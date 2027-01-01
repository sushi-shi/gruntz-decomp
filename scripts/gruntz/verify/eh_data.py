"""gruntz.verify.eh_data - every function's exception tables against retail's.

    gruntz verify eh-data [--unmatched] [--all] [--tsv PATH]

objdiff scores a function's code. Its exception tables (the FuncInfo, the
unwind map, the try blocks) and the funclets they name are not part of the
score: a function at 100 can have a state too few, and the image of `gruntz
link --matched` then differs from retail's. This compares them, decoded, for
every function of the score ledger, and says in words what differs.

  below 100   a clue for the source: an object, a temporary or a `new` of a
              class with a constructor that one side has and the other lacks
  at 100      the code is equal and the source is not yet

The gate (normal tier): a function at MAX 100 whose tables differ fails, unless
config/cleanliness/eh-data-exceptions.tsv admits it with a reason. An entry
that admits nothing any more fails as well.

`--unmatched` takes only the functions below 100, `--all` lists the equal ones
as well. Exit code 1 when the gate has a finding. `gruntz walls eh <function>`
shows one function's tables side by side.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path
from typing import NamedTuple

from gruntz.compare import eh_tables as eh
from gruntz.core.paths import CONFIG
from gruntz.verify.baseline import EXACT

ALLOW = CONFIG / "cleanliness" / "eh-data-exceptions.tsv"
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


def scan(wanted=lambda score, best: True) -> tuple[list[Row], list[str]]:
    """(the functions with exception tables on either side, what could not be
    compared), of the functions whose score and MAX are `wanted`."""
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
        if entry["addr"] in sizes and wanted(score, entry["best"]):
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


def read_allow(path: Path | None = None) -> dict[int, tuple[str, str]]:
    """{rva: (function, reason)} of the admitted functions."""
    path = path or ALLOW
    out = {}
    if path.is_file():
        for line in path.read_text().splitlines():
            cells = line.split("\t")
            if line.startswith("#") or len(cells) < 2 or cells[0] == "rva":
                continue
            out[int(cells[0], 16)] = (cells[1],
                                      cells[2] if len(cells) > 2 else "")
    return out


def judge(rows: list[Row], problems: list[str],
          allow: dict[int, tuple[str, str]]) -> list[str]:
    """The findings on the functions at MAX 100: a difference that is not
    admitted, and an entry that admits nothing or gives no reason."""
    out = [f"not compared: {line}" for line in problems]
    wrong = {r.rva: r for r in rows if r.found and r.best >= EXACT}
    for rva, r in sorted(wrong.items()):
        if rva not in allow:
            out.append(f"0x{rva:06x}  {r.function} [{r.unit}] is at MAX 100 and "
                       f"its exception tables differ: {r.found[0]}")
    for rva, (name, reason) in sorted(allow.items()):
        if rva not in wrong:
            out.append(f"0x{rva:06x}  {name} is admitted in {ALLOW.name} but its "
                       f"tables agree or it is not at MAX 100: drop the entry")
        elif wrong[rva].function != name:
            out.append(f"0x{rva:06x}  {ALLOW.name} says {name}, the function is "
                       f"{wrong[rva].function}: correct the entry")
        elif not reason.strip():
            out.append(f"0x{rva:06x}  {name} is admitted in {ALLOW.name} "
                       f"without a reason")
    return out


def gate_findings() -> list[str]:
    return judge(*scan(lambda _score, best: best >= EXACT), read_allow())


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz verify eh-data",
                                 description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unmatched", action="store_true",
                    help="only functions whose score is below 100")
    ap.add_argument("--all", action="store_true",
                    help="list the functions whose tables are equal as well")
    ap.add_argument("--tsv", metavar="PATH", help="write the list there")
    args = ap.parse_args(argv)
    from gruntz.walls.pairscan import require_pairs
    require_pairs()
    rows, problems = scan((lambda score, _best: score < EXACT)
                          if args.unmatched else lambda _score, _best: True)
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
    if args.unmatched:
        return 0
    findings = judge(rows, [], read_allow())
    for line in findings:
        print(line, file=sys.stderr)
    print(f"eh-data: {'FATAL' if findings else 'OK'} - {len(read_allow())} "
          f"function(s) admitted in {ALLOW.name}")
    return 1 if findings else 0
