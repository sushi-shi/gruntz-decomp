"""gruntz.verify.fingerprint_migrate - write the ledgers' hashes by today's rule.

    gruntz verify fingerprints --migrate --dry-run
    gruntz verify fingerprints --migrate

Every row of config/match_baseline.tsv gets the hash today's rule gives the
text the row was banked for: the function's text in the tree, or, in a file
that changed since the last bank, its text in the commit of that bank. So a
function edited since then still reads as edited. The rows of
config/codex_wall_reviews.tsv whose hash is current are rewritten too. A
private helper's row also gets its retail address.

No score, count or state changes, and the file is compared column by column
before it is written. A function without a text (`RVA_COMPGEN` says that cl
wrote it) gets the hash of its unit's source. Any other row that had a
fingerprint of its own and whose text is nowhere to be found stops the
migration.
"""

from __future__ import annotations

import subprocess
from collections import Counter
from typing import NamedTuple

from gruntz.core.paths import REPO
from gruntz.verify import baseline, fingerprint_text
from gruntz.verify.fingerprints import (FALLBACK, SAME, Texts, readable, compare,
                                        is_fallback, scan_texts)

#: Columns of a function row that the migration may write.
WRITTEN = {"src_hash": 5, "rva": 6}


class Plan(NamedTuple):
    rows: dict                             # the ledger as it should be
    counts: Counter
    missing: list                          # (unit, function) without a text
    edited: list                           # edited since the bank


def _git(*argv: str) -> bytes:
    return subprocess.run(["git", *argv], cwd=REPO, capture_output=True,
                          check=True).stdout


def bank_revision() -> str:
    """The last commit that wrote the ledger."""
    return _git("log", "-1", "--format=%H", "--",
                str(baseline.BASELINE.relative_to(REPO))).decode().strip()


def texts_at(revision: str) -> Texts:
    """The texts as they were at `revision`: the tree's, and the older version
    of each file that changed since."""
    files = dict(scan_texts().files)
    changed = _git("diff", "--name-only", "--no-renames", "-z", revision, "--",
                   "src", "include", "vendor").decode().split("\0")
    for path in filter(readable, changed):
        try:
            old = _git("show", f"{revision}:{path}")
        except subprocess.CalledProcessError:
            files.pop(path, None)          # it came after the bank
        else:
            files[path] = fingerprint_text.read(old.decode("utf-8", "replace"))
    return Texts(files)


def plan(rows: dict, banked: Texts, fp, sources: dict[str, str],
         rvas: dict[tuple[str, str], int], generated: set[int] = frozenset()) -> Plan:
    """`banked` has the texts at the bank, `fp` today's fingerprints, `rvas` the
    addresses known today, `generated` those of functions without a text."""
    new, counts, missing, edited = {}, Counter(), [], []
    for key, row in rows.items():
        unit, _name = key
        row = dict(row)
        if row["addr"] is None and key in rvas:
            row["addr"] = rvas[key]
            counts["rva filled in"] += 1
        now = fp(*key)
        text = banked.by_rva.get(row["addr"])
        if text is not None:
            counts["text at its label"] += 1
            if not is_fallback(now) and text != now:
                edited.append(key)
        elif not is_fallback(now):
            text = str(now)
            counts["text found by name"] += 1
        elif is_fallback(row["fp"]) or row["addr"] in generated:
            text = banked.file(sources.get(unit, ""))
            if text == FALLBACK + "nosrc":
                text = str(now)
            counts["no text of its own (the unit's source stands for it)"] += 1
        elif row["state"] == "absent":
            text = row["fp"]
            counts["absent from the build and the tree, left as it is"] += 1
        else:
            missing.append(key)
            text = row["fp"]
        counts["rows that change"] += text != rows[key]["fp"]
        row["fp"] = text
        new[key] = row
    return Plan(new, counts, missing, edited)


def _function_rows(text: str) -> list[list[str]]:
    lines = text.splitlines()
    start = next(i for i, line in enumerate(lines) if line.startswith("# [functions]\t"))
    return [line.split("\t") for line in lines[start + 1:] if line]


def other_changes(before: str, after: str) -> list[str]:
    """Rows of the two files that differ outside the WRITTEN columns."""
    def kept(cells: list[str]) -> list[str]:
        return [cell for index, cell in enumerate(cells) if index not in WRITTEN.values()]
    old, new = _function_rows(before), _function_rows(after)
    if len(old) != len(new):
        return [f"{len(old)} rows before, {len(new)} after"]
    return ["\t".join(a) for a, b in zip(old, new) if kept(a) != kept(b)]


def run(dry_run: bool) -> int:
    from gruntz.verify import fingerprints
    from gruntz.verify.classify import scored_rvas
    from gruntz.walls import reviews
    fingerprints.regenerate()
    before = baseline.BASELINE.read_text()
    rows = baseline.load(before)
    fp, _cpp_of, _stale = fingerprints.fingerprinter()
    revision = bank_revision()
    found = plan(rows, texts_at(revision), fp, fingerprints.unit_sources(),
                 scored_rvas(rows), fingerprints.unit_functions()[1])
    after = baseline.render(found.rows)
    print(f"[fingerprints] {len(rows)} row(s) of {baseline.BASELINE.relative_to(REPO)}, "
          f"banked at {revision[:9]}")
    for label, count in found.counts.most_common():
        print(f"  {count:6}  {label}")
    for label, keys in (("edited since the bank (the row keeps the banked text's hash, so "
                         "the next bank sees the edit)", found.edited),
                        ("had a fingerprint and has no text now", found.missing)):
        print(f"  {len(keys):6}  {label}")
        for unit, name in keys[:20]:
            print(f"            {unit}  {name}")
    wall = reviews.load()
    current = reviews.current()
    by_rva = {row["addr"]: row["fp"] for row in found.rows.values()
              if row["addr"] is not None and not is_fallback(row["fp"])}
    moved = [rva for rva in current if rva in by_rva
             and wall[rva]["src_hash"] != by_rva[rva]]
    print(f"[fingerprints] {len(wall)} wall review(s), {len(current)} current, "
          f"{len(moved)} get today's hash")
    if found.missing:
        print("[fingerprints] REFUSED: nothing written. Bank first, or give each "
              "function above its RVA label back")
        return 1
    if wrong := other_changes(before, after):
        print(f"[fingerprints] REFUSED: {len(wrong)} row(s) would change outside "
              f"{', '.join(WRITTEN)}: {wrong[0]}")
        return 1
    if dry_run:
        print("[fingerprints] dry run: nothing written")
        return 0
    baseline.BASELINE.write_text(after)
    for rva in moved:
        wall[rva]["src_hash"] = by_rva[rva]
    if moved:
        reviews.REVIEWS.write_text(reviews.render(wall))
    still = sum(compare(row["fp"], fp(*key)) == SAME for key, row in found.rows.items())
    print(f"[fingerprints] written; {still} of {len(rows)} row(s) are today's text")
    return 0
