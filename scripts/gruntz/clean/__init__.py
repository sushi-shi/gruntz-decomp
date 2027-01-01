"""Export one standalone C++ source project from a committed reconstruction.

    gruntz clean --out DIR [--ref REVISION | --working-tree] [--verify]

The project compiles and links on its own, on the link line `gruntz link` uses
(docs/vc5/linker-flags.md). What that line is made from here (retail's link
order, the archive plan, the precompiled headers) reaches the project as plain
lists in `build.json`. `--verify` builds the project and compares it with what
`gruntz link` makes here (gruntz.clean.candidate).
"""

import argparse
import ast
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import tarfile
import tempfile
import tomllib

from gruntz.clean.lexer import clean_source
from gruntz.tool.cl import CLOCK

TEMPLATE = 'scripts/gruntz/clean/project/'
MARKER = '.gruntz-source-export'
BRIDGES = ('__init__.py', 'wine.py', 'cl.py', 'import_library.py', 'link.py', 'rc.py')
#: Modules of the project made from single definitions of ours, so the project
#: has no second version of them: {output: (module, names, docstring)}.
PARTS = {
    'scripts/gruntzbuild/linker.py': (
        'scripts/gruntz/graph/link.py',
        ('QSORT_DLL', 'LINKER_DIR', '_pe', '_file_offset', 'import_slot', 'bind_import',
         'era_qsort_linker'),
        """The linker as it ran in 1998: a copy of link.exe.

link.exe sorts with the `qsort` of its host's MSVCRT.DLL and leaves ties, so
the order of the import tables depends on that function. The copy takes it
from a small DLL built out of the toolchain's own LIBCMT.LIB."""),
    'scripts/gruntzbuild/pch.py': (
        'scripts/gruntz/graph/pch.py', ('AUTO', 'create_flags', 'use_flags'),
        """The compiler flags that make and use a precompiled header."""),
}
#: Shipped only when a function has a row in the table: the back end that is
#: told its counts of names (docs/tooling/names-in-front.md).
NAMES_IN_FRONT = 'config/exact/names-in-front.tsv'
TOLD_COMPILER = ('scripts/gruntz/names_in_front/compiler.py',
                 'scripts/gruntzbuild/names_in_front.py')
#: What rva.h is without the annotations. It stays a header of its own: cl 5.0
#: counts every header file it opens among the names in front of a function, so
#: with the integer types included directly some functions compile differently.
INTS = '''#ifndef GRUNTZ_NO_PROJECT_INTS
#include <Ints.h>
#endif
'''
INTS_HEADER = f'''#ifndef GRUNTZ_PROJECTINTS_H
#define GRUNTZ_PROJECTINTS_H

// The project's integer types. A library whose own text uses none of them
// defines GRUNTZ_NO_PROJECT_INTS in its StdAfx.h. This stays a header apart from
// Ints.h: cl 5.0 compiles a few functions differently when a unit opens one
// header less.

{INTS}
#endif
'''


def snapshot(repo, revision, working=False):
    commit = subprocess.check_output(
        ['git', '-C', str(repo), 'rev-parse', '--verify', f'{revision}^{{commit}}'],
        text=True).strip()
    if working:
        names = subprocess.check_output(['git', '-C', str(repo), 'ls-files', '-z'],
                                        text=True).split('\0')
        return commit, {name: (repo / name).read_bytes() for name in names
                        if name and not (repo / name).is_symlink() and (repo / name).is_file()}
    data = subprocess.check_output(['git', '-C', str(repo), 'archive', commit])
    with tarfile.open(fileobj=io.BytesIO(data)) as archive:
        return commit, {entry.name: archive.extractfile(entry).read()
                        for entry in archive if entry.isfile()}


def renamed(text):
    """One of our modules as a module of the project."""
    return text.replace('gruntz.', 'gruntzbuild.').replace('`gruntz init`',
                                                           '`python3 build.py`')


def extract(text, names, docstring):
    """A module that holds the top-level definitions `names` of the module
    `text`, in its order, and the imports they use."""
    tree, wanted, body, imports = ast.parse(text), set(names), [], []
    for node in tree.body:
        name = (node.name if isinstance(node, (ast.FunctionDef, ast.ClassDef)) else
                node.targets[0].id if isinstance(node, ast.Assign)
                and isinstance(node.targets[0], ast.Name) else None)
        if name in wanted:
            wanted.discard(name)
            body.append(node)
    if wanted:
        raise ValueError(f'no definition of {", ".join(sorted(wanted))}')
    used = {node.id for part in body for node in ast.walk(part) if isinstance(node, ast.Name)}
    for node in tree.body:
        if isinstance(node, (ast.Import, ast.ImportFrom)) and node.names[0].name != 'annotations':
            kept = [alias for alias in node.names
                    if (alias.asname or alias.name).split('.')[0] in used]
            if kept:
                node.names = kept
                imports.append(ast.unparse(node))
    parts = [f'"""{docstring}\n"""' if '\n' in docstring else f'"""{docstring}"""',
             'from __future__ import annotations', '\n'.join(imports)]
    previous = None
    source = '\n\n'.join(part for part in parts if part)
    for node in body:
        plain = isinstance(node, ast.Assign)
        source += ('\n' if plain and isinstance(previous, ast.Assign) else
                   '\n\n' if plain else '\n\n\n') + ast.get_source_segment(text, node)
        previous = node
    return source + '\n'


def link_plan(files, manifest, names):
    """The link line of `gruntz link`, without retail's addresses: the objects
    of the command line in order, and the libraries in order with the members
    of those made here."""
    from gruntz.graph import archives
    from gruntz.graph.link import place_preludes
    with tempfile.TemporaryDirectory() as temp:
        order, plan = Path(temp) / 'link_order.tsv', Path(temp) / 'link_archives.tsv'
        order.write_bytes(files['config/retail/link_order.tsv'])
        plan.write_bytes(files['config/link_archives.tsv'])
        line = archives.link_line(sorted(Path(f'{name}.obj') for name in names),
                                  plan=archives.read_plan(plan), rows=archives.read_order(order))
    stems = {path.stem for path in line.cmdline}
    place_preludes(line, [(Path(f'{prelude_object(project, row)}.obj'), row['object_after'])
                          for project, row in manifest.get('pch', {}).items()
                          if row.get('object_after') in stems])
    return {'time': CLOCK,
            'objects': [path.stem for path in line.cmdline],
            'libraries': [{'name': library.name,
                           **({'members': [path.stem for path in members]} if members else {})}
                          for library, members in line.libraries]}


def prelude_object(project, row):
    """The name of the object a project's precompiled header leaves."""
    return f'{project}.{PurePosixPath(row["source"]).stem}'


def told(files):
    """{unit: {function: what its compiler is told}}; empty without a table."""
    if NAMES_IN_FRONT not in files:
        return {}
    from gruntz.names_in_front import table
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / 'names-in-front.tsv'
        path.write_bytes(files[NAMES_IN_FRONT])
        return {unit: {name: [count.names, count.made, list(map(list, count.headers)), count.group] for name, count in sorted(counts.items())}
                for unit, counts in table.counts(table.read(path)).items()}


def generate(files):
    manifest = tomllib.loads(files['config/units.toml'].decode())
    projects = manifest.get('pch', {})
    counts = told(files)
    units = []
    names = set()
    for unit in manifest['unit']:
        name, source = unit['unit'], unit['source']
        if name in names or not name or any(c not in 'abcdefghijklmnopqrstuvwxyz0123456789_-' for c in name):
            raise ValueError(f'invalid or duplicate unit name: {name}')
        names.add(name)
        if not source.startswith(('src/', 'vendor/')):
            raise ValueError(f'unsupported unit source: {source}')
        if unit.get('pch', 'auto') != 'auto' and unit['pch'] not in projects:
            raise ValueError(f'{name}: unknown precompiled header {unit["pch"]}')
        units.append({'name': name, 'source': source, 'flags': manifest['flags'][unit['flags']],
                      **({'pch': unit['pch']} if 'pch' in unit else {}),
                      **({'names_in_front': counts[name]} if name in counts else {})})
    if not units:
        raise ValueError('empty source manifest')
    sources = {unit['source'] for unit in units} | {row['source'] for row in projects.values()}
    sources.update(name for name in files if name.startswith(('src/', 'include/'))
                   and Path(name).suffix.lower() in ('.h', '.hpp', '.inl', '.inc', '.rc'))
    sources.discard('include/rva.h')
    if INTS not in files['include/rva.h'].decode() or 'include/ProjectInts.h' in files:
        raise ValueError('include/rva.h is not what include/ProjectInts.h stands in for')
    output = {'include/ProjectInts.h': INTS_HEADER.encode()}
    for name in sorted(sources):
        try:
            data = files[name]
            output[name] = (data if name.startswith('vendor/') else
                            clean_source(data.decode('utf-8')).encode('utf-8'))
        except (ValueError, KeyError) as error:
            raise ValueError(f'{name}: {error}') from error
    for name, data in sorted(files.items()):
        if name.startswith(TEMPLATE):
            output[name.removeprefix(TEMPLATE)] = data
        elif name.startswith('src/Gruntz/res/'):
            output[name] = data
        elif name.startswith('vendor/') and (Path(name).suffix.lower() in ('.h', '.hpp', '.inl', '.inc')
                                            or Path(name).name in ('README', 'LICENSE', 'COPYING')):
            output[name] = data
    for name in BRIDGES:
        output[f'scripts/gruntzbuild/tool/{name}'] = renamed(
            files[f'scripts/gruntz/tool/{name}'].decode()).encode()
    for name, (module, wanted, docstring) in PARTS.items():
        output[name] = renamed(extract(files[module].decode(), wanted, docstring)).encode()
    if counts:
        output[TOLD_COMPILER[1]] = renamed(files[TOLD_COMPILER[0]].decode()).encode()
    output['scripts/gruntzbuild/play.py'] = files['scripts/gruntz/graph/play.py']
    for name in ('scripts/gruntzbuild/__init__.py', 'scripts/gruntzbuild/core/__init__.py'):
        output[name] = b''
    for name in ('LICENSE', 'nix/toolchain.nix', 'nix/runtime.nix'):
        output[name] = files[name]
    output['build.json'] = (json.dumps({
        'units': units,
        'pch': {project: {'header': row['header'], 'source': row['source'],
                          'object': prelude_object(project, row)}
                for project, row in projects.items()},
        'link': link_plan(files, manifest, names)}, indent=2) + '\n').encode()
    lock = json.loads(files['flake.lock'])
    nixpkgs = lock['nodes'][lock['nodes']['root']['inputs']['nixpkgs']]
    output['flake.lock'] = (json.dumps({'nodes': {'nixpkgs': nixpkgs,
        'root': {'inputs': {'nixpkgs': 'nixpkgs'}}}, 'root': 'root', 'version': lock['version']},
        indent=2) + '\n').encode()
    for name in output:
        path = PurePosixPath(name)
        if path.is_absolute() or any(part in ('..', '.git', 'tests', '__pycache__') for part in path.parts):
            raise ValueError(f'unsafe output name: {name}')
    for name in ('build.py', 'flake.nix', 'scripts/gruntzbuild/core/paths.py'):
        if name not in output:
            raise ValueError(f'missing export template: {name}')
    return output


def validate_output(repo, requested):
    path = requested.absolute()
    if path.is_symlink() or any(parent.is_symlink() for parent in path.parents):
        raise ValueError('output must not traverse symlinks')
    path, repo = path.resolve(), repo.resolve()
    if path == repo or path in repo.parents:
        raise ValueError('output must not contain the repository')
    if path.is_relative_to(repo) and (not path.is_relative_to(repo / 'build') or path == repo / 'build'):
        raise ValueError('output in this checkout must be a child of build/')
    if path.exists():
        marker = path / MARKER
        if not marker.is_file() or marker.is_symlink():
            raise ValueError('existing output is not a generated directory')
        if any(path.rglob('.git')):
            raise ValueError('output contains a Git repository; export to a fresh directory')
        try:
            metadata = json.loads(marker.read_text())
            if not isinstance(metadata, dict) or metadata.get('generator') != 'gruntz clean':
                raise ValueError('unrecognized output marker')
        except json.JSONDecodeError as error:
            raise ValueError('invalid output marker') from error
    return path


def write_output(repo, requested, files, commit, working=False):
    output = validate_output(repo, requested)
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.gruntz-source-', dir=output.parent) as temp:
        staging = Path(temp) / 'project'
        staging.mkdir()
        for name, data in sorted(files.items()):
            path = staging / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        (staging / MARKER).write_text(json.dumps({
            'generator': 'gruntz clean', 'commit': commit, 'working_tree': working}) + '\n')
        if output.exists():
            shutil.rmtree(output)
        staging.rename(output)
    return output


def verify(repo, output):
    """Build the project at `output` in its own Nix shell and compare it with
    what `gruntz link` makes of the sources in `repo`."""
    from gruntz.clean import candidate

    def run(argv, directory, environment=None):
        return subprocess.run(argv, cwd=directory, env=environment).returncode

    if run(('nix', 'develop', 'path:.', '-c', 'python3', 'build.py'), output):
        raise ValueError(f'{output} does not build')
    problem, report = candidate.check(output, repo, run)
    if problem:
        raise ValueError(problem)
    print(f'Verified: {report}')


def main(argv=None):
    from gruntz.core.paths import REPO
    parser = argparse.ArgumentParser(prog='gruntz clean', description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--out', type=Path, default=REPO / 'build/clean-source')
    parser.add_argument('--ref', default='HEAD')
    parser.add_argument('--working-tree', action='store_true', help='preview tracked working files, including staged additions')
    parser.add_argument('--verify', action='store_true',
                        help='build the exported project in its own Nix shell and compare it '
                             'with what `gruntz link` makes here')
    args = parser.parse_args(argv)
    try:
        if args.working_tree and args.ref != 'HEAD':
            raise ValueError('--working-tree cannot be combined with --ref')
        commit, inputs = snapshot(REPO, args.ref, args.working_tree)
        if args.verify and inputs != snapshot(REPO, 'HEAD', True)[1]:
            raise ValueError(f'--verify compares with `gruntz link` of this checkout, whose files '
                             f'are not those of {args.ref}: check that revision out with nothing '
                             f'modified, or export with --working-tree')
        files = generate(inputs)
        output = write_output(REPO, args.out, files, commit, args.working_tree)
        digest = hashlib.sha256(b''.join(name.encode() + b'\0' + data
                                         for name, data in sorted(files.items()))).hexdigest()
        print(f'Exported {len(files)} files to {output}\nSource: {commit}\nSHA-256: {digest}', flush=True)
        if args.verify:
            verify(REPO, output)
        return 0
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
