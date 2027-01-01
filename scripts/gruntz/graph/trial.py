"""gruntz.graph.trial - one unit compiled outside the build and scored.

    a source --cl--> <work>/base/<unit>.obj --normalize, objdiff--> {function: percent}

The steps of `gruntz match` on a private copy of one unit's pairing: trials run
side by side and never touch the tree, build/objdiff or the ninja state. The
retail objects are the ones the last build delinked, so a function is scored
under the name the build's labels give it. `gruntz match --try`,
`gruntz walls inline-trace --try`, `inline-solve --try` and `gruntz
names-in-front` compile through here.
"""

from __future__ import annotations

import os
import shutil
import sys
from contextlib import contextmanager
from pathlib import Path
from typing import NamedTuple

from gruntz import graph
from gruntz.core.paths import BUILD, REPO

#: Scratch of `--try`; a run removes its own.
SCRATCH = BUILD / "try"


class Built(NamedTuple):
    unit: str
    work: Path
    given: Path | None         # the alternative source, as it was named
    source: Path               # its copy that cl was given
    flags: list                # of the unit, without the told count and the pch
    object: Path               # as cl wrote it, until `normalize`


@contextmanager
def built(unit: str, work: Path, *, source: Path | None = None,
          names_in_front: int = 0):
    """`unit` compiled into `work`, which is removed afterwards.

    `source` replaces the unit's own file. It is compiled as `<work>/<the
    unit's path>`: an anonymous namespace is named for the path below src/. Its
    quoted includes are found beside `source`, then in the unit's directory."""
    from gruntz.graph import pch
    from gruntz.graph.cc import compile_unit
    from gruntz.manifest import by_unit, flag_profiles

    spec = by_unit()[unit]
    own = compiled = REPO / spec["source"]
    flags = list(flag_profiles()[spec["flags"]])
    shutil.rmtree(work, ignore_errors=True)
    try:
        if source is not None:
            from gruntz.tool.wine import winepath
            compiled = work / spec["source"]
            compiled.parent.mkdir(parents=True)
            shutil.copyfile(source, compiled)
            flags += [f"/I{winepath(folder.resolve())}"
                      for folder in (source.parent, own.parent)]
        out = work / "base" / f"{unit}.obj"
        compile_unit(compiled, out, flags, names_in_front=names_in_front,
                     pch=pch.for_unit(unit, names_in_front=names_in_front))
        yield Built(unit, work, source, compiled, flags, out)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def normalize(made: Built) -> None:
    """Pair the trial's object with retail's, both normalized in `work`."""
    from gruntz.compare import normalize as pairing
    pairing.normalize(made.work / "base", REPO / graph.TARGET_DIR, made.work,
                      [made.unit], quiet=True)


def score(made: Built) -> dict[str, float]:
    """{function: percent} of a trial that is not normalized yet."""
    from gruntz.compare import project
    from gruntz.tool import objdiff
    from gruntz.verify import scores as report
    normalize(made)
    project.project([made.unit], REPO / graph.TARGET_DIR, made.work)
    found = report.functions(report.load(
        objdiff.report(made.work, made.work / "report.json")))
    return {name: pct for (owner, name), pct in found.items() if owner == made.unit}


def scores(unit: str, work: Path, *, source: Path | None = None,
           names_in_front: int = 0) -> dict[str, float]:
    """Compile `unit` into `work` and score it."""
    with built(unit, work, source=source, names_in_front=names_in_front) as made:
        return score(made)


@contextmanager
def tried(unit: str, source: Path):
    """The unit built from the alternative file, told the count the build
    tells it."""
    from gruntz import names_in_front
    try:
        with built(unit, SCRATCH / f"{unit}.{os.getpid()}", source=source,
                   names_in_front=names_in_front.told(unit)) as made:
            yield made
    finally:
        try:
            SCRATCH.rmdir()                # empty unless another trial runs
        except OSError:
            pass


def missing(files: list[Path], verb: str) -> bool:
    """Names the trial sources that do not exist."""
    gone = [str(path) for path in files if not path.is_file()]
    if gone:
        print(f"[{verb}] no such file: {' '.join(gone)}", file=sys.stderr)
    return bool(gone)


def each(unit: str, files: list[Path], verb: str, use) -> tuple[list, int]:
    """([(number, file, use(built))], failures): a source that does not
    compile is reported and the next one tried."""
    from gruntz.tool import ToolError
    found, failed = [], 0
    for number, path in enumerate(files, 1):
        try:
            with tried(unit, path) as made:
                found.append((number, path, use(made)))
        except ToolError as error:
            failed += 1
            print(f"[{verb}] {path}: {error}", file=sys.stderr)
    return found, failed
