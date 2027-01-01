"""gruntz names-in-front - what the compiler is told for a function, so that
its code is retail's.

    gruntz names-in-front                  is each row right, and needed? rc 1 if not
    gruntz names-in-front --write          the table made again: every unit with a
                                           function below 100 or with a row
    gruntz names-in-front --write UNIT...  only the rows of these units
    gruntz names-in-front --write --units-from FILE
                                           only the rows of the units in FILE
    gruntz names-in-front UNIT...          what the counts do to each function below 100
    gruntz names-in-front UNIT... --counts 0,24-40
                                           its score with so many names more
    gruntz names-in-front --state-drops [UNIT...]
                                           which functions of docs/todos/state-drops.tsv
                                           and syntactic-recovery.tsv come back to
                                           their lost score
    gruntz names-in-front --findings       docs/todos/names-in-front-findings.md made
                                           again from the searches
    gruntz names-in-front --prove UNIT...  the told compiler against the plain one
                                           with real names in front of a function

    the unit's source --c1xx.dll--> its streams, once
        --told c2.exe, each function with other counts--> objects
        --> each function's score with each count
        --> config/exact/names-in-front.tsv: for a function that some count makes
            exact, the middle of the longest run of such counts

The compiler numbers every declared name, and in some functions the order of
two operands, of two loads or of two equal register candidates follows from
the numbers. So an unchanged function changes with the count of names declared
in front of it, and with the count of names the back end has made before it
(docs/vc5/names-in-front.md). The original's headers had some count; most names
of ours are ours, so no source can say it. The table says it for each function:
its unit is compiled by a copy of c2.exe that reads the numbers of this one
function as if its counts were the told ones (gruntz.names_in_front.compiler).
Nothing is declared, no line moves, and every other function is compiled as the
plain compiler compiles it. docs/tooling/names-in-front.md is the contract.
"""

from __future__ import annotations

from pathlib import Path

from gruntz.core.paths import CONFIG, REPO

#: The table, repo-relative for messages and the ninja manifest.
TABLE_REL = "config/exact/names-in-front.tsv"
TABLE = CONFIG / "exact" / "names-in-front.tsv"


def told(unit: str) -> dict:
    """{function: its counts} that the build tells the compiler for `unit`."""
    from gruntz.names_in_front import table
    return table.counts(table.read(TABLE)).get(unit, {})


def unit_of(source: Path | str) -> str | None:
    """The manifest unit a source file is, or None for any other file."""
    from gruntz.manifest import units
    path = Path(source)
    if path.is_absolute():
        try:
            path = path.resolve().relative_to(REPO)
        except ValueError:
            return None
    return next((u["unit"] for u in units() if Path(u["source"]) == path), None)


def cl_flags(unit: str | None) -> list[str]:
    """The cl flags that compile `unit` as the build does: the told copy of the
    back end for a unit with a row, nothing otherwise."""
    if unit is None:
        return []
    from gruntz.names_in_front import compiler
    return compiler.flag(told(unit))


def main(argv: list[str] | None = None) -> int:
    from gruntz.names_in_front.verb import main as verb
    return verb(argv)


def lines(units: list[str] | None, scores: dict[tuple[str, str], float]) -> dict[str, list[str]]:
    """What `gruntz match` and `gruntz build` say about the table: unit ->
    lines, for the units with a row (all of them for `units` None). `scores`
    is the report's {(unit, function): percent}."""
    from gruntz.names_in_front import table
    said: dict[str, list[str]] = {}
    rows = [row for row in table.read(TABLE) if units is None or row.unit in units]
    for unit in sorted({row.unit for row in rows}):
        names = [row.function for row in rows if row.unit == unit]
        held = [name for name in names if scores.get((unit, name), 0.0) >= table.EXACT]
        lost = [name for name in names if name not in held]
        said[unit] = [f"{len(held)} function(s) exact only by {TABLE_REL}"
                      + (": " + " ".join(held) if held else "")]
        if lost:
            said[unit].append(f"has a row and is not exact: {' '.join(lost)}; "
                              f"run `gruntz names-in-front --write {unit}`")
    return said


def told_exact(scores: dict[tuple[str, str], float]) -> tuple[int, int]:
    """(functions that are exact only by the table, the numbers it tells for it)."""
    from gruntz.names_in_front import table
    rows = table.read(TABLE)
    return (sum(scores.get((row.unit, row.function), 0.0) >= table.EXACT for row in rows),
            table.numbers(rows))


def summary(scores: dict[tuple[str, str], float]) -> list[str]:
    """The end of a full build: one line for the whole table, one per unit
    with a row that no longer holds."""
    said = lines(None, scores)
    if not said:
        return []
    held, numbers = told_exact(scores)
    out = [f"[names-in-front] {held} function(s) of {len(said)} unit(s) are exact only by "
           f"the {numbers} number(s) of {TABLE_REL}"]
    out += [f"[names-in-front] {unit}: {line}" for unit, unit_lines in said.items()
            for line in unit_lines[1:]]
    return out
