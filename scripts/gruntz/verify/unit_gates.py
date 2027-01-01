"""gruntz.verify.unit_gates - what the fast tier would say about one unit's files.

The gates of `gruntz build verify` that judge one file at a time, asked of the
files a unit owns, so that `gruntz match <unit>` can print their findings
beside the scores:

    board               each ratcheted count of a file against the same file
                        where the branch left main (the gate caps the TREE's
                        total: a rise here is paid for elsewhere or fails)
    vtable-bans         all of it
    casts               functions that return a call to themselves
    compiler-artifacts  the source half
    enum-domains        all of it, with the domains of the whole tree
    label-style         all of it
    include-order       all of it but the layers of the library headers

Not asked, because they need the whole tree: the board's duplicate header
externs and its totals, the code only our objects define, and that layering.
Nothing here fails a run.

A unit's own files are its source, the headers of the same stem, and every
header it includes that differs from where the branch left main.
"""

from __future__ import annotations

import subprocess
from pathlib import Path

from gruntz.core.paths import REPO

#: So many findings are printed for one unit.
SHOWN = 8


def _git(*argv: str) -> str:
    """Its output, "" when git cannot answer."""
    done = subprocess.run(["git", *argv], cwd=REPO, capture_output=True, text=True,
                          errors="replace")
    return done.stdout if done.returncode == 0 else ""


def base() -> str:
    """The commit this branch left main at; HEAD without a main."""
    return _git("merge-base", "HEAD", "main").strip() or "HEAD"


def changed(since: str) -> set[str]:
    return set((_git("diff", "--name-only", "--no-renames", since, "--", "src", "include")
                + _git("ls-files", "--others", "--exclude-standard", "--", "src",
                       "include")).splitlines())


def own_files(source: str, headers, edited: set[str]) -> list[str]:
    """Repo-relative paths: see the module's text."""
    stem = Path(source).stem.lower()
    mine = {source, *(h for h in headers if Path(h).stem.lower() == stem or h in edited)}
    return sorted(path for path in mine if path.startswith(("src/", "include/"))
                  and (REPO / path).is_file())


def findings(files: list[str], edited: set[str], since: str) -> list[str]:
    """Every finding of the per-file gates, each starting with its file."""
    from gruntz.verify import (bans, board, casts, compiler_artifacts, enum_domains,
                               include_order, label_style)
    from gruntz.verify.srcscan import _SKIP, rel
    paths = [REPO / path for path in files if (REPO / path).resolve() not in _SKIP]
    code = [path for path in paths if path.suffix in (".h", ".cpp")]
    out = board.rises({path: (_git("show", f"{since}:{path}"),
                              (REPO / path).read_text(errors="ignore"))
                       for path in files if path in edited})
    out += [f"{rel(path)}:{line}: banned {label}: {token}"
            for label, path, line, token in bans.scan(code)]
    out += casts.self_recursion(code)
    out += compiler_artifacts.file_findings(code)
    out += enum_domains.audit(only=set(code))[0]
    out += label_style.violations(code)
    dupes, preludes, unordered, _manual, _changed = include_order.audit(files=code)
    out += [f"{path}: duplicate include(s): {', '.join(names)}"
            for path, names in dupes.items()]
    out += [f"{path}: {', '.join(why)}" for path, why in preludes.items()]
    out += [f"{path}: include block out of canonical order "
            "(`gruntz verify include-order --fix`)" for path in unordered]
    return out


def lines(unit: str) -> list[str]:
    """The section `gruntz match` prints for a unit."""
    from gruntz.graph.scan import Scanner
    from gruntz.verify.fingerprints import unit_sources
    source = unit_sources().get(unit)
    if not source:
        return []
    since = base()
    edited = changed(since)
    files = own_files(source, Scanner().headers(source), edited)
    found = findings(files, edited, since)
    what = f"fast gates on {len(files)} file(s) of the unit"
    if not found:
        return [f"  {what}: OK"]
    return [f"  {what}: {len(found)} finding(s) to settle before `gruntz build verify`",
            *(f"    {finding.splitlines()[0][:200]}" for finding in found[:SHOWN]),
            *([f"    ... and {len(found) - SHOWN} more"] if len(found) > SHOWN else [])]
