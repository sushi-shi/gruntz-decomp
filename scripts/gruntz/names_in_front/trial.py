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
    from gruntz.graph import pch
    from gruntz.graph.cc import compile_unit
    from gruntz.manifest import by_unit, flag_profiles
    from gruntz.tool import objdiff
    from gruntz.verify import scores as report

    spec = by_unit()[unit]
    work = TRIAL / unit / str(more)
    shutil.rmtree(work, ignore_errors=True)
    try:
        compile_unit(REPO / spec["source"], work / "base" / f"{unit}.obj",
                     flag_profiles()[spec["flags"]], names_in_front=more,
                     pch=pch.for_unit(unit, names_in_front=more))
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


def key(unit: str) -> str:
    """What a unit's trials depend on, as one hash: its source, every header
    it reads, its flags, the retail object it is compared with, and the front
    end. Saved trials are those of this key and of no other."""
    import hashlib

    from gruntz.compare.normalize import target_object
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import by_unit, flag_profiles

    spec = by_unit()[unit]
    digest = hashlib.sha256()
    for rel in (spec["source"], *Scanner().headers(spec["source"])):
        digest.update(rel.encode() + b"\0" + (REPO / rel).read_bytes() + b"\0")
    digest.update(" ".join(flag_profiles()[spec["flags"]]).encode() + b"\0")
    target = target_object(REPO / graph.TARGET_DIR, unit)
    digest.update(target.read_bytes() if target is not None else b"no target")
    digest.update(compiler.SHA256.encode())
    return digest.hexdigest()


def saved(unit: str, key_: str) -> table.Found:
    """The trials saved for the unit under this key; none under another."""
    import json
    path = TRIAL / f"{unit}.json"
    try:
        data = json.loads(path.read_text())
    except (OSError, ValueError):
        return {}
    if data.get("key") != key_:
        return {}
    return {int(more): scores_ for more, scores_ in data["found"].items()}


def save(unit: str, key_: str, found: table.Found) -> None:
    """Keep the unit's trials, so an interrupted search goes on where it was."""
    import json
    import os
    TRIAL.mkdir(parents=True, exist_ok=True)
    path = TRIAL / f"{unit}.json"
    fresh = path.with_name(f".{unit}.json.{os.getpid()}")
    fresh.write_text(json.dumps({"key": key_, "found": {str(more): scores_
                                                         for more, scores_ in sorted(found.items())}}))
    fresh.replace(path)
