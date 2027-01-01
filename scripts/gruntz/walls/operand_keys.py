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

    a name decides      the number of names in front of the function can: so many
                        names more
    temporaries only    no number of names in front can. Expressions or locals
                        are missing (or too many) earlier in the function: the
                        temporaries from some place on need numbers so much higher

A turned order is a reading of the compiler, like a forced inline decision of
`walls inline-reach`: nothing of it goes into the tree. When no turned order
helps, the difference is no order of operands, and the tool says so.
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

from gruntz.core.paths import BUILD
from gruntz.walls import wholediff

FOLDER = BUILD / "operand-keys"
#: Copies of a function in one object, at least and at most, and compiles at a
#: time: each compiles the rest of the unit too.
FEWEST, COPIES, JOBS = 12, 48, 8
#: Of more operands than this not every order is tried.
MOST = 4
#: How far the numbers of temporaries, and of names, are moved to see what turns.
REACH, NAMES = 256, 1024
NAME, TEMPORARY = "name", "temporary"

OPERATIONS = {
    0x135: "convert", 0x136: "~", 0x137: "-", 0x141: "+", 0x142: "-", 0x143: "*",
    0x146: "&", 0x147: "|", 0x148: "^", 0x149: "/", 0x14A: "%", 0x14B: ">>", 0x151: "compare"}
_TOKEN = re.compile(r"[()\[\]]|:=|[^\s()\[\]:]+(?::(?!=)[^\s()\[\]:]*)*")


class Leaf(NamedTuple):
    """A number that the hash of an operand is made of."""
    kind: str                     # "temporary" or "name"
    name: str                     # t12, or the name
    number: int                   # the temporary's number, the name's key


class Operand(NamedTuple):
    key: int
    text: str                     # as the trace has it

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
def parse(text: str) -> list[Comparison]:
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
            operands.append(Operand(int(key, 16), expression))
        elif kind == "refused":
            raise ValueError("the shim refused to hook: " + line)
    close()
    return found


def leaves(text: str) -> list[Leaf]:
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
            leaf = Leaf(NAME, readable(name), int(key, 16))
        else:
            continue
        found[leaf] = found.get(leaf, 0) ^ 1
    return [leaf for leaf, odd in found.items() if odd]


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
    once, the larger hash first."""
    found: dict[Order, None] = {}
    for comparison in comparisons:
        keys = {operand.key: operand for operand in comparison.operands}
        ordered = sorted(keys.values(), key=lambda operand: -operand.key)
        for _rank, group in itertools.groupby(ordered, key=lambda operand: operand.rank):
            if len(order := tuple(group)) > 1:
                found.setdefault(order)
    return list(found)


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
def moved(operand: Operand, names: int = 0, temporaries: int = 0, since: int = 0) -> int:
    """The operand's hash with so many names more in front, and with so much
    higher numbers for the temporaries from `since` on."""
    value = operand.hash
    for leaf in leaves(operand.text):
        number = leaf.number
        if leaf.kind == NAME and names:
            value ^= _folded(number) ^ _folded(number + names)
        elif leaf.kind == TEMPORARY and temporaries and number >= since:
            value ^= (number ^ number + temporaries) & 0xFFFF
    return value


def _folded(key: int) -> int:
    return key & 0xFFFF ^ key >> 16


def holds(order: Order, **moves: int) -> bool:
    """Whether the operands stand in this order once the numbers have moved."""
    hashes = [moved(operand, **moves) for operand in order]
    return all(one > other for one, other in zip(hashes, hashes[1:]))


def decides(order: Order) -> str:
    """What is in the hashes: a name, or temporaries only."""
    return NAME if any(leaf.kind == NAME for operand in order
                       for leaf in leaves(operand.text)) else TEMPORARY


def runs(numbers: list[int]) -> str:
    """[1, 2, 3, 7] as `1 to 3, 7`."""
    out: list[list[int]] = []
    for number in numbers:
        if out and number == out[-1][1] + 1:
            out[-1][1] = number
        else:
            out.append([number, number])
    return ", ".join(str(a) if a == b else f"{a} to {b}" for a, b in out)


def counts_that_give(orders: list[Order]) -> list[int]:
    """How many names more in front of everything give all of these orders."""
    return [count for count in range(1, NAMES) if all(holds(o, names=count) for o in orders)]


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
                      for leaf in leaves(operand.text) if leaf.kind == TEMPORARY})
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
    retail: list                  # its instructions in retail
    spelling: dict[str, str]      # {a name of our object: the normalized pair's}
    copies: int                   # so many fit into one object


def _run(work: Work, sets: list, log: Path | None = None) -> bytes:
    """The object with one copy of the function for each set of turned pairs;
    with `log` a plain compile of it that writes the trace there."""
    from gruntz.names_in_front import trial
    from gruntz.tool.wine import winepath
    from gruntz.walls import inline_trace
    place = work.front.folder / f"{os.getpid():08d}"
    place.mkdir(exist_ok=True)
    log_, turns = log or place / "turned.trace", place / "turns"
    log_.unlink(missing_ok=True)
    turns.write_text(inline_trace.turn_lines([(number, *pair) for number, pairs
                                              in enumerate(sets, 1) for pair in pairs]))
    env = {"GRUNTZ_C2_TRACE": winepath(log_), "GRUNTZ_C2_KEYS": work.name}
    with inline_trace.settings(env if log else {**env, "GRUNTZ_C2_TURN": winepath(turns)}):
        counts = {name: [count] for name, count in work.counts.items()}
        data, _output = trial.compiled(
            work.front, {**counts, work.name: [work.own] * len(sets)}, search=True,
            beside=work.beside)
    return data


def _instructions(work: Work, body: tuple) -> list[wholediff.Insn]:
    from gruntz.walls.semdiff import _decode
    lines = _decode(*body, work.name)
    for line in lines:
        line.ref = line.ref and work.spelling.get(line.ref, line.ref)
    return wholediff.instructions(lines, work.name)


def _compared(task: tuple[Work, list[list], str]) -> list[list | None]:
    """The differing rows of the function with each set of turned pairs; None
    for the code that it has without any, whose digest is the last of `task`."""
    from gruntz.names_in_front import objects
    work, sets, plain = task
    data = _run(work, sets)
    copies = objects.copies(data, [work.name]).get(work.name, [])
    if len(copies) != len(sets):
        raise RuntimeError(f"{len(copies)} copies of {work.name} for {len(sets)} sets")
    bodies, seen, out = objects.bodies(data, work.name), {plain: None}, []
    for copy, body in zip(copies, bodies):
        if copy.digest not in seen:
            seen[copy.digest] = differing(wholediff.align(_instructions(work, body), work.retail))
        out.append(seen[copy.digest])
    return out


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

    def right(self) -> list[Order]:
        """The orders that change the code when turned and are not wrong."""
        wrong = [trial.was for trial in self.wrong]
        return list(dict.fromkeys(trial.was for trial in self.trials
                                  if trial.rows is not None and trial.was not in wrong))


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
        if len(raw) != len(ours):
            raise ToolError("the normalized pair has other instructions than the object")
        spelling = {line.ref: normal.ref for line, normal in zip(raw, ours)
                    if line.ref and normal.ref}
        yield Work(front, beside, made.told, here, _absolute(front, made.told, here),
                   wholediff.instructions(retail, name), {**spelling, here: name},
                   min(COPIES, trial.RELOCATIONS // (len(built[0][1]) or 1)))
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def found(made, name: str, ours: list, retail: list, say=lambda text: None) -> Found:
    """Turn every order that only a hash decides, alone; then those that help,
    together."""
    from gruntz.names_in_front import objects
    from gruntz.tool import ToolError
    with _work(made, name, ours, retail) as work:
        log = work.front.folder / "keys.trace"
        plain = _run(work, [()], log)
        digest = objects.copies(plain, [work.name])[work.name][0].digest
        if digest != objects.copies(made.object.read_bytes(), [work.name])[work.name][0].digest:
            raise ToolError(f"the traced code of {name} is not the build's")
        comparisons = parse(log.read_text(encoding="latin1"))
        orders = told_apart(comparisons)
        before = differing(wholediff.align(
            _instructions(work, objects.bodies(plain, work.name)[0]), work.retail))
        turns = [(order, now) for order in orders for now in others(order)]
        say(f"{len(orders)} orders that only a hash decides; {len(turns)} compiles of the function")
        with ProcessPoolExecutor(JOBS) as pool:
            def each(sets: list[list]) -> list[list | None]:
                size = min(work.copies, max(FEWEST, -(-len(sets) // JOBS)))
                tasks = [(work, sets[at:at + size], digest) for at in range(0, len(sets), size)]
                return [rows for part in pool.map(_compared, tasks) for rows in part]
            trials = [Trial(was, now, rows) for (was, now), rows in
                      zip(turns, each([turned(was, now) for was, now in turns]))]
            better, left = [], counted(before)
            for trial in sorted((t for t in trials if t.rows is not None
                                 and counted(t.rows) < left), key=lambda t: counted(t.rows)):
                if trial.was not in [one.was for one in better]:
                    better.append(trial)
            if len(better) < 2:
                return Found(comparisons, orders, before, trials, better,
                             better[0].rows if better else before)
            sets = [better[:n] for n in range(1, len(better) + 1)]
            say(f"{len(better)} of them help; turning them together")
            rows = each([[pair for one in some for pair in turned(one.was, one.now)]
                         for some in sets])
            at = min(range(len(sets)), key=lambda n: counted(before if rows[n] is None else rows[n]))
            return Found(comparisons, orders, before, trials, sets[at], rows[at])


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


def _key(operand: Operand) -> str:
    return f"depth {operand.key >> 24}, leaves {operand.key >> 16 & 0xFF}, hash {operand.hash:04x}"


def _numbers(operand: Operand) -> str:
    return ", ".join(f"{leaf.name} #{leaf.number}" if leaf.kind == "name" else leaf.name
                     for leaf in leaves(operand.text)) or "constants only"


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
    at = [c for c in comparisons if set(wrong.was) <= set(c.operands)]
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
             before: list[wholediff.Row], source: tuple | None) -> list[str]:
    """What would give the wrong orders as retail has them; `right` are the other
    orders that change the code."""
    def of(orders: list[Order], kind: str) -> list[Order]:
        return [order for order in orders if decides(order) == kind]
    wanted = [trial.now for trial in wrong]
    names, temporaries, out = of(wanted, NAME), of(wanted, TEMPORARY), []
    if names:
        out.append(f"a name decides {len(names)} of them: the count of names in front can "
                   "turn " + ("it" if len(names) == 1 else "them"))
        fitting, kept = counts_that_give(names), counts_that_give([*names, *of(right, NAME)])
        out.append("    names more in front of everything: " + (
            _few(runs(kept)) + " (every other order that changes the code stays)" if kept else
            _few(runs(fitting)) + " (each turns a right order too)" if fitting else
            f"none of 1 to {NAMES - 1} gives all of them"))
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
                                for leaf in leaves(operand.text)))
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
                              result.before, source)]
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
                   say=lambda text: print(f"[keys] {text}", file=sys.stderr, flush=True))
    if args.json:
        print(json.dumps(data(binding, result), indent=1))
        return
    source = opening(made.source, binding.rva)
    print(f"{binding.name}  0x{binding.rva:06x}  [{binding.unit}]")
    print("\n".join(report(result, source and (*source, made.source.name), args.all)))


def data(binding, result: Found) -> dict:
    def one(operand: Operand) -> dict:
        return dict(key=operand.key, expression=spelled(operand.text),
                    numbers=[leaf._asdict() for leaf in leaves(operand.text)])
    return dict(function=binding.name, rva=binding.rva, unit=binding.unit,
                differs=counted(result.before), left=counted(result.after),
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
    ap.add_argument("--json", action="store_true")
    from gruntz.graph import trial
    trial.option(ap, "read the function as a trial has it")
    args = ap.parse_args(argv)
    from gruntz.walls.diagnose import _locate
    binding, why = _locate(args.token)
    if binding is None:
        raise SystemExit(f"[keys] {why}")
    return trial.show(binding.unit, args.tries or [trial.TREE], "keys",
                      lambda made: show(binding, made, args),
                      heading=bool(args.tries) and not args.json, only=binding.name)


if __name__ == "__main__":
    raise SystemExit(main())
