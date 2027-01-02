"""Inspect cl 5.0 local register requests in a verified build of one unit.

    gruntz walls register-trace <unit> [--root TEXT] [--colors] [--blocks] [--json]
    gruntz walls register-trace <unit> --try FILE [--root TEXT] ...

`--try` traces another source of the unit, or another header, without touching
the tree (gruntz.graph.trial).
The order is C2 selector order, before final scheduling. A named local can
use a globally assigned register where a direct operand makes a request here.
Compare the first changed request with the corresponding load in both objects.
The request number is local to the function. Group handles are compiler IDs.
Global choices precede scratch requests. Names come from the rebuilt source.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys
import tempfile

from gruntz.core.paths import BUILD
from gruntz.manifest import unit_name
from gruntz.walls import check_unit, inline_trace

_REGS = {1: "eax", 2: "ecx", 3: "edx", 4: "ebx", 6: "ebp", 7: "esi", 8: "edi"}


def _register(raw: str) -> str:
    number = int(raw)
    if number not in _REGS:
        raise ValueError(f"unknown C2 register {number}")
    return _REGS[number]


def _label(kind: int, number: int, name: str, expression: str) -> str:
    """What a value is called: its variable, the temporary's number (that of
    `gruntz walls keys`), or the constant or address that it holds."""
    from gruntz.walls.operand_keys import readable, spelled
    if name != "?":
        return readable(name)
    if expression:
        return spelled(expression)
    return f"t{number}" if kind == 3 else f"v{number}"


class _Pass:
    """The global allocation of one pass, event by event.

    Every round weighs each value that has no register yet, queues the values by
    priority and gives out registers until one value has none left. That value
    and all others without one are then split, or one gets a place in memory, and
    the next round begins. Keep each visit of a value to the queue. Never
    attribute a previous range's priority terms to its replacement."""

    def __init__(self):
        self.terms, self.blocks, self.values, self.whole = {}, {}, {}, {}
        self.places: dict[int, dict] = {}
        self.colors: list[dict] = []
        self.rounds: list[dict] = []
        self.epoch = self.popped = None
        self.near: list[int] = []
        self.taken: dict[int, dict[str, str]] = {}

    def begin(self, epoch: str) -> None:
        if epoch != self.epoch:
            self.epoch, self.taken = epoch, {}
            self._new_round()

    def _new_round(self) -> None:
        self.rounds.append(dict(round=len(self.rounds) + 1, split={}, spilled={}, weighed={}))

    def label(self, group: int) -> str:
        """A group's name now: a later round can give its number to another."""
        return self.values.get(group, (None, f"group {group}"))[1]

    def value(self, fields: str) -> None:
        head, _tab, expression = fields.partition("\t")
        epoch, group, kind, number, name = head.split(" ", 4)
        self.begin(epoch)
        self.values[int(group)] = (int(kind), int(number)), _label(
            int(kind), int(number), name, expression)

    def priority(self, fields: str) -> None:
        epoch, block, factor, values, first, last, *items = fields.split()
        self.begin(epoch)
        index = self.blocks.setdefault(block, len(self.blocks) + 1)
        self.places[index] = dict(block=index, values=int(values), lines=[int(first), int(last)],
                                  loop=int(factor) // int(values) if int(values) else 1)
        for item in items:
            group, prior, refs = map(int, item.split(","))
            if group not in self.terms or self.terms[group][0] != epoch:
                self.terms[group] = (epoch, 0, [])
            _, running, uses = self.terms[group]
            if running != prior:
                raise ValueError("inconsistent C2 block priority")
            uses.append(dict(block=index, factor=int(factor), refs=refs))
            self.terms[group] = (epoch, prior + int(factor) * refs, uses)
            (kind, operand), label = self.values.get(group, ((0, None), f"group {group}"))
            self.rounds[-1]["weighed"][group] = dict(
                group=group, label=label, kind=kind, operand=operand, priority=self.terms[group][1],
                tie=None, blocks=self.terms[group][2])
            if len(self.rounds) == 1 and group in self.values:
                self.whole[self.values[group][0]] = self.terms[group][1]

    def color(self, fields: str) -> None:
        data, tab, name = fields.partition("\t")
        addr, reg, handle, priority, tie, weight, flags, *eligible = data.split()
        if not tab:
            raise ValueError("incomplete register group")
        group = int(handle)
        if reg == "0":
            self.popped = addr
            # A split piece can have a new priority without a block walk.
            # Omit terms if the recorded priority cannot be reconstructed.
            _, total, uses = self.terms.pop(group, (None, None, None))
            variable, _label_ = self.values.get(group, (None, None))
            if (weighed := self.rounds[-1]["weighed"].get(group) if self.rounds else None):
                weighed["tie"] = int(tie)
            self.colors.append(dict(
                group=group, name=None if name == "?" else name, label=self.label(group),
                priority=int(priority), tie=int(tie), weight=int(weight),
                flags=int(flags, 16), chosen=None,
                candidates=[_register(r) for r in eligible], costs=None,
                blocks=uses if total == int(priority) else None,
                round=len(self.rounds), whole=self.whole.get(variable), near=[],
                taken=dict(self.taken.get(group, {}))))
            return
        if self.popped != addr or self.colors[-1]["group"] != group:
            raise ValueError("register choice does not match the queued group")
        costs = {_register(r): int(c) for r, c in (pair.split(",") for pair in eligible)}
        # Splitting a live range can narrow the candidates after the pop.
        if not costs.keys() <= set(self.colors[-1]["candidates"]) or _register(reg) not in costs:
            raise ValueError("invalid register candidates at assignment")
        self.colors[-1].update(chosen=_register(reg), costs=costs, flags=int(flags, 16),
                               near=self.near)
        for other in self.near:
            self.taken.setdefault(other, {})[_register(reg)] = self.label(group)
        self.popped, self.near = None, []

    def ended(self, event: str, groups: list[int]) -> None:
        if not self.rounds:
            self._new_round()
        self.rounds[-1]["spilled" if event == "spill" else "split"].update(
            {group: self.label(group) for group in groups})

    def report(self) -> dict:
        if self.terms and not self.colors:
            raise ValueError("a weighed value never reached the queue")
        return dict(colors=self.colors, rounds=self.rounds, blocks=list(self.places.values()))


def _allocations(lines: list[str]) -> list[dict]:
    """Attach the preceding global pass to each scratch cursor reset."""
    reports, state = [], _Pass()
    for line in lines:
        event, _, fields = line.partition(" ")
        if event == "regs":
            reports.append(state.report())
            state = _Pass()
        elif event in ("value", "priority", "color"):
            getattr(state, event)(fields)
        elif event == "near":
            _group, *state.near = map(int, fields.split())
        elif event in ("split", "cut", "spill"):
            state.ended(event, list(map(int, fields.split())))
    if state.terms or state.colors:
        raise ValueError("missing function after global allocation")
    return reports


def function_report(text: str) -> dict:
    """The global allocation of the one function that a trace holds."""
    found = [report for report in _allocations(text.splitlines()) if report["colors"]]
    return found[0] if found else dict(colors=[], rounds=[], blocks=[])


def _print_colors(root: dict, blocks: bool) -> None:
    round_ = 0

    def ended(number: int) -> None:
        found = root["rounds"][number - 1]
        for words, groups in (("split", found["split"]), ("no register", found["spilled"])):
            if groups:
                print(f"  round {number}, {words}: " + ", ".join(
                    f"{label} ({group})" for group, label in groups.items()))
    for group in root["colors"]:
        while round_ < group["round"]:
            if round_:
                ended(round_)
            round_ += 1
        costs = group["costs"]
        choices = " ".join(group["candidates"])
        if costs:
            choices = " ".join(f"{r}={cost}" for r, cost in costs.items())
        whole = f" of {group['whole']}" if group["whole"] not in (None, group["priority"]) else ""
        print(f"  group {group['group']:<5} {group['label']:<20} "
              f"priority {str(group['priority']) + whole:>6} tie {group['tie']:<5} "
              f"weight {group['weight']:>4} "
              f"-> {group['chosen'] or '-'}  [{choices}]")
        if blocks:
            if group["taken"]:
                print("    taken before: " + ", ".join(
                    f"{register} by {by}" for register, by in group["taken"].items()))
            if costs and set(costs) != set(group["candidates"]):
                print("    candidates before assignment " + " ".join(group["candidates"]))
            if group["blocks"] is None:
                print("    block contributions unavailable for this range")
                continue
            print("    " + " ".join(
                f"b{row['block']}={row['factor']}*{row['refs']}" for row in group["blocks"]
            ))
    for number in range(max(round_, 1), len(root["rounds"]) + 1):
        ended(number)
    if blocks and root["blocks"]:
        print("  blocks, with their lines from the opening brace, the values that each "
              "refers to and the factor of a loop: " + " ".join(
            f"b{b['block']}={b['lines'][0]}" + (f"-{b['lines'][1]}" if b["lines"][1] !=
                                                b["lines"][0] else "")
            + f":{b['values']}" + (f"x{b['loop']}" if b["loop"] > 1 else "")
            for b in root["blocks"]))


def parse(text: str, *, colors: bool = False) -> list[dict]:
    """Pair selector and binding records by group within the named pass."""
    lines = text.splitlines()
    if not lines or lines[0] != "begin" or lines[-1] != "end":
        raise ValueError("incomplete register trace")
    roots = []
    pending = None
    for line in lines[1:-1]:
        event, _, fields = line.partition(" ")
        if event == "regs":
            if pending or not fields:
                raise ValueError("invalid register pass boundary")
            roots.append(dict(symbol=fields, requests=[]))
        elif event == "request":
            if not roots or pending:
                raise ValueError("out-of-order register request")
            pending, handle, op, kind, disp, before = fields.split()
            request = dict(group=int(handle), opcode=int(op), kind=int(kind, 16),
                           displacement=int(disp) if kind == "122" else None,
                           before=_register(before))
        elif event == "bind":
            address, reg, after = fields.split()
            if address != pending:
                raise ValueError("register binding does not match the requested group")
            roots[-1]["requests"].append(dict(request, chosen=_register(reg),
                                              after=_register(after)))
            pending = None
    if pending or not roots:
        raise ValueError("missing allocation pass or binding")
    if colors:
        for root, allocation in zip(roots, _allocations(lines[1:-1]), strict=True):
            root.update(allocation)
    return roots


def trace_unit(unit: str, *, colors: bool = False) -> list[dict]:
    """Collect actual register decisions without changing the saved build."""
    check_unit(unit)
    BUILD.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="register-trace-") as work:
        log, *_ = inline_trace.verified_compile(
            unit, Path(work) / f"{unit}.obj", registers=True, colors=colors
        )
        return parse(log, colors=colors)


def trace_trial(made, *, colors: bool = False) -> list[dict]:
    """The register decisions of a trial, under the names of the build."""
    from gruntz.graph.trial_names import translator
    named = translator(made.names)
    roots = parse(inline_trace.compile_trial(made, registers=True, colors=colors),
                  colors=colors)
    return [dict(root, symbol=named(root["symbol"])) for root in roots]


def _operand(r: dict) -> str:
    if r["opcode"] != 1:
        return f"op {r['opcode']}"
    if r["kind"] == 0x122:
        return f"memory {r['displacement']:+#x}"
    if r["kind"] == 0x121:
        return "symbol"
    return f"source {r['kind']:#x}"


def _print(roots: list[dict], blocks: bool) -> None:
    for root in roots:
        print(f"{root['symbol']}  {len(root['requests'])} local requests")
        if "colors" in root:
            _print_colors(root, blocks)
        for i, r in enumerate(root["requests"], 1):
            print(f"  #{i:<4} group {r['group']:<5} {_operand(r):<18} "
                  f"cursor {r['before']} -> {r['after']}   chose {r['chosen']}")


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls register-trace",
                                 description=__doc__.splitlines()[0])
    ap.add_argument("unit", type=unit_name)
    ap.add_argument("--root", help="only functions whose mangled name contains TEXT")
    ap.add_argument("--colors", action="store_true",
                    help="show global groups and the cost of each eligible register")
    ap.add_argument("--blocks", action="store_true",
                    help="also show each block's contribution to priority (implies --colors)")
    ap.add_argument("--json", action="store_true")
    from gruntz.graph import trial
    from gruntz.tool import limits
    limits.options(ap)
    trial.option(ap, "trace a trial")
    args = trial.parse(ap, argv)
    colors = args.colors or args.blocks

    def wanted(roots: list[dict]) -> list[dict]:
        roots = [r for r in roots if not args.root or args.root in r["symbol"]]
        if not roots:
            raise ValueError(f"no allocation pass for {args.root!r} in {args.unit}")
        return roots
    if args.tries:
        if args.json:
            return trial.as_json(args.unit, args.tries, "register-trace",
                                 lambda made: dict(roots=wanted(trace_trial(made, colors=colors))))
        return trial.show(args.unit, args.tries, "register-trace", lambda made: _print(
            wanted(trace_trial(made, colors=colors)), args.blocks))
    try:
        roots = wanted(trace_unit(args.unit, colors=colors))
    except ValueError as exc:
        print(f"[register-trace] {exc}", file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(dict(unit=args.unit, roots=roots), indent=1))
        return 0
    print(f"{args.unit}  verified against an untraced compile")
    _print(roots, args.blocks)
    return 0
