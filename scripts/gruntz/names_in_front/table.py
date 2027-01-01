"""gruntz.names_in_front.table - the table and the choice of the counts. Pure.

    rva       unit     names  names_fit       made  made_fit  headers        together  without  function
    0x162c50  plane    33488  33480 to 33495  -     -         -              -         99.9286  ?Activate...
    0x096800  minimap  -      -               -     -         47984=?g_x...  -         97.7811  ?SetTile...
    0x143cf0  fileima  35012  35010 to 35044  -     -         -              0x143cf0  99.9312  ?Load...
    0x143f20  fileima  -      -               -     -         -              0x143cf0  99.1204  ?Save...

One row tells the compiler one function's counts: `names`, the key it gives the
function's first own name, `made`, the first key the back end gives a name it
makes for the function, and in `headers` the keys of names declared in front,
where the function looks at them (gruntz.names_in_front.compiler). `-` leaves a
count as it is. All are whole numbers and no differences, so a row goes on
fitting when names come or go outside the function.

One number can do for all counts of a function, and for several functions of a
unit: where so many names more in front of everything make them exact. The first
of them has it as its `names`, and all say in `together` the address of that one.
"""

from __future__ import annotations

from pathlib import Path
from typing import NamedTuple

from gruntz.core import tsv
from gruntz.names_in_front.compiler import TEMPORARY, Count

#: So many counts in a row show what the nine low bits of the keys do
#: (docs/vc5/names-in-front.md).
PERIOD = 512
#: So many windows of them have every value of the sixteen bits of a hash.
WINDOWS = 128
COLUMNS = ["rva", "unit", "names", "names_fit", "made", "made_fit", "headers", "together",
           "without", "function"]
BANNER = [
    "# GENERATED: `gruntz names-in-front --write` makes it again.",
    "# What the compiler is told for one function, so that its code is retail's:",
    "# names  so many names are counted in front of the function",
    "# made   so many when the back end begins it, its own names included",
    "# *_fit  the run of counts around it that do the same; - leaves the count as it is",
    "# headers  the keys of names declared in front that the function looks at",
    "# together  the address of the function whose `names` tells everything for this one:",
    "# all names of both, own, made and in front, count by as much more as it is above ours",
    "# without  the function's score without the row. docs/tooling/names-in-front.md",
]
#: Scores are objdiff percentages; two that differ by less are the same.
EPS = 1e-6
EXACT = 100.0

Scores = dict[str, float]               # function -> fuzzy percent
Run = tuple[int, int]                   # first and last of consecutive numbers
Counts = dict[str, Count]               # function -> what it is told


class Row(NamedTuple):
    rva: int
    unit: str
    function: str
    count: Count
    names_fit: Run | None
    made_fit: Run | None
    without: float
    leader: int = 0             # the row whose number moves all names of this one: it or another


def runs(numbers) -> list[Run]:
    """(first, last) of each run of consecutive numbers, ascending."""
    found: list[Run] = []
    for number in sorted(set(numbers)):
        if found and found[-1][1] == number - 1:
            found[-1] = (found[-1][0], number)
        else:
            found.append((number, number))
    return found


def spelled(numbers) -> str:
    """`3, 24 to 130`; `none` for no number."""
    return ", ".join(spelled_run(run) for run in runs(numbers)) or "none"


def spelled_run(run: Run | None) -> str:
    if run is None:
        return "-"
    return f"{run[0]} to {run[1]}" if run[1] > run[0] else str(run[0])


def parsed_run(text: str) -> Run | None:
    if text == "-":
        return None
    first, _, last = text.partition(" to ")
    return int(first), int(last or first)


def longest(numbers) -> Run:
    """The longest run (the first of equally long ones)."""
    return max(runs(numbers), key=lambda run: (run[1] - run[0], -run[0]))


def around(number: int, numbers) -> Run:
    """The run of `numbers` that holds `number`."""
    return next(run for run in runs(numbers) if run[0] <= number <= run[1])


def middle(run: Run) -> int:
    return (run[0] + run[1]) // 2


def exact(scores: Scores) -> frozenset[str]:
    return frozenset(name for name, pct in scores.items() if pct >= EXACT)


def read(path: Path) -> list[Row]:
    """The rows. No table is no rows."""
    if not Path(path).is_file():
        return []
    _banner, header, rows = tsv.read(path)
    if header != COLUMNS:
        raise ValueError(f"{path}: the columns are {header}, not {COLUMNS}")
    table, seen = [], set()
    for row in rows:
        names, made = (0 if row[kind] == "-" else int(row[kind]) for kind in ("names", "made"))
        leader = 0 if row["together"] == "-" else tsv.rint(row["together"])
        count = Count(names, made, parsed_keys(row["headers"]))
        if not (any(count) or leader) or not all(0 <= number < TEMPORARY for number in (names, made)):
            raise ValueError(f"{path}: the row of {row['function']} tells nothing")
        key = row["unit"], row["function"]
        if key in seen:
            raise ValueError(f"{path}: {row['function']} of {row['unit']} has two rows")
        seen.add(key)
        table.append(Row(tsv.rint(row["rva"]), *key, count, parsed_run(row["names_fit"]),
                         parsed_run(row["made_fit"]), float(row["without"]), leader))
    return table


def write(path: Path, rows: list[Row]) -> bool:
    """The table by unit and address. Without rows it keeps its banner and
    header: the file is an input of the build graph. True if it changed."""
    return tsv.write(Path(path), BANNER, COLUMNS, [
        {"rva": f"{row.rva:#08x}", "unit": row.unit, "function": row.function,
         "names": str(row.count.names or "-"), "made": str(row.count.made or "-"),
         "names_fit": spelled_run(row.names_fit), "made_fit": spelled_run(row.made_fit),
         "headers": spelled_keys(row.count.headers),
         "together": f"{row.leader:#08x}" if row.leader else "-",
         "without": f"{row.without:.4f}"}
        for row in sorted(rows, key=lambda row: (row.unit, row.rva, row.function))])


def counts(rows: list[Row]) -> dict[str, Counts]:
    """unit -> function -> what it is told."""
    found: dict[str, Counts] = {}
    for row in rows:
        # Without its leader in the unit a row tells nothing, and the check says so.
        leaders = sorted(other.rva for other in rows
                         if other.unit == row.unit and other.leader == other.rva)
        group = leaders.index(row.leader) + 1 if row.leader in leaders else 0
        found.setdefault(row.unit, {})[row.function] = row.count._replace(group=group)
    return found


def numbers(rows: list[Row]) -> int:
    """How many numbers the table tells."""
    return sum(bool(row.count.names) + bool(row.count.made) + len(row.count.headers)
               for row in rows)


def spelled_keys(headers: tuple[tuple[str, int], ...]) -> str:
    return " ".join(f"{key}={name}" for name, key in headers) or "-"


def parsed_keys(text: str) -> tuple[tuple[str, int], ...]:
    return tuple((name, int(key)) for key, _, name in (
        part.partition("=") for part in text.split() if part != "-"))


def told(told_counts: Counts) -> str:
    """A unit's counts as one word of a command line: `33488:0=?f@@YAXXZ,...`,
    with `;47984=?g_x@@3HA` behind a function for each told key. A group has its
    number in the place of `made`: `33488:+1=?f@@YAXXZ,0:+1=?g@@YAXXZ`. No
    decorated name holds a comma, a semicolon or an equals sign."""
    return ",".join(";".join([f"{count.names}:"
                              + (f"+{count.group}" if count.group else str(count.made)) + f"={name}",
                              *(f"{key}={front}" for front, key in count.headers)])
                    for name, count in sorted(told_counts.items()))


def parsed(text: str) -> Counts:
    """The counts `told` wrote."""
    found = {}
    for part in filter(None, text.split(",")):
        own, *keys = part.split(";")
        numbers, _, name = own.partition("=")
        names, _, made = numbers.partition(":")
        grouped, made = made.startswith("+"), made.removeprefix("+")
        if not name or not names.isdigit() or not made.isdigit() \
                or not all(key.partition("=")[0].isdigit() and key.partition("=")[2] for key in keys):
            raise ValueError(f"{part!r} is not NAMES:MADE=FUNCTION;KEY=NAME...")
        found[name] = Count(int(names), 0, group=int(made)) if grouped else \
            Count(int(names), int(made), parsed_keys(" ".join(keys)))
    return found


def renewed(rows: list[Row], present: dict[int, tuple[str, str]]) -> list[Row]:
    """The rows under the unit and the name that hold each address today
    (`present`), so that a renamed or moved function keeps its counts."""
    return [row._replace(**dict(zip(("unit", "function"), present.get(row.rva, row[1:3]))))
            for row in rows]
