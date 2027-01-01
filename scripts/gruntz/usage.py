"""gruntz usage - what the commands took, over every worktree.

    gruntz usage                    one row per command
    gruntz usage --since 2          of the last two days
    gruntz usage --failures         the last failures, with their message
    gruntz usage --match 'verify'   only commands that contain this

Every command leaves a record in its worktree's build/gruntz_usage.jsonl
(gruntz.core.usage), and `gruntz worktree remove` moves the records of a tree
to the repository's git directory. This reads them all. Test runs
(GRUNTZ_USAGE_TEST) are left out.

    runs     finished invocations; a killed one leaves no record
    failed   an answered "different" is not a failure
    median, p90, max, total    seconds
"""

from __future__ import annotations

import argparse
import datetime
import json
import shlex
from collections import defaultdict
from pathlib import Path


def sources() -> list[Path]:
    from gruntz import worktree
    from gruntz.core.checkout import shared_dir
    from gruntz.core.paths import REPO
    found = [entry["path"] / "build/gruntz_usage.jsonl" for entry in worktree.worktrees()]
    found += sorted((shared_dir(REPO) / "usage").glob("*.jsonl"))
    # a linked build/ shows one file under two names
    return list({path.resolve(): path for path in found if path.is_file()}.values())


def records(paths: list[Path], *, since: datetime.datetime | None = None) -> list[dict]:
    """Every finished command once, oldest first."""
    out = {}
    for path in paths:
        for line in path.read_text(errors="replace").splitlines():
            try:
                row = json.loads(line)
                when = datetime.datetime.fromisoformat(row["time"])
            except (ValueError, KeyError, TypeError):
                continue
            if row.get("is_test") or (since is not None and when < since):
                continue
            out[row.get("event_id") or (row["time"], row.get("pid"))] = row
    return sorted(out.values(), key=lambda row: row["time"])


def verb(command: str) -> str:
    """`gruntz verify names --extend-ledger` -> `verify names`. A word that is
    no sub-command (a unit, an address) is left out."""
    try:
        words = shlex.split(command)[1:]
    except ValueError:
        words = command.split()[1:]
    if not words:
        return "(help)"
    families = ("verify", "sema", "walls", "worktree", "lane", "ripple", "sibling",
                "tool", "lsp", "lineage", "permute", "ghidra", "rsrc")
    if words[0] in families and len(words) > 1 and not words[1].startswith("-"):
        return " ".join(words[:2])
    if words[0] in ("build", "match") and any(not w.startswith("-") for w in words[1:]):
        target = next(w for w in words[1:] if not w.startswith("-"))
        return f"build {target}" if words[0] == "build" else "match UNIT"
    return words[0]


def quantile(values: list[float], share: float) -> float:
    return values[min(len(values) - 1, int(share * len(values)))]


def table(rows: list[dict]) -> list[str]:
    groups: dict[str, list[dict]] = defaultdict(list)
    for row in rows:
        groups[verb(row.get("command", ""))].append(row)
    out = [f"{'command':<30} {'runs':>6} {'failed':>6} {'median':>8} {'p90':>8} "
           f"{'max':>8} {'total':>9}"]
    order = []
    for name, members in groups.items():
        times = sorted(float(row.get("duration_seconds") or 0) for row in members)
        failed = sum(row.get("outcome") == "error" for row in members)
        order.append((sum(times), f"{name:<30} {len(times):>6} {failed:>6} "
                      f"{quantile(times, .5):>8.1f} {quantile(times, .9):>8.1f} "
                      f"{times[-1]:>8.1f} {sum(times):>9.0f}"))
    return out + [line for _total, line in sorted(order, reverse=True)]


def failures(rows: list[dict], limit: int) -> list[str]:
    out = []
    for row in [row for row in rows if row.get("outcome") == "error"][-limit:]:
        text = (row.get("error") or "").strip().splitlines()
        out.append(f"{row['time'][:16]} {Path(row.get('worktree') or '?').name} "
                   f"[{row.get('error_category')}] {row.get('command')}")
        out += [f"    {line[:160]}" for line in text[-2:]]
    return out


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz usage", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--since", type=float, metavar="DAYS")
    ap.add_argument("--match", default="", metavar="TEXT")
    ap.add_argument("--failures", nargs="?", type=int, const=20, metavar="N")
    args = ap.parse_args(argv)
    since = None
    if args.since is not None:
        since = datetime.datetime.now(datetime.timezone.utc) \
            - datetime.timedelta(days=args.since)
    paths = sources()
    rows = [row for row in records(paths, since=since)
            if args.match in row.get("command", "")]
    if not rows:
        print("no records")
        return 0
    lines = table(rows) if args.failures is None else failures(rows, args.failures)
    print("\n".join(lines))
    print(f"{len(rows)} command(s) from {len(paths)} worktree log(s), "
          f"{rows[0]['time'][:16]} to {rows[-1]['time'][:16]} UTC")
    return 0
