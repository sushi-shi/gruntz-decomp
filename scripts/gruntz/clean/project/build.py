"""Compile and link the standalone Win32 game; never launch it.

    python3 build.py [--jobs N] [--objects DIR]        inside `nix develop path:.`

build.json says what is built: every unit with its compiler flags, the
precompiled headers, and the link line. Its objects and libraries are in the
order the original was linked in. The linker takes the objects on the command
line first and pulls the rest out of the libraries as they are needed, so that
order decides where everything stands in build/GRUNTZ.EXE. The image depends on
the source tree alone: cl.exe orders some of what it emits by the path of the
source and puts the time into the names of unnamed namespaces, so it sees the
project as drive G: and its clock stands still, wherever and whenever it runs.

--objects DIR links the units' objects in DIR instead of compiling them, into
build/linked/GRUNTZ.EXE.

A new unit goes into `units`; one that the link line does not name is linked
last. To place it, add its name to `link.objects` or to the members of a
library.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import hashlib
import json
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / 'scripts'))

from gruntzbuild import linker, pch
from gruntzbuild.tool import ToolError, cl, import_library, link, rc
from gruntzbuild.tool.wine import (era_tool, init_prefix, run, shutdown_wineserver,
                                   verify_prefix, winepath)

#: import library -> the variable that names the vendor's own DLL (flake.nix)
VENDOR_DLLS = {'mss32.lib': 'GRUNTZ_MSS32', 'smackw32.lib': 'GRUNTZ_SMACKW32'}
LINK_FLAGS = ['/NOLOGO', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/INCREMENTAL:YES',
              '/FIXED:NO', '/OPT:NOREF', '/OPT:NOICF']
DRIVE = 'g:'
LINK_ERRORS = ('LNK4006', 'LNK2005', 'LNK2001', 'LNK2019')


def prepare_compiler(clock):
    """A Wine prefix of the project's own in which the project is drive G:, and
    a clock that stands still for every compiler run."""
    init_prefix()
    drive = Path(os.environ['WINEPREFIX']) / 'dosdevices' / DRIVE
    if not drive.is_symlink() or Path(os.readlink(drive)) != ROOT:
        drive.unlink(missing_ok=True)
        drive.symlink_to(ROOT, target_is_directory=True)
    verify_prefix()
    seen = winepath(ROOT / 'build.json').lower()
    if seen != f'{DRIVE}\\build.json':
        raise ToolError(f'Wine sees the project at {seen}, not on drive {DRIVE}')
    frozen = ['env', *(f'{name}={value}' for name, value in linker.frozen_clock(clock).items())]
    cl.run = lambda argv, **options: run([*frozen, *argv], **options)


def build_import_library(name, directory):
    """The library of a vendor DLL, from the DLL's own export table."""
    dll = os.environ.get(VENDOR_DLLS[name])
    if not dll:
        raise ToolError(f'{VENDOR_DLLS[name]} is not set: run inside `nix develop path:.`')
    return import_library.write(import_library.dll_exports(Path(dll)), directory / name)


def shared_fingerprint(project):
    """Conservative header closure: a changed header invalidates every object."""
    digest = hashlib.sha256(json.dumps(project['pch'], sort_keys=True).encode())
    paths = [ROOT / 'build.py', *(ROOT / row['source'] for row in project['pch'].values())]
    for directory in ('src', 'include', 'vendor', 'scripts'):
        paths.extend(path for path in (ROOT / directory).rglob('*')
                     if path.suffix.lower() in ('.h', '.hpp', '.inl', '.inc', '.py'))
    for path in sorted(paths):
        digest.update(str(path.relative_to(ROOT)).encode() + b'\0' + path.read_bytes())
    for variable in ('MSVC_DIR', 'DXSDK_DIR'):
        digest.update(os.environ[variable].encode() + b'\0')
    return digest.digest()


def compiler_flags(unit):
    """The unit's flags, and the front end it asks for (`names_in_front`)."""
    if not unit.get('names_in_front'):
        return unit['flags']
    from gruntzbuild import names_in_front
    return [*unit['flags'], *names_in_front.flag(unit['names_in_front'])]


def header_images(project, directory):
    """{(header project, flags, names): (row, unit, image, object)}: one
    precompiled header for each set of flags its units are compiled with. The
    object of the first is the one the link line names."""
    images = {}
    for unit in project['units']:
        name = unit.get('pch', pch.AUTO)
        key = image_key(unit)
        if name == pch.AUTO or key in images:
            continue
        row = project['pch'][name]
        others = sum(1 for other in images if other[0] == name)
        stem = f'{name}.{others}' if others else row['object']
        images[key] = (row, unit, directory / f'{stem}.pch', directory / f'{stem}.obj')
    return images


def image_key(unit):
    return (unit.get('pch'), tuple(unit['flags']), unit.get('names_in_front', 0))


def precompile(image, shared):
    row, unit, path, obj = image
    stamp = path.with_suffix('.sha256')
    flags = compiler_flags(unit)
    expected = hashlib.sha256(shared + json.dumps([row, flags]).encode()).hexdigest()
    if path.is_file() and obj.is_file() and stamp.is_file() and stamp.read_text() == expected:
        return
    stamp.unlink(missing_ok=True)
    path.unlink(missing_ok=True)
    cl.compile(ROOT / row['source'], obj, [*flags, *pch.create_flags(row['header'], path)])
    stamp.write_text(expected)


def compile_unit(unit, directory, shared, images):
    source = ROOT / unit['source']
    obj = directory / (unit['name'] + '.obj')
    stamp = obj.with_suffix('.sha256')
    expected = hashlib.sha256(shared + source.read_bytes()
                              + json.dumps(unit, sort_keys=True).encode()).hexdigest()
    if obj.is_file() and stamp.is_file() and stamp.read_text() == expected:
        return obj, False
    stamp.unlink(missing_ok=True)
    flags, own = compiler_flags(unit), None
    if unit.get('pch') == pch.AUTO:
        # The unit's own headers: an image this compile makes and nothing reads.
        own = directory / (unit['name'] + '.pch')
        own.unlink(missing_ok=True)
        flags = [*flags, *pch.use_flags(pch.AUTO, own)]
    elif 'pch' in unit:
        row, _unit, image, _obj = images[image_key(unit)]
        flags = [*flags, *pch.use_flags(row['header'], image)]
    try:
        cl.compile(source, obj, flags)
    finally:
        if own:
            own.unlink(missing_ok=True)
    stamp.write_text(expected)
    return obj, True


def compile_all(project, build, jobs, given=None):
    """Every object of the project: {name on the link line: file}. With `given`
    the units' objects come from that directory and only the precompiled
    headers' are made here."""
    objects = build / 'obj'
    headers = build / 'pch'
    objects.mkdir(parents=True, exist_ok=True)
    headers.mkdir(parents=True, exist_ok=True)
    shared = shared_fingerprint(project)
    images = header_images(project, headers)
    units, compiled = project['units'], 0
    for unit in units:
        compiler_flags(unit)    # makes its front end, before two threads want the same one
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for done in [pool.submit(precompile, image, shared) for image in images.values()]:
            done.result()
        made = {obj.stem: obj for _row, _unit, _path, obj in images.values()}
        if given:
            return made | {unit['name']: given / (unit['name'] + '.obj') for unit in units}
        work = [pool.submit(compile_unit, unit, objects, shared, images) for unit in units]
        for count, future in enumerate(as_completed(work), 1):
            obj, changed = future.result()
            compiled += changed
            if changed:
                print(f'[{count}/{len(units)}] {obj.stem}', flush=True)
    print(f'Compiled {compiled} of {len(units)} units', flush=True)
    return made | {unit['name']: objects / (unit['name'] + '.obj') for unit in units}


def build_archive(name, members, directory):
    """One library of our own objects, as LIB.EXE makes it."""
    library = directory / name
    library.unlink(missing_ok=True)
    response = library.with_suffix('.rsp')
    response.write_text('\n'.join([f'/OUT:"{winepath(library)}"',
                                   *(f'"{winepath(obj)}"' for obj in members)]) + '\n')
    output, _rc = run(['wine', str(era_tool('lib.exe')), '/NOLOGO', f'@{winepath(response)}'],
                      cwd=directory, success=library)
    if not library.exists():
        raise ToolError(f'LIB.EXE made no {name}:\n{output}')
    return library


def link_line(project, objects, resource, directory):
    """The libraries in order, the command line's objects in order, the resource."""
    plan, archived, arguments = project['link'], set(), []
    named = [*plan['objects'], *(member for library in plan['libraries']
                                 for member in library.get('members', ()))]
    missing = [name for name in named if name not in objects or not objects[name].is_file()]
    if missing:
        raise ToolError(f'build.json links objects that are not there: {", ".join(missing)}')
    for library in plan['libraries']:
        name, members = library['name'], library.get('members')
        if members:
            archived.update(members)
            arguments.append(build_archive(name, [objects[member] for member in members],
                                           directory))
        elif name in VENDOR_DLLS:
            arguments.append(build_import_library(name, directory))
        else:
            arguments.append(name)
    last = [unit['name'] for unit in project['units']
            if unit['name'] not in archived and unit['name'] not in plan['objects']]
    if last:
        print(f'Linked last, build.json places them nowhere: {", ".join(last)}')
    arguments += [objects[name] for name in [*plan['objects'], *last]]
    return [f'"{winepath(item)}"' if isinstance(item, Path) else item
            for item in [*arguments, resource]]


def link_game(project, objects, out):
    """GRUNTZ.EXE and its map in `out`, always from nothing: with an .ilk of an
    earlier link beside it, link.exe would patch the old image instead."""
    libraries = out / 'lib'
    libraries.mkdir(parents=True, exist_ok=True)
    resource = out / 'Gruntz.res'
    rc.compile(ROOT / 'src/Gruntz/Gruntz.rc', resource)
    executable, response, symbols = out / 'GRUNTZ.EXE', out / 'link.rsp', out / 'GRUNTZ.map'
    response.write_text('\n'.join([
        *LINK_FLAGS, f'/OUT:"{winepath(executable)}"', f'/MAP:"{winepath(symbols)}"',
        *link_line(project, objects, resource, libraries)]) + '\n')
    (out / 'GRUNTZ.ilk').unlink(missing_ok=True)
    output = link.link([f'@{winepath(response)}'], cwd=out, expect=[executable, symbols],
                       exe=linker.era_qsort_linker(),
                       env=linker.frozen_clock(project['link']['time']))
    (out / 'link.log').write_text(output)
    if any(code in output for code in LINK_ERRORS):
        raise ToolError(f'link reported duplicate or unresolved symbols:\n{output}')
    return executable


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--objects', type=Path, metavar='DIR',
                        help='link the objects in DIR instead of compiling the units')
    args = parser.parse_args(argv)
    given = args.objects.resolve() if args.objects else None
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    os.chdir(ROOT)
    # Always isolate the project from the caller's matching/build Wine prefix.
    os.environ['WINEPREFIX'] = str(ROOT / 'build/wineprefix')
    os.environ.setdefault('WINEDLLOVERRIDES', 'mscoree,mshtml=')
    build = ROOT / 'build'
    build.mkdir(exist_ok=True)
    try:
        project = json.loads((ROOT / 'build.json').read_text())
        prepare_compiler(project['link']['time'])
        objects = compile_all(project, build, args.jobs, given)
        print(link_game(project, objects, build / 'linked' if given else build))
        return 0
    except (ToolError, OSError, KeyError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1
    finally:
        shutdown_wineserver()


if __name__ == '__main__':
    raise SystemExit(main())
