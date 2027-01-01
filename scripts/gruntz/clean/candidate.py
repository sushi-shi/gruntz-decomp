"""The exported project against what `gruntz link` makes of the same commit.

Two things have to hold, and together they are the candidate image:

* the project compiles every unit to the object the reconstruction compiles,
  but for the order of type records, vtables and their thunks, and the places of
  a precompiled header's inline functions among the unit's own, which cl takes
  from addresses and offsets of its own (gruntz.clean.objects);
* the project's own link of the reconstruction's objects is the candidate byte
  for byte.

The project's own GRUNTZ.EXE is the candidate where no such thing moved.
Otherwise it has to be the same things, with the same bytes, in another order
of these kinds and of what the linker orders by them (gruntz.clean.images).
"""

import json
import os
from pathlib import Path
import shutil
import struct
import sys
import tempfile

from gruntz import graph
from gruntz.clean import images, objects

#: Where `gruntz link` leaves its image and its objects, and the project its own.
CANDIDATE, OBJECTS = graph.CANDIDATE_EXE, graph.BASE_DIR
IMAGE, PROJECT_OBJECTS = 'build/GRUNTZ.EXE', 'build/obj'
#: The project's link of objects it was given (`build.py --objects`).
LINKED = 'build/linked/GRUNTZ.EXE'
LINK = (sys.executable, '-m', 'gruntz', 'link')


def place(image, offset):
    """Where the byte at a file offset is once the image is loaded."""
    try:
        pe = struct.unpack_from('<I', image, 0x3C)[0]
        count, = struct.unpack_from('<H', image, pe + 6)
        first = pe + 24 + struct.unpack_from('<H', image, pe + 20)[0]
        for at in range(first, first + count * 40, 40):
            _vsize, rva, size, start = struct.unpack_from('<IIII', image, at + 8)
            if start <= offset < start + size:
                name = image[at:at + 8].rstrip(b'\0').decode('latin-1')
                return f'{name} RVA 0x{rva + offset - start:x}'
    except struct.error:
        pass
    return 'the headers'


def difference(project, candidate):
    """Where two images are not the same file, or ''."""
    if project == candidate:
        return ''
    shared = min(len(project), len(candidate))
    unequal = [at for at in range(shared) if project[at] != candidate[at]]
    said = []
    if len(project) != len(candidate):
        said.append(f"{len(project):,} bytes, the candidate has {len(candidate):,}")
    if unequal:
        at = unequal[0]
        said.append(f'{len(unequal):,} byte(s) differ, the first at file offset 0x{at:x} '
                    f'({place(candidate, at)}): {project[at]:02x}, the candidate has '
                    f'{candidate[at]:02x}')
    return '; '.join(said)


def link_environment(repo):
    """The environment `LINK` runs in, for the sources in the checkout `repo`."""
    return {**os.environ, 'GRUNTZ_DIR': str(repo), 'PYTHONPATH': str(repo / 'scripts')}


def compare_images(ours, theirs):
    for path in (ours, theirs):
        if not path.is_file():
            return f'there is no {path}'
    return difference(ours.read_bytes(), theirs.read_bytes())


def compare_order(ours, theirs):
    """(why the image `ours` is not the things of `theirs` in another order,
    what is in another order)."""
    try:
        why, found = images.compare(*(images.Image(
            path.read_bytes(), path.with_suffix('.map').read_text(errors='replace'))
            for path in (ours, theirs)))
    except (OSError, ValueError, KeyError, struct.error) as error:
        return f'it cannot be compared: {error}', ''
    return why, images.report(found)


def compare_objects(project, repo):
    """(why the objects are not the same, the units written in another order)."""
    wrong, moved = [], []
    units = {unit['name']: 'pch' in unit
             for unit in json.loads((project / 'build.json').read_text())['units']}
    for unit, precompiled in units.items():
        paths = (project / PROJECT_OBJECTS / f'{unit}.obj', repo / OBJECTS / f'{unit}.obj')
        absent = [path for path in paths if not path.is_file()]
        if absent:
            wrong.append(f'there is no {absent[0]}')
            continue
        ours, theirs = (path.read_bytes() for path in paths)
        why = objects.difference(ours, theirs, precompiled)
        if why:
            wrong.append(f'{unit}: {why}')
        elif objects.emission(ours) != objects.emission(theirs):
            moved.append(unit)
    return (f'{len(wrong)} of {len(units)} object(s) are not the reconstruction\'s: '
            + '; '.join(wrong[:5]) if wrong else ''), moved


def shell(project, flake):
    """`nix develop` for the project, from a copy of its flake alone: `path:.`
    would copy the whole build directory to the store."""
    for name in ('flake.nix', 'flake.lock'):
        shutil.copyfile(project / name, flake / name)
    shutil.copytree(project / 'nix', flake / 'nix')
    return ('nix', 'develop', f'path:{flake}', '-c')


def check(project, repo, run, environment=None):
    """(problem, report) of the built `project` against `gruntz link` in `repo`.
    `run(argv, directory, environment)` runs a command and returns its exit
    code; `environment` is the one the project is built in."""
    project, repo = Path(project), Path(repo)
    if run(LINK, repo, link_environment(repo)):
        return f'`gruntz link` failed in {repo}', ''
    problem, moved = compare_objects(project, repo)
    if problem:
        return problem, ''
    with tempfile.TemporaryDirectory(prefix='gruntz-flake-') as flake:
        if run((*shell(project, Path(flake)), 'python3', 'build.py',
                '--objects', str(repo / OBJECTS)), project,
               dict(os.environ) if environment is None else environment):
            return 'the project cannot link the reconstruction\'s objects', ''
    problem = compare_images(project / LINKED, repo / CANDIDATE)
    if problem:
        return f'the project links the same objects to another image: {problem}', ''
    apart = compare_images(project / IMAGE, repo / CANDIDATE)
    if not apart:
        return '', f'the same objects and the same link; {IMAGE} is the candidate byte for byte'
    why, order = compare_order(project / IMAGE, repo / CANDIDATE)
    if why:
        return f'{IMAGE} is not the candidate in another order: {why} ({apart})', ''
    return '', (f'the same objects and the same link; {IMAGE} is the candidate but for the order '
                f'of {order} ({apart}): cl wrote {len(moved)} unit(s) in another order: '
                f'{" ".join(moved)}')
