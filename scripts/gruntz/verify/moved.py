"""gruntz.verify.moved - functions whose score moved since the bank.

    gruntz verify status --since-bank      the unedited ones
    gruntz verify status --moved           every one; `gruntz build --moved`
                                           builds first
    gruntz verify status --since REV       every one, against the build of REV

A function compiles differently although its own text is the one that was
banked: something in front of it in the unit moved the compiler's state, or a
change that the source fingerprint does not tell from a rename is an edit after
all. The list says by how much, and which inputs of the unit changed since the
commit that wrote the ledger (uncommitted changes included): the files only few
units read come first, as the likelier cause.

`--moved` is for an edit of a header many units include: it lists the units
whose own source changed apart from those that only saw a header change.

The build of another commit is known when some worktree ran `gruntz build` on
it with nothing uncommitted: the scores are then in the store every worktree
shares, under the git objects of what decides them (INPUTS).
"""

from __future__ import annotations

import json
import subprocess
from collections import Counter, defaultdict
from typing import NamedTuple

from gruntz.core.paths import REPO
from gruntz.core.score import percent
from gruntz.verify import baseline
from gruntz.verify.baseline import EPS
from gruntz.verify.fingerprints import EDITED, UNKNOWN, compare

#: Inputs of a unit's object beside its source and headers.
SETTINGS = ("config/units.toml", "config/exact/names-in-front.tsv")
#: What decides the scores of a build, as far as it is the project's own text.
INPUTS = ("src", "include", "vendor", "config/retail", *SETTINGS)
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
    edited: bool = False


def differences(cur: dict, base: dict, fp, rvas: dict) -> list[Moved]:
    """Every function whose score is not that of its row in `base`, joined by
    address as the bank does. Without `fp` nobody says what was edited."""
    from gruntz.verify.classify import index_by_rva, rebound
    by_rva = index_by_rva(base)
    found = []
    for key, pct in cur.items():
        rva = rvas.get(key)
        old = key if key in base else by_rva.get(rva)
        row = base.get(old)
        if row is None or rebound(row.get("addr"), rva) or abs(pct - row["cur"]) <= EPS:
            continue
        verdict = compare(row["fp"], fp(*key)) if fp else None
        found.append(Moved(*key, rva, row["cur"], pct, row["best"],
                           "" if old == key else " ".join(old), verdict == UNKNOWN,
                           verdict == EDITED))
    return sorted(found, key=lambda m: (m.unit, m.now - m.banked, m.name))


def moved(cur: dict, base: dict, fp, rvas: dict) -> tuple[list[Moved], int]:
    """(unedited functions whose score differs from the banked one, how many
    edited ones differ)."""
    found = differences(cur, base, fp, rvas)
    return [m for m in found if not m.edited], sum(m.edited for m in found)


def _git(*argv: str) -> str:
    return subprocess.run(["git", *argv], cwd=REPO, capture_output=True, text=True,
                          check=True).stdout


def report_key(revision: str) -> str:
    """The store's name for the scores of a commit."""
    from gruntz.core import store
    listed = _git("ls-tree", revision, "--", *INPUTS)
    return store.key("scores", 1, listed)


def keep() -> bool:
    """Keep the scores of the build just made, when the tree is a commit."""
    from gruntz.core import store
    from gruntz.verify import scores
    from gruntz.verify.classify import scored_rvas
    try:
        if _git("status", "--porcelain", "--untracked-files=all", "--", *INPUTS).strip():
            return False
        key = report_key("HEAD")
    except (OSError, subprocess.CalledProcessError):
        return False                       # no repository: nothing to name it by
    if store.get("scores", key) is not None:
        return True
    cur = scores.functions(scores.load())
    rvas = scored_rvas(cur)
    rows = [[*name, pct, rvas.get(name)] for name, pct in sorted(cur.items())]
    return store.put("scores", key, json.dumps(rows, separators=(",", ":")).encode())


def kept(revision: str) -> dict | None:
    """{(unit, function): a row like the bank's} of a commit's build, or None
    when no worktree has kept one."""
    from gruntz.core import store
    body = store.get("scores", report_key(revision))
    if body is None:
        return None
    return {(unit, name): {"cur": pct, "best": pct, "addr": rva}
            for unit, name, pct, rva in json.loads(body)}


def changed_files(revision: str) -> set[str]:
    """Files of the build that differ from `revision`, new ones included."""
    def git(*argv: str) -> set[str]:
        return set(filter(None, _git(*argv).split("\0")))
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
    return [f"{len(found)} unedited function(s) score differently than at the bank "
            f"({revision[:9]}); {edited} edited one(s) do, too",
            *unit_lines(found, why)]


def moved_lines(found: list[Moved], why: dict[str, list[str]], sources: dict[str, str],
                since: str) -> list[str]:
    """Every moved function, the units with an edited source first, and the
    totals in the last line."""
    own = [m for m in found if sources.get(m.unit) in why.get(m.unit, ())]
    seen = [m for m in found if sources.get(m.unit) not in why.get(m.unit, ())]
    out = []
    for title, rows in (("in units whose own source changed", own),
                        ("in units that only saw a header or a setting change", seen)):
        if rows:
            out += [f"== {title}", *unit_lines(rows, why), ""]
    up = sum(m.now > m.banked for m in found)
    return [*out, f"{len(found)} function(s) moved since {since}: {up} up, "
            f"{len(found) - up} down; {len(own)} in {len({m.unit for m in own})} unit(s) "
            f"whose own source changed, {len(seen)} in {len({m.unit for m in seen})} "
            "that only saw a header or a setting change"]


def unit_lines(found: list[Moved], why: dict[str, list[str]]) -> list[str]:
    out = []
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
        out.append(f"    {'before':>7} {'now':>7} {'max':>7}  {'rva':<8}  function")
        for m in rows:
            rva = f"0x{m.rva:06x}" if m.rva is not None else " " * 8
            scores = " ".join(f"{percent(pct):>7}" for pct in (m.banked, m.now, m.best))
            out.append(f"    {scores}  {rva}  {m.name}"
                       + (f"  (was {m.was})" if m.was else "")
                       + ("  (no text of its own to compare)" if m.unknown else "")
                       + ("  [edited]" if m.edited else ""))
    return out


def report(cur: dict, base: dict, fp, rvas: dict, *, every: bool = False,
           since: str = "") -> int:
    """The unedited functions, or `every` one; against the bank, or against the
    kept scores of the commit `since`."""
    from gruntz.graph.scan import Scanner
    from gruntz.verify.fingerprints import unit_sources
    revision = _git("log", "-1", "--format=%H", "--",
                    str(baseline.BASELINE.relative_to(REPO))).strip()
    label = f"the bank ({revision[:9]})"
    if since:
        try:
            revision = _git("rev-parse", "--verify", "--quiet", f"{since}^{{commit}}").strip()
        except subprocess.CalledProcessError:
            print(f"[status] no commit {since!r}")
            return 2
        label = f"the build of {since}" + (
            "" if revision.startswith(since) else f" ({revision[:9]})")
        rows = kept(revision)
        if rows is None:
            print(f"[status] nobody kept the scores of {since} ({revision[:9]}): "
                  "`gruntz build` in a worktree that stands on it, with nothing "
                  "uncommitted, does (`gruntz worktree new PATH --from REV`)")
            return 2
        for key, row in rows.items():
            row["best"] = base[key]["best"] if key in base else row["cur"]
        base, fp, every = rows, None, True
    found = differences(cur, base, fp, rvas)
    sources = unit_sources()
    why = causes({m.unit for m in found}, sources, changed_files(revision),
                 Scanner().headers)
    unedited = [m for m in found if not m.edited]
    print("\n".join(moved_lines(found, why, sources, label) if every else
                    lines(unedited, len(found) - len(unedited), why, revision)))
    return 0
