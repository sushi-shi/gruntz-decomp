"""gruntz walls inline-budget - by how much an inline call misses retail's
decision, and what the cost of a function is made of.

    gruntz walls inline-budget <rva|name> [--try FILE] [--json]
    gruntz walls inline-budget <rva|name> --cost [TEXT]

Without `--cost`: each call that retail has and ours expands, or the reverse,
with the budget at that site, the callee's cost line by line, and by how much it
misses: so much more or less cost in the caller, or in the callee, turns this
decision, and what else turns with it. That is the replay of `gruntz walls
inline-solve`, asked about one site.

`--cost` prints the cost of the function's own text line by line instead; with
TEXT that of every function of the unit whose decorated name contains it.

The front end writes a function as a sequence of operators, and the cost that the
back end weighs a call with is the number of them. So the cost is counted here,
not estimated: a name, a load, a constant, an operation, a conversion, an
argument, a label, a jump, the begin and the end of a scope are 1 each. What it
is for a spelling can be read from the line.
"""

from __future__ import annotations

import argparse
import json
import shutil
import sys
from collections import Counter
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import BUILD, REPO

SHIM_SOURCE = Path(__file__).resolve().parent / "c1shim"
OVERLAY = BUILD / "c1-shim"
FRONT_END = "c1xx.dll"
#: The cost of a function is moved by up to so much to see what turns a site.
REACH = 2000
#: Lines of a callee that are printed.
LISTED = 24

#: What the operators are, found with one statement each (c1xx.dll's table of
#: their operands is at 0x104cf868).
OPERATORS = {
    0x02: "+", 0x03: "-", 0x04: "*", 0x05: "/", 0x06: "%", 0x08: "negate", 0x09: "<<",
    0x0A: ">>", 0x0B: "&", 0x0C: "|", 0x0D: "^", 0x0E: "~", 0x0F: "op=", 0x1A: "!",
    0x1B: "||", 0x1C: "&&", 0x1F: "==", 0x20: "!=", 0x21: "<=", 0x22: "<", 0x23: ">=",
    0x24: ">", 0x26: "name", 0x27: "member", 0x28: "index", 0x29: "label",
    0x2A: "method", 0x2B: "method-end", 0x2C: "convert",
    0x2D: "parameter", 0x30: "load", 0x32: "=", 0x33: "constant", 0x35: "x++", 0x38: "if",
    0x39: "if-not", 0x3A: "jump", 0x3B: "switch", 0x3D: "case", 0x3E: "call", 0x41: "return",
    0x42: ":", 0x43: "?", 0x44: ",", 0x46: "function", 0x47: "end", 0x4B: ";", 0x4C: "called",
    0x53: "{", 0x54: "}", 0x55: "argument", 0x5A: "this", 0x5C: "object", 0x5E: "destroy",
    0x99: "member-call", 0x9A: "virtual-call", 0x9B: "temporary"}


class Line(NamedTuple):
    file: str                     # as the front end names it
    line: int
    operators: tuple[int, ...]

    @property
    def cost(self) -> int:
        return len(self.operators)


class Cost(NamedTuple):
    """The cost of one function."""
    name: str                     # its name without the class
    total: int
    lines: tuple[Line, ...]       # in the order that they are written in


def parse(text: str) -> dict[int, Cost]:
    """{the function's key: its cost} of a front-end trace."""
    rows = text.splitlines()
    if rows and rows[0].startswith("refused"):
        raise ValueError("the shim refused to hook: " + rows[0])
    if not rows or rows[0] != "begin" or rows[-1] != "end":
        raise ValueError("incomplete front-end trace")
    found, file = {}, "?"
    lines: list[tuple[str, int, list[int]]] = []
    for row in rows[1:-1]:
        kind, _, rest = row.partition(" ")
        if kind == "file":
            file = rest
        elif kind == "op":
            number, line = rest.split()
            if not lines or lines[-1][:2] != (file, int(line)):
                lines.append((file, int(line), []))
            lines[-1][2].append(int(number, 16))
        elif kind == "function":
            key, total, name = rest.split(" ", 2)
            # what stands in front of the function belongs to no function
            spare = sum(len(ops) for _f, _l, ops in lines) - int(total)
            if spare < 0:
                raise ValueError(f"{name}: {total} operators are counted and fewer written")
            kept = []
            for where, line, ops in lines:
                drop = min(spare, len(ops))
                spare -= drop
                if ops[drop:]:
                    kept.append(Line(where, line, tuple(ops[drop:])))
            found[int(key, 16)] = Cost(name, int(total), tuple(kept))
            lines = []
    return found


def overlay() -> Path:
    """The traced front end: c1xx.dll with its library renamed, and the stand-in
    library beside it. Returns the path of c1xx.dll."""
    from gruntz.names_in_front.compiler import place
    from gruntz.tool import ToolError
    from gruntz.tool.wine import boot, era_tool, run
    from gruntz.walls.inline_trace import _sha

    sources = (SHIM_SOURCE / "c1trace.c", SHIM_SOURCE / "mspdbfe.def")
    stock = era_tool(FRONT_END).read_bytes()
    if stock.count(b"mspdb50.dll") != 1:
        raise ToolError(f"{FRONT_END} does not name its library once")
    copy, library, stamp = (OVERLAY / name for name in (
        FRONT_END, "mspdbfe.dll", "shim.sha256"))
    place(copy, stock.replace(b"mspdb50.dll", b"mspdbfe.dll"))
    if library.is_file() and stamp.is_file() and stamp.read_text().strip() == _sha(*sources):
        return copy
    work = OVERLAY / "shim-build"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir()
    for source in sources:
        shutil.copyfile(source, work / source.name)
    boot()
    output, _rc = run(["wine", str(era_tool("cl.exe")), "/nologo", "/O1", "/MT", "/LD",
                       "c1trace.c", "/link", "/DEF:mspdbfe.def", "/OUT:mspdbfe.dll"],
                      cwd=work, success=work / "mspdbfe.dll")
    if not (work / "mspdbfe.dll").is_file():
        raise ToolError("c1 shim build failed:\n" + output[-2000:])
    place(library, (work / "mspdbfe.dll").read_bytes())
    stamp.write_text(_sha(*sources) + "\n")
    return copy


def compile_costs(src: Path, flags: list[str], out: Path) -> dict[int, Cost]:
    """Compile `src` with the traced front end: {key: cost} of every function."""
    import os

    from gruntz.tool import cl, limits
    from gruntz.tool.wine import winepath
    from gruntz.walls.inline_trace import whole
    front, log = overlay(), out.with_suffix(".front")
    env = {"GRUNTZ_C1_TRACE": winepath(log), "WINEPATH": winepath(front.parent)}
    before = {key: os.environ.get(key) for key in env}
    os.environ.update(env)
    try:
        with limits.trace(log) as bounded:
            cl.compile(src, out, [*flags, f"/Bx{winepath(front)}"], log=bounded)
            return parse(whole(log))
    finally:
        for key, value in before.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value


def costs(made) -> dict[int, Cost]:
    """{key: cost} of the functions of a trial. The bodies of a precompiled header
    were written when it was made and are not among them."""
    from gruntz.tool import ToolError
    from gruntz.walls.inline_trace import _comparable, trial_flags
    out = made.work / "front" / f"{made.unit}.obj"
    out.parent.mkdir(exist_ok=True)
    found = compile_costs(made.source, trial_flags(made), out)
    if _comparable(out.read_bytes()) != _comparable(made.object.read_bytes()):
        raise ToolError("the traced front end made another object")
    return found


# --------------------------------------------------------------------------- #
# the sites that decide otherwise
# --------------------------------------------------------------------------- #
class Turn(NamedTuple):
    """The smallest change that turns one decision."""
    by: int                       # the cost is so much more (or less)
    others: int                   # so many other sites decide otherwise then


class Miss(NamedTuple):
    """One site where retail decides otherwise."""
    index: int                    # in the trace
    site: dict
    calls: bool                   # retail has the call
    caller: Turn | None           # the cost of the caller's own text
    callee: Turn | None           # the cost of the callee, at all its sites


def missing(root: dict, ours: list[str], retail: list[str]) -> list[tuple[int, str]]:
    """(site, "E" or "K"): the sites that account for the difference of the calls,
    as many as calls differ. Which of several calls of one function it is
    follows from the order of the calls in the code."""
    from gruntz.walls import inline_reach
    traced = {site["symbol"] for site in root["sites"]}
    surplus, lacking = inline_reach.divergence(ours, retail, traced)
    left = {"E": Counter(surplus), "K": Counter(lacking)}
    out = []
    for index, action in inline_reach.candidates(root, ours, retail, set(), 10 ** 6):
        symbol = root["sites"][index]["symbol"]
        if left[action][symbol]:
            left[action][symbol] -= 1
            out.append((index, action))
    return sorted(out)


def turn(model, node: int, symbol: str | None) -> Turn | None:
    """The smallest change of the caller's cost, or of the cost of `symbol` at
    every site, that turns the decision at a node."""
    was, _counts, _incomplete = model.run()
    for size in range(1, REACH):
        for by in (size, -size):
            if symbol is None:
                if model.root["cb"] + by < 1:
                    continue
                now, *_rest = model.run(cb=model.root["cb"] + by)
            else:
                cost = {n: model.cost[n] + by for n, name in enumerate(model.sym) if name == symbol}
                if min(cost.values()) < 1:
                    continue
                now, *_rest = model.run(cost=cost)
            if now[node] != was[node]:
                return Turn(by, sum(a != b for n, (a, b) in enumerate(zip(was, now))
                                    if n != node and model.index[n] >= 0))
    return None


def misses(report: dict, name: str, pair: Path) -> tuple[dict, list[Miss]]:
    """(the root, where retail decides otherwise) of a traced unit, whose
    normalized pair lies in `pair`."""
    from gruntz.walls import inline_reach, inline_solve
    root = inline_solve._root(report, name)
    unit = report["unit"]
    target = pair / "target" / f"{unit}.c.obj"
    ours, retail = (inline_reach.call_stream(path, name) for path in (
        pair / "base" / f"{unit}.obj",
        target if target.is_file() else pair / "target" / f"{unit}.obj"))
    model = inline_solve.Model.build(root, unit_roots=report["roots"])
    nodes = {index: node for node, index in enumerate(model.index) if index >= 0}
    out = []
    for index, action in missing(root, ours, retail):
        site = root["sites"][index]
        out.append(Miss(index, site, action == "K", turn(model, nodes[index], None),
                        turn(model, nodes[index], site["symbol"])))
    return root, out


# --------------------------------------------------------------------------- #
# what it says
# --------------------------------------------------------------------------- #
def _place(path: str) -> Path | None:
    """The file on this side that the front end names."""
    from gruntz.tool.wine import drives
    path = path.replace("\\", "/")
    for root, letter in drives():
        if path.lower().startswith(letter.lower() + "/"):
            return Path(root) / path[len(letter) + 1:]
    return None


def _text(cache: dict, file: str, line: int) -> str:
    if file not in cache:
        where = _place(file)
        cache[file] = where.read_text(errors="replace").splitlines() \
            if where and where.is_file() else []
    lines = cache[file]
    return lines[line - 1].strip() if 0 < line <= len(lines) else ""


def _shown(file: str) -> str:
    return file.replace("\\", "/").rpartition("/")[2]


def cost_lines(cost: Cost, limit: int | None = None) -> list[str]:
    """The cost line by line: the number, the line with its text, the operators."""
    cache: dict = {}
    rows: dict[tuple[str, int], list[int]] = {}
    for line in cost.lines:
        rows.setdefault((line.file, line.line), []).extend(line.operators)
    out = []
    shown = list(rows.items()) if limit is None else list(rows.items())[:limit]
    for (file, line), operators in shown:
        words = " ".join(OPERATORS.get(op, f"op{op:x}") for op in operators)
        text = _text(cache, file, line)
        out.append(f"{len(operators):>6}  {_shown(file)}:{line}  {text[:70]}")
        out.append(f"{'':>12}{words[:120]}" + ("..." if len(words) > 120 else ""))
    if len(shown) < len(rows):
        out.append(f"        {len(rows) - len(shown)} more lines")
    return out


def _turned(what: str, found: Turn | None) -> str:
    if found is None:
        return f"no change of the cost of {what} up to {REACH - 1} turns it alone"
    return (f"turns with {abs(found.by)} {'more' if found.by > 0 else 'less'} in {what}"
            + (f", and {found.others} other site(s) with it" if found.others else
               ", and nothing else with it"))


def report(binding, root: dict, found: list[Miss], known: dict[int, Cost],
           source: tuple | None, names) -> list[str]:
    from gruntz.walls.inline_model import SMALL_FREE
    from gruntz.walls.inline_solve import budget_of
    from gruntz.walls.operand_keys import _line
    out = [f"{binding.name}  0x{binding.rva:06x}  [{binding.unit}]",
           f"  cost {root['cb']}, budget {budget_of(root['cb'])} (twice the cost, at least 1000), "
           f"{len(root['sites'])} sites"]
    if not found:
        out.append("  retail makes the same decisions at every site")
    told = set()
    for miss in found:
        site = miss.site
        out += ["", f"{names(site['symbol'])}, site #{miss.index}"
                + (f" at {_line(source, site['line'])}" if site["depth"] == 1 and site.get("line")
                   else f" inside {names(site['owner'])}") + ": "
                + ("retail calls it, ours expands it" if miss.calls else
                   "retail expands it, ours calls it"),
                f"  cost {site['cb']}, budget there {site['budget']}, {site['remaining']} site(s) "
                "of this list left"]
        if site["cb"] <= SMALL_FREE:
            out.append(f"  a cost of {SMALL_FREE} or less needs no budget: this is no matter of it")
        elif not miss.calls and site["budget"] >= site["cb"]:
            out.append("  the budget is enough: the call was refused for another reason")
        else:
            gap = abs(site["cb"] - site["budget"]) + miss.calls
            out.append(f"  misses by {gap}: " + (
                f"{gap} more spent in front of it keeps the call" if miss.calls else
                f"{gap} less spent in front of it expands it"))
            out.append("  " + _turned("the caller's own text", miss.caller))
            out.append("  " + _turned("this function", miss.callee))
        if site["symbol"] in told:
            continue
        told.add(site["symbol"])
        cost = known.get(site["key"])
        out.append(f"  its cost of {site['cb']}, line by line:" if cost else
                   "  its body is in the precompiled header, so its lines are not known")
        out += [f"  {line}" for line in cost_lines(cost, LISTED)] if cost else []
    return out


def show(binding, made, args) -> None:
    from gruntz.graph import trial
    from gruntz.sema.index import short_name
    from gruntz.walls import inline_trace
    from gruntz.walls.operand_keys import opening
    traced = inline_trace.trace_trial(made)
    known = costs(made)
    keys = {root["symbol"]: root["key"] for root in traced["roots"]}
    for root in traced["roots"]:
        keys.update({site["symbol"]: site["key"] for site in root["sites"]})
    if args.cost is not None:
        wanted = [name for name in keys if (args.cost in name if args.cost else
                                               name == binding.name)]
        if not wanted:
            raise ValueError(f"no function of {binding.unit} has {args.cost!r} in its name")
        for name in sorted(wanted):
            cost = known.get(keys[name])
            print(f"{name}  " + (f"cost {cost.total}" if cost else
                                 "is written in the precompiled header"))
            print("\n".join(cost_lines(cost)) if cost else "")
        return
    trial.normalize(made)
    root, found = misses(traced, binding.name, made.pair)
    if args.json:
        print(json.dumps(dict(
            function=binding.name, rva=binding.rva, unit=binding.unit, cost=root["cb"],
            misses=[dict(miss._asdict(), caller=miss.caller and miss.caller._asdict(),
                         callee=miss.callee and miss.callee._asdict(),
                         lines=[dict(file=_shown(line.file), line=line.line, cost=line.cost)
                                for line in getattr(known.get(miss.site["key"]), "lines", ())])
                    for miss in found]), indent=1))
        return
    source = opening(made.source, binding.rva)
    print("\n".join(report(binding, root, found, known,
                           source and (*source, made.source.name), short_name)))


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls inline-budget", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("token", help="hex rva, mangled name, or CClass::Member")
    ap.add_argument("--cost", nargs="?", const="", metavar="TEXT",
                    help="the cost of the function line by line, or of the unit's functions "
                         "with TEXT in their decorated name")
    ap.add_argument("--json", action="store_true")
    from gruntz.graph import trial
    from gruntz.tool import limits
    limits.options(ap)
    trial.option(ap, "read the function as a trial has it")
    args = trial.parse(ap, argv)
    from gruntz.walls.diagnose import _locate
    binding, why = _locate(args.token)
    if binding is None:
        raise SystemExit(f"[inline-budget] {why}")
    return trial.show(binding.unit, args.tries or [trial.TREE], "inline-budget",
                      lambda made: show(binding, made, args),
                      heading=bool(args.tries) and not args.json, only=binding.name)


if __name__ == "__main__":
    raise SystemExit(main())
