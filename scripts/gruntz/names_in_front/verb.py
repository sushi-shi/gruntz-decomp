"""gruntz.names_in_front.verb - the command: try the counts, write the table,
check it, show what each function allows. See the package docstring."""

from __future__ import annotations

import argparse
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from gruntz import names_in_front
from gruntz.core.paths import REPO
from gruntz.names_in_front import table

TAG = "[names-in-front]"
#: Compiles at a time: one shared wineserver thrashes past about eight cl.exe.
JOBS = 8
#: So many trials between two saves of a unit's results.
CHUNK = 64
#: The lists of functions that fell with what stands in front of them.
DROPS = ("docs/todos/state-drops.tsv", "docs/todos/syntactic-recovery.tsv")
EVERY = list(range(table.PERIOD))


def _trial(task: tuple[str, int]) -> table.Scores:
    from gruntz.names_in_front import trial
    return trial.scores(*task)


class Search:
    """The trials of units, kept in build/told/trial/<unit>.json as they are
    made: a search that is stopped goes on from what it has, as long as the
    unit's source, headers, flags and retail object are the same. The images
    of the front end and of the precompiled headers that it made for its counts
    are deleted when it ends: there can be 512 of each, 3 GB together."""

    def __init__(self, jobs: int):
        self.jobs = jobs
        self.pool: ProcessPoolExecutor | None = None
        self.counts: set[int] = set()

    def __enter__(self) -> "Search":
        return self

    def __exit__(self, *_exc) -> None:
        if self.pool is not None:
            self.pool.shutdown(cancel_futures=True)
        from gruntz.names_in_front import trial
        trial.discard_images(self.counts)

    def tried(self, unit: str, counts: list[int]) -> table.Found:
        """The unit's scores with each of the counts."""
        from gruntz.names_in_front import trial
        key = trial.key(unit)
        found = trial.saved(unit, key)
        missing = [more for more in counts if more not in found]
        self.counts.update(missing)
        if missing and self.pool is None:
            self.pool = ProcessPoolExecutor(self.jobs)
        for start in range(0, len(missing), CHUNK):
            chunk = missing[start:start + CHUNK]
            for more, scores in zip(chunk, self.pool.map(_trial, [(unit, more) for more in chunk])):
                found[more] = scores
            trial.save(unit, key, found)
        return {more: found[more] for more in counts}

    def choice(self, unit: str, screen: bool) -> tuple[table.Choice, bool]:
        """(the unit's choice, whether no function changes with the count).
        With `screen` the 47 counts of the screen come first, and a unit that
        does not move with them is not tried further."""
        if screen:
            found = self.tried(unit, table.SCREEN)
            if not table.moves(found):
                return table.Choice(found), True
        found = self.tried(unit, EVERY)
        return table.Choice(found), not table.moves(found)


def manifest_units() -> dict[str, dict]:
    from gruntz.manifest import by_unit
    return by_unit()


def tellable(units: dict[str, dict]) -> set[str]:
    from gruntz.names_in_front.trial import told_cplusplus
    return {unit for unit, spec in units.items() if told_cplusplus(spec["source"])}


def report_scores() -> dict[tuple[str, str], float]:
    from gruntz.verify import scores
    return scores.functions(scores.load())


def open_units() -> list[str]:
    """The units with a function below 100 by the last build's report."""
    return sorted({unit for (unit, _name), pct in report_scores().items() if pct < table.EXACT})


def asked_units(given: list[str]) -> list[str]:
    from gruntz.graph.verbs import resolve_units
    asked = resolve_units(given)
    if strangers := [unit for unit in asked if unit not in tellable(manifest_units())]:
        raise SystemExit(f"{TAG} not C++ sources, so not compiled by c1xx.dll: "
                         f"{' '.join(strangers)}")
    return asked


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
    if not numbers:
        raise ValueError(f"{text!r} holds no count")
    return sorted(numbers)


def said(choice: table.Choice, still: bool) -> str:
    """One line for one unit."""
    if choice.names is not None:
        line = (f"{choice.names} names more, of {table.spelled(choice.fits)}: "
                f"{len(choice.turns)} exact by it: {' '.join(choice.turns)}")
        if choice.apart:
            line += f"; want another count: {' '.join(choice.apart)}"
        if choice.lowers:
            line += f"; below 100 and lower than with 0: {' '.join(choice.lowers)}"
        return line
    if choice.blocked:
        more, lost = next(iter(choice.blocked.items()))
        return (f"no row: {' '.join(choice.apart)} would be exact with {more} and others, "
                f"but each such count costs functions that are exact now, {more} costs {' '.join(lost)}")
    return ("no function changes with the count" if still
            else "functions change with the count, none turns exact")


def write(given: list[str], from_file: str | None, jobs: int) -> int:
    from gruntz.graph import verbs
    units = manifest_units()
    before = table.read(names_in_front.TABLE)
    gone = sorted(before.keys() - units.keys())
    named = asked_units([*given, *(listed(from_file) if from_file else [])])
    asked = named or sorted((set(open_units()) | before.keys()) & tellable(units))
    kept = [row for unit, row in before.items()
            if named and unit not in asked and unit not in gone]
    # Units named on the command line get every count. The tree, and a list
    # in a file, go through the screen first.
    screen = not given
    print(f"{TAG} {len(asked)} unit(s), {'47 counts first, then ' if screen else ''}"
          f"{table.PERIOD} counts each, {jobs} at a time", flush=True)
    made = []
    with Search(jobs) as search:
        for number, unit in enumerate(asked, 1):
            choice, still = search.choice(unit, screen and unit not in before)
            print(f"{TAG} {number}/{len(asked)} {unit}: {said(choice, still)}", flush=True)
            if choice.names is not None:
                made.append(table.row(unit, choice))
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
    lines = []
    with Search(jobs) as search:
        for unit, row in rows.items():
            if unit not in tellable(units):
                lines.append(f"{unit}: stale, there is no such C++ unit")
                continue
            more = int(row["names"])
            found = search.tried(unit, [0, more])
            plain, with_count = found[0], found[more]
            turns = sorted(table.exact(with_count) - table.exact(plain))
            if not turns:
                lines.append(f"{unit}: not needed, no function is exact only with {more}")
            elif lost := sorted(table.exact(plain) - table.exact(with_count)):
                lines.append(f"{unit}: {more} does not fit any more, it costs {' '.join(lost)}")
            elif turns != row["turns"].split():
                lines.append(f"{unit}: {more} turns {' '.join(turns)}, the row says {row['turns']}")
    for line in lines:
        print(f"{TAG} {line}")
    print(f"{TAG} {len(rows)} unit(s) are told a count"
          + ("; `gruntz names-in-front --write` makes the table again" if lines
             else ", all of them right and needed" if rows else ""))
    return int(bool(lines))


def show(given: list[str], jobs: int) -> int:
    """Per function: the counts with which it is exact."""
    with Search(jobs) as search:
        for unit in asked_units(given):
            found = search.tried(unit, EVERY)
            choice = table.Choice(found)
            print(f"{unit}: told {names_in_front.told(unit)} now. {said(choice, not table.moves(found))}")
            for name in sorted(found[0]):
                scores = [found[more].get(name, -1.0) for more in EVERY]
                if len({round(score, 6) for score in scores}) == 1:
                    continue
                fits = [more for more in EVERY if scores[more] >= table.EXACT]
                if fits:
                    print(f"    exact with {table.spelled(fits)}: {name}")
                else:
                    print(f"    never exact, {min(scores):.2f} to {max(scores):.2f} "
                          f"({scores[0]:.2f} with 0): {name}")
    return 0


def show_counts(given: list[str], counts: list[int], jobs: int) -> int:
    """Per function: its score with each of the chosen counts, 0 beside them."""
    counts = sorted({0, *counts})
    with Search(jobs) as search:
        for unit in asked_units(given):
            found = search.tried(unit, counts)
            rows = {name: [found[more].get(name, -1.0) for more in counts]
                    for name in sorted(found[0])}
            moved = {name: scores for name, scores in rows.items()
                     if max(scores) - min(scores) > table.EPS}
            print(f"{unit}: told {names_in_front.told(unit)} now; with each count "
                  + ", ".join(f"{more}: {len(table.exact(found[more]))} exact" for more in counts))
            if not moved:
                print("    no function changes between these counts")
                continue
            print("    " + " ".join(f"{more:>7}" for more in counts) + "  function")
            for name, scores in sorted(moved.items(), key=lambda item: (min(item[1]), item[0])):
                print("    " + " ".join(f"{score:7.2f}" for score in scores) + f"  {name}")
    return 0


#: The lists round a score to four places.
ROUNDED = 0.00006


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


def state_drops(given: list[str], jobs: int) -> int:
    """For each function of the two lists: the counts that bring it back to
    the score it lost. Writes nothing."""
    (rows, strangers), units = dropped(given), tellable(manifest_units())
    back = already = total = 0
    with Search(jobs) as search:
        for number, (unit, lost) in enumerate(sorted(rows.items()), 1):
            total += len(lost)
            if unit not in units:
                print(f"{TAG} {number}/{len(rows)} {unit}: not a C++ unit, {len(lost)} row(s) left")
                continue
            found = search.tried(unit, EVERY)
            regained = {name: [more for more in EVERY
                               if found[more].get(name, -1.0) >= score - ROUNDED]
                        for name, score in lost.items()}
            wanted = [fits for fits in regained.values() if fits and 0 not in fits]
            together = [more for more in EVERY if all(more in fits for fits in regained.values())]
            print(f"{TAG} {number}/{len(rows)} {unit}: {len(wanted)} of {len(lost)} back with a count"
                  + (f", all rows of the unit with {table.spelled(together)}" if wanted else ""),
                  flush=True)
            for name, score in sorted(lost.items()):
                scores = [found[more].get(name, -1.0) for more in EVERY]
                if 0 in regained[name]:
                    print(f"    back without a count, {scores[0]:.2f}: {name}")
                    already += 1
                elif regained[name]:
                    print(f"    {score:.2f} again with {table.spelled(regained[name])}: {name}")
                    back += 1
                else:
                    best = max(scores)
                    print(f"    not with any count: lost {score:.2f}, {scores[0]:.2f} with 0, at most "
                          f"{best:.2f} with {scores.index(best)}: {name}")
    for row in strangers:
        print(f"{TAG} no unit has this function today: {row}")
    print(f"{TAG} of {total} function(s) of {' and '.join(DROPS)}: {back} back with a count, "
          f"{already} back without one, {total - back - already} with none"
          + (f"; {len(strangers)} row(s) name a function that is gone" if strangers else ""))
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="gruntz names-in-front", description=names_in_front.__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="unit stems or source paths")
    parser.add_argument("--write", action="store_true",
                        help=f"write {names_in_front.TABLE_REL}, then build the units whose count changed")
    parser.add_argument("--units-from", metavar="FILE",
                        help="with --write: the units of this file, one a line or several")
    parser.add_argument("--state-drops", action="store_true",
                        help=f"which functions of {' and '.join(DROPS)} a count brings back to "
                             "their lost score (of the named units, or of all); writes nothing")
    parser.add_argument("--counts", metavar="A,B,C",
                        help="with units: try only these counts (and 0), `24-40` is a range; "
                             "prints each moving function's score with every one")
    parser.add_argument("-j", "--jobs", type=int, default=JOBS, help=f"compiles at a time (default {JOBS})")
    args = parser.parse_args(sys.argv[1:] if argv is None else argv)
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.write and args.state_drops:
        parser.error("--state-drops writes nothing; it does not go with --write")
    if args.units_from and not args.write:
        parser.error("--units-from goes with --write")
    counts = None
    if args.counts is not None:
        if not args.unit or args.write or args.state_drops:
            parser.error("--counts goes with units, and with neither --write nor --state-drops")
        try:
            counts = chosen(args.counts)
        except ValueError as e:
            parser.error(f"--counts: {e}")
    try:
        if counts is not None:
            return show_counts(args.unit, counts, args.jobs)
        if args.write:
            return write(args.unit, args.units_from, args.jobs)
        if args.state_drops:
            return state_drops(args.unit, args.jobs)
        return show(args.unit, args.jobs) if args.unit else check(args.jobs)
    except KeyboardInterrupt:
        print(f"{TAG} stopped. The trials made so far are kept; the same command goes on from them",
              file=sys.stderr)
        return 130
