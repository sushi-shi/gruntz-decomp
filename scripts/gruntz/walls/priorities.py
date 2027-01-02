"""gruntz walls priorities - the register choices that are not retail's, and which
value is short by how much.

    gruntz walls priorities <rva|name> [--all] [--json]
    gruntz walls priorities <rva|name> --try FILE

cl 5.0 gives the values that live across statements their registers in the order
of a priority: every statement, assignment and use adds to it, more inside a
loop, and every block that a value is only carried through takes some away
(docs/tooling/tooling-map.md, "Register priorities"). The first value takes the
cheapest register, and the values that live beside it have one less to choose
from. So where retail has another register in a value, some value came earlier or
later there.

    the function --traced c2.exe--> each value's priority, choice and neighbours
        each choice that another register could replace, one at a time
        --c2.exe, one copy of the function each--> compared with retail
        --> the choices that are retail's, kept and tried on
        --> for each: whose priority, moved past the other's, gives the same code
        each block weighed as if it referred to one value more or less, and each
        value as if a block had one reference to it more or less
        --c2.exe--> those that bring the code nearer to retail's

All of it is measured in the code that comes out. A value more in a block is a
local, a temporary or a shared expression there; a reference is one read or one
assignment. The tool names the block by its lines and says no more: which
statement the source lacks is for the reader. `gruntz walls register-trace
--blocks` shows every priority with its blocks.
"""

from __future__ import annotations

import argparse
import json
import sys
from typing import NamedTuple

from gruntz.walls import register_trace, wholediff
from gruntz.walls.copies import Copy, Lost, prepared, runner, survived, traced
from gruntz.walls.operand_keys import _line, opening

#: So many choices are changed one on top of the other, at most so many copies
#: compiled for one of them and for the blocks and references, and so many rivals
#: of one value tried.
ROUNDS, LAST, RIVALS = 6, 512, 16
#: What one reference to a value weighs (0x429f49, 0x40ed6c); times the block's.
REFERENCE = 2
#: The kinds of a number, of an address, and of a constant that is neither; the
#: compiler numbers the values of every other kind.
CONSTANTS = 13, 14, 0
#: So many blocks and references that help are listed.
LISTED = 6
_NUMBERS = {name: number for number, name in register_trace._REGS.items()}


class Choice(NamedTuple):
    """One value with the register that retail's code has."""
    value: dict                   # its row of the allocation, before the change
    register: str                 # instead of value["chosen"]
    left: int                     # differences then, with the choices before it
    movers: list                  # [Mover]: priorities that give the same


class Mover(NamedTuple):
    value: dict                   # whose priority
    by: int                       # is moved by so much
    past: dict                    # past this value's
    left: int                     # differences then


class Weight(NamedTuple):
    """One block weighed otherwise."""
    block: dict
    value: dict | None            # a reference to this value; None: a value of the block
    by: int                       # one more, or one less
    left: int                     # differences then


class Found(NamedTuple):
    allocation: dict              # of the function as it is
    before: list                  # differing rows
    choices: list[Choice]
    weights: list[Weight]         # one value or reference more or less that helps
    tried: int
    untried: int                  # of these, for want of room
    unassigned: int               # choices of a register that were not tried
    untold: list[str]             # constants that nothing tells from another
    crashed: int = 0              # of those tried: the compiler made no object


def swapped(rows: list[wholediff.Row]) -> set[tuple[str, str]]:
    """(our register, retail's) at the same place of an instruction, as 32 bits."""
    def registers(insn) -> list[str]:
        return [_whole(m.group(0)) for m in wholediff._REGISTER.finditer(insn.text)]
    return {(a, b) for row in rows if row.mark == wholediff.REGISTER
            for a, b in zip(registers(row.ours), registers(row.retail)) if a != b}


def _whole(register: str) -> str:
    """The 32-bit register that a name is a part of."""
    if register[0] == "e":
        return register
    return f"e{register}" if register[-1] in "xip" else f"e{register[0]}x"


def candidates(allocation: dict, pairs: set[tuple[str, str]], held: dict[int, str],
               every: bool) -> list[tuple[dict, str]]:
    """The values that could have another register when they get theirs: those
    whose change of register the differing rows show, or all."""
    return [(value, register) for value in allocation["colors"]
            if value["chosen"] and value["group"] not in held
            for register in value["costs"] if register != value["chosen"]
            and (every or (value["chosen"], register) in pairs)]


def past(value: dict, other: dict) -> int:
    """What puts `value` in front of `other` in the queue (positive), or behind
    it, as a change of `value`'s priority. Of equal priorities the larger tie is
    first; one that is not known (`other` was split before its turn) is taken
    to lose."""
    by = other["priority"] - value["priority"]
    ties = None not in (value["tie"], other["tie"])
    if by > 0 or by == 0 and ties and value["tie"] < other["tie"]:
        return by + (not ties or value["tie"] < other["tie"])           # up, in front
    return by - (not ties or value["tie"] >= other["tie"])              # down, behind


def rivals(allocation: dict, value: dict) -> list[dict]:
    """The values that live beside this one and had no register yet when it got
    one, the nearest priority first. Some are split before their turn."""
    weighed = allocation["rounds"][value["round"] - 1]["weighed"]
    beside = [weighed[group] for group in value["near"] if group in weighed]
    return sorted(beside, key=lambda other: abs(value["priority"] - other["priority"]))[:RIVALS]


def _told(value: dict) -> tuple[int, int]:
    """What tells the value from the others in every round."""
    return value["kind"], value["operand"]


def untold(allocation: dict) -> dict[tuple[int, int], set[str]]:
    """The constants that nothing tells from another: {what they have: their
    labels}. In the first round nothing is split, so a second one of a block that
    has the same is another constant."""
    labels: dict[tuple[int, int], set[str]] = {}
    places, alike = set(), set()
    for value in allocation["rounds"][0]["weighed"].values() if allocation["rounds"] else ():
        told = _told(value)
        if told[0] not in CONSTANTS:
            continue
        labels.setdefault(told, set()).add(value["label"])
        here = {(told, row["block"]) for row in value["blocks"] if row["refs"] >= 0}
        if not told[0] or len(labels[told]) > 1 or here & places:
            alike.add(told)
        places |= here
    return {told: labels[told] for told in alike}


def weights(allocation: dict) -> list[tuple[dict, dict | None, int]]:
    """(block, value or None, one more or less): a value more or less in each
    block, and a reference more or less to each value in each block that has one.
    A constant of `untold` gets none: it would go to the others as well."""
    alike = untold(allocation)
    blocks = {block["block"]: block for block in allocation["blocks"]}
    out = [(block, None, by) for block in blocks.values() for by in (1, -1)
           if block["values"] + by > 0]
    seen = set()
    for round_ in allocation["rounds"]:
        for value in round_["weighed"].values():
            for row in value["blocks"]:
                place = row["block"], _told(value)
                if row["refs"] >= 0 and place not in seen and value["kind"] and place[1] not in alike:
                    seen.add(place)
                    out += [(blocks[row["block"]], value, by) for by in (1, -1)
                            if row["refs"] + by * REFERENCE >= 0]
    return out


def _copy_of(block: dict, value: dict | None, by: int) -> Copy:
    if value is None:
        return Copy(wider=((block["block"], by),))
    return Copy(uses=((block["block"], by * REFERENCE, *_told(value)),))


def _weighed(moves) -> tuple:
    return tuple((value["group"], by) for value, by in moves)


def left(rows: list | None | Lost, before: list) -> float:
    """The differences of a copy; None is the code as it was, `before`."""
    return float("inf") if rows is Lost.CRASHED else \
        wholediff.differences(before if rows is None else rows)


def found(made, name: str, ours: list, retail: list, every: bool = False, limit: int = LAST,
          say=lambda text: None) -> Found:
    records = dict(registers=True, colors=True)
    crashed = 0
    with prepared(made, name, ours, retail) as work, runner(work) as run:
        from gruntz.walls.copies import against_retail

        def each(copies: list[Copy]) -> list:
            nonlocal crashed
            results = run(copies, survived)
            crashed += results.count(Lost.CRASHED)
            return results

        def allocation(copies: list[Copy]) -> dict:
            return register_trace.function_report(traced(work, copies, **records)[1])
        data, log = traced(work, **records)
        first = current = register_trace.function_report(log)
        before = rows = against_retail(work, data)
        held: dict[int, str] = {}
        choices, tried, untried = [], 0, 0

        def assigned() -> tuple:
            return tuple((group, _NUMBERS[register]) for group, register in held.items())
        while rows and len(choices) < ROUNDS:
            options = candidates(current, swapped(rows), held, every)
            untried += max(0, len(options) - limit)
            options = options[:limit]
            if not options:
                break
            say(f"{len(options)} other choices of a register, {wholediff.differences(rows)} "
                "differences now")
            results = each([Copy(assigned=(*assigned(), (value["group"], _NUMBERS[register])))
                            for value, register in options])
            tried += len(options)
            counted = [left(one, before) for one in results]
            at = min(range(len(options)), key=counted.__getitem__)
            if counted[at] >= wholediff.differences(rows):
                break
            value, register = options[at]
            others = rivals(current, value)
            moves = [(move, other) for other in others
                     for move in ((other, past(other, value)), (value, past(value, other)))]
            moved = each([Copy(assigned=assigned(), weighed=_weighed([move]))
                          for move, _other in moves]) if moves else []
            tried += len(moves)
            movers = sorted((Mover(move[0], move[1], other if move[0] is not other else value,
                                   left(one, before))
                             for (move, other), one in zip(moves, moved)),
                            key=lambda mover: (mover.left, abs(mover.by)))
            choices.append(Choice(value, register, counted[at],
                                  [mover for mover in movers if mover.left <= counted[at]]))
            held[value["group"]] = register
            rows = results[at] or []
            if rows:
                current = allocation([Copy(assigned=assigned())])
        helpful, moves = [], weights(first) if before else []
        if moves:
            say(f"{min(len(moves), limit)} blocks with a value or a reference more or less")
            now = wholediff.differences(before)
            for (block, value, by), rows in zip(moves, each(
                    [_copy_of(*move) for move in moves[:limit]])):
                if left(rows, before) < now:
                    helpful.append(Weight(block, value, by, left(rows, before)))
    helpful.sort(key=lambda weight: (weight.left, weight.value is not None))
    return Found(first, before, choices, helpful, tried + min(len(moves), limit),
                 max(0, len(moves) - limit), untried,
                 sorted(set().union(*untold(first).values())), crashed)


# --------------------------------------------------------------------------- #
# what it says
# --------------------------------------------------------------------------- #
def _named(value: dict) -> str:
    return f"{value['label']} (group {value['group']}, priority {value['priority']})"


def _mover(mover: Mover) -> str:
    more = mover.by > 0
    return (f"{mover.value['label']} is {'short by' if more else 'too high by'} {abs(mover.by)}: "
            f"{mover.value['priority']} {'+' if more else '-'} {abs(mover.by)} puts it "
            f"{'in front of' if more else 'behind'} {mover.past['label']} "
            f"({mover.past['priority']})")


def _weight(weight: Weight, allocation: dict, source: tuple | None) -> str:
    block = weight.block["block"]
    values = list(dict.fromkeys(
        value["label"] for round_ in allocation["rounds"][:1] for value in round_["weighed"].values()
        for row in value["blocks"] if row["block"] == block and row["refs"] >= 0))
    first, last = weight.block["lines"]
    where = f"b{weight.block['block']}, " + _line(source, first) + (
        f" to {source[0] + last - 1 if source else last}" if last != first else "")
    what = "one value" if weight.value is None else f"one reference to {weight.value['label']}"
    return (f"{weight.left:>4} with {what} {'more' if weight.by > 0 else 'less'} in {where} "
            f"(it has {weight.block['values']}: {', '.join(values[:6]) or 'temporaries'}"
            + (", ..." if len(values) > 6 or 0 < len(values) < weight.block["values"] else "") + ")")


def report(result: Found, source: tuple | None = None) -> list[str]:
    differ = wholediff.differences(result.before)
    colors = result.allocation["colors"]
    out = [f"  {len({value['group'] for value in colors})} values in "
           f"{max((value['round'] for value in colors), default=0)} round(s); {differ} "
           f"difference(s) from retail; {result.tried} other allocations compiled"]
    for choice in result.choices:
        value = choice.value
        costs = ", ".join(f"{register} {cost}" for register, cost in value["costs"].items())
        out += ["", f"{_named(value)}: {choice.register} in retail, {value['chosen']} in ours. "
                f"With {choice.register} {choice.left} difference(s) are left",
                f"    it chose among {costs} (the cheapest, of equal ones the first of esi, "
                "edi, ebx, ebp)" if set(value["costs"]) <= {"esi", "edi", "ebx", "ebp"} else
                f"    it chose among {costs} (the cheapest, of equal ones the first)"]
        if choice.movers:
            out += [f"    the same code when {_mover(mover)}" for mover in choice.movers[:4]]
        else:
            out.append("    no single priority moved past another gives that")
    if result.weights:
        out += ["", "differences left when one block weighs otherwise:"]
        out += [f"    {_weight(weight, result.allocation, source)}" for weight in result.weights[:LISTED]]
        if len(result.weights) > LISTED:
            out.append(f"    and {len(result.weights) - LISTED} more that help less")
    elif differ:
        out += ["", "no value or reference more or less in one block brings the code nearer"]
    if result.untold:
        out.append("    no reference to these constants was tried, nothing tells them from "
                   f"another: {', '.join(result.untold[:LISTED])}"
                   + (", ..." if len(result.untold) > LISTED else ""))
    if result.untried:
        out.append(f"    {result.untried} more blocks and references were not tried (--limit)")
    if differ and not result.choices:
        out.append("no other register for a value brings the code nearer to retail's"
                   if swapped(result.before) else
                   "no instruction differs in its registers alone, so no value was given "
                   "another (--all does)")
    if result.crashed:
        out.append(f"    {result.crashed} of those tried end the compiler, so nothing is known of them")
    if result.unassigned:
        out.append(f"    {result.unassigned} more choices of a register were not tried")
    return out


def show(binding, made, args) -> None:
    from gruntz.graph import trial
    from gruntz.walls.semdiff import function_lines
    trial.normalize(made)
    result = found(made, binding.name, *function_lines(binding.unit, binding.name, made.pair),
                   every=args.all, limit=args.limit,
                   say=lambda text: print(f"[priorities] {text}", file=sys.stderr, flush=True))
    if args.json:
        print(json.dumps(dict(
            function=binding.name, rva=binding.rva, unit=binding.unit,
            differs=wholediff.differences(result.before),
            choices=[choice._replace(movers=[mover._asdict() for mover in choice.movers])._asdict()
                     for choice in result.choices],
            weights=[weight._asdict() for weight in result.weights],
            allocation=result.allocation), indent=1))
        return
    print(f"{binding.name}  0x{binding.rva:06x}  [{binding.unit}]")
    source = opening(made.source, binding.rva)
    print("\n".join(report(result, source and (*source, made.source.name))))


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls priorities", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("token", help="hex rva, mangled name, or CClass::Member")
    ap.add_argument("--all", action="store_true",
                    help="try every register that a value could take, not only those "
                         "that the differing instructions show")
    ap.add_argument("--limit", type=int, default=LAST, metavar="N",
                    help=f"at most N compiles of the function at each step (default {LAST}): a "
                         "value more or less in each block comes first, then the references")
    ap.add_argument("--json", action="store_true",
                    help="with every value, its priority, neighbours and blocks")
    from gruntz.graph import trial
    from gruntz.tool import limits
    limits.options(ap)
    trial.option(ap, "read the function as a trial has it")
    args = trial.parse(ap, argv)
    from gruntz.walls.diagnose import _locate
    binding, why = _locate(args.token)
    if binding is None:
        raise SystemExit(f"[priorities] {why}")
    return trial.show(binding.unit, args.tries or [trial.TREE], "priorities",
                      lambda made: show(binding, made, args),
                      heading=bool(args.tries) and not args.json, only=binding.name)


if __name__ == "__main__":
    raise SystemExit(main())
