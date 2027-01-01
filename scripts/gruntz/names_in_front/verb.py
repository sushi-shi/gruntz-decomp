"""gruntz.names_in_front.verb - the command: try the counts, write the table,
check it, say what the counts do. See the package docstring."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from gruntz import names_in_front
from gruntz.core.paths import REPO
from gruntz.names_in_front import search, table
from gruntz.names_in_front.compiler import Count

TAG = "[names-in-front]"
#: Compiles at a time: one shared wineserver thrashes past about eight.
JOBS = 8
#: The lists of functions that fell with what stands in front of them.
DROPS = ("docs/todos/state-drops.tsv", "docs/todos/syntactic-recovery.tsv")
#: The lists round a score to four places.
ROUNDED = 0.00006


def manifest_units() -> dict[str, dict]:
    from gruntz.manifest import by_unit
    return by_unit()


def report_scores() -> dict[tuple[str, str], float]:
    from gruntz.verify import scores
    return scores.functions(scores.load())


def addresses() -> dict[tuple[str, str], int]:
    """(unit, function) -> retail address, for every scored function."""
    from gruntz.verify.classify import scored_rvas
    return {key: rva for key, rva in scored_rvas(report_scores()).items() if rva is not None}


def asked_units(given: list[str]) -> list[str]:
    from gruntz.graph.verbs import resolve_units
    return resolve_units(given)


def listed(path: str) -> list[str]:
    """The units of a file: one a line or several, `#` starts a comment."""
    try:
        text = Path(path).read_text()
    except OSError as e:
        raise SystemExit(f"{TAG} cannot read the list of units {path}: {e}") from e
    return [word for line in text.splitlines() for word in line.split("#")[0].split()]


def chosen(text: str) -> list[int]:
    """`0,24-40,256` as numbers; ValueError for anything else."""
    numbers: set[int] = set()
    for part in text.split(","):
        first, dash, last = part.strip().partition("-")
        if not first.isdigit() or (dash and not last.isdigit()):
            raise ValueError(f"{part.strip()!r} is neither a count nor a range")
        numbers.update(range(int(first), int(last or first) + 1))
    return sorted(numbers)


# --------------------------------------------------------------------------- #
# what a search says
# --------------------------------------------------------------------------- #
def told_as(count: Count) -> str:
    return " and ".join(part for part in (
        f"{count.names} names in front" if count.names else "",
        f"{count.made} made" if count.made else "",
        f"the move of its group ({count.group})" if count.group else "",
        ", ".join(f"{name} as {key}" for name, key in count.headers)) if part)


def said(name: str, function: search.Function, row: table.Row | None) -> str:
    """One line for one function."""
    now = function.without()
    if row:
        return f"{now:.2f}, 100 with {told_as(row.count)}: {name}"
    if not function.changes():
        return f"{now:.2f} with every count: {name}"
    best, point = function.best()
    return (f"{now:.2f}, never exact, at most {best:.2f}"
            + (f" with {told_as(search.counts_of(function))}" if any(point) else " (as it is)")
            + f": {name}"
            + (f"\n        see it with --try '{table.told({name: search.counts_of(function)})}'"
               if any(point) and function.sayable else ""))


def line(functions: dict[str, search.Function], rows: list[table.Row]) -> str:
    """One line for one unit."""
    turned = [row.function for row in rows]
    move = [name for name, f in functions.items() if name not in turned and f.changes()]
    return (f"{len(functions)} function(s) below 100, {len(turned)} exact with a count, "
            f"{len(move)} change and are never exact"
            + (": " + " ".join(turned) if turned else ""))


def rows_of(unit: str, functions: dict[str, search.Function], where: dict,
            before: dict[str, table.Row]) -> list[table.Row]:
    """The unit's rows. A row that still makes its function exact stays as it
    is: one that was written again each time would say nothing new."""
    made = []
    for name, function in functions.items():
        old = before.get(name)
        if old and not old.leader and function.without() < table.EXACT \
                and fits(function, old.count):
            made.append(old._replace(without=function.without()))
        elif new := search.row(where[unit, name], unit, name, function):
            made.append(new)
    return made if table.numbers(made) < 2 else search.grouped(
        [search.row(row.rva, unit, row.function, functions[row.function]) for row in made], functions)


def fits(function: search.Function, count: Count) -> bool:
    """Whether a count was tried and made the function exact."""
    point = (*(told - own if told else 0 for told, own in zip(count[:2], function.count)),
             function.final()[search.HEADERS])
    return (count.headers == function.headers and function.sayable
            and function.scores.get(function.points.get(point), 0.0) >= table.EXACT)


def progress(text: str) -> None:
    print(f"{TAG}     {text}", flush=True)


# --------------------------------------------------------------------------- #
# the verbs
# --------------------------------------------------------------------------- #
def write(given: list[str], from_file: str | None, jobs: int) -> int:
    from gruntz.graph import verbs
    units, where = manifest_units(), addresses()
    before = table.renewed(table.read(names_in_front.TABLE),
                           {rva: key for key, rva in where.items()})
    asked = asked_units([*given, *(listed(from_file) if from_file else [])]) or sorted(
        {unit for (unit, _name), pct in report_scores().items() if pct < table.EXACT}
        | {row.unit for row in before if row.unit in units})
    kept = [row for row in before if row.unit not in asked and row.unit in units]
    print(f"{TAG} {len(asked)} unit(s), {jobs} compiles at a time", flush=True)
    made = []
    with search.Search(jobs, progress) as tries:
        for number, unit in enumerate(asked, 1):
            print(f"{TAG} {number}/{len(asked)} {unit}", flush=True)
            functions = tries.unit(unit)
            rows = rows_of(unit, functions, where,
                           {row.function: row for row in before if row.unit == unit})
            made += rows
            print(f"{TAG} {number}/{len(asked)} {unit}: {line(functions, rows)}", flush=True)
    table.write(names_in_front.TABLE, [*kept, *made])
    print(f"{TAG} {names_in_front.TABLE_REL}: {len(kept) + len(made)} function(s) in "
          f"{len({row.unit for row in [*kept, *made]})} unit(s) by {table.numbers([*kept, *made])} "
          f"numbers, {len(made)} of the functions in the units tried")
    now, was = table.counts([*kept, *made]), table.counts(before)
    changed = [unit for unit in asked if now.get(unit) != was.get(unit)]
    discard(now)
    if not changed:
        return 0
    verbs.configure_if_needed(force=True)
    return verbs.match_units(changed, jobs=None, verbose=False)


def discard(told: dict[str, table.Counts]) -> None:
    """Delete the told copies of the compiler that no row asks for."""
    import shutil

    from gruntz.core.paths import BUILD
    from gruntz.names_in_front import compiler
    from gruntz.names_in_front.trial import FOLDER
    from gruntz.tool.wine import era_tool
    wanted = {compiler.told(era_tool(compiler.BACK_END), era_tool(compiler.LIBRARY),
                            BUILD / compiler.TOLD, counts).parent for counts in told.values()}
    for folder in (BUILD / compiler.TOLD).iterdir() if (BUILD / compiler.TOLD).is_dir() else ():
        if folder.is_dir() and folder != FOLDER and folder not in wanted:
            shutil.rmtree(folder, ignore_errors=True)


def _checked(task: tuple[str, list[table.Row], dict]) -> list[str]:
    """What is wrong with the rows of one unit."""
    from gruntz.names_in_front import objects, trial
    unit, rows, here = task
    told, lines_ = table.counts(rows)[unit], []
    with trial.front(unit) as front:
        (plain, _out), (data, _out) = trial.compiled(front, {}), trial.compiled(front, told)
        _codes, scores = trial.scored((front, told, []))
        _codes, without = trial.scored((front, {}, []))
    for row in rows:
        name = row.function
        if name not in scores:
            today = here.get(row.rva)
            lines_.append(f"{unit}: {name} is "
                          + (f"{today[1]} of {today[0]} now" if today else "gone"))
        elif scores[name] < table.EXACT:
            lines_.append(f"{unit}: {scores[name]:.2f} and not exact with {told_as(told[name])}: "
                          f"{name}")
        elif without[name] >= table.EXACT:
            lines_.append(f"{unit}: not needed, exact without the row: {name}")
    if others := [name for name in objects.differences(plain, data) if name not in told]:
        lines_.append(f"{unit}: the rows change more than their functions: {' '.join(others)}")
    return lines_


def check(jobs: int) -> int:
    """Is every row right, and needed, and does no other function change?"""
    from concurrent.futures import ProcessPoolExecutor
    units = manifest_units()
    here = {rva: key for key, rva in addresses().items()}
    rows = table.read(names_in_front.TABLE)
    by_unit: dict[str, list[table.Row]] = {}
    for row in rows:
        by_unit.setdefault(row.unit, []).append(row)
    lines_ = [f"{unit}: there is no such unit any more" for unit in by_unit if unit not in units]
    with ProcessPoolExecutor(jobs) as pool:
        for found in pool.map(_checked, [(unit, own, here) for unit, own in by_unit.items()
                                         if unit in units]):
            lines_ += found
    for text in lines_:
        print(f"{TAG} {text}")
    print(f"{TAG} {len(rows)} function(s) are told a count, by {table.numbers(rows)} numbers"
          + ("; `gruntz names-in-front --write UNIT` makes the rows of a unit again" if lines_
             else ", all of them right and needed" if rows else ""))
    return int(bool(lines_))


def show(given: list[str], jobs: int) -> int:
    """What the counts do to each function that is below 100 without a row."""
    where = addresses()
    with search.Search(jobs, progress) as tries:
        for unit in asked_units(given):
            functions = tries.unit(unit)
            rows = {name: search.row(where.get((unit, name), 0), unit, name, function)
                    for name, function in functions.items()}
            print(f"{unit}: {line(functions, [row for row in rows.values() if row])}")
            for name, function in functions.items():
                print(f"    {said(name, function, rows[name])}")
                if function.orders and not rows[name]:
                    print("        pairs of operands that only a hash orders: {} with a name in it, "
                          "{} of temporaries alone".format(*function.orders))
                count, row = function.count, rows[name]
                print(f"        in our unit {told_as(count)}"
                      + (f"; exact with {table.spelled_run(row.names_fit)} names" if row and row.names_fit else "")
                      + (f"; exact with {table.spelled_run(row.made_fit)} made" if row and row.made_fit else "")
                      + (f"; looks at {told_as(Count(headers=row.count.headers))}"
                         if row and row.count.headers else ""))
    return 0


def show_counts(given: list[str], more: list[int], jobs: int) -> int:
    """Per function: its score with so many names more in front, and with so
    many more made."""
    more = sorted({0, *more})
    for unit in asked_units(given):
        with search.Search(jobs) as tries:
            known = tries.unit(unit, {})
            functions = tries.unit(unit, {name: [point for kind in (*function.kinds, search.HEADERS)
                                                 for point in search.line(kind, search.OURS, more)]
                                          for name, function in known.items()})
        print(f"{unit}: with so many more than in our unit\n    "
              + " ".join(f"{number:>7}" for number in more))
        for name, function in functions.items():
            for kind in (*function.kinds, search.HEADERS):
                scores = [function.scores.get(function.points[point], float("nan"))
                          for point in search.line(kind, search.OURS, more)]
                print("    " + " ".join(f"{score:7.2f}" for score in scores)
                      + f"  {Count._fields[kind]:<7} {name}")
    return 0


def dropped(given: list[str]) -> tuple[dict[str, dict[str, float]], list[str]]:
    """(unit -> function -> the score it lost, the rows whose function no
    unit has today). A row is filed under the unit that holds its function
    now: by its address in the bank where the name or the unit has changed."""
    from gruntz.core import tsv
    from gruntz.verify import baseline
    present = set(report_scores())
    home = {name: unit for (unit, name) in present}
    banked = {row.get("addr"): key for key, row in baseline.load().items()}
    only = set(asked_units(given)) if given else None
    rows: dict[str, dict[str, float]] = {}
    lost_rows = []
    for rel in DROPS:
        if not (REPO / rel).is_file():
            continue
        for row in tsv.read(REPO / rel)[2]:
            unit, name = row["unit"], row["function"]
            if (unit, name) not in present:
                unit, name = banked.get(tsv.rint(row["rva"]) if row["rva"] else None,
                                        (home.get(name, unit), name))
            if only is not None and unit not in only:
                continue
            if (unit, name) not in present:
                lost_rows.append(f"{row['rva']} {row['unit']} {row['function']}")
                continue
            lost = rows.setdefault(unit, {})
            lost[name] = max(float(row["lost_max"]), lost.get(name, 0.0))
    return rows, lost_rows


def regained(function: search.Function | None, score: float) -> tuple[str, str]:
    """(back | told | no, words): whether a count brings the lost score back.
    A search leaves out a function that is exact without a row."""
    if function is None or function.without() >= score - ROUNDED:
        return "back", "back without a count"
    best, _point = function.best()
    if best >= score - ROUNDED and function.sayable:
        return "told", f"{best:.2f} with {told_as(search.counts_of(function))}"
    return "no", (f"lost {score:.2f}, {function.without():.2f} now, "
                  + ("the same with every count" if not function.changes() else
                     f"at most {best:.2f} with a count"))


def state_drops(given: list[str], jobs: int) -> int:
    """For each function of the two lists: the counts that bring it back to
    the score it lost. Writes nothing."""
    rows, strangers = dropped(given)
    tally = {"back": 0, "told": 0, "no": 0}
    with search.Search(jobs, progress) as tries:
        for number, (unit, lost) in enumerate(sorted(rows.items()), 1):
            functions = tries.unit(unit)
            found = {name: regained(functions.get(name), score) for name, score in lost.items()}
            print(f"{TAG} {number}/{len(rows)} {unit}", flush=True)
            for name, (verdict, words) in sorted(found.items(), key=lambda item: item[1][0]):
                tally[verdict] += 1
                print(f"    {words}: {name}")
    for row in strangers:
        print(f"{TAG} no unit has this function today: {row}")
    print(f"{TAG} of {sum(tally.values())} function(s) of {' and '.join(DROPS)}: {tally['told']} "
          f"back with a count, {tally['back']} back without one, {tally['no']} with none"
          + (f"; {len(strangers)} row(s) name a function that is gone" if strangers else ""))
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="gruntz names-in-front", description=names_in_front.__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="unit stems or source paths")
    does = parser.add_mutually_exclusive_group()
    does.add_argument("--write", action="store_true",
                      help=f"write {names_in_front.TABLE_REL}, then build the units whose counts changed")
    does.add_argument("--state-drops", action="store_true",
                      help=f"which functions of {' and '.join(DROPS)} a count brings back to "
                           "their lost score (of the named units, or of all); writes nothing")
    does.add_argument("--counts", metavar="A,B,C", type=chosen,
                      help="with units: each function's score with so many more than in our unit; "
                           "`24-40` is a range")
    does.add_argument("--findings", action="store_true",
                      help="write docs/todos/names-in-front-findings.md from what the searches saved")
    does.add_argument("--prove", action="store_true",
                      help="with units: compare the told compiler with the plain one")
    parser.add_argument("--units-from", metavar="FILE",
                        help="with --write: the units of this file, one a line or several")
    parser.add_argument("-j", "--jobs", type=int, default=JOBS, help=f"compiles at a time (default {JOBS})")
    args = parser.parse_args(sys.argv[1:] if argv is None else argv)
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.units_from and not args.write:
        parser.error("--units-from goes with --write")
    if (args.counts or args.prove) and not args.unit:
        parser.error("--counts and --prove go with units")
    try:
        if args.counts:
            return show_counts(args.unit, args.counts, args.jobs)
        if args.write:
            return write(args.unit, args.units_from, args.jobs)
        if args.state_drops:
            return state_drops(args.unit, args.jobs)
        if args.findings:
            from gruntz.names_in_front import findings
            return findings.write()
        if args.prove:
            from gruntz.names_in_front import prove
            return prove.main(asked_units(args.unit), args.jobs)
        return show(args.unit, args.jobs) if args.unit else check(args.jobs)
    except KeyboardInterrupt:
        print(f"{TAG} stopped. What was tried is kept; the same command goes on from there",
              file=sys.stderr)
        return 130
