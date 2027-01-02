"""gruntz.land.inside - the part of a landing that runs in the lane's tree.

    python3 -m gruntz.land.inside --lane NAME --target SHA --result FILE

`gruntz land` has rebased the lane and holds the landing lock; this process
runs with the lane's own code and build/, and ends with one commit on the
lane's branch that holds everything a landing writes. In order, each step
stopping the landing when it fails:

    build       `gruntz build`, then a proof that it was enough: every object
                and claim fragment carries the digest of the sources, flags
                and tools it was made from (gruntz.graph.inputs), and the
                digests have to be the ones of this tree. What they are not is
                made again. The delink always runs again
    link        `gruntz link`: no unresolved external, no duplicate; then the
                link tier over the linked image
    lists       the three review lists regenerated (`--extend-ledger`), the
                lane's verdicts applied, and each list's own gate
    ledgers     the lane's state drops into docs/todos/state-drops.tsv, its
                proposals into docs/todos/cleanup-proposals/
    gates       the MAX gate and the fast and normal tiers, once. A fresh
                REGRESS passes only for a function with a row in the lane's
                state-drop file or in docs/todos/syntactic-recovery.tsv. Every
                RESET gets its row in the second
    bank        config/match_baseline.tsv and README.md, then the MAX gate
                again against what was banked
    commit      the files above and nothing else
    checks      the tree is clean, `build` and the pending files are not
                tracked, only the expected top-level paths changed, every
                table has one column count
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

from gruntz.core.paths import REPO
from gruntz.core.score import percent

PENDING = "config/reviews/pending"
STATE_DROPS = "docs/todos/state-drops.tsv"
RECOVERY = "docs/todos/syntactic-recovery.tsv"
PROPOSALS = "docs/todos/cleanup-proposals"
#: What the commit of a landing may hold.
WRITTEN = ("config/reviews", "config/match_baseline.tsv", "README.md",
           "docs/todos", "config/exact")
#: Top-level names a lane's commits may touch.
TOP = frozenset((".agents", ".claude", ".githooks", ".gitignore", "AGENTS.md",
                 "CLAUDE.md", "README.md", "config", "docs", "editor",
                 "flake.lock", "flake.nix", "include", "nix", "recomp",
                 "scripts", "src", "tools", "vendor"))
#: Tables whose rows all have the header's number of cells.
TABLES = ("config/reviews/names.tsv", "config/reviews/globals.tsv",
          "config/reviews/constants.tsv", STATE_DROPS, RECOVERY,
          "docs/todos/rule-exceptions.tsv", "config/match_baseline.tsv")


class Stop(Exception):
    """The landing ends here: `step`, and what to do about it."""

    def __init__(self, step: str, detail: str):
        super().__init__(f"{step}: {detail}")
        self.step, self.detail = step, detail


def say(message: str) -> None:
    print(f"[land] {message}", flush=True)


def git(*args: str, check: bool = True) -> str:
    done = subprocess.run(["git", *args], cwd=REPO, capture_output=True, text=True)
    if check and done.returncode:
        raise Stop(f"git {args[0]}", (done.stderr or done.stdout).strip())
    return done.stdout


def gruntz(*args: str) -> tuple[int, str]:
    """Run one of this tree's verbs; its output goes on and is returned."""
    say("$ gruntz " + " ".join(args))
    lines = []
    with subprocess.Popen([sys.executable, "-m", "gruntz", *args], cwd=REPO,
                          text=True, errors="replace", stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as process:
        for line in process.stdout:
            lines.append(line)
            sys.stdout.write(line)
        sys.stdout.flush()
        rc = process.wait()
    return rc, "".join(lines)


# --------------------------------------------------------------------------- #
# the steps
# --------------------------------------------------------------------------- #
def build() -> None:
    from gruntz.graph import inputs
    for attempt in (1, 2):
        rc, output = gruntz("build", "--reconfigure", "--force-delink")
        if rc:
            failed = re.findall(r"^(?:FAILED|\[cl\]|.*error C\d+).*$", output, re.M)
            raise Stop("build", "the rebased tree does not build: "
                       + ("; ".join(failed[:5]) or "see the log"))
        stale = inputs.stale(REPO)
        if not stale:
            say("build: every object and claim fragment was made from this tree")
            return
        say(f"build: {len(stale)} output(s) carry another state's digest"
            f"{'; making them again' if attempt == 1 else ''}: "
            + ", ".join(path.name for path in stale[:8]))
        for path in stale:
            path.unlink(missing_ok=True)
    raise Stop("build", "ninja does not rebuild these from the tree's own "
               "sources; delete build/objdiff and build/gen/claims and land again")


def violations() -> None:
    path = REPO / "build/gen/violations.tsv"
    rows = [line for line in path.read_text().splitlines()
            if line and not line.startswith("#")][1:] if path.is_file() else []
    if rows:
        raise Stop("model", f"{len(rows)} label violation(s) in {path}: {rows[0]}")


def link() -> None:
    rc, output = gruntz("link")
    if rc:
        named = re.findall(r"^.*(?:LNK\d+|unresolved).*$", output, re.M)
        raise Stop("link", "the tree does not link: " + ("; ".join(named[:5]) or "see the log"))
    from gruntz.verify import link_tier
    findings = link_tier.gate_findings()
    for finding in findings:
        say(f"link tier: {finding}")
    if findings:
        raise Stop("link tier", f"{len(findings)} finding(s): {findings[0]}")
    say("link tier: OK")


def regenerate(mode: str) -> None:
    """Every list's own verb with `mode`. globals and names read one census, so
    names follows globals and finds it made; constants runs beside them."""
    from concurrent.futures import ThreadPoolExecutor

    def ask(names: tuple[str, ...]) -> list[tuple[list[str], int, str]]:
        out = []
        for name in names:
            command = ["verify", name, *(["--ledger"] if name == "constants" else []),
                       mode]
            done = subprocess.run([sys.executable, "-m", "gruntz", *command], cwd=REPO,
                                  text=True, errors="replace", stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT)
            out.append((command, done.returncode, done.stdout))
        return out

    with ThreadPoolExecutor(2) as pool:
        answers = [row for rows in pool.map(ask, (("globals", "names"), ("constants",)))
                   for row in rows]
    for command, rc, output in answers:
        say("$ gruntz " + " ".join(command))
        sys.stdout.write(output)
    sys.stdout.flush()
    for command, rc, output in answers:
        if rc:
            raise Stop("lists", f"`gruntz {' '.join(command)}` failed: "
                       + " | ".join(output.strip().splitlines()[-3:]))


def lists(pending: Path) -> dict:
    """Regenerate the lists, apply the lane's verdicts, gate each list.

    The verdicts go in twice. Before the lists are regenerated, for a thing
    the lane renamed: its verdict stands under the old key, and the row takes
    it along to the new one (gruntz.verify.ledger_renames). And afterwards, for
    a row that the lane's own edit has just reopened."""
    from gruntz.verify import pending as verdicts
    found: list = []
    if pending.is_file():
        found, errors = verdicts.parse(pending)
        if errors:
            raise Stop("verdicts", f"{len(errors)} bad row(s) in {pending.name}: "
                       + "; ".join(errors[:5]))
    _, unknown = verdicts.apply(found)
    regenerate("--extend-ledger")
    applied, gone = verdicts.apply(found)
    missing = [v for v in gone if v in unknown]
    if found:
        say("verdicts applied: " + (", ".join(f"{n} {applied[n]}" for n in applied) or "none")
            + f"; {len(gone) - len(missing)} on rows the lane renamed or removed"
            + (f"; no row for {', '.join(v.key for v in missing[:8])}" if missing else ""))
    regenerate("--gate")
    return {"applied": dict(applied), "missing": [v.key for v in missing]}


def read_rows(path: Path) -> list[list[str]]:
    """Data rows of a lane's or a committed state-drop table."""
    if not path.is_file():
        return []
    return [line.split("\t") for line in path.read_text().splitlines()
            if line.strip() and not line.startswith(("#", "rva\t"))]


def joined_notes(before: str, now: str) -> str:
    """A lane that lands again adds to its notes, unless the new ones hold the old."""
    return now if before.strip() in now else f"{before.rstrip()}\n\n{now}"


def ledgers(lane: str, drops: Path, proposals: Path) -> set[tuple[str, str]]:
    """Move the lane's state drops and proposals to their committed places;
    the (unit, function) pairs whose lower score is accounted for."""
    rows = read_rows(drops)
    path = REPO / STATE_DROPS
    lines = path.read_text().splitlines()
    width = len(next(l for l in lines if l and not l.startswith("#")).split("\t"))
    for row in rows:
        if len(row) != width or not re.fullmatch(r"0x[0-9a-f]+", row[0]):
            raise Stop("state drops", f"{drops.name}: bad row {row[:3]} "
                       f"(the table has {width} columns and a hex rva first)")
    if rows:
        fresh = {(row[1], row[2]): "\t".join(row) for row in rows}
        kept = []
        for line in lines:
            cells = line.split("\t")
            kept.append(fresh.pop((cells[1], cells[2]), line)
                        if len(cells) == width and not line.startswith("#") else line)
        path.write_text("\n".join([*kept, *fresh.values()]) + "\n")
        say(f"state drops: {len(rows)} row(s)")
    if proposals.is_file():
        target = REPO / PROPOSALS / f"{lane}.md"
        target.parent.mkdir(parents=True, exist_ok=True)
        before = target.read_text() if target.is_file() else ""
        target.write_text(joined_notes(before, proposals.read_text()))
        say(f"proposals: {target.relative_to(REPO)}")
    return {(row[1], row[2]) for row in
            [*read_rows(path), *read_rows(REPO / RECOVERY)] if len(row) > 2}


def misread(cur: dict, base: dict, fp, closures: dict[str, set[str]],
            changed: set[str]) -> list[tuple[str, str]]:
    """Functions whose source looks edited although nothing their unit reads
    has changed since the target. The fingerprint cache is then not of this
    tree, and a bank would take their best scores away."""
    from gruntz.verify.fingerprints import real_edit
    return sorted(key for key in cur
                  if key in base and not closures.get(key[0], set()) & changed
                  and real_edit(base[key]["fp"], fp(*key)))


def closures() -> dict[str, set[str]]:
    from gruntz.graph.scan import Scanner
    from gruntz.verify.fingerprints import unit_sources
    scanner = Scanner()
    return {unit: {source, *scanner.headers(source)}
            for unit, source in unit_sources().items() if source}


def unexplained(fresh: list, accounted: set[tuple[str, str]]) -> list:
    """The regressions no ledger accounts for."""
    return [row for row in fresh if (row[0], row[1]) not in accounted]


def gates(accounted: set[tuple[str, str]], target: str) -> dict:
    """The MAX gate with the lane's own ledger applied, then the tiers."""
    from gruntz.verify import classify, scores, tiers, verbs
    doc, cur, base, fp, stale, rvas = verbs.load_state()
    changed = set(git("diff", "--name-only", target).split())
    wrong = misread(cur, base, fp, closures(), changed)
    if wrong:
        say(f"{len(wrong)} function(s) look edited in files nobody changed; "
            "reading every fingerprint again")
        if gruntz("verify", "fingerprints", "--all")[0]:
            raise Stop("fingerprints", "`gruntz verify fingerprints --all` failed")
        doc, cur, base, fp, stale, rvas = verbs.load_state()
        for unit, name in misread(cur, base, fp, closures(), changed)[:20]:
            say(f"edited on the target itself since its last bank: {unit} {name}")
    if stale:
        raise Stop("MAX gate", f"no source fingerprints for {len(stale)} unit(s): "
                   + ", ".join(sorted(stale)[:8]))
    fails = scores.hard_failures(doc)
    if fails:
        raise Stop("MAX gate", "; ".join(fails))
    buckets = classify.buckets_of(cur, base, fp, rvas)
    fresh = classify.fresh_regressions(cur, base, buckets.get("REGRESS", []))
    lost = buckets.get("LOST", [])
    for unit, name, pct, best in fresh:
        known = (unit, name) in accounted
        say(f"REGRESS {'(recorded)' if known else '(NOT RECORDED)'} {unit} {name} "
            f"{percent(best, 4)} -> {percent(pct, 4)}")
    for unit, name, _pct, best in lost:
        say(f"LOST {unit} {name} (MAX {percent(best, 4)})")
    open_rows = unexplained(fresh, accounted)
    if open_rows or lost:
        raise Stop("MAX gate", f"{len(open_rows)} regression(s) without a row in the "
                   f"lane's state-drop file or {RECOVERY}, {len(lost)} function(s) "
                   "no longer scored. Fix the source, or record the drop with its "
                   "cause in config/reviews/pending/<lane>.state-drops.tsv")
    resets = [(rvas.get((unit, name)), unit, name, best, pct)
              for unit, name, pct, best in buckets.get("RESET", [])
              if (unit, name) not in accounted]
    if resets:
        from gruntz.graph.verbs import record_resets
        record_resets(resets)
        say(f"{RECOVERY}: {len(resets)} function(s) whose edit kept the score "
            "and lost the best one")
    say(f"MAX gate: OK ({len(fresh)} recorded drop(s), "
        f"{len(buckets.get('IMPROVE', []))} improvement(s), "
        f"{len(buckets.get('RESET', []))} reset(s))")
    if tiers.run(tiers.DEFAULT, jobs=tiers.JOBS):
        raise Stop("gate tiers", "fix the findings above; a gate is never weakened "
                   "to land")
    return {"drops": len(fresh), "improved": len(buckets.get("IMPROVE", []))}


def stage() -> None:
    present = [path for path in WRITTEN if (REPO / path).exists()]
    git("add", "--", *present)


def bank() -> None:
    stage()                            # bank refuses unstaged inputs
    rc, _ = gruntz("verify", "bank")
    if rc:
        raise Stop("bank", "`gruntz verify bank` refused; see the log")
    stage()
    # Only the two files the bank wrote have changed since the gates ran, and
    # no tier gate reads them: the MAX gate is the one to ask again.
    rc, _ = gruntz("verify", "check", "--tier", "none")
    if rc:
        raise Stop("MAX gate", "the banked ledger does not describe this build")


def commit(lane: str, trailer: str) -> str | None:
    if not git("diff", "--cached", "--name-only").strip():
        say("nothing to commit")
        return None
    message = f"land: {lane}; review lists, ledgers and scores"
    if trailer:
        message += f"\n\n{trailer}"
    git("commit", "-q", "--no-verify", "-m", message)
    return git("rev-parse", "HEAD").strip()


# --------------------------------------------------------------------------- #
# the safety checks
# --------------------------------------------------------------------------- #
def column_problems(root: Path, tables=TABLES) -> list[str]:
    """Tables whose rows do not all have the header's number of cells."""
    out = []
    for name in tables:
        path = root / name
        if not path.is_file():
            continue
        width = None
        for number, line in enumerate(path.read_text().splitlines(), 1):
            if line.startswith("#") and name.endswith("match_baseline.tsv"):
                width = None            # a section of its own
                continue
            if not line.strip() or line.startswith("#"):
                continue
            count = line.count("\t") + 1
            width = width or count
            if count != width:
                out.append(f"{name}:{number}: {count} columns, not {width}")
                break
    return out


def path_problems(changed: list[str], tracked: list[str]) -> list[str]:
    out = []
    strays = sorted({path for path in changed if path.split("/")[0] not in TOP})
    if strays:
        out.append("unexpected paths: " + ", ".join(strays[:8]))
    if tracked:
        out.append("tracked but must never be: " + ", ".join(tracked[:8]))
    return out


def checks(target: str) -> None:
    problems = path_problems(
        git("diff", "--name-only", f"{target}..HEAD").split(),
        git("ls-files", "build", PENDING, ".lane").split())
    if (REPO / "build").is_symlink():
        problems.append("build is a symbolic link")
    dirty = git("status", "--porcelain").splitlines()
    if dirty:
        problems.append("the tree is not clean: " + "; ".join(dirty[:8]))
    problems += column_problems(REPO)
    marked = git("diff", "--check", f"{target}..HEAD", check=False)
    markers = [line for line in marked.splitlines() if "conflict marker" in line]
    if markers:
        problems.append("conflict markers: " + "; ".join(markers[:5]))
    if problems:
        raise Stop("checks", " | ".join(problems))
    say("checks: OK")


def run(args) -> dict:
    lane = args.lane
    pending = REPO / PENDING / f"{lane}.tsv"
    drops = REPO / PENDING / f"{lane}.state-drops.tsv"
    proposals = REPO / PENDING / f"{lane}.proposals.md"
    strangers = [path.name for path in sorted((REPO / PENDING).glob("*"))
                 if path not in (pending, drops, proposals)]
    if strangers:
        raise Stop("pending files", f"{PENDING} holds files that are not of lane "
                   f"{lane!r}: {', '.join(strangers)} (name the lane with --lane)")
    times, result = [], {}

    def phase(name: str) -> None:
        times.append((name, time.monotonic()))
        print(f"[land] == {name}", flush=True)
    phase("build")
    build()
    violations()
    phase("link")
    link()
    phase("lists")
    result["lists"] = lists(pending)
    phase("ledgers")
    accounted = ledgers(lane, drops, proposals)
    phase("gates")
    result["gates"] = gates(accounted, args.target)
    if (REPO / PENDING).exists():
        git("rm", "-q", "-r", "--cached", "--ignore-unmatch", PENDING)
        shutil.rmtree(REPO / PENDING)
    phase("bank")
    bank()
    phase("commit")
    result["commit"] = commit(lane, args.trailer)
    phase("checks")
    checks(args.target)
    times.append(("end", time.monotonic()))
    result["seconds"] = {name: round(until - at, 1)
                         for (name, at), (_n, until) in zip(times, times[1:])}
    return result


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz.land.inside", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--lane", required=True)
    ap.add_argument("--target", required=True)
    ap.add_argument("--result", type=Path, required=True)
    ap.add_argument("--trailer", default="")
    args = ap.parse_args(argv)
    os.environ.setdefault("GRUNTZ_SLOTS_FIRST", "1")
    from gruntz.core import build_lock
    try:
        with build_lock.hold("gruntz land"):
            result = run(args)
    except Stop as stop:
        args.result.write_text(json.dumps({"stop": stop.step, "detail": stop.detail}))
        return 1
    args.result.write_text(json.dumps(result))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
