"""gruntz.names_in_front.table - the table and the choice of a count. Pure.

    unit      names  fits       turns
    bitarray  207    80 to 335  ?realloc@zBitSet@@AAEHI@Z

`names` is what the compiler is told for the unit, `fits` every count tried
that turns the same functions, `turns` the functions that are exact with the
count and not without it.
"""

from __future__ import annotations

from pathlib import Path

from gruntz.core import tsv

#: The counts tried are 0 to PERIOD - 1. Every function seen to turn exact
#: does so in runs of 256 counts that come again 512 later, and whole objects
#: repeat at 512 (docs/vc5/names-in-front.md); a few unfinished functions
#: keep changing with larger counts, so "period" is the rule, not a law.
PERIOD = 512
#: When the whole tree is asked, a unit is first tried with these counts:
#: every one below 16 and every 16th. A unit in which no function scores
#: differently among them is not tried further.
SCREEN = sorted({*range(16), *range(0, PERIOD, 16)})
COLUMNS = ["unit", "names", "fits", "turns"]
BANNER = [
    "# GENERATED: `gruntz names-in-front --write` makes it again.",
    "# What the compiler is told: it counts `names` names more in front of the",
    "# unit. docs/tooling/names-in-front.md.",
    f"# fits: every count below {PERIOD} that turns the same functions.",
    "# turns: the functions that are exact with the count and not without it.",
]
#: Scores are objdiff percentages; two that differ by less are the same.
EPS = 1e-6
EXACT = 100.0

Scores = dict[str, float]               # function -> fuzzy percent
Found = dict[int, Scores]               # names more -> the unit's scores


def runs(numbers: list[int]) -> list[tuple[int, int]]:
    """(first, last) of each run of consecutive numbers, ascending."""
    found: list[tuple[int, int]] = []
    for number in sorted(set(numbers)):
        if found and found[-1][1] == number - 1:
            found[-1] = (found[-1][0], number)
        else:
            found.append((number, number))
    return found


def spelled(numbers: list[int]) -> str:
    """`3, 24 to 130`; `none` for no number."""
    return ", ".join(f"{first} to {last}" if last > first else str(first)
                     for first, last in runs(numbers)) or "none"


def parsed(text: str) -> list[int]:
    """The numbers `spelled` wrote."""
    numbers: list[int] = []
    if text.strip() in ("", "none"):
        return numbers
    for part in text.split(","):
        first, _, last = part.strip().partition(" to ")
        numbers += range(int(first), int(last or first) + 1)
    return numbers


def longest(numbers: list[int]) -> tuple[int, int]:
    """The longest run (the first of equally long ones)."""
    return max(runs(numbers), key=lambda run: (run[1] - run[0], -run[0]))


def middle(numbers: list[int], quiet: frozenset[int] = frozenset()) -> int:
    """The middle of the longest run: it still fits when a header gets a few
    names more or fewer. Where some counts of that run are `quiet`, the one
    of them nearest the middle."""
    first, last = longest(numbers)
    centre = (first + last) // 2
    inside = [number for number in range(first, last + 1) if number in quiet]
    return min(inside, key=lambda number: (abs(number - centre), number)) if inside else centre


def exact(scores: Scores) -> frozenset[str]:
    return frozenset(name for name, pct in scores.items() if pct >= EXACT)


def worse(now: Scores, before: Scores) -> list[str]:
    """The functions that score lower in `now` than in `before`, or are gone."""
    return sorted(name for name, pct in before.items()
                  if now.get(name, -1.0) < pct - EPS)


class Choice:
    """What one unit's trials say.

    A count FITS when every function that is exact with 0 is exact with it,
    at least one more is, and no count keeping all of those turns more.

    names     the count to tell, or None when no count fits
    fits      the counts that fit and turn the same functions as `names`
    turns     the functions exact with `names` and not with 0
    lowers    the functions below 100 that score lower with `names` than
              with 0: their code changes with the count too
    never     below 100 with every count: something else is wrong with them
    apart     exact with some count, but not with `names`: they want another
              count than the chosen functions, so names are missing or
              surplus between them in the source
    blocked   {count: functions}: counts that turn a function exact but
              cost one that is exact with 0, where no count fits
    """

    def __init__(self, found: Found):
        if 0 not in found:
            raise ValueError("the trials lack count 0, the plain source")
        plain = found[0]
        was = exact(plain)
        ever = frozenset().union(*(exact(scores) for scores in found.values()))
        self.never = sorted(set(plain) - ever)
        gain = {more: exact(scores) - was for more, scores in found.items()
                if exact(scores) - was}
        good = {more: turned for more, turned in gain.items()
                if was <= exact(found[more])}
        self.names: int | None = None
        self.fits: list[int] = []
        self.turns: list[str] = []
        self.lowers: list[str] = []
        self.blocked: dict[int, list[str]] = {}
        if good:
            most = max(len(turned) for turned in good.values())
            # Counts that turn equally many functions can turn other ones; a
            # run is of counts that turn exactly the same set.
            sets: dict[frozenset[str], list[int]] = {}
            for more, turned in good.items():
                if len(turned) == most:
                    sets.setdefault(turned, []).append(more)
            turned, self.fits = max(
                sets.items(), key=lambda item: (longest(item[1])[1] - longest(item[1])[0],
                                                len(item[1]), sorted(item[0])))
            self.fits.sort()
            quiet = frozenset(more for more in self.fits if not worse(found[more], plain))
            self.names = middle(self.fits, quiet)
            self.turns = sorted(turned)
            self.lowers = worse(found[self.names], plain)
        elif gain:
            self.blocked = {more: sorted(was - exact(found[more])) for more in sorted(gain)}
        self.apart = sorted(ever - was - set(self.turns))


def moves(found: Found) -> bool:
    """Does any function score differently with one of the counts tried?"""
    first = next(iter(found.values()))
    return any(scores != first for scores in found.values())


def read(path: Path) -> dict[str, dict[str, str]]:
    """unit -> its row. No table is no rows."""
    if not Path(path).is_file():
        return {}
    _banner, header, rows = tsv.read(path)
    if header != COLUMNS:
        raise ValueError(f"{path}: the columns are {header}, not {COLUMNS}")
    table: dict[str, dict[str, str]] = {}
    for row in rows:
        more = int(row["names"])
        if not 0 < more < PERIOD:
            raise ValueError(f"{path}: {row['unit']} is told {more} names; "
                             f"a count is 1 to {PERIOD - 1}")
        if row["unit"] in table:
            raise ValueError(f"{path}: {row['unit']} has two rows")
        table[row["unit"]] = row
    return table


def names(path: Path) -> dict[str, int]:
    """unit -> so many names more."""
    return {unit: int(row["names"]) for unit, row in read(path).items()}


def write(path: Path, rows: list[dict[str, str]]) -> bool:
    """The table, sorted by unit. Without rows it keeps its banner and header:
    the file is an input of the build graph and stays. True if it changed."""
    return tsv.write(Path(path), BANNER, COLUMNS, sorted(rows, key=lambda row: row["unit"]))


def row(unit: str, choice: Choice) -> dict[str, str]:
    return {"unit": unit, "names": str(choice.names), "fits": spelled(choice.fits),
            "turns": " ".join(choice.turns)}


def by_table(row: dict[str, str], scores: Scores) -> tuple[list[str], list[str]]:
    """A row's `turns` split by the unit's scores now: (exact, so only by the
    table; no longer exact, so the row wants writing again)."""
    turns = row["turns"].split()
    held = [name for name in turns if scores.get(name, 0.0) >= EXACT]
    return held, [name for name in turns if name not in held]
