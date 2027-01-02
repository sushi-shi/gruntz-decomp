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


def _color_reports(lines: list[str]) -> list[list[dict]]:
    """Attach the preceding global pass to each scratch cursor reset.

    A split can send a group back through the queue. Keep each occurrence.
    Never attribute a previous range's priority terms to its replacement.
    """
    reports = []
    terms, blocks, colors = {}, {}, []
    popped = None
    for line in lines:
        event, _, fields = line.partition(" ")
        if event == "regs":
            reports.append(colors)
            terms, blocks, colors = {}, {}, []
            popped = None
        elif event == "priority":
            epoch, block, factor, *items = fields.split()
            index = blocks.setdefault(block, len(blocks) + 1)
            for item in items:
                addr, before, refs = item.split(",")
                prior = int(before)
                if addr not in terms or terms[addr][0] != epoch:
                    terms[addr] = (epoch, 0, [])
                _, running, uses = terms[addr]
                if running != prior:
                    raise ValueError("inconsistent C2 block priority")
                uses.append(dict(block=index, factor=int(factor), refs=int(refs)))
                terms[addr] = (epoch, prior + int(factor) * int(refs), uses)
        elif event == "color":
            data, tab, name = fields.partition("\t")
            addr, reg, handle, priority, tie, weight, flags, *eligible = data.split()
            if not tab:
                raise ValueError("incomplete register group")
            if reg == "0":
                popped = addr
                # A split piece can have a new priority without a block walk.
                # Omit terms if the recorded priority cannot be reconstructed.
                _, total, uses = terms.pop(addr, (None, None, None))
                colors.append(dict(group=int(handle), name=None if name == "?" else name,
                                   priority=int(priority), tie=int(tie), weight=int(weight),
                                   flags=int(flags, 16), chosen=None,
                                   candidates=[_register(r) for r in eligible], costs=None,
                                   blocks=uses if total == int(priority) else None))
            else:
                if popped != addr or colors[-1]["group"] != int(handle):
                    raise ValueError("register choice does not match the queued group")
                costs = {_register(r): int(c) for r, c in (pair.split(",") for pair in eligible)}
                # Splitting a live range can narrow the candidates after the pop.
                if not costs.keys() <= set(colors[-1]["candidates"]) or _register(reg) not in costs:
                    raise ValueError("invalid register candidates at assignment")
                colors[-1].update(chosen=_register(reg), costs=costs, flags=int(flags, 16))
                popped = None
    if terms or colors:
        raise ValueError("missing function after global allocation")
    return reports


def _print_colors(groups: list[dict], blocks: bool) -> None:
    for group in groups:
        costs = group["costs"]
        choices = " ".join(group["candidates"])
        if costs:
            choices = " ".join(f"{r}={cost}" for r, cost in costs.items())
        print(f"  group {group['group']:<5} {group['name'] or '?':<20} "
              f"priority {group['priority']:>6} tie {group['tie']:<5} weight {group['weight']:>4} "
              f"-> {group['chosen'] or '-'}  [{choices}]")
        if blocks:
            if costs and set(costs) != set(group["candidates"]):
                print("    candidates before assignment " + " ".join(group["candidates"]))
            if group["blocks"] is None:
                print("    block contributions unavailable for this range")
                continue
            print("    " + " ".join(
                f"b{row['block']}={row['factor']}*{row['refs']}" for row in group["blocks"]
            ))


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
        for root, groups in zip(roots, _color_reports(lines[1:-1]), strict=True):
            root["colors"] = groups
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
            _print_colors(root["colors"], blocks)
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
    print(f"{args.unit}  verified against the build object")
    _print(roots, args.blocks)
    return 0
