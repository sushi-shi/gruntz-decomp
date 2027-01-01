"""gruntz.verify.eh_data - every function's exception tables against retail's.

    gruntz verify eh-data [--unmatched] [--all] [--tsv PATH] [--gate]

objdiff scores a function's code. Its exception tables (the FuncInfo, the
unwind map, the try blocks) and the funclets they name are not part of the
score: a function at 100 can have a state too few, and the image of `gruntz
link --matched` then differs from retail's. This compares them, decoded, for
every function of the score ledger, and says in words what differs.

  below 100   a clue for the source: an object, a temporary or a `new` of a
              class with a constructor that one side has and the other lacks
  at 100      the code is equal and the source is not yet

`--unmatched` takes only the functions below 100, `--all` lists the equal ones
as well. Exit code 0; with `--gate` 1 when a function at 100 differs.
`gruntz walls eh <function>` shows one function's tables side by side.
"""

from __future__ import annotations

import argparse
import sys
from typing import NamedTuple

from gruntz.compare import eh_tables as eh
from gruntz.verify.baseline import EXACT

HEADER = ["rva", "unit", "function", "score", "max", "states_ours",
          "states_retail", "tries_ours", "tries_retail", "difference"]
BANNER = ["# gruntz verify eh-data: the functions whose exception tables "
          "(states, actions, try blocks) differ from retail's. `-` is a side "
          "without an exception frame."]


class Row(NamedTuple):
    rva: int
    unit: str
    function: str
    score: float
    best: float
    ours: eh.Tables | None
    retail: eh.Tables | None
    found: list[str]

    def cells(self) -> list[str]:
        def count(tables, what: str) -> str:
            return "-" if tables is None else str(len(getattr(tables, what)))
        more = f" (and {len(self.found) - 1} more)" if len(self.found) > 1 \
            else ""
        return [f"0x{self.rva:06x}", self.unit, self.function,
                f"{self.score:.2f}", f"{self.best:.2f}",
                count(self.ours, "states"), count(self.retail, "states"),
                count(self.ours, "tries"), count(self.retail, "tries"),
                self.found[0] + more if self.found else ""]


def scan(unmatched: bool = False) -> tuple[list[Row], list[str]]:
    """(the functions with exception tables on either side, what could not be
    compared)."""
    from gruntz.verify.baseline import load
    from gruntz.walls import pairscan
    from gruntz.walls.eh import BASE_OBJS, world
    retail, names, sizes = world()
    live, _units = pairscan.scores()
    units: dict[str, list] = {}
    for (unit, name), entry in load().items():
        score = live.get((unit, name))
        if score is None:               # no object of today's tree has it
            continue
        if entry["addr"] in sizes and not (unmatched and score >= EXACT):
            units.setdefault(unit, []).append((entry["addr"], name, score,
                                               entry["best"]))
    rows, problems = [], []
    for unit, members in sorted(units.items()):
        path = BASE_OBJS / f"{unit}.obj"
        if not path.is_file():
            problems.append(f"{unit}: no compiled object")
            continue
        obj = eh.Object(path, names.canonical)
        functions = pairscan.functions(obj.obj)
        for rva, name, score, best in sorted(members):
            try:
                theirs = eh.of_retail(retail, rva, sizes[rva])
                if name not in functions:
                    if theirs is not None:
                        problems.append(f"{unit}: our object does not define "
                                        f"{name}")
                    continue
                ours = eh.of_object(obj, functions, name)
            except eh.Unreadable as error:
                problems.append(f"{unit}: {name}: {error}")
                continue
            if ours is None and theirs is None:
                continue
            rows.append(Row(rva, unit, name, score, best, ours, theirs,
                            eh.differences(ours, theirs, score >= EXACT)))
    return rows, problems


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz verify eh-data",
                                 description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unmatched", action="store_true",
                    help="only functions whose score is below 100")
    ap.add_argument("--all", action="store_true",
                    help="list the functions whose tables are equal as well")
    ap.add_argument("--tsv", metavar="PATH", help="write the list there")
    ap.add_argument("--gate", action="store_true",
                    help="exit 1 when a function at 100 differs")
    args = ap.parse_args(argv)
    from gruntz.walls.pairscan import require_pairs
    require_pairs()
    rows, problems = scan(args.unmatched)
    listed = sorted((r for r in rows if r.found or args.all),
                    key=lambda r: (not r.found, -r.score, r.rva))
    if args.tsv:
        from gruntz.core.tsv import write
        write(args.tsv, BANNER, HEADER, [r.cells() for r in listed])
    else:
        for r in listed:
            head = r.cells()
            print(f"{head[0]}  {r.unit}  {r.function}  score {head[3]}  "
                  f"states {head[5]} ours, {head[6]} retail")
            for line in r.found or ["equal"]:
                print(f"    {line}")
    exact = [r for r in rows if r.score >= EXACT]
    wrong = sum(bool(r.found) for r in exact)
    below = [r for r in rows if r.score < EXACT]
    if not args.unmatched:
        print(f"{len(exact)} functions at 100 have exception tables: {wrong} "
              f"differ from retail's")
    print(f"{len(below)} functions below 100 have exception tables: "
          f"{sum(bool(r.found) for r in below)} differ from retail's")
    for line in problems:
        print(f"[eh-data] not compared: {line}", file=sys.stderr)
    if args.tsv:
        print(f"table written to {args.tsv}")
    return 1 if args.gate and wrong else 0
