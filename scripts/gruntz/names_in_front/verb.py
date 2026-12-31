"""gruntz.names_in_front.verb - the command: try the counts, write the table,
check it, show what each function allows. See the package docstring."""

from __future__ import annotations

import argparse
import sys
from concurrent.futures import ProcessPoolExecutor

from gruntz import names_in_front
from gruntz.names_in_front import table

TAG = "[names-in-front]"
#: Compiles at a time: one shared wineserver thrashes past about eight cl.exe.
JOBS = 8


def _trial(task: tuple[str, int]) -> table.Scores:
    from gruntz.names_in_front import trial
    return trial.scores(*task)


def tried(tasks: list[tuple[str, int]], jobs: int = JOBS) -> dict[str, table.Found]:
    """Each (unit, count) compiled and scored: unit -> count -> scores."""
    found: dict[str, table.Found] = {}
    with ProcessPoolExecutor(jobs) as pool:
        for (unit, more), scores in zip(tasks, pool.map(_trial, tasks, chunksize=1)):
            found.setdefault(unit, {})[more] = scores
    return found


def every(units: list[str], counts: list[int]) -> list[tuple[str, int]]:
    return [(unit, more) for unit in units for more in counts]


def manifest_units() -> dict[str, dict]:
    from gruntz.manifest import by_unit
    return by_unit()


def tellable(units: dict[str, dict]) -> set[str]:
    from gruntz.names_in_front.trial import told_cplusplus
    return {unit for unit, spec in units.items() if told_cplusplus(spec["source"])}


def open_units() -> dict[str, list[str]]:
    """unit -> its functions below 100 by the last build's report."""
    from gruntz.verify import scores
    found: dict[str, list[str]] = {}
    for (unit, name), pct in scores.functions(scores.load()).items():
        if pct < table.EXACT:
            found.setdefault(unit, []).append(name)
    return found


def asked_units(given: list[str]) -> list[str]:
    from gruntz.graph.verbs import resolve_units
    units = manifest_units()
    asked = resolve_units(given)
    if strangers := [unit for unit in asked if unit not in tellable(units)]:
        raise SystemExit(f"{TAG} not C++ sources, so not compiled by c1xx.dll: "
                         f"{' '.join(strangers)}")
    return asked


def report(unit: str, choice: table.Choice, still: bool = False) -> None:
    """What the trials of one unit say, beyond its row."""
    if choice.names is not None:
        print(f"{TAG} {unit}: {choice.names} names more, of {table.spelled(choice.fits)}: "
              f"{' '.join(choice.turns)}")
    if choice.apart:
        print(f"{TAG} {unit}: want another count than "
              f"{'the row' if choice.names is not None else 'any that lowers nothing'}, "
              f"so names are missing or surplus between the functions: {' '.join(choice.apart)}. "
              f"`gruntz names-in-front {unit}` shows what each one allows")
    if choice.lowers:
        print(f"{TAG} {unit}: below 100 and lower with {choice.names} than with 0: "
              f"{' '.join(choice.lowers)}")
    for more, lost in list(choice.blocked.items())[:3]:
        print(f"{TAG} {unit}: {more} would turn a function exact but costs {' '.join(lost)}")
    if choice.names is None and not choice.apart and not still:
        print(f"{TAG} {unit}: functions change with the count, none turns exact")


def chosen(asked: list[str], jobs: int) -> tuple[dict[str, table.Choice], list[str]]:
    """Named units: every count of the range. (choices, units in which no
    function changes with the count)"""
    print(f"{TAG} {len(asked)} unit(s), {table.PERIOD} counts each")
    found = tried(every(asked, list(range(table.PERIOD))), jobs)
    return ({unit: table.Choice(found[unit]) for unit in asked},
            [unit for unit in asked if not table.moves(found[unit])])


def screened(asked: list[str], jobs: int) -> tuple[dict[str, table.Choice], list[str]]:
    """The whole tree: 47 counts for each unit first. Two units in five have
    no function that changes with the count at all, and the screen says so
    for a tenth of the compiles; every other unit gets every count."""
    print(f"{TAG} {len(asked)} unit(s), first {len(table.SCREEN)} counts each")
    found = tried(every(asked, table.SCREEN), jobs)
    still = [unit for unit in asked if not table.moves(found[unit])]
    moving = [unit for unit in asked if unit not in still]
    print(f"{TAG} no function changes with the count in {len(still)} unit(s); "
          f"{len(moving)} unit(s), {table.PERIOD} counts each")
    rest = [more for more in range(table.PERIOD) if more not in table.SCREEN]
    for unit, further in tried(every(moving, rest), jobs).items():
        found[unit].update(further)
    return {unit: table.Choice(found[unit]) for unit in asked}, still


def write(given: list[str], jobs: int) -> int:
    from gruntz.graph import verbs
    units = manifest_units()
    before = table.read(names_in_front.TABLE)
    gone = sorted(before.keys() - units.keys())
    asked = asked_units(given) if given else sorted(
        (open_units().keys() | before.keys()) & tellable(units))
    kept = [row for unit, row in before.items()
            if given and unit not in asked and unit not in gone]
    choices, still = chosen(asked, jobs) if given else screened(asked, jobs)
    made = []
    for unit in asked:
        report(unit, choices[unit], unit in still)
        if choices[unit].names is not None:
            made.append(table.row(unit, choices[unit]))
    table.write(names_in_front.TABLE, [*kept, *made])
    now = {row["unit"]: int(row["names"]) for row in made}
    if away := [*gone, *(unit for unit in asked if unit in before and unit not in now)]:
        print(f"{TAG} without a row now: {' '.join(away)}")
    print(f"{TAG} {names_in_front.TABLE_REL}: {len(made) + len(kept)} unit(s), "
          f"{sum(len(row['turns'].split()) for row in made)} function(s) turned; "
          f"no count helps {len(asked) - len(made)} of the {len(asked)} tried")
    changed = [unit for unit in asked
               if now.get(unit, 0) != int(before.get(unit, {}).get("names", 0))]
    if not changed:
        return 0
    verbs.configure_if_needed(force=True)
    return verbs.match_units(changed, jobs=None, verbose=False)


def check(jobs: int) -> int:
    """Is every row right, and needed?"""
    units = manifest_units()
    rows = table.read(names_in_front.TABLE)
    live = [unit for unit in rows if unit in tellable(units)]
    lines = [f"{unit}: stale, there is no such C++ unit" for unit in rows if unit not in live]
    found = {}
    for unit in live:                   # one unit's two counts at a time: few compiles
        found.update(tried(every([unit], [0, int(rows[unit]["names"])]), jobs))
    for unit in live:
        more = int(rows[unit]["names"])
        plain, with_count = found[unit][0], found[unit][more]
        turns = sorted(table.exact(with_count) - table.exact(plain))
        if not turns:
            lines.append(f"{unit}: not needed, no function is exact only with {more}")
        elif lost := sorted(table.exact(plain) - table.exact(with_count)):
            lines.append(f"{unit}: {more} does not fit any more, it costs {' '.join(lost)}")
        elif turns != rows[unit]["turns"].split():
            lines.append(f"{unit}: {more} turns {' '.join(turns)}, the row says "
                         f"{rows[unit]['turns']}")
    for line in lines:
        print(f"{TAG} {line}")
    print(f"{TAG} {len(rows)} unit(s) are told a count"
          + ("; `gruntz names-in-front --write` makes the table again" if lines
             else ", all of them right and needed" if rows else ""))
    return int(bool(lines))


def show(given: list[str], jobs: int) -> int:
    """Per function: the counts with which it is exact."""
    asked = asked_units(given)
    counts = list(range(table.PERIOD))
    for unit, found in tried(every(asked, counts), jobs).items():
        choice = table.Choice(found)
        exact_with = {more: table.exact(scores) for more, scores in found.items()}
        ever = sorted(frozenset().union(*exact_with.values()) - exact_with[0])
        print(f"{unit}: told {names_in_front.told(unit)} now")
        report(unit, choice)
        for name in ever:
            print(f"    {table.spelled([m for m in counts if name in exact_with[m]])}: {name}")
        moving = sorted(name for name in found[0]
                        if name not in ever and len({round(found[m].get(name, -1.0), 6) for m in counts}) > 1)
        for name in moving:
            scores = [found[m].get(name, -1.0) for m in counts]
            print(f"    never exact, {min(scores):.2f} to {max(scores):.2f} "
                  f"({scores[0]:.2f} with 0): {name}")
        if not ever and not moving:
            print("    no function changes with the count")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="gruntz names-in-front", description=names_in_front.__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="unit stems or source paths")
    parser.add_argument("--write", action="store_true",
                        help=f"write {names_in_front.TABLE_REL}, then build the units whose count changed")
    parser.add_argument("-j", "--jobs", type=int, default=JOBS, help=f"compiles at a time (default {JOBS})")
    args = parser.parse_args(sys.argv[1:] if argv is None else argv)
    if args.write:
        return write(args.unit, args.jobs)
    return show(args.unit, args.jobs) if args.unit else check(args.jobs)
