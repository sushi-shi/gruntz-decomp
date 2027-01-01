"""gruntz.verify.moved - unedited functions whose score moved since the bank.

    gruntz verify status --since-bank

A function compiles differently although its own text is the one that was
banked: something in front of it in the unit moved the compiler's state, or a
change that the source fingerprint does not tell from a rename is an edit after
all. The list says by how much, and which inputs of the unit changed since the
commit that wrote the ledger (uncommitted changes included): the files only few
units read come first, as the likelier cause.
"""

from __future__ import annotations

import subprocess
from collections import Counter, defaultdict
from typing import NamedTuple

from gruntz.core.paths import REPO
from gruntz.verify import baseline
from gruntz.verify.baseline import EPS
from gruntz.verify.fingerprints import EDITED, UNKNOWN, compare

#: Inputs of a unit's object beside its source and headers.
SETTINGS = ("config/units.toml", "config/exact/names-in-front.tsv")
#: So many changed files are named for one unit.
SHOWN = 4


class Moved(NamedTuple):
    unit: str
    name: str
    rva: int | None
    banked: float
    now: float
    best: float
    was: str                               # "unit name" before a move, else ""
    unknown: bool                          # no text to compare: may be edited


def moved(cur: dict, base: dict, fp, rvas: dict) -> tuple[list[Moved], int]:
    """(unedited functions whose score differs from the banked one, how many
    edited ones differ). Functions are joined by address, as the bank does."""
    from gruntz.verify.classify import index_by_rva, rebound
    by_rva = index_by_rva(base)
    found, edited = [], 0
    for key, pct in cur.items():
        rva = rvas.get(key)
        old = key if key in base else by_rva.get(rva)
        row = base.get(old)
        if row is None or rebound(row.get("addr"), rva) or abs(pct - row["cur"]) <= EPS:
            continue
        verdict = compare(row["fp"], fp(*key))
        if verdict == EDITED:
            edited += 1
            continue
        found.append(Moved(*key, rva, row["cur"], pct, row["best"],
                           "" if old == key else " ".join(old), verdict == UNKNOWN))
    return sorted(found, key=lambda m: (m.unit, m.now - m.banked, m.name)), edited


def changed_files(revision: str) -> set[str]:
    """Files of the build that differ from `revision`, new ones included."""
    def git(*argv: str) -> set[str]:
        out = subprocess.run(["git", *argv], cwd=REPO, capture_output=True,
                             text=True, check=True).stdout
        return set(filter(None, out.split("\0")))
    paths = ("src", "include", "vendor", *SETTINGS)
    return git("diff", "--name-only", "--no-renames", "-z", revision, "--", *paths) \
        | git("ls-files", "--others", "--exclude-standard", "-z", "--", *paths)


def causes(units: set[str], sources: dict[str, str], changed: set[str],
           headers) -> dict[str, list[str]]:
    """{unit: its changed inputs, the ones the fewest units read first}.
    `headers(source)` gives a source's include closure."""
    inputs = {unit: {source, *headers(source)} & changed
              for unit, source in sources.items() if source}
    readers = Counter(path for files in inputs.values() for path in files)
    return {unit: sorted(inputs.get(unit, ()),
                         key=lambda path: (path != sources[unit], readers[path], path))
            + sorted(changed & set(SETTINGS)) for unit in units}


def lines(found: list[Moved], edited: int, why: dict[str, list[str]],
          revision: str) -> list[str]:
    out = [f"{len(found)} unedited function(s) score differently than at the bank "
           f"({revision[:9]}); {edited} edited one(s) do, too"]
    by_unit = defaultdict(list)
    for one in found:
        by_unit[one.unit].append(one)
    for unit, rows in by_unit.items():
        files = why.get(unit, [])
        shown = ", ".join(files[:SHOWN]) + (f" and {len(files) - SHOWN} more"
                                            if len(files) > SHOWN else "")
        out.append(f"\n{unit}: changed since: "
                   + (shown or "none of its inputs (is the report of this tree? "
                               "`gruntz build`)"))
        out.append(f"    {'bank':>7} {'now':>7} {'max':>7}  {'rva':<8}  function")
        for m in rows:
            rva = f"0x{m.rva:06x}" if m.rva is not None else " " * 8
            out.append(f"    {m.banked:7.2f} {m.now:7.2f} {m.best:7.2f}  {rva}  {m.name}"
                       + (f"  (was {m.was})" if m.was else "")
                       + ("  (no text of its own to compare)" if m.unknown else ""))
    return out


def report(cur: dict, base: dict, fp, rvas: dict) -> int:
    from gruntz.graph.scan import Scanner
    from gruntz.verify.fingerprints import unit_sources
    revision = subprocess.run(
        ["git", "log", "-1", "--format=%H", "--",
         str(baseline.BASELINE.relative_to(REPO))],
        cwd=REPO, capture_output=True, text=True, check=True).stdout.strip()
    found, edited = moved(cur, base, fp, rvas)
    why = causes({m.unit for m in found}, unit_sources(), changed_files(revision),
                 Scanner().headers)
    print("\n".join(lines(found, edited, why, revision)))
    return 0
