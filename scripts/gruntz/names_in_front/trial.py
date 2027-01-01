"""gruntz.names_in_front.trial - one unit compiled with many counts.

    the unit's source --c1xx.dll, once--> its four streams
        --told c2.exe, once per trial--> an object
            --> {function: digest}, or normalized and compared: {function: percent}

Counts are told to the back end, so the front end runs once for a unit and its
streams are kept for every trial. `cl /Bd` says how it runs the back end.
"""

from __future__ import annotations

import hashlib
import os
import re
import shutil
from contextlib import contextmanager
from pathlib import Path
from typing import NamedTuple

from gruntz import graph
from gruntz.core.paths import BUILD, REPO
from gruntz.names_in_front import compiler, objects, table
from gruntz.names_in_front.compiler import Count

FOLDER = BUILD / compiler.TOLD / "trial"


class Front(NamedTuple):
    """What the front end made of a unit."""
    unit: str
    folder: Path
    command: tuple[str, ...]            # the line of c2.exe
    counts: table.Counts                # every function's counts as they are


def _streams(unit: str, folder: Path) -> tuple[str, ...]:
    """The unit's streams as `folder`/il*; the line that cl gives c2.exe."""
    from gruntz.core import slots
    from gruntz.graph import pch
    from gruntz.manifest import by_unit, flag_profiles
    from gruntz.tool import ToolError, cl
    from gruntz.tool.wine import boot, run, winepath

    spec = by_unit()[unit]
    image = pch.for_unit(unit)
    if image and image[0] == pch.AUTO:
        image = (pch.AUTO, folder / f"{unit}.pch")
    flags = [*flag_profiles()[spec["flags"]], *(pch.use_flags(*image) if image else []),
             "/Bd", f"/d1il{winepath(folder / 'il')}"]
    boot()
    with slots.hold():
        # cl looks for the streams where it would have put them and stops.
        output, _rc = run(cl.command(REPO / spec["source"], folder / f"{unit}.obj", flags),
                          cwd=folder)
    line = re.search(r"`(\S*\\c2\.exe -il .*)'", output)
    if line is None or not (folder / "ilex").is_file():
        raise ToolError(f"{unit}: cl made no streams:\n{output[-2000:]}")
    return tuple(line[1].split())


def compiled(front: Front, counts: table.Counts, log: bool = False) -> tuple[bytes, str]:
    """(the unit's object with these counts told, what the back end printed)."""
    from gruntz.core import slots
    from gruntz.graph.cc import coff_defect, stabilise
    from gruntz.tool import ToolError, cl
    from gruntz.tool.wine import era_tool, run, winepath

    place = front.folder / f"{os.getpid():08d}"
    copy, out = place / compiler.BACK_END, place / f"{front.unit}.obj"
    compiler.place(copy.with_name(compiler.LIBRARY), era_tool(compiler.LIBRARY).read_bytes())
    compiler.place(copy, compiler.back_end(era_tool(compiler.BACK_END).read_bytes(), counts, log))
    out.unlink(missing_ok=True)
    line = list(front.command)
    line[0] = winepath(copy)
    line[line.index("-il") + 1] = winepath(front.folder / "il")
    line = [f"-Fo{winepath(out)}" if word.startswith("-Fo") else word for word in line]
    with slots.hold():
        output, rc = run(cl.clocked(line), cwd=place, success=out)
    data = stabilise(out.read_bytes()) if out.is_file() else b""
    if defect := coff_defect(data):
        raise ToolError(f"{front.unit}: the told c2.exe made no object ({defect}, rc={rc}):\n"
                        f"{output[-2000:]}")
    return data, output


def logged(output: str) -> table.Counts:
    """The counts that the logging copy printed. A function without a name of
    its own has no `names` to tell."""
    found = {}
    for line in output.replace("\r", "").splitlines():
        if line_ := re.fullmatch(r"(\d+) (\d+) (\S+)", line):
            names = int(line_[1])
            found[line_[3]] = Count(names if names < compiler.TEMPORARY else 0, int(line_[2]))
    return found


@contextmanager
def front(unit: str):
    """The unit's streams, kept as long as the block runs."""
    from gruntz.tool.wine import boot
    for left in FOLDER.glob("*.*/"):           # by a run that was killed
        if left.is_dir() and not Path("/proc", left.suffix[1:]).exists():
            shutil.rmtree(left, ignore_errors=True)
    folder = FOLDER / f"{unit}.{os.getpid()}"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    try:
        made = Front(unit, folder, _streams(unit, folder), {})
        boot()
        yield made._replace(counts=logged(compiled(made, {}, log=True)[1]))
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def digests(task: tuple[Front, table.Counts, list[str]]) -> dict[str, str]:
    """{function: digest} of the wanted functions with these counts."""
    front_, counts, wanted = task
    found = objects.functions(compiled(front_, counts)[0])
    return {name: found.get(name, "-") for name in wanted}


def scored(task: tuple[Front, table.Counts, list[str]]) -> tuple[dict[str, str], table.Scores]:
    """`digests`, and every function's score against retail."""
    from gruntz.graph import trial
    front_, counts, wanted = task
    data, _output = compiled(front_, counts)
    work = front_.folder / f"{os.getpid():08d}" / "score"
    place = work / "base" / f"{front_.unit}.obj"
    place.parent.mkdir(parents=True, exist_ok=True)
    place.write_bytes(data)
    try:
        scores = trial.score(trial.Built(front_.unit, work, "", place, [], place))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    found = objects.functions(data)
    return {name: found.get(name, "-") for name in wanted}, scores


def key(unit: str) -> str:
    """What a unit's trials depend on, as one hash: its source, every header
    it reads, its flags, the retail object it is compared with, and the back
    end. Saved trials are those of this key and of no other."""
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
    digest.update(compiler.SHA256.encode() + compiler.patch())
    return digest.hexdigest()


def saved(unit: str) -> dict | None:
    """What a search saved of the unit, or None."""
    import json
    try:
        return json.loads((FOLDER / f"{unit}.json").read_text())
    except (OSError, ValueError):
        return None


def save(unit: str, data: dict) -> None:
    import json
    compiler.place(FOLDER / f"{unit}.json", json.dumps(data).encode())
