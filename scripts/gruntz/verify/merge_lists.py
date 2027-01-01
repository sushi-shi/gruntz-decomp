"""gruntz.verify.merge_lists - three-way row merge of the committed lists.

    gruntz verify merge-lists                     # every conflicted list of a rebase
    gruntz verify merge-lists PATH...             # these
    gruntz verify merge-lists PATH --from BASE MAIN LANE     # three revisions

Git merges these tables by neighbouring lines, so two lanes that touch rows
next to each other conflict although each row has one owner. Here a row is
found by its key and taken from the side that changed it:

    one side changed it       that side's row
    both, to the same         that row
    review list, both         the side whose verdict a reviewer wrote; when
                              both did, the lane's, and its note names main's
    todo table, both          the lane's row, with the higher lost_max
    one side deleted it       gone, unless the other side changed it

A review row is taken whole: its fingerprint says which state its verdict was
given for, so `--extend-ledger` afterwards reopens it exactly when that state
is gone. The columns the tools generate need no merge, for the same run
writes them again. config/match_baseline.tsv has its own rules
(gruntz.verify.merge_baseline).
"""

from __future__ import annotations

import subprocess
import sys

from gruntz.core.paths import REPO
from gruntz.verify import ledger

#: path -> (key columns, whether the table is a review list)
TABLES = {
    "config/reviews/globals.tsv": (("key",), True),
    "config/reviews/names.tsv": (("key",), True),
    "config/reviews/constants.tsv": (("key",), True),
    "docs/todos/state-drops.tsv": (("unit", "function"), False),
    "docs/todos/syntactic-recovery.tsv": (("unit", "function"), False),
    "docs/todos/rule-exceptions.tsv": (("rva", "function", "rule"), False),
}


def _read(text: str) -> tuple[list[str], list[str], list[list[str]]]:
    """(comment lines, header, rows)."""
    comments, header, rows = [], [], []
    for line in text.splitlines():
        if line.startswith("#") and not header:
            comments.append(line)
        elif line:
            cells = line.split("\t")
            if header:
                rows.append(cells + [""] * (len(header) - len(cells)))
            else:
                header = cells
    return comments, header, rows


def _keyed(header: list[str], rows, key) -> dict[tuple, list[str]]:
    columns = [header.index(name) for name in key if name in header]
    return {tuple(row[c] for c in columns): row for row in rows}


def _review(header, main, lane) -> list[str]:
    verdict, note = header.index(ledger.VERDICT), header.index(ledger.NOTE)
    if ledger.is_machine(lane[verdict]):
        return main
    if ledger.is_machine(main[verdict]) or main[verdict] == lane[verdict]:
        return lane
    row = list(lane)
    row[note] = f"{lane[note]} (main had {main[verdict]}: {main[note]})".strip()
    return row


def _todo(header, main, lane) -> list[str]:
    row = list(lane)
    if "lost_max" in header:
        column = header.index("lost_max")
        try:
            row[column] = max(main[column], lane[column], key=float)
        except ValueError:
            pass
    return row


def merge(base: str, main: str, lane: str, key, review: bool) -> str:
    _, base_header, base_rows = _read(base)
    comments, header, main_rows = _read(main)
    _, lane_header, lane_rows = _read(lane)
    if lane_header != header:
        raise ValueError("the two sides have different columns; regenerate the "
                         "lane's list with main's tool first")
    was = _keyed(base_header or header, base_rows, key)
    ours, theirs = _keyed(header, main_rows, key), _keyed(header, lane_rows, key)
    out = []
    order = list(ours) + [k for k in theirs if k not in ours]
    for name in order:
        old, m, l = was.get(name), ours.get(name), theirs.get(name)
        if m is None or l is None:
            kept = l if m is None else m
            # deleted on the other side: gone, unless this side moved on
            if old is not None and kept == old:
                continue
            out.append(kept)
        elif l == old or m == l:
            out.append(m)
        elif m == old:
            out.append(l)
        else:
            out.append((_review if review else _todo)(header, m, l))
    lines = [*comments, "\t".join(header), *("\t".join(row) for row in out)]
    return "\n".join(lines) + "\n"


def _show(spec: str) -> str:
    done = subprocess.run(["git", "show", spec], cwd=REPO, capture_output=True,
                          text=True)
    return done.stdout if done.returncode == 0 else ""


def merge_path(path: str, revisions=None) -> None:
    """Merge one table in the working tree."""
    key, review = TABLES[path]
    specs = [f"{rev}:{path}" for rev in revisions] if revisions \
        else [f":{stage}:{path}" for stage in (1, 2, 3)]
    (REPO / path).write_text(merge(*(_show(spec) for spec in specs), key, review))


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser(prog="gruntz verify merge-lists",
                                 description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("paths", nargs="*")
    ap.add_argument("--from", dest="revisions", nargs=3,
                    metavar=("BASE", "MAIN", "LANE"))
    args = ap.parse_args(argv)
    paths = args.paths
    if not paths:
        conflicted = subprocess.run(
            ["git", "diff", "--name-only", "--diff-filter=U"], cwd=REPO,
            capture_output=True, text=True).stdout.split()
        paths = [path for path in conflicted if path in TABLES]
    for path in paths:
        if path not in TABLES:
            print(f"{path} is not one of the lists: {', '.join(TABLES)}",
                  file=sys.stderr)
            return 2
        merge_path(path, args.revisions)
        print(f"merged {path}")
    if not paths:
        print("no conflicted list")
    return 0
