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


#: So many copies of a function one back end makes, and at most so many
#: relocations: an object counts those of a section in sixteen bits.
COPIES, RELOCATIONS = 64, 60000


class Front(NamedTuple):
    """What the front end made of a unit."""
    unit: str
    folder: Path
    command: tuple[str, ...]            # the line of c2.exe
    counts: table.Counts                # every function's counts as they are
    retail: dict[str, bytes]            # the functions' code in retail
    copies: dict[str, int]              # so many of one fit into its section


def _streams(unit: str, folder: Path, source: Path | None) -> tuple[str, ...]:
    """The unit's streams as `folder`/il*; the line that cl gives c2.exe. With
    `source` those of a copy, compiled under the unit's own path below."""
    from gruntz.graph import pch
    from gruntz.manifest import by_unit, flag_profiles
    from gruntz.tool.wine import winepath

    spec, flags = by_unit()[unit], []
    compiled_ = REPO / spec["source"]
    if source is not None:
        flags.append(f"/I{winepath(compiled_.parent)}")
        compiled_ = folder / spec["source"]
        compiled_.parent.mkdir(parents=True)
        shutil.copyfile(source, compiled_)
    return streams(unit, folder, compiled_, [*flag_profiles()[spec["flags"]], *flags],
                   pch.for_unit(unit))


def streams(unit: str, folder: Path, source: Path, flags: list[str],
            image: tuple | None) -> tuple[str, ...]:
    """The streams that the front end makes of `source`, which stands where it is,
    as `folder`/il*; the line that cl gives c2.exe."""
    from gruntz.core import slots
    from gruntz.graph import pch
    from gruntz.tool import ToolError, cl
    from gruntz.tool.wine import boot, run, winepath

    if image and image[0] == pch.AUTO:
        image = (pch.AUTO, folder / f"{unit}.pch")
    flags = [*flags, *(pch.use_flags(*image) if image else []),
             "/Bd", f"/d1il{winepath(folder / 'il')}"]
    boot()
    with slots.hold():
        # cl looks for the streams where it would have put them and stops.
        output, _rc = run(cl.command(source, folder / f"{unit}.obj", flags), cwd=folder)
    line = re.search(r"`(\S*\\c2\.exe -il .*)'", output)
    if line is None or not (folder / "ilex").is_file():
        raise ToolError(f"{unit}: cl made no streams:\n{output[-2000:]}")
    return tuple(line[1].split())


def compiled(front: Front, counts: dict, search: bool = False, ask: bool = False,
             beside: dict[str, Path] | None = None, log=None) -> tuple[bytes, str]:
    """(the unit's object with these counts told, what the back end printed).
    With `search` a function has a list of counts and is compiled with each;
    with `ask` the back end prints the names in front whose keys it reads.
    `beside` is what the back end finds beside itself, {name: file}, in place of
    its library (gruntz.walls.inline_trace has one that traces), and `log` what
    that one writes (gruntz.tool.limits)."""
    from gruntz.core import slots
    from gruntz.graph.cc import coff_defect, stabilise
    from gruntz.tool import ToolError, cl
    from gruntz.tool.wine import boot, era_tool, run, winepath

    place = front.folder / f"{os.getpid():08d}"
    copy, out = place / compiler.BACK_END, place / f"{front.unit}.obj"
    for name, library in (beside or {compiler.LIBRARY: era_tool(compiler.LIBRARY)}).items():
        compiler.place(copy.with_name(name), library.read_bytes())
    stock = era_tool(compiler.BACK_END).read_bytes()
    compiler.place(copy, compiler.searching(stock, counts, ask) if search
                   else compiler.back_end(stock, counts))
    out.unlink(missing_ok=True)
    line = list(front.command)
    line[0] = winepath(copy)
    line[line.index("-il") + 1] = winepath(front.folder / "il")
    line = [f"-Fo{winepath(out)}" if word.startswith("-Fo") else word for word in line]
    with slots.hold():
        boot()                  # the server may have gone while this one waited
        output, rc = run(cl.clocked(line), cwd=place, log=log)
    data = stabilise(out.read_bytes()) if out.is_file() else b""
    if defect := coff_defect(data):
        raise ToolError(f"{front.unit}: the told c2.exe made no object ({defect}, rc={rc}):\n"
                        f"{output[-2000:]}")
    return data, output


def own_counts(made) -> table.Counts:
    """The counts that the functions of a unit have in a trial that
    gruntz.graph.trial has just built, with nothing told."""
    folder = made.work / "counts"
    folder.mkdir()
    front_ = Front(made.unit, folder, streams(made.unit, folder, made.source, made.flags, made.pch),
                   {}, {}, {})
    _data, output = compiled(front_, {}, search=True)
    return logged(output)


def with_more(made, more: int) -> table.Counts:
    """What to tell each function of that trial so that it compiles as behind so
    many names more in front of everything; nothing for none."""
    return {name: Count(own.names and own.names + more, own.made + more, shift=more)
            for name, own in own_counts(made).items()} if more else {}


def logged(output: str) -> table.Counts:
    """The counts that a searching copy printed, each function's first. One
    without a name of its own has no `names` to tell."""
    found: table.Counts = {}
    for line in output.replace("\r", "").splitlines():
        if line_ := re.fullmatch(r"(\d+) (\d+) (\S+)", line):
            names = int(line_[1])
            found.setdefault(line_[3], Count(names if names < compiler.TEMPORARY else 0,
                                             int(line_[2])))
    return found


def looked_at(output: str) -> dict[str, dict[str, int]]:
    """{function: {a name in front of it whose key it looks at: the key}}, from
    what a copy that was asked printed: each function's line and then these."""
    found: dict[str, dict[str, int]] = {}
    keys: dict[str, int] = {}
    for line in output.replace("\r", "").splitlines():
        if line_ := re.fullmatch(r"\d+ \d+ (\S+)", line):
            keys = found.setdefault(line_[1], {})
        elif line_ := re.fullmatch(r"F (\S+) (\d+)", line):
            keys[line_[1]] = int(line_[2])
    return found


def ordered(output: str) -> dict[str, set[str]]:
    """{function: the pairs of operands of one rank, by their hashes}, from what
    a copy that was asked printed."""
    found: dict[str, set[str]] = {}
    pairs: set[str] = set()
    for line in output.replace("\r", "").splitlines():
        if line_ := re.fullmatch(r"\d+ \d+ (\S+)", line):
            pairs = found.setdefault(line_[1], set())
        elif re.fullmatch(r"O -?\d+ -?\d+", line):
            pairs.add(line)
    return found


def orders(front: Front, counts: table.Counts) -> dict[str, tuple[int, int]]:
    """{function: (how many different pairs of operands are ordered by a hash that
    a name is in, and by one of temporaries alone)}. Every name is moved, by two
    amounts; a pair that keeps its hashes has none."""
    runs = []
    for shift in (0, 777, 12345):
        _data, output = compiled(front, {
            name: [Count(count.names and count.names + shift, count.made + shift, shift=shift)]
            for name, count in counts.items()}, search=True, ask=True)
        runs.append(ordered(output))
    out = {}
    for name in counts:
        pairs = [run.get(name, set()) for run in runs]
        same = set.intersection(*pairs)
        out[name] = len(pairs[0] - same), len(same)
    return out


@contextmanager
def front(unit: str, source: Path | None = None):
    """The unit's streams, or those of a copy of its source, kept as long as the
    block runs."""
    from gruntz.compare.normalize import target_object
    from gruntz.tool.wine import boot
    for left in FOLDER.glob("*.*/"):           # by a run that was killed
        if left.is_dir() and not Path("/proc", left.suffix[1:]).exists() \
                and compiler.abandoned(left):
            shutil.rmtree(left, ignore_errors=True)
    folder = FOLDER / f"{unit}.{os.getpid()}"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    try:
        made = Front(unit, folder, _streams(unit, folder, source), {}, {}, {})
        boot()
        data, output = compiled(made, {}, search=True)
        counts = logged(output)
        target = target_object(REPO / graph.TARGET_DIR, unit)
        retail = objects.retail(target.read_bytes()) if target else {}
        yield made._replace(counts=counts, retail=retail, copies={
            name: min(COPIES, RELOCATIONS // (found[0].relocations or 1))
            for name, found in objects.copies(data, counts).items()})
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def digests(task: tuple[Front, dict[str, list[Count]]]) -> dict[str, list[tuple[str, int]]]:
    """{function: (digest, bytes that differ from retail's) with each of its
    counts}."""
    front_, counts = task
    found = objects.copies(compiled(front_, counts, search=True)[0], counts)
    for name, told in counts.items():
        if len(found.get(name, [])) != len(told):
            raise RuntimeError(f"{front_.unit}: {len(found.get(name, []))} copies of {name} "
                               f"for {len(told)} counts")
    out = {}
    for name, made in found.items():
        apart = {copy.digest: copy.code for copy in made}
        retail = front_.retail.get(name)
        apart = {digest: objects.apart(code, retail) if retail else 0
                 for digest, code in apart.items()}
        out[name] = [(copy.digest, apart[copy.digest]) for copy in made]
    return out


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
    found = objects.copies(data, wanted)
    return {name: found[name][0].digest for name in wanted if name in found}, scores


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
        data = json.loads((FOLDER / f"{unit}.json").read_text())
    except (OSError, ValueError):
        return None
    # a file of an older form, or one that is not a search's, is no memory
    return data if isinstance(data, dict) and isinstance(data.get("functions"), dict) else None


def save(unit: str, data: dict) -> None:
    import json
    compiler.place(FOLDER / f"{unit}.json", json.dumps(data).encode())
