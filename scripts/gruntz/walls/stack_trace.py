"""Show VC5 stack slots, their offsets and the values assigned to each.

    gruntz walls stack-trace <unit> [--root TEXT] [--json]
    gruntz walls stack-trace <unit> --try FILE [--root TEXT]

`--try` traces another source of the unit, or another header, without touching
the tree (gruntz.graph.trial).

C2 variable indices are local to one allocation pass. The blocked set belongs
to the whole slot and can include its own members. Offsets use C2's frame
origin before final ESP adjustments. A positive offset can be an argument
whose storage a later local reuses.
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


def _assign(slots: list[dict], values: list[dict]) -> None:
    """Join the pre-assignment sets to the offsets C2 actually wrote."""
    for index, slot in enumerate(slots):
        members = slot["members"]
        if not members or any(i < 0 or i >= len(values) for i in members + slot["blocked"]):
            raise ValueError("invalid stack slot membership")
        offset = values[members[0]]["offset"]
        for i in members:
            if values[i]["slot"] is not None or values[i]["offset"] != offset:
                raise ValueError("inconsistent stack slot assignment")
            values[i]["slot"] = index
        slot["offset"] = offset
    for value in values:
        if value["slot"] is None:
            # VC5 can leave an argument in the table without assigning a home.
            if value["kind"] != 5 or value["offset"] != 0:
                raise ValueError("missing stack assignment")
            value["offset"] = None


def parse(text: str) -> list[dict]:
    """Require both observations for every stack assignment pass."""
    lines = text.splitlines()
    if not lines or lines[0] != "begin" or lines[-1] != "end":
        raise ValueError("incomplete stack trace")
    roots = []
    active = False
    for line in lines[1:-1]:
        event, _, fields = line.partition(" ")
        if event == "stack":
            if active:
                raise ValueError("unfinished stack pass")
            nv, ns, nf, symbol = fields.split(maxsplit=3)
            count, nslots, fixed = int(nv), int(ns), int(nf)
            if not 0 <= fixed <= nslots <= count:
                raise ValueError("invalid stack table dimensions")
            active = True
            slots, values = [], []
        elif event in ("slot", "home", "stack-end"):
            if not active:
                raise ValueError("stack record outside an assignment pass")
            if event == "slot":
                left, sep, right = fields.partition("|")
                index, size, refs, *members = map(int, left.split())
                if not sep or index != len(slots) or values:
                    raise ValueError("out-of-order stack slot")
                slots.append(dict(size=size, refs=refs, fixed=index < fixed,
                                  members=members, blocked=list(map(int, right.split()))))
            elif event == "home":
                i, kind, size, offset, weight, handle, name = fields.split(maxsplit=6)
                if len(slots) != nslots or int(i) != len(values):
                    raise ValueError("out-of-order stack value")
                values.append(dict(kind=int(kind), size=int(size), offset=int(offset),
                                   weight=int(weight), handle=int(handle, 16),
                                   name=None if name == "?" else name, slot=None))
            else:
                if len(slots) != nslots or len(values) != count:
                    raise ValueError("incomplete stack table")
                _assign(slots, values)
                roots.append(dict(symbol=symbol, slots=slots, values=values))
                active = False
    if active:
        raise ValueError("unfinished stack pass")
    return roots


def trace_unit(unit: str) -> list[dict]:
    check_unit(unit)
    BUILD.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="stack-trace-") as work:
        log, *_ = inline_trace.verified_compile(unit, Path(work) / f"{unit}.obj", stack=True)
        return parse(log)


def trace_trial(made) -> list[dict]:
    """The stack slots of a trial, under the names of the build."""
    from gruntz.graph.trial_names import translator
    named = translator(made.names)
    return [dict(root, symbol=named(root["symbol"]))
            for root in parse(inline_trace.compile_trial(made, stack=True))]


def _print(root: dict) -> None:
    values = root["values"]

    def label(i: int) -> str:
        value = values[i]
        name = value["name"] or "<temporary>"
        return f"#{i} {name} ({value['size']}B)"

    print(f"{root['symbol']}  {len(root['slots'])} slots")
    for slot in root["slots"]:
        tag = "arg  " if slot["fixed"] else "local"
        names = ", ".join(label(i) for i in slot["members"])
        print(f"  {slot['offset']:+#6x}  {tag} {slot['size']:4}B  {names}")
    for i, value in enumerate(values):
        if value["slot"] is None:
            print(f"  unassigned         {label(i)}")


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls stack-trace",
                                 description=__doc__.splitlines()[0])
    ap.add_argument("unit", type=unit_name)
    ap.add_argument("--root", help="only functions whose mangled name contains TEXT")
    ap.add_argument("--json", action="store_true", help="include slot interference sets")
    from gruntz.graph import trial
    from gruntz.tool import limits
    limits.options(ap)
    trial.option(ap, "trace a trial")
    args = trial.parse(ap, argv)

    def wanted(roots: list[dict]) -> list[dict]:
        roots = [r for r in roots if not args.root or args.root in r["symbol"]]
        if not roots:
            raise ValueError(f"no stack assignment pass for {args.root or args.unit!r}")
        return roots

    def show(made) -> None:
        for root in wanted(trace_trial(made)):
            _print(root)
    if args.tries:
        if args.json:
            return trial.as_json(args.unit, args.tries, "stack-trace",
                                 lambda made: dict(roots=wanted(trace_trial(made))))
        return trial.show(args.unit, args.tries, "stack-trace", show)
    try:
        roots = wanted(trace_unit(args.unit))
    except ValueError as exc:
        print(f"[stack-trace] {exc}", file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(dict(unit=args.unit, roots=roots), indent=1))
    else:
        print(f"{args.unit}  verified against an untraced compile")
        for root in roots:
            _print(root)
    return 0
