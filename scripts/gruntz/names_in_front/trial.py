"""gruntz.names_in_front.trial - one unit compiled with one count, scored.

    the unit's source --cl /Bx build/told/<N>/c1xx.dll--> build/told/trial/<unit>/<N>/
                      --normalize, objdiff--> {function: fuzzy percent}

The same steps as `gruntz match`, on a private copy of one unit's pairing, so
trials run side by side and never touch build/objdiff. The target objects are
the ones the last build delinked.
"""

from __future__ import annotations

import shutil
from pathlib import Path

from gruntz import graph
from gruntz.core.paths import BUILD, REPO
from gruntz.names_in_front import compiler, table

TRIAL = BUILD / compiler.TOLD / "trial"


def scores(unit: str, more: int) -> table.Scores:
    """The unit compiled with `more` names in front: its functions' scores."""
    from gruntz.compare import normalize, project
    from gruntz.graph.cc import compile_unit
    from gruntz.manifest import by_unit, flag_profiles
    from gruntz.tool import objdiff
    from gruntz.verify import scores as report

    spec = by_unit()[unit]
    work = TRIAL / unit / str(more)
    shutil.rmtree(work, ignore_errors=True)
    try:
        compile_unit(REPO / spec["source"], work / "base" / f"{unit}.obj",
                     flag_profiles()[spec["flags"]], names_in_front=more)
        target = REPO / graph.TARGET_DIR
        normalize.normalize(work / "base", target, work, [unit], quiet=True)
        project.project([unit], target, work)
        found = report.functions(report.load(
            objdiff.report(work, work / "report.json")))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return {name: pct for (owner, name), pct in found.items() if owner == unit}


def told_cplusplus(source: str | Path) -> bool:
    """Only the C++ front end is known; a C source goes through c1.dll."""
    return Path(source).suffix.lower() in (".cpp", ".cxx", ".cc")
