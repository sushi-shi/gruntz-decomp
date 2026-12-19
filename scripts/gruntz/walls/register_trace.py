"""Inspect cl 5.0 local register requests in a verified build of one unit.

    gruntz walls register-trace <unit> [--root TEXT] [--json]

The order is C2 selector order, before final scheduling. A named local can
use a globally assigned register where a direct operand makes a request here.
Compare the first changed request with the corresponding load in both objects.
The request number is local to the function. Group handles are compiler IDs.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys
import tempfile

from gruntz.core.paths import BUILD
from gruntz.walls import check_unit, inline_trace

_REGS = {1: "eax", 2: "ecx", 3: "edx", 4: "ebx", 6: "ebp", 7: "esi", 8: "edi"}


def _register(raw: str) -> str:
    number = int(raw)
    if number not in _REGS:
        raise ValueError(f"unknown C2 register {number}")
    return _REGS[number]


def parse(text: str) -> list[dict]:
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
    return roots


def trace_unit(unit: str) -> list[dict]:
    """Collect actual register decisions without changing the saved build."""
    check_unit(unit)
    BUILD.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="register-trace-") as work:
        log, *_ = inline_trace.verified_compile(unit, Path(work) / f"{unit}.obj", registers=True)
        return parse(log)


def _operand(r: dict) -> str:
    if r["opcode"] != 1:
        return f"op {r['opcode']}"
    if r["kind"] == 0x122:
        return f"memory {r['displacement']:+#x}"
    if r["kind"] == 0x121:
        return "symbol"
    return f"source {r['kind']:#x}"


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls register-trace",
                                 description=__doc__.splitlines()[0])
    ap.add_argument("unit")
    ap.add_argument("--root", help="only functions whose mangled name contains TEXT")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args(argv)
    try:
        roots = trace_unit(args.unit)
    except ValueError as exc:
        print(f"[register-trace] {exc}", file=sys.stderr)
        return 2
    if args.root:
        roots = [r for r in roots if args.root in r["symbol"]]
    if not roots:
        print(f"no allocation pass for {args.root!r} in {args.unit}", file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(dict(unit=args.unit, roots=roots), indent=1))
        return 0
    print(f"{args.unit}  verified against the build object")
    for root in roots:
        print(f"{root['symbol']}  {len(root['requests'])} local requests")
        for i, r in enumerate(root["requests"], 1):
            print(f"  #{i:<4} group {r['group']:<5} {_operand(r):<18} "
                  f"cursor {r['before']} -> {r['after']}   chose {r['chosen']}")
    return 0
