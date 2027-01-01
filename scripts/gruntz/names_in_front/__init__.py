"""gruntz names-in-front - how many names more the compiler counts in front
of a unit, so that its functions are retail's.

    gruntz names-in-front                  is each row right, and needed? rc 1 if not
    gruntz names-in-front --write          the table made again: the units with a
                                           function below 100 and those with a row
    gruntz names-in-front --write UNIT...  only the rows of these units
    gruntz names-in-front --write --units-from FILE
                                           only the rows of the units in FILE
    gruntz names-in-front UNIT...          which counts make each function exact
    gruntz names-in-front UNIT... --counts 0,24-40
                                           only these counts: each moving
                                           function's score with every one
    gruntz names-in-front --state-drops [UNIT...]
                                           which functions of docs/todos/state-drops.tsv
                                           and syntactic-recovery.tsv a count brings
                                           back to their lost score

A search prints one line for each unit as it is done and keeps its trials in
build/told/trial/, so one that is stopped goes on where it was. The compiler
images made for the counts are deleted at its end.

    the unit's source, told 0 .. 511 names more --cl--> build/told/trial/
        --> each function's score with each count
        --> config/exact/names-in-front.tsv: the middle of the longest run of
            counts that turn functions exact and cost none

The C++ front end numbers every declared name; the back end files a name by
the low bits of that number, and in a few functions the order of two loads,
of two equal register candidates or of two operands follows from it. So an
unchanged function changes with the count of names declared in front of it,
and most of that comes again 512 names later (docs/vc5/names-in-front.md). The original's headers had
some count; most names of ours are ours, so no source can say it. The table
says it: a unit with a row is compiled by a copy of c1xx.dll that starts
counting that much later (gruntz.names_in_front.compiler). Nothing is
declared and no line moves. docs/tooling/names-in-front.md is the contract.
"""

from __future__ import annotations

from pathlib import Path

from gruntz.core.paths import CONFIG, REPO

#: The table, repo-relative for messages and the ninja manifest.
TABLE_REL = "config/exact/names-in-front.tsv"
TABLE = CONFIG / "exact" / "names-in-front.tsv"


def told(unit: str) -> int:
    """So many names more the build tells the compiler for `unit`; 0 without a row."""
    from gruntz.names_in_front import table
    return table.names(TABLE).get(unit, 0)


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
    """The cl flags that compile `unit` as the build does: the told copy of
    the front end for a unit with a row, nothing otherwise."""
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
    for unit, row in sorted(table.read(TABLE).items()):
        if units is not None and unit not in units:
            continue
        held, lost = table.by_table(row, {name: pct for (owner, name), pct in scores.items()
                                          if owner == unit})
        said[unit] = [f"told {row['names']} names in front ({TABLE_REL}): "
                      f"{len(held)} function(s) exact only by the table"
                      + (": " + " ".join(held) if held else "")]
        if lost:
            said[unit].append(f"no longer exact with {row['names']}: {' '.join(lost)}; "
                              f"run `gruntz names-in-front --write {unit}`")
    return said


def summary(scores: dict[tuple[str, str], float]) -> list[str]:
    """The end of a full build: one line for the whole table, one per row
    that no longer holds."""
    said = lines(None, scores)
    if not said:
        return []
    from gruntz.names_in_front import table
    rows = table.read(TABLE)
    held = sum(len(table.by_table(rows[unit], {name: pct for (owner, name), pct in scores.items()
                                               if owner == unit})[0]) for unit in said)
    out = [f"[names-in-front] {len(said)} unit(s) are told a count; {held} function(s) "
           f"are exact only by {TABLE_REL}"]
    out += [f"[names-in-front] {unit}: {line}" for unit, unit_lines in said.items()
            for line in unit_lines[1:]]
    return out
