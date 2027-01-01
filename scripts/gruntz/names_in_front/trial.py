"""gruntz.names_in_front.trial - one unit compiled with one count, scored.

    the unit's source --cl /Bx build/told/<N>/c1xx.dll--> build/told/trial/<unit>/<N>/
                      --normalize, objdiff--> {function: fuzzy percent}

The compile and the comparison are `gruntz.graph.trial`'s: a private copy of one
unit's pairing, so trials run side by side and never touch build/objdiff.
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
    from gruntz.graph import trial
    return trial.scores(unit, TRIAL / unit / str(more), names_in_front=more)


def discard_images(counts: set[int]) -> None:
    """Delete the copies of the front end and the precompiled headers made for
    these counts. Those of a count that config/exact/names-in-front.tsv tells
    stay: the build uses them."""
    from gruntz import names_in_front
    from gruntz.graph import pch
    kept = set(table.names(names_in_front.TABLE).values()) | {0}
    for more in counts - kept:
        shutil.rmtree(BUILD / compiler.TOLD / str(more), ignore_errors=True)
        for image in (REPO / pch.DIR).glob(f"*.{more}.pch"):
            image.unlink(missing_ok=True)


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
