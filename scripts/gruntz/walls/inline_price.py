"""gruntz walls inline-price - which cost of a helper gives all its callers retail's calls.

    gruntz walls inline-price <helper> [--from N] [--to N] [--with TEXT:COST] [--units U,..]
    gruntz walls inline-price <helper> --try FILE [...]

A small helper has one body, so it has one cost, and each function that expands it
is a witness of that cost. This replays the traced inline decisions of every unit
(the replay of `gruntz walls inline-solve`) with each cost of the helper in turn and
says at which costs which functions call something else than retail. Nothing is
compiled but the traces. A cost that suits all of them is what the helper's text has
to come to (`gruntz walls inline-budget <fn> --cost <helper>` counts a text); no such
cost means that the helper is not what those functions lack.

`--with` gives other helpers another cost at the same time. `--try` prices the
callers as another header has them, for instance with a changed signature.

A function with retail's calls keeps every decision where it is. One without them has
to come to retail's number of calls for each callee, whatever their order. Retail's calls
are compared with those of the last build, so build first when a source or a header has
changed; a unit whose object is older than the tree is not priced.
"""

from __future__ import annotations

import argparse
from concurrent.futures import ProcessPoolExecutor
import sys

from gruntz.core.paths import REPO
from gruntz.manifest import unit_name

#: How far from the cost of today the prices go, when nothing else is asked.
SPAN = 40
#: Functions that are named for one range of costs.
NAMED = 8


def decisions(model, expanded: list[bool]) -> list[tuple[str, bool]]:
    """What is expanded and what is called, in the order of the walk."""
    found, todo = [], list(reversed(model.top))
    while todo:
        n = todo.pop()
        found.append((model.sym[n], expanded[n]))
        if expanded[n]:
            todo.extend(reversed(model.kids[n]))
    return found


def priced(model, costs: dict[str, int]) -> dict[int, int]:
    """The costs by decorated name as the replay takes them, by site."""
    return {n: costs[s] for n, s in enumerate(model.sym) if s in costs}


def suits(model, helper: str, prices, beside: dict[str, int],
          delta: dict[str, int]) -> set[int]:
    """The prices of `helper` at which the function has retail's calls. `delta`
    is retail's number of calls less ours, by callee, where they differ."""
    expanded, counts, _ = model.run()
    now = decisions(model, expanded)
    wanted = {s: counts.get(s, 0) + d for s, d in delta.items()}
    for s in set(model.sym) - set(wanted):
        wanted[s] = counts.get(s, 0)
    good = set()
    for price in prices:
        expanded, counts, _ = model.run(cost=priced(model, {**beside, helper: price}))
        if (all(counts.get(s, 0) == n for s, n in wanted.items()) if delta
                else decisions(model, expanded) == now):
            good.add(price)
    return good


def ranges(prices, bad: dict[int, frozenset]) -> list[tuple[int, int, frozenset]]:
    """Neighbouring prices with the same functions, as one range."""
    found: list[tuple[int, int, frozenset]] = []
    for price in prices:
        if found and found[-1][2] == bad[price] and found[-1][1] == price - 1:
            found[-1] = (found[-1][0], price, bad[price])
        else:
            found.append((price, price, bad[price]))
    return found


def named(helper: str, symbols) -> str | None:
    """The one decorated name that `helper` stands for."""
    from gruntz.sema.index import short_name
    symbols = set(symbols)
    if helper in symbols:
        return helper
    hits = sorted(s for s in symbols if short_name(s) == helper)
    if len(hits) > 1:
        raise SystemExit(f"inline-price: {helper} is {len(hits)} functions: {' '.join(hits)}")
    return hits[0] if hits else None


def _callers(report: dict, pair, helper: str, prices, beside) -> list[tuple]:
    from gruntz.walls.inline_solve import Model, call_counts
    symbol = named(helper, {s["symbol"] for r in report["roots"] for s in r["sites"]})
    if symbol is None:
        return []
    found = []
    for root in report["roots"]:
        cost = next((s["cb"] for s in root["sites"] if s["symbol"] == symbol), None)
        if cost is None:
            continue
        model = Model.build(root, unit_roots=report["roots"])
        try:
            ours, retail = call_counts(report["unit"], root["symbol"], pair)
        except SystemExit:             # a function that retail does not have
            continue
        if model.mismatches():
            found.append((root["symbol"], symbol, cost, None))
            continue
        delta = {s: retail[s] - ours[s] for s in set(model.sym) if retail[s] != ours[s]}
        every = {s: c for text, c in beside for s in model.sym if text in s}
        span = prices or range(max(1, cost - SPAN), cost + SPAN + 1)
        found.append((root["symbol"], symbol, cost, suits(model, symbol, span, every, delta)))
    return found


def stale(report: dict, built) -> bool:
    """Whether the trace is of another object than `built`, from which the calls
    are counted: the tree is newer than the build."""
    from gruntz.walls import inline_trace
    return not built.is_file() or report["object_sha256"] != inline_trace.object_sha(built)


def _unit(job) -> tuple[list[tuple], str]:
    """One unit's callers of the helper, and why it has no answer."""
    from gruntz import graph
    from gruntz.graph import trial
    from gruntz.tool import ToolError
    from gruntz.walls import inline_trace
    unit, helper, prices, beside, one = job
    try:
        if one is None:
            report = inline_trace.load(unit)
            if stale(report, REPO / graph.BASE_DIR / f"{unit}.obj"):
                return [], f"{unit}: the tree is newer than its object, run `gruntz build`"
            return _callers(report, None, helper, prices, beside), ""
        source, headers = trial.part_of(unit, one)
        if source is None and not headers:
            return [], ""
        with trial.tried(unit, one) as made:
            report = inline_trace.trace_trial(made)
            trial.normalize(made)
            return _callers(report, made.pair, helper, prices, beside), ""
    except (ToolError, SystemExit) as error:
        return [], f"{unit}: {error}"


def show(found: list[tuple], prices) -> int:
    from gruntz.sema.index import short_name
    if not found:
        print("[inline-price] no traced function expands or calls it", file=sys.stderr)
        return 1
    cost = found[0][2]
    prices = prices or range(max(1, cost - SPAN), cost + SPAN + 1)
    known = {s: good for s, _h, _c, good in found if good is not None}
    never = {s for s, good in known.items() if not good}
    bad = {p: frozenset(s for s, good in known.items() if good and p not in good)
           for p in prices}
    print(f"[inline-price] {found[0][1]} costs {cost} now, and {len(known)} function(s) "
          "expand or call it")
    for first, last, who in ranges(prices, bad):
        names = sorted(map(short_name, who))
        more = f" and {len(names) - NAMED} more" if len(names) > NAMED else ""
        print(f"  {f'{first}..{last}' if last > first else first:>10}  "
              + (f"{len(names)} without retail's calls: {', '.join(names[:NAMED])}{more}"
                 if names else "every one has retail's calls"))
    if never:
        print("  no cost gives them retail's calls: "
              + ", ".join(sorted(map(short_name, never))))
    lost = sorted(short_name(s) for s, _h, _c, good in found if good is None)
    if lost:
        print("  the replay does not repeat their trace: " + ", ".join(lost))
    return 0


def main(argv=None) -> int:
    from gruntz.graph import trial
    from gruntz.graph.emit import load_units
    ap = argparse.ArgumentParser(prog="gruntz walls inline-price", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("helper", help="mangled name, or CClass::Member")
    ap.add_argument("--from", dest="first", type=int, metavar="N",
                    help=f"the lowest cost (default: {SPAN} below the cost of today)")
    ap.add_argument("--to", dest="last", type=int, metavar="N",
                    help=f"the highest (default: {SPAN} above it)")
    ap.add_argument("--with", dest="beside", action="append", default=[], metavar="TEXT:COST",
                    help="every callee with TEXT in its decorated name costs COST")
    ap.add_argument("--units", metavar="U,..", help="only these units (default: all)")
    ap.add_argument("--jobs", type=int, default=8)
    trial.option(ap, "price the callers as a trial has them")
    args = trial.parse(ap, argv)
    if (args.first is None) != (args.last is None):
        ap.error("--from goes with --to")
    if trial.missing(args.tries, "inline-price"):
        return 1
    prices = None if args.first is None else range(args.first, args.last + 1)
    beside = [(text, int(cost)) for text, _, cost in (b.rpartition(":") for b in args.beside)]
    units = [unit_name(u) for u in args.units.split(",")] if args.units \
        else [u["unit"] for u in load_units()[1]]
    worst = 0
    for one in args.tries or [None]:
        if one is not None:
            print(f"== {one.given}")
        with ProcessPoolExecutor(args.jobs) as pool:
            answers = list(pool.map(_unit, [(u, args.helper, prices, beside, one)
                                            for u in units]))
        for _found, why in answers:
            if why:
                print(f"[inline-price] {why}", file=sys.stderr)
        worst |= show([row for found, _why in answers for row in found], prices)
    return worst


if __name__ == "__main__":
    raise SystemExit(main())
