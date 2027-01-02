"""gruntz.walls.copies - one function compiled many times, each time with other
decisions of the back end, and compared with retail.

    a unit that gruntz.graph.trial has built --c1xx.dll, once--> its streams
        --traced c2.exe, so many copies of the function--> one object
            --> each copy's instructions beside retail's

`gruntz walls keys` turns orders of operands this way, `gruntz walls priorities`
gives values other registers. The copies are diagnostics: nothing of them goes
into the tree or the build. The first copy of a run is the one whose decisions
the trace records.

The streams are made once for a unit and a back end makes many copies in one
run (gruntz.names_in_front.compiler), so a hundred copies of a function cost
little more than compiling its unit a few times.
"""

from __future__ import annotations

import os
import shutil
from contextlib import contextmanager
from enum import Enum
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import BUILD, REPO
from gruntz.walls import wholediff

FOLDER = BUILD / "copies"
#: Copies of a function in one object, at least and at most, and compiles at a
#: time: each compiles the rest of the unit too.
FEWEST, MOST, JOBS = 12, 48, 8


class Copy(NamedTuple):
    """How one copy of the function is compiled."""
    turned: tuple = ()            # pairs of operand keys that stand the other way round
    assigned: tuple = ()          # (group, register number) that a value gets
    weighed: tuple = ()           # (group, what is added to its priority)
    wider: tuple = ()             # (block, so many values more that it refers to)
    uses: tuple = ()              # (block, so much more weight there, a value's kind, operand)
    own: object = None            # other counts of names than the function's


class Work(NamedTuple):
    """What a run of the traced back end needs."""
    front: object                 # gruntz.names_in_front.trial.Front
    beside: dict[str, Path]
    told: dict                    # {function: its told counts} of the unit
    name: str                     # the function, as the object has it
    plain: object                 # its counts with nothing told ...
    own: object                   # ... and as the build has them, absolute
    retail: list                  # its instructions in retail
    spelling: dict                # {a name of our object: the normalized pair's, or None}
    most: int                     # so many copies fit into one object
    code: bytes                   # retail's, with nothing where a relocation stands
    digest: str                   # of the function as the build has it


def run(work: Work, copies: list[Copy], log: Path | None = None, **records: bool) -> bytes:
    """The object with these copies of the function. `records` are the kinds of
    `gruntz.walls.inline_trace.settings_for` that the trace `log` gets."""
    from gruntz.names_in_front import trial
    from gruntz.tool import limits
    from gruntz.tool.wine import winepath
    from gruntz.walls import inline_trace
    place = work.front.folder / f"{os.getpid():08d}"
    place.mkdir(exist_ok=True)
    log = log or place / "copies.trace"
    env = {"GRUNTZ_C2_TRACE": winepath(log), "GRUNTZ_C2_FUNCTION": work.name,
           **inline_trace.settings_for(**records), **inline_trace.decided(place, **{
               kind: [(number, *row) for number, copy in enumerate(copies, 1)
                      for row in getattr(copy, field)]
               for kind, field in (("turn", "turned"), ("assign", "assigned"),
                                   ("weigh", "weighed"), ("block", "wider"),
                                   ("use", "uses"))})}
    counts = {name: [count] for name, count in work.told.items()}
    with limits.trace(log) as bounded, inline_trace.settings(env):
        data, _output = trial.compiled(
            work.front, {**counts, work.name: [copy.own or work.own for copy in copies]},
            search=True, beside=work.beside, log=bounded)
    return data


def instructions(work: Work, body: tuple) -> list[wholediff.Insn]:
    from gruntz.walls.semdiff import _decode
    lines = _decode(*body, work.name)
    for line in lines:
        line.ref = work.spelling.get(line.ref, line.ref)
    return wholediff.instructions(lines, work.name)


def against_retail(work: Work, data: bytes, number: int = 0) -> list[wholediff.Row]:
    """The differing rows of one copy in an object."""
    from gruntz.names_in_front import objects
    return wholediff.differing(wholediff.align(
        instructions(work, objects.bodies(data, work.name)[number]), work.retail))


def compared(task: tuple[Work, list[Copy]]) -> list[list | None]:
    """The differing rows of each copy; None for the code of the build."""
    from gruntz.names_in_front import objects
    work, copies = task
    data = run(work, copies)
    found = objects.copies(data, [work.name]).get(work.name, [])
    if len(found) != len(copies):
        raise RuntimeError(f"{len(found)} copies of {work.name} for {len(copies)}")
    seen: dict[str, list | None] = {work.digest: None}
    for number, copy in enumerate(found):
        if copy.digest not in seen:
            seen[copy.digest] = against_retail(work, data, number)
    return [seen[copy.digest] for copy in found]


class Lost(Enum):
    """In place of what a copy differs in."""
    CRASHED = "the back end makes no object with it"


def survived(task: tuple[Work, list[Copy]], do=compared) -> list:
    """`compared`, for decisions that may be more than the back end can take: a
    copy that ends it is `Lost.CRASHED`, and the others of its run are compiled
    without it."""
    from gruntz.tool import ToolError
    from gruntz.tool.wine import Stopped
    work, copies = task
    try:
        return do(task)
    except Stopped:                # a limit says nothing about the decisions
        raise
    except ToolError:
        if len(copies) == 1:
            return [Lost.CRASHED]
        half = len(copies) // 2
        return [found for part in (copies[:half], copies[half:])
                for found in survived((work, part), do)]


def digests(task: tuple[Work, list[Copy]]) -> list[tuple[str, int]]:
    """(digest, in how many bytes it differs from retail's) of each copy."""
    from gruntz.names_in_front import objects
    work, copies = task
    return [(copy.digest, objects.apart(copy.code, work.code)) for copy in
            objects.copies(run(work, copies), [work.name])[work.name]]


@contextmanager
def runner(work: Work):
    """`each(copies)` gives what `compared`, or another such function, says of
    every copy, in order."""
    from gruntz.tool import limits
    with limits.pool(JOBS) as pool:
        def each(copies: list[Copy], do=compared) -> list:
            size = min(work.most, max(FEWEST, -(-len(copies) // JOBS)))
            tasks = [(work, copies[at:at + size]) for at in range(0, len(copies), size)]
            return [found for part in pool.map(do, tasks) for found in part]
        yield each


def _absolute(front, told: dict, name: str):
    """The counts that the function has in the build, each said by itself: the
    back end counts on from copy to copy."""
    from gruntz.names_in_front.compiler import Count
    own, count = front.counts[name], told.get(name, Count())
    if count.group:
        lead = next(key for key, one in told.items() if one.group == count.group and one.names)
        by = told[lead].names - front.counts[lead].names
        return Count(own.names and own.names + by, own.made + by, count.headers, by)
    return Count(count.names or own.names, count.made or own.made, count.headers, count.shift)


@contextmanager
def prepared(made, name: str, ours: list, retail: list):
    """A `Work` for a unit that `gruntz.graph.trial` has just built; `ours` and
    `retail` are the function's lines of the normalized pair."""
    from gruntz import graph
    from gruntz.compare.normalize import target_object
    from gruntz.names_in_front import objects, trial
    from gruntz.names_in_front.compiler import abandoned
    from gruntz.tool import ToolError
    from gruntz.tool.wine import era_tool
    from gruntz.walls import inline_trace
    from gruntz.walls.semdiff import _decode
    for left in FOLDER.glob("*.*/"):           # by a run that was killed
        if not Path("/proc", left.suffix[1:]).exists() and abandoned(left):
            shutil.rmtree(left, ignore_errors=True)
    folder = FOLDER / f"{made.unit}.{os.getpid()}"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    beside = {"mspdb50.dll": inline_trace.overlay().with_name("mspdb50.dll"),
              "mspdb50r.dll": era_tool("mspdb50.dll")}
    here = next((mine for mine, theirs in made.names.items() if theirs == name), name)
    try:
        front = trial.Front(made.unit, folder, trial.streams(
            made.unit, folder, made.source, made.flags, made.pch), {}, {}, {})
        _data, output = trial.compiled(front, {}, search=True)
        front = front._replace(counts=trial.logged(output))
        if here not in front.counts:
            raise ToolError(f"{made.unit} does not compile {here}")
        data = made.object.read_bytes()
        built = objects.bodies(data, here)
        raw = _decode(*built[0], here)
        if len(raw) != len(ours):
            raise ToolError("the normalized pair has other instructions than the object")
        target = target_object(REPO / graph.TARGET_DIR, made.unit)
        yield Work(
            front, beside, made.told, here, front.counts[here],
            _absolute(front, made.told, here), wholediff.instructions(retail, name),
            {**{line.ref: normal.ref for line, normal in zip(raw, ours) if line.ref}, here: name},
            min(MOST, trial.RELOCATIONS // (len(built[0][1]) or 1)),
            objects.retail(target.read_bytes())[name],
            objects.copies(data, [here])[here][0].digest)
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def traced(work: Work, copies: list[Copy] = [Copy()], **records: bool) -> tuple[bytes, str]:
    """(the object, the trace of its first copy). A plain copy has to have the
    code of the build."""
    from gruntz.names_in_front import objects
    from gruntz.tool import ToolError
    from gruntz.walls.inline_trace import whole
    log = work.front.folder / "first.trace"
    data = run(work, copies, log, **records)
    if copies[0] == Copy() and objects.copies(
            data, [work.name])[work.name][0].digest != work.digest:
        raise ToolError(f"the traced code of {work.name} is not the build's")
    return data, whole(log)
