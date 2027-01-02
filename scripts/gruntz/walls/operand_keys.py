"""gruntz walls keys - the operand orders that are not retail's, and what decides them.

    gruntz walls keys <rva|name> [--all] [--json]
    gruntz walls keys <rva|name> --try FILE

cl 5.0 puts the operands of `+ * & | ^` in the order of a sort key, and evaluates
the one with the larger key first: its depth, the number of its leaves, and a
hash of them (docs/vc5/names-in-front.md). Of two operands of one depth and as
many leaves the hash decides, and that is made of numbers the compiler gave: the
key of each NAME (a local, a parameter, a global) and the number of each
TEMPORARY. Nothing in the source says which of the two should come first.

    the function --traced c2.exe--> every comparison of two keys
        each that only the hash decides, turned around, one at a time
        --c2.exe, one copy of the function each--> compared with retail
        --> the turned comparisons that bring the code nearer to retail's

For each of these it prints the operands as retail has them, their keys, and what
would give that order:

    a name decides      a count of names can. The table tells two to a function
                        (docs/tooling/names-in-front.md): `names`, for its own
                        names, and `made`, for those of the bodies expanded in
                        it. The function is compiled with up to 1,023 more of
                        each alone, of both, and of every name in front too,
                        and the best number of each way is said
    temporaries only    no number of names in front can. Expressions or locals
                        are missing (or too many) earlier in the function: the
                        temporaries from some place on need numbers so much higher

A turned order is a reading of the compiler, like a forced inline decision of
`walls inline-reach`: nothing of it goes into the tree. When no turned order
helps, the difference is no order of operands, and the tool says so. Rows that no
turned order changes are listed as not decided by the hash.
"""

from __future__ import annotations

import argparse
import itertools
import json
import os
import re
import shutil
import sys
from concurrent.futures import ProcessPoolExecutor
from contextlib import contextmanager
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import BUILD, REPO
from gruntz.walls import wholediff

FOLDER = BUILD / "operand-keys"
#: Copies of a function in one object, at least and at most, and compiles at a
#: time: each compiles the rest of the unit too.
FEWEST, COPIES, JOBS = 12, 48, 8
#: Of more operands than this not every order is tried.
MOST = 4
#: So many rows that the hash does not decide are shown.
LISTED = 16
#: How far the numbers of temporaries are moved to see what turns.
REACH = 256
#: So many names more are compiled, one number out of STEP and then those around
#: the best; of the different codes, those nearest to retail's are compared.
NAMES, STEP, COMPARED = 1024, 8, 24
#: What a number in a hash belongs to. A name declared in front of the function;
#: one of its own; one that the back end makes for a body expanded in it; a
#: temporary of the back end; one of the front end, which no count moves.
FRONT, OWN, MADE, TEMPORARY, FIXED = "front", "own", "made", "temporary", "fixed"
NAME = "name"
#: The ways to have more names, and whose numbers each moves.
WAYS = (("`made` alone", (MADE,)), ("`names` alone", (OWN,)),
        ("`names` and `made`", (OWN, MADE)), ("in front of everything", (FRONT, OWN, MADE)))

OPERATIONS = {
    0x135: "convert", 0x136: "~", 0x137: "-", 0x141: "+", 0x142: "-", 0x143: "*",
    0x146: "&", 0x147: "|", 0x148: "^", 0x149: "/", 0x14A: "%", 0x14B: ">>", 0x151: "compare"}
_TOKEN = re.compile(r"[()\[\]]|:=|[^\s()\[\]:]+(?::(?!=)[^\s()\[\]:]*)*")


class Leaf(NamedTuple):
    """A number that the hash of an operand is made of."""
    kind: str                     # FRONT, OWN, MADE, TEMPORARY or FIXED
    name: str                     # t12, or the name
    number: int                   # the temporary's number, the name's key as it counts


class Numbering(NamedTuple):
    """Whose a key is: the function's first own one, the first that the back end
    makes for it; and how much higher the told counts make them count."""
    first: int = 0
    made: int = 1 << 24
    by: tuple[int, int, int] = (0, 0, 0)                # front, own, made
    headers: tuple[tuple[str, int], ...] = ()           # told keys of names in front

    def leaf(self, name: str, key: int) -> Leaf:
        from gruntz.names_in_front.compiler import TEMPORARY as UNMOVED
        if key >= UNMOVED:
            return Leaf(FIXED, readable(name), key)
        kind = MADE if key >= self.made else OWN if self.first and key >= self.first else FRONT
        if kind == FRONT and name in dict(self.headers):
            return Leaf(kind, readable(name), dict(self.headers)[name])
        return Leaf(kind, readable(name), key + self.by[(FRONT, OWN, MADE).index(kind)])


class Operand(NamedTuple):
    key: int
    text: str                     # as the trace has it
    leaves: tuple[Leaf, ...] = ()

    @property
    def rank(self) -> int:
        """Depth and leaves."""
        return self.key >> 16

    @property
    def hash(self) -> int:
        return self.key & 0xFFFF


class Comparison(NamedTuple):
    """One sort of the operands of an operation, or the choice of the operand
    that is evaluated first."""
    sorts: bool
    operation: int
    line: int                     # of the function, from its opening brace
    operands: tuple[Operand, ...]


#: Operands of one rank, as they stand in one another's order.
Order = tuple[Operand, ...]


# --------------------------------------------------------------------------- #
# the trace
# --------------------------------------------------------------------------- #
def parse(text: str, numbering: Numbering = Numbering()) -> list[Comparison]:
    """The comparisons of the traced function, in the compiler's order."""
    found: list[Comparison] = []
    head, operands = None, []

    def close() -> None:
        if head is not None:
            found.append(Comparison(*head, tuple(operands)))
    for line in text.splitlines():
        kind, _, rest = line.partition(" ")
        if kind in ("sort", "pair"):
            close()
            operation, _type, source, *_blocks = rest.split()
            head, operands = (kind == "sort", int(operation, 16), int(source)), []
        elif kind == "operand":
            key, _type, expression = rest.split(" ", 2)
            operands.append(Operand(int(key, 16), expression, leaves(expression, numbering)))
        elif kind == "refused":
            raise ValueError("the shim refused to hook: " + line)
    close()
    return found


def leaves(text: str, numbering: Numbering = Numbering()) -> tuple[Leaf, ...]:
    """The numbers in an operand's hash. One that stands in it twice is out of it
    again. A temporary that stands for an expression has the expression's."""
    found: dict[Leaf, int] = {}
    tokens = _TOKEN.findall(text)
    for token, behind in zip(tokens, [*tokens[1:], ""]):
        if behind == ":=":
            continue
        if re.fullmatch(r"t\d+", token):
            leaf = Leaf(TEMPORARY, token, int(token[1:]))
        elif re.fullmatch(r"[^$].*#[0-9a-f]+", token):
            name, _, key = token.rpartition("#")
            leaf = numbering.leaf(name.removeprefix("&"), int(key, 16))
        else:
            continue
        found[leaf] = found.get(leaf, 0) ^ 1
    return tuple(leaf for leaf, odd in found.items() if odd)


def readable(name: str) -> str:
    """A name as the source has it, as far as its decoration says."""
    name = name.lstrip("&")
    if match := re.match(r"\?\?_C@_\w+@(.*)$", name):
        return f'"{match[1]}"'
    if match := re.match(r"\?(\w+)@(\w*)", name):
        return f"{match[2]}::{match[1]}" if match[2] else match[1]
    return "?" if name.startswith("?") else re.sub(r"^_(?=\w)", "", name)


def spelled(text: str) -> str:
    """An operand as an expression: `[grunt+0x17c]`, `t64*28`, `(a+b)>>5`."""
    tokens = _TOKEN.findall(text)
    at = 0

    def number(word: str) -> str:
        value = int(word[1:], 16)
        value -= (value >> 31) << 32
        return str(value) if -10 < value < 10 else hex(value)

    def one() -> str:
        nonlocal at
        token = tokens[at]
        at += 1
        if token == "(":
            operation = int(tokens[at], 16)
            at += 1
            parts = []
            while tokens[at] != ")":
                parts.append(one())
            at += 1
            sign = OPERATIONS.get(operation, f"op{operation:x}")
            if len(parts) == 1:
                return f"{sign}({parts[0]})"
            return "(" + f" {sign} ".join(parts) + ")"
        if token == "[":
            offset = number(tokens[at])
            at += 1
            parts = []
            while tokens[at] != "]":
                if tokens[at] == "*":
                    at += 1
                parts.append(one())
            at += 1
            inside = " + ".join(parts + ([offset] if offset != "0" or not parts else []))
            if inside.startswith("(") and inside.endswith(")") and len(parts) == 1:
                inside = inside[1:-1]
            return f"[{inside}]"
        if at < len(tokens) and tokens[at] == ":=":
            at += 1
            return one()
        if token.startswith("$"):
            return number(token)
        return readable(token.rpartition("#")[0]) if "#" in token else token
    try:
        return one()
    except (IndexError, ValueError):
        return text


def told_apart(comparisons: list[Comparison]) -> list[Order]:
    """The operands of one comparison that only the hash tells apart, each group
    of keys once, the larger hash first."""
    found: dict[tuple[int, ...], Order] = {}
    for comparison in comparisons:
        keys = {operand.key: operand for operand in comparison.operands}
        ordered = sorted(keys.values(), key=lambda operand: -operand.key)
        for _rank, group in itertools.groupby(ordered, key=lambda operand: operand.rank):
            if len(order := tuple(group)) > 1:
                found.setdefault(tuple(operand.key for operand in order), order)
    return list(found.values())


def others(order: Order) -> list[Order]:
    """The other orders of the same operands; of more than MOST only those with
    two neighbours exchanged."""
    if len(order) <= MOST:
        return list(itertools.permutations(order))[1:]
    return [(*order[:at], order[at + 1], order[at], *order[at + 2:])
            for at in range(len(order) - 1)]


def turned(was: Order, now: Order) -> list[tuple[int, int]]:
    """The keys of the pairs that have to stand the other way round."""
    return [(one.key, other.key) for one, other in itertools.combinations(was, 2)
            if now.index(one) > now.index(other)]


# --------------------------------------------------------------------------- #
# what moves an order
# --------------------------------------------------------------------------- #
def moved(operand: Operand, temporaries: int = 0, since: int = 0) -> int:
    """The operand's hash with so much higher numbers for the temporaries from
    `since` on."""
    value = operand.hash
    for kind, _name, number in operand.leaves:
        if kind == TEMPORARY and number >= since:
            value ^= (number ^ number + temporaries) & 0xFFFF
    return value


def holds(order: Order, **moves) -> bool:
    """Whether the operands stand in this order once the numbers have moved."""
    hashes = [moved(operand, **moves) for operand in order]
    return all(one > other for one, other in zip(hashes, hashes[1:]))


def decides(order: Order) -> str:
    """What is in the hashes: a name, or temporaries only."""
    return NAME if any(leaf.kind in (FRONT, OWN, MADE) for operand in order
                       for leaf in operand.leaves) else TEMPORARY


def runs(numbers: list[int]) -> str:
    """[1, 2, 3, 7] as `1 to 3, 7`."""
    out: list[list[int]] = []
    for number in numbers:
        if out and number == out[-1][1] + 1:
            out[-1][1] = number
        else:
            out.append([number, number])
    return ", ".join(str(a) if a == b else f"{a} to {b}" for a, b in out)


class Way(NamedTuple):
    """The best that one way to have more names gives."""
    name: str
    first: int                    # so many more, and up to `last`, give the same code
    last: int
    differ: int                   # its differences from retail
    see: str                      # the option that shows that code in other tools


class Shift(NamedTuple):
    """The temporaries from `since` on, moved by one of `by`, give every wanted
    order, and turn so many right ones."""
    since: int
    by: list[int]
    broken: int


def shifts(wanted: list[Order], right: list[Order]) -> list[Shift]:
    """Where the numbers of the temporaries would have to go on higher, or
    lower, and by how much: the fewest right orders turned first, then the
    latest place."""
    numbers = sorted({leaf.number for order in wanted for operand in order
                      for leaf in operand.leaves if leaf.kind == TEMPORARY})
    found: dict[tuple[int, int], list[int]] = {}
    for since in numbers:
        for by in range(-REACH, REACH + 1):
            move = dict(temporaries=by, since=since)
            if by and since + by >= 0 and all(holds(order, **move) for order in wanted):
                broken = sum(not holds(order, **move) for order in right)
                found.setdefault((broken, since), []).append(by)
    fewest = min((broken for broken, _since in found), default=0)
    return [Shift(since, by, broken) for (broken, since), by in sorted(
        found.items(), key=lambda item: (item[0][0], -item[0][1])) if broken == fewest]


# --------------------------------------------------------------------------- #
# the compiler
# --------------------------------------------------------------------------- #
class Work(NamedTuple):
    """What a run of the traced back end needs."""
    front: object                 # gruntz.names_in_front.trial.Front
    beside: dict[str, Path]
    counts: dict                  # {function: its told counts} of the unit
    name: str                     # the function, as the object has it
    own: object                   # its counts as the build has them, absolute
    numbering: Numbering
    retail: list                  # its instructions in retail
    spelling: dict                # {a name of our object: the normalized pair's, or None}
    copies: int                   # so many fit into one object
    code: bytes                   # retail's, with nothing where a relocation stands


class Copy(NamedTuple):
    """How one copy of the function is compiled."""
    turned: tuple = ()            # pairs of keys that stand the other way round
    own: object = None            # other counts than the function's


def _run(work: Work, copies: list[Copy], log: Path | None = None) -> bytes:
    """The object with these copies of the function; with `log` the trace of it
    is written there, and nothing can be turned."""
    from gruntz.names_in_front import trial
    from gruntz.tool.wine import winepath
    from gruntz.walls import inline_trace
    place = work.front.folder / f"{os.getpid():08d}"
    place.mkdir(exist_ok=True)
    log_, turns = log or place / "turned.trace", place / "turns"
    log_.unlink(missing_ok=True)
    turns.write_text(inline_trace.turn_lines([(number, *pair) for number, copy
                                              in enumerate(copies, 1) for pair in copy.turned]))
    env = {"GRUNTZ_C2_TRACE": winepath(log_), "GRUNTZ_C2_KEYS": work.name}
    with inline_trace.settings(env if log else {**env, "GRUNTZ_C2_TURN": winepath(turns)}):
        counts = {name: [count] for name, count in work.counts.items()}
        data, _output = trial.compiled(
            work.front, {**counts, work.name: [copy.own or work.own for copy in copies]},
            search=True,
            beside=work.beside)
    return data


def _instructions(work: Work, body: tuple) -> list[wholediff.Insn]:
    from gruntz.walls.semdiff import _decode
    lines = _decode(*body, work.name)
    for line in lines:
        line.ref = work.spelling.get(line.ref, line.ref)
    return wholediff.instructions(lines, work.name)


def _compared(task: tuple[Work, list[Copy], str]) -> list[list | None]:
    """The differing rows of each copy; None for the code that the function has
    as it is, whose digest is the last of `task`."""
    from gruntz.names_in_front import objects
    work, copies, plain = task
    data = _run(work, copies)
    seen: dict[str, list | None] = {plain: None}
    out, found_ = [], objects.copies(data, [work.name]).get(work.name, [])
    if len(found_) != len(copies):
        raise RuntimeError(f"{len(found_)} copies of {work.name} for {len(copies)}")
    for copy, body in zip(found_, objects.bodies(data, work.name)):
        if copy.digest not in seen:
            seen[copy.digest] = differing(wholediff.align(_instructions(work, body), work.retail))
        out.append(seen[copy.digest])
    return out


def _digests(task: tuple[Work, list[Copy], str]) -> list[tuple[str, int]]:
    """(digest, in how many bytes it differs from retail's) of each copy."""
    from gruntz.names_in_front import objects
    work, copies, _plain = task
    return [(copy.digest, objects.apart(copy.code, work.code)) for copy in
            objects.copies(_run(work, copies), [work.name])[work.name]]


def differing(rows: list[wholediff.Row]) -> list[wholediff.Row]:
    return [row for row in rows if row.mark != wholediff.SAME]


def counted(rows: list[wholediff.Row]) -> int:
    """Differing instructions, a moved one once."""
    return sum(wholediff.counts(rows).values())


class Trial(NamedTuple):
    """One order turned alone."""
    was: Order
    now: Order
    rows: list | None             # the differing rows then; None: the same code


class Found(NamedTuple):
    comparisons: list[Comparison]
    orders: list[Order]           # those that only a hash decides
    before: list[wholediff.Row]   # the differing rows as it is
    trials: list[Trial]
    wrong: list[Trial]            # turned together ...
    after: list[wholediff.Row]    # ... these rows are left
    ways: list[Way]               # what the counts of names do for them

    def right(self) -> list[Order]:
        """The orders that change the code when turned and are not wrong."""
        wrong = [trial.was for trial in self.wrong]
        return list(dict.fromkeys(trial.was for trial in self.trials
                                  if trial.rows is not None and trial.was not in wrong))

    def undecided(self) -> list[wholediff.Row]:
        """The rows left that no turned order repairs."""
        repaired = {id(row) for trial in self.trials if trial.rows is not None
                    for row in wholediff.against(self.before, trial.rows).fixed}
        held = {row.retail.addr for row in self.before if row.retail and id(row) in repaired}
        return [row for row in self.after if row.retail and row.retail.addr not in held
                or not row.retail and row.mark == wholediff.OURS]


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
def _work(made, name: str, ours: list, retail: list):
    """A `Work` for a unit that `gruntz.graph.trial` has just built; `ours` and
    `retail` are the function's lines of the normalized pair."""
    from gruntz import graph
    from gruntz.compare.normalize import target_object
    from gruntz.names_in_front import objects, trial
    from gruntz.tool import ToolError
    from gruntz.tool.wine import era_tool
    from gruntz.walls import inline_trace
    from gruntz.walls.semdiff import _decode
    folder = FOLDER / f"{made.unit}.{os.getpid()}"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    traced = inline_trace.overlay()
    beside = {"mspdb50.dll": traced.with_name("mspdb50.dll"),
              "mspdb50r.dll": era_tool("mspdb50.dll")}
    here = next((mine for mine, theirs in made.names.items() if theirs == name), name)
    try:
        front = trial.Front(made.unit, folder, trial.streams(
            made.unit, folder, made.source, made.flags, made.pch), {}, {}, {})
        _data, output = trial.compiled(front, {}, search=True)
        front = front._replace(counts=trial.logged(output))
        if here not in front.counts:
            raise ToolError(f"{made.unit} does not compile {here}")
        built = objects.bodies(made.object.read_bytes(), here)
        raw = _decode(*built[0], here)
        plain, own = front.counts[here], _absolute(front, made.told, here)
        numbering = Numbering(plain.names, plain.made, (
            own.shift, own.names - plain.names if plain.names else 0, own.made - plain.made),
            own.headers)
        if len(raw) != len(ours):
            raise ToolError("the normalized pair has other instructions than the object")
        spelling = {line.ref: normal.ref for line, normal in zip(raw, ours) if line.ref}
        yield Work(front, beside, made.told, here, own, numbering,
                   wholediff.instructions(retail, name), {**spelling, here: name},
                   min(COPIES, trial.RELOCATIONS // (len(built[0][1]) or 1)),
                   objects.retail(target_object(REPO / graph.TARGET_DIR, made.unit).read_bytes())
                   [name])
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def found(made, name: str, ours: list, retail: list, quick: bool = False,
          say=lambda text: None) -> Found:
    """Turn every order that only a hash decides, alone; then those that help,
    together."""
    from gruntz.names_in_front import objects
    from gruntz.tool import ToolError
    with _work(made, name, ours, retail) as work:
        log = work.front.folder / "keys.trace"
        plain = _run(work, [Copy()], log)
        digest = objects.copies(plain, [work.name])[work.name][0].digest
        if digest != objects.copies(made.object.read_bytes(), [work.name])[work.name][0].digest:
            raise ToolError(f"the traced code of {name} is not the build's")
        comparisons = parse(log.read_text(encoding="latin1"), work.numbering)
        orders = told_apart(comparisons)
        before = differing(wholediff.align(
            _instructions(work, objects.bodies(plain, work.name)[0]), work.retail))
        turns = [(order, now) for order in orders for now in others(order)]
        say(f"{len(orders)} orders that only a hash decides; {len(turns)} compiles of the function")
        with ProcessPoolExecutor(JOBS) as pool:
            def each(copies: list[Copy], do=_compared) -> list:
                size = min(work.copies, max(FEWEST, -(-len(copies) // JOBS)))
                tasks = [(work, copies[at:at + size], digest)
                         for at in range(0, len(copies), size)]
                return [found_ for part in pool.map(do, tasks) for found_ in part]
            trials = [Trial(was, now, rows) for (was, now), rows in
                      zip(turns, each([Copy(turned(was, now)) for was, now in turns]))]
            better, left = [], counted(before)
            for trial in sorted((t for t in trials if t.rows is not None
                                 and counted(t.rows) < left), key=lambda t: counted(t.rows)):
                if trial.was not in [one.was for one in better]:
                    better.append(trial)
            sets = [better[:n] for n in range(1, len(better) + 1)]
            say(f"{len(better)} of them help")
            rows = each([Copy([pair for one in some for pair in turned(one.was, one.now)])
                         for some in sets]) if len(better) > 1 else [one.rows for one in better]
            at = min(range(len(sets)), default=0,
                     key=lambda n: counted(before if rows[n] is None else rows[n]))
            wrong, after = (sets[at], rows[at]) if sets else ([], before)
            found_ways = []
            if not quick and any(decides(trial.now) == NAME for trial in wrong):
                say("the counts of names")
                found_ways = counted_ways(work, each, counted(before))
        return Found(comparisons, orders, before, trials, wrong, after, found_ways)


def counted_ways(work: Work, each, now: int) -> list[Way]:
    """What each way to have up to NAMES more names gives: the number whose code
    has the fewest differences from retail's, and the run of numbers around it."""
    def compiled(points: list[tuple[str, int]], do) -> dict[tuple[str, int], object]:
        return dict(zip(points, each([Copy(own=more(work.own, dict(WAYS)[name], by))
                                      for name, by in points], do)))
    points = [(name, by) for name, _of in WAYS for by in range(STEP, NAMES, STEP)]
    codes = compiled(points, _digests)
    near: dict[str, tuple[str, int]] = {}               # a code: one point that has it
    for point, (digest, _apart) in codes.items():
        near.setdefault(digest, point)
    apart = {digest: bytes_ for digest, bytes_ in codes.values()}
    kept = sorted(near, key=lambda digest: apart[digest])[:COMPARED]
    # and the nearest of each way, whatever the others have
    for name, _of in WAYS:
        kept.append(min((codes[point] for point in points if point[0] == name),
                        key=lambda code: code[1])[0])
    kept = list(dict.fromkeys(kept))
    rows = compiled([near[digest] for digest in kept], _compared)
    differ = {digest: now if rows[near[digest]] is None else counted(rows[near[digest]])
              for digest in kept}
    best = {}
    for name, _of in WAYS:
        best[name] = min((point for point in points if point[0] == name
                          and codes[point][0] in differ),
                         key=lambda point: (differ[codes[point][0]], point[1]))
    around = [(name, by) for name, (_name, at) in best.items()
              for by in range(max(1, at - STEP + 1), at + STEP) if by != at]
    codes.update(compiled(around, _digests))
    out = []
    for name, of in WAYS:
        digest = codes[best[name]][0]
        first = last = best[name][1]
        while codes.get((name, first - 1), ("",))[0] == digest:
            first -= 1
        while codes.get((name, last + 1), ("",))[0] == digest:
            last += 1
        out.append(Way(name, first, last, differ[digest], _seen(work, of, (first + last) // 2)))
    return out


def _seen(work: Work, of: tuple[str, ...], by: int) -> str:
    """The option that shows the function with so many names more. `--count` is
    counted from the unit's own number, which a function with a row has not."""
    from gruntz.names_in_front.table import told
    if FRONT in of:
        return "" if work.name in work.counts else f"--count {by}"
    return f"--try '{told({work.name: more(work.own, of, by)._replace(shift=0)})}'"


def more(own, of: tuple[str, ...], by: int):
    """A function's counts with so many names more in front of those `of` these
    kinds."""
    return own._replace(names=own.names + by if own.names and OWN in of else own.names,
                        made=own.made + by if MADE in of else own.made,
                        shift=own.shift + by if FRONT in of else own.shift)


# --------------------------------------------------------------------------- #
# what it says
# --------------------------------------------------------------------------- #
def opening(source: Path, rva: int) -> tuple[int, list[str]] | None:
    """(the number of the line with the function's opening brace, the source's
    lines), or None when its label is not in this file."""
    lines = source.read_text(errors="replace").splitlines()
    label = re.compile(r"\s*RVA\w*\(\s*0x0*%x\b" % rva, re.I)
    at = next((n for n, line in enumerate(lines) if label.match(line)), None)
    brace = next((n for n in range(at, len(lines)) if "{" in lines[n].split("//")[0]), None) \
        if at is not None else None
    return None if brace is None else (brace + 1, lines)


def place(rows: list[wholediff.Row]) -> str:
    """Where in retail a list of rows begins."""
    at = [row.retail.addr for row in rows if row.retail]
    return f"+{min(at):#x}" if at else f"ours +{min(row.ours.addr for row in rows):#x}"


WHOSE = {FRONT: "declared in front", OWN: "its own", MADE: "of an expanded body",
         FIXED: "fixed"}


def _key(operand: Operand) -> str:
    return f"depth {operand.key >> 24}, leaves {operand.key >> 16 & 0xFF}, hash {operand.hash:04x}"


def _numbers(operand: Operand) -> str:
    return ", ".join(leaf.name if leaf.kind == TEMPORARY else
                     f"{leaf.name} #{leaf.number} ({WHOSE[leaf.kind]})"
                     for leaf in operand.leaves) or "constants only"


def _shortened(text: str, width: int = 88) -> str:
    return text if len(text) <= width else text[:width - 3] + "..."


def statement(lines: list[str], at: int) -> str:
    """The text of the statement that ends at a line: the compiler numbers one of
    several lines by its last."""
    first = at
    while first and at - first < 12 and lines[first - 1].split("//")[0].rstrip()[-1:] \
            not in ("", ";", "{", "}", ":"):
        first -= 1
    return " ".join(line.strip() for line in lines[first:at + 1])


def _line(source: tuple | None, line: int) -> str:
    return f"line {line} of the function" if source is None else \
        f"{source[2]}:{source[0] + line - 1}"


def describe(wrong: Trial, comparisons: list[Comparison], before: list[wholediff.Row],
             source: tuple | None) -> list[str]:
    """One wrong order: where it is, the operands as retail has them, their keys."""
    at = [c for c in comparisons
          if {operand.key for operand in wrong.was} <= {operand.key for operand in c.operands}]
    signs = list(dict.fromkeys(OPERATIONS.get(c.operation, f"op{c.operation:x}") for c in at))
    lines = list(dict.fromkeys(c.line for c in at))
    change = wholediff.against(before, wrong.rows)
    out = [f"{place(change.fixed or change.added)}  operands of {' and '.join(signs)}, "
           + _line(source, lines[0]) + (f" and {len(lines) - 1} more line(s)" if lines[1:] else "")
           + f": turned, fixes {len(change.fixed)} row(s), adds {len(change.added)}"]
    if source and source[0] + lines[0] - 1 <= len(source[1]):
        out.append(f"    {_shortened(statement(source[1], source[0] + lines[0] - 2), 100)}")
    for operand in wrong.now:
        out += [f"  {'retail' if operand is wrong.now[0] else '':<6}  "
                f"{_shortened(spelled(operand.text))}",
                f"            {_key(operand)}: {_numbers(operand)}"]
    out.append("  ours    " + _shortened(", then ".join(spelled(o.text) for o in wrong.was), 120))
    return out


def verdicts(wrong: list[Trial], right: list[Order], comparisons: list[Comparison],
             before: list[wholediff.Row], found_ways: list[Way],
             source: tuple | None) -> list[str]:
    """What would give the wrong orders as retail has them; `right` are the other
    orders that change the code."""
    def of(orders: list[Order], kind: str) -> list[Order]:
        return [order for order in orders if decides(order) == kind]
    wanted = [trial.now for trial in wrong]
    names, temporaries, out = of(wanted, NAME), of(wanted, TEMPORARY), []
    if names:
        out.append(f"a name decides {len(names)} of them, so a count of names can give "
                   + ("it. " if len(names) == 1 else "them. ") + f"Compiled with up to {NAMES - 1} "
                   f"names more than now, of {counted(before)} difference(s) are left at best:")
        out += [f"    {way.name:<22}  " + (
            "none of them helps" if way.differ >= counted(before) else
            f"{way.differ:>4} with " + (str(way.first) if way.first == way.last else
                                        f"{way.first} to {way.last}")
            + " more" + (f"   {way.see}" if way.see else "")) for way in found_ways]
        if not found_ways:
            out.append("    not compiled (--quick)")
    if temporaries:
        out.append(f"temporaries only in {len(temporaries)} of them: no count of names helps. "
                   "Expressions or locals are missing, or too many, in front of "
                   + place([row for trial in wrong if decides(trial.now) == TEMPORARY
                            for row in wholediff.against(before, trial.rows).fixed]))
        found = shifts(temporaries, of(right, TEMPORARY))
        if not found:
            out.append(f"    no move of their numbers by up to {REACH} gives all of them")
        for shift in found[:3]:
            first = next(c.line for c in comparisons for operand in c.operands
                         if any(leaf.number == shift.since and leaf.kind == TEMPORARY
                                for leaf in operand.leaves))
            out.append(f"    the numbers from t{shift.since} on (first used at "
                       f"{_line(source, first)}) have to be higher by {_few(runs(shift.by))}"
                       + (f"; {shift.broken} right order(s) turn with them" if shift.broken else
                          "; every other order that changes the code stays"))
    return out


def _few(text: str, limit: int = 8) -> str:
    parts = text.split(", ")
    return ", ".join(parts[:limit]) + (f" and {len(parts) - limit} more runs"
                                       if len(parts) > limit else "")


def report(result: Found, source: tuple | None, every: bool) -> list[str]:
    changing = [trial for trial in result.trials if trial.rows is not None]
    out = [f"  {len(result.comparisons)} comparisons of sort keys; {len(result.orders)} orders that "
           f"only a hash decides, {len({trial.was for trial in changing})} of them change the "
           "code when turned"]
    differ = counted(result.before)
    if not differ:
        out.append("  no difference from retail")
    elif not result.wrong:
        out.append(f"  none of them brings the code nearer to retail's: its {differ} "
                   "difference(s) are no order of operands by a hash")
    else:
        kinds = [decides(trial.now) for trial in result.wrong]
        out.append(f"  {differ} difference(s) from retail; {len(result.wrong)} order(s) turned "
                   f"leave {counted(result.after)}. " + ", ".join(
                       f"{kinds.count(kind)} by {words}" for kind, words in
                       ((NAME, "a name"), (TEMPORARY, "temporaries only")) if kind in kinds))
        for trial in result.wrong:
            out += ["", *describe(trial, result.comparisons, result.before, source)]
        out += ["", *verdicts(result.wrong, result.right(), result.comparisons,
                              result.before, result.ways, source)]
        if rest := result.undecided():
            out += ["", f"{len(rest)} row(s) left are not decided by the hash: no turned order "
                    "repairs them", *wholediff.listing(rest)[:LISTED]]
    if every:
        out += ["", "every order that changes the code when turned, and the differences then:"]
        out += [f"  {counted(trial.rows):>4}  {decides(trial.now):<9}  "
                + _shortened(" | ".join(spelled(o.text) for o in trial.now), 110)
                for trial in changing]
    return out


def show(binding, made, args) -> None:
    from gruntz.graph import trial
    from gruntz.walls.semdiff import function_lines
    trial.normalize(made)
    result = found(made, binding.name, *function_lines(binding.unit, binding.name, made.pair),
                   quick=args.quick, say=lambda text: print(f"[keys] {text}", file=sys.stderr, flush=True))
    if args.json:
        print(json.dumps(data(binding, result), indent=1))
        return
    source = opening(made.source, binding.rva)
    print(f"{binding.name}  0x{binding.rva:06x}  [{binding.unit}]")
    print("\n".join(report(result, source and (*source, made.source.name), args.all)))


def data(binding, result: Found) -> dict:
    def one(operand: Operand) -> dict:
        return dict(key=operand.key, expression=spelled(operand.text),
                    numbers=[leaf._asdict() for leaf in operand.leaves])
    return dict(function=binding.name, rva=binding.rva, unit=binding.unit,
                differs=counted(result.before), left=counted(result.after),
                counts=[way._asdict() for way in result.ways],
                orders=[dict(ours=[one(o) for o in trial.was], turned=[one(o) for o in trial.now],
                             decides=decides(trial.now), wrong=trial in result.wrong,
                             differs=None if trial.rows is None else counted(trial.rows))
                        for trial in result.trials])


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls keys", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("token", help="hex rva, mangled name, or CClass::Member")
    ap.add_argument("--all", action="store_true",
                    help="also every other pair that changes the code when turned")
    ap.add_argument("--quick", action="store_true",
                    help="do not compile other counts of names for an order that a name "
                         "decides, the longer half of the work")
    ap.add_argument("--json", action="store_true")
    from gruntz.graph import trial
    trial.option(ap, "read the function as a trial has it")
    args = trial.parse(ap, argv)
    from gruntz.walls.diagnose import _locate
    binding, why = _locate(args.token)
    if binding is None:
        raise SystemExit(f"[keys] {why}")
    return trial.show(binding.unit, args.tries or [trial.TREE], "keys",
                      lambda made: show(binding, made, args),
                      heading=bool(args.tries) and not args.json, only=binding.name)


if __name__ == "__main__":
    raise SystemExit(main())
