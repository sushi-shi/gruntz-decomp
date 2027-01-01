"""gruntz.graph.trial - one unit compiled outside the build and scored.

    a source --cl--> <work>/base/<unit>.obj --normalize, objdiff--> {function: percent}

The steps of `gruntz match` on a private copy of one unit's pairing: trials run
side by side and never touch the tree, build/objdiff or the ninja state. The
retail objects are the ones the last build delinked, so a function is scored
under the name the build's labels give it. `gruntz match --try` and
`gruntz names-in-front` compile through here.
"""

from __future__ import annotations

import os
import shutil
from pathlib import Path

from gruntz import graph
from gruntz.core.paths import BUILD, REPO

#: Scratch of `--try`; a run removes its own.
SCRATCH = BUILD / "try"


def scores(unit: str, work: Path, *, source: Path | None = None,
           names_in_front: int = 0) -> dict[str, float]:
    """Compile `unit` into `work` and score it; `work` is removed afterwards.

    `source` replaces the unit's own file. It is compiled as `<work>/<the
    unit's path>`: an anonymous namespace is named for the path below src/. Its
    quoted includes are found beside `source`, then in the unit's directory."""
    from gruntz.compare import normalize, project
    from gruntz.graph import pch
    from gruntz.graph.cc import compile_unit
    from gruntz.manifest import by_unit, flag_profiles
    from gruntz.tool import objdiff
    from gruntz.verify import scores as report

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
        compile_unit(compiled, work / "base" / f"{unit}.obj", flags,
                     names_in_front=names_in_front,
                     pch=pch.for_unit(unit, names_in_front=names_in_front))
        target = REPO / graph.TARGET_DIR
        normalize.normalize(work / "base", target, work, [unit], quiet=True)
        project.project([unit], target, work)
        found = report.functions(report.load(
            objdiff.report(work, work / "report.json")))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return {name: pct for (owner, name), pct in found.items() if owner == unit}


def try_source(unit: str, source: Path) -> dict[str, float]:
    """The unit's scores with the alternative file, told the count the build
    tells it."""
    from gruntz import names_in_front
    work = SCRATCH / f"{unit}.{os.getpid()}"
    try:
        return scores(unit, work, source=source, names_in_front=names_in_front.told(unit))
    finally:
        try:
            SCRATCH.rmdir()                # empty unless another trial runs
        except OSError:
            pass
