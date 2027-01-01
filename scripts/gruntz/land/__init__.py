"""gruntz land - put finished lanes on the target branch, one at a time.

    gruntz land BRANCH                 land one lane
    gruntz land --queue B1 B2 ...      several in this order; stop at the first
                                       that does not land
    gruntz land --dry-run BRANCH...    say what would happen, change nothing
    gruntz land --check BRANCH         the whole landing except the last step:
                                       the lane is rebased and its landing
                                       commit made, the target does not move
    gruntz land --status               who holds the lock, who waits, the last
                                       landings

A landing holds a lock of the whole repository (gruntz.land.queue), so the
target cannot move under it, and works in the lane's own worktree:

    rebase    onto the target. Conflicts in files the tools own are merged row
              by row (`gruntz verify merge-baseline`, `merge-lists`); any other
              conflict aborts the rebase and is yours
    (the rest runs with the lane's own code: gruntz.land.inside)
    build, link, lists, ledgers, gates, bank, commit, checks
    advance   the target branch is fast-forwarded to the lane

Nothing is ever pushed. A stop leaves the target as it was and names the step
and the log, build/land/<time>-<lane>.log in the checkout the command ran in.
The lane stays rebased and is otherwise as its worker left it.
"""

from __future__ import annotations

import argparse
import datetime
import json
import os
import signal
import subprocess
import sys
import time
from pathlib import Path

from gruntz import worktree
from gruntz.core import build_lock
from gruntz.core.paths import BUILD, REPO
from gruntz.land import queue as land_queue
from gruntz.land.inside import PENDING, WRITTEN, Stop

TARGET = "main"
LEDGER = "config/match_baseline.tsv"
#: Files a build writes into the tree; a landing regenerates them.
GENERATED = ("README.md",)


class Log:
    """Everything goes to the file; the terminal gets the landing's own lines."""

    def __init__(self, path: Path, *, verbose: bool = False):
        self.path, self.verbose = path, verbose
        path.parent.mkdir(parents=True, exist_ok=True)
        self.stream = path.open("a", buffering=1)
        latest = path.with_name("latest.log")
        latest.unlink(missing_ok=True)
        latest.symlink_to(path.name)

    def __call__(self, message: str) -> None:
        self.raw(f"[land] {message}\n")

    def raw(self, line: str) -> None:
        self.stream.write(f"{datetime.datetime.now():%H:%M:%S} {line}")
        if self.verbose or line.startswith("[land]"):
            sys.stdout.write(line)
            sys.stdout.flush()

    def close(self) -> None:
        self.stream.close()


def lane_name(branch: str) -> str:
    """`lane/cleanup-shell` -> `cleanup-shell`: the name of its pending files."""
    return branch.rsplit("/", 1)[-1]


def git(tree: Path, *args: str) -> str:
    """Git in one worktree. A landing has no business with a remote."""
    if args and args[0] in ("push", "send-pack"):
        raise Stop("push", "gruntz land never pushes")
    try:
        return worktree.git(tree, *args)
    except worktree.WorktreeError as e:
        raise Stop(f"git {args[0]}", str(e)) from e


def rebasing(tree: Path) -> bool:
    return any(Path(git(tree, "rev-parse", "--path-format=absolute", "--git-path",
                        name).strip()).exists()
               for name in ("rebase-merge", "rebase-apply"))


# --------------------------------------------------------------------------- #
# before the lock
# --------------------------------------------------------------------------- #
def preflight(branch: str, target: str) -> Path:
    """The lane's worktree, or the reason it cannot land as it stands."""
    import shutil
    if branch == target:
        raise Stop("preflight", f"{branch} is the target itself")
    if not worktree.git(REPO, "branch", "--list", branch).strip():
        raise Stop("preflight", f"no branch {branch!r}")
    tree = worktree.of_branch(branch)
    if tree is None:
        raise Stop("preflight", f"{branch} is checked out in no worktree: "
                   f"`gruntz worktree new PATH --from {branch}`")
    if (tree / "build").is_symlink() or git(tree, "ls-files", "build").strip():
        raise Stop("preflight", f"{tree}/build is a link or is tracked; a "
                   "fast-forward to it deletes the target's build/. Take it out of "
                   "the commits (`git rebase -i`) and run `gruntz worktree adopt`")
    if rebasing(tree):
        raise Stop("preflight", f"a rebase is unfinished in {tree}")
    for path in GENERATED:
        git(tree, "checkout", "--", path)
    dirty = git(tree, "status", "--porcelain").splitlines()
    if dirty:
        raise Stop("preflight", f"{tree} is not clean (commit or remove these):\n  "
                   + "\n  ".join(dirty[:20]))
    from gruntz import lane as lanes
    strays = lanes.outside(tree, target)
    if strays:
        raise Stop("preflight", f"commits of {branch} touch files outside the "
                   "lane's list:\n  " + "\n  ".join(
                       f"{path}: {lanes.advice(path)}" for path in strays[:20]))
    missing = [tool for tool in ("ninja", "wine") if shutil.which(tool) is None]
    if missing:
        raise Stop("preflight", f"{', '.join(missing)} not on PATH: run inside `nix develop`")
    return tree


def target_tree(target: str) -> Path | None:
    """The checkout that has the target, which the landing moves with it."""
    tree = worktree.of_branch(target)
    if tree is None:
        return None
    if (tree / "build").is_symlink():
        raise Stop("preflight", f"{tree}/build is a link")
    dirty = [line for line in git(tree, "status", "--porcelain",
                                  "--untracked-files=no").splitlines()
             if line[3:] not in GENERATED]
    if dirty:
        raise Stop("preflight", f"the target's checkout {tree} has uncommitted "
                   "changes:\n  " + "\n  ".join(dirty[:20]))
    return tree


# --------------------------------------------------------------------------- #
# the plan (--dry-run)
# --------------------------------------------------------------------------- #
def plan(branch: str, target: str, lane: str) -> list[str]:
    """What landing `branch` would do, read from git alone."""
    from collections import Counter
    out = [f"{branch} -> {target}"]
    base = git(REPO, "merge-base", target, branch).strip()
    commits = git(REPO, "log", "--oneline", "--reverse", f"{target}..{branch}").splitlines()
    behind = git(REPO, "rev-list", "--count", f"{branch}..{target}").strip()
    out.append(f"  {len(commits)} commit(s), {behind} behind {target}:")
    out += [f"    {line}" for line in commits[:20]]
    if len(commits) > 20:
        out.append(f"    ... {len(commits) - 20} more")
    changed = git(REPO, "diff", "--name-only", f"{base}..{branch}").split()
    places = Counter("/".join(path.split("/")[:2]) for path in changed)
    out.append("  changes: " + ", ".join(f"{place} {n}" for place, n in places.most_common(10)))
    done = subprocess.run(["git", "merge-tree", "--write-tree", "--name-only",
                           "--no-messages", target, branch], cwd=REPO,
                          capture_output=True, text=True)
    conflicts = sorted(set(done.stdout.split("\n\n")[0].split()[1:])) if done.returncode else []
    mine = [path for path in conflicts if not owned(path)]
    if conflicts:
        out.append("  conflicts the landing merges itself: "
                   + (", ".join(path for path in conflicts if owned(path)) or "none"))
    if mine:
        out.append("  CONFLICTS IT WOULD STOP AT: " + ", ".join(mine))
    from gruntz.land.inside import path_problems
    out += [f"  WOULD STOP: {problem}" for problem in path_problems(
        changed, git(REPO, "ls-tree", "-r", "--name-only", branch, "build").split())]
    for suffix, what in ((".tsv", "verdicts"), (".state-drops.tsv", "state drops"),
                         (".proposals.md", "proposals")):
        done = subprocess.run(["git", "show", f"{branch}:{PENDING}/{lane}{suffix}"],
                              cwd=REPO, capture_output=True, text=True)
        if done.returncode:
            continue
        rows = [line for line in done.stdout.splitlines()
                if line.strip() and not line.startswith(("#", "list\t", "rva\t"))]
        line = f"  {what}: {len(rows)} line(s)"
        if suffix == ".tsv":
            import tempfile

            from gruntz.verify import pending
            with tempfile.TemporaryDirectory() as folder:
                path = Path(folder) / f"{lane}.tsv"
                path.write_text(done.stdout)
                found, errors = pending.parse(path)
            line += " (" + ", ".join(f"{n} {c}" for n, c in sorted(
                Counter(v.name for v in found).items())) + ")"
            out += [f"  WOULD STOP: {error}" for error in errors[:10]]
        out.append(line)
    source = [path for path in changed if path.startswith(("src/", "include/", "vendor/"))]
    out.append(f"  then: build ({len(source)} source file(s) changed), link, the three "
               f"lists, {'bank, ' if source else 'bank if a score moved, '}one commit, "
               f"fast-forward of {target}")
    return out


# --------------------------------------------------------------------------- #
# the rebase
# --------------------------------------------------------------------------- #
def owned(path: str) -> bool:
    """A conflicted file the landing merges or regenerates itself."""
    from gruntz.verify.merge_lists import TABLES
    return path == LEDGER or path in TABLES or path in GENERATED


def resolve(tree: Path, path: str) -> None:
    """Settle one conflicted file of our own. During a rebase git's `ours` is
    the target and `theirs` the lane's commit."""
    if path in GENERATED:
        git(tree, "checkout", "--ours", "--", path)
    else:
        # The code of this checkout: the lane's tree is half rebased.
        from gruntz.verify import merge_baseline, merge_lists
        stages = [subprocess.run(["git", "show", f":{stage}:{path}"], cwd=tree,
                                 capture_output=True, text=True).stdout
                  for stage in (1, 2, 3)]
        if path == LEDGER:
            text, _taken = merge_baseline.merge(*stages)
        else:
            text = merge_lists.merge(*stages, *merge_lists.TABLES[path])
        (tree / path).write_text(text)
    git(tree, "add", "--", path)


def rebase(tree: Path, target: str, log: Log) -> None:
    def step(*args: str):
        done = subprocess.run(["git", *args], cwd=tree, capture_output=True,
                              text=True, env=dict(os.environ, GIT_EDITOR="true"))
        for line in (done.stdout + done.stderr).splitlines():
            log.raw(line + "\n")
        return done

    done = step("rebase", target)
    while done.returncode:
        if not rebasing(tree):
            raise Stop("rebase", (done.stderr or done.stdout).strip()[-400:])
        conflicted = git(tree, "diff", "--name-only", "--diff-filter=U").split()
        foreign = [path for path in conflicted if not owned(path)]
        if foreign or not conflicted:
            commit = git(tree, "log", "-1", "--format=%h %s", "REBASE_HEAD").strip()
            step("rebase", "--abort")
            raise Stop("rebase", f"conflict in {', '.join(foreign) or 'the rebase'} "
                       f"at {commit}; the rebase was undone.\n"
                       f"  cd {tree}\n  git rebase {target}\n"
                       "  ... settle the named files by hand, `git add` them; for "
                       f"{LEDGER} run `gruntz verify merge-baseline`, for the lists "
                       "`gruntz verify merge-lists` ...\n"
                       "  git rebase --continue\n"
                       "  gruntz match <the units you touched>, then land again")
        for path in conflicted:
            resolve(tree, path)
            log(f"merged {path}")
        nothing = subprocess.run(["git", "diff", "--cached", "--quiet"],
                                 cwd=tree).returncode == 0
        done = step("rebase", "--skip" if nothing else "--continue")


# --------------------------------------------------------------------------- #
# one landing
# --------------------------------------------------------------------------- #
def in_the_lane(tree: Path, lane: str, base: str, trailer: str, log: Log) -> dict:
    """Run gruntz.land.inside with the lane's code; its result."""
    record = tree / "build/land-result.json"
    record.unlink(missing_ok=True)
    env = dict(os.environ, GRUNTZ_DIR=str(tree), PYTHONPATH=str(tree / "scripts"),
               WINEPREFIX=str(tree / "build/wineprefix"), GRUNTZ_SLOTS_FIRST="1")
    for name in ("GRUNTZ_REENTERED", "GRUNTZ_BUILD_LOCK_PID"):
        env.pop(name, None)
    command = [sys.executable, "-u", "-m", "gruntz.land.inside", "--lane", lane,
               "--target", base, "--result", str(record), "--trailer", trailer]
    with subprocess.Popen(command, cwd=tree, env=env, text=True, errors="replace",
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as process:
        try:
            tail = []
            for line in process.stdout:
                log.raw(line)
                tail = [*tail[-20:], line]
            rc = process.wait()
        finally:
            if process.poll() is None:
                process.terminate()
                process.wait()
    try:
        result = json.loads(record.read_text())
    except (OSError, ValueError):
        raise Stop("inside", f"the lane's own part ended with {rc} and no result:\n"
                   + "".join(tail)) from None
    if "stop" in result:
        raise Stop(result["stop"], result["detail"])
    return result


def give_back(tree: Path, head: str) -> None:
    """Undo what a stopped landing wrote: its commit, the lists, the ledgers.
    The lane was clean when it began, and only the files a landing writes are
    touched, so nothing of the worker's is lost."""
    git(tree, "reset", "-q", head)
    for path in WRITTEN:
        if git(tree, "ls-tree", "--name-only", head, path).strip():
            git(tree, "checkout", "-q", head, "--", path)
        if (tree / path).is_dir():
            git(tree, "clean", "-fdq", "--", path)


def advance(branch: str, target: str, base: str, log: Log) -> str:
    """Fast-forward the target to the lane."""
    now = git(REPO, "rev-parse", target).strip()
    if now != base:
        raise Stop("advance", f"{target} moved from {base[:10]} to {now[:10]} during "
                   "the landing, by something that does not take the lock; land again")
    tree = target_tree(target)
    head = git(REPO, "rev-parse", branch).strip()
    if tree is None:
        git(REPO, "update-ref", f"refs/heads/{target}", head, base)
    else:
        for path in GENERATED:
            git(tree, "checkout", "--", path)
        had_build = (tree / "build").is_dir()
        git(tree, "merge", "-q", "--ff-only", branch)
        if had_build and not ((tree / "build").is_dir()
                              and not (tree / "build").is_symlink()):
            raise Stop("advance", f"{tree}/build is gone or is a link after the merge")
    log(f"{target} is now {head[:10]}")
    return head


def land(branch: str, args) -> int:
    lane = args.lane or lane_name(branch)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    log = Log(BUILD / "land" / f"{stamp}-{lane}.log", verbose=args.verbose)
    started = time.monotonic()
    log(f"{branch} -> {args.target}; log {log.path}")
    try:
        tree = preflight(branch, args.target)
        target_tree(args.target)
        queue = land_queue.Queue.for_checkout(REPO)
        info = {"worktree": str(tree), "branch": branch, "log": str(log.path),
                "dry_run": args.check}
        with queue.turn(info, report=log, poll=args.poll) as turn:
            try:
                locked = time.monotonic()
                preflight(branch, args.target)     # it may have waited for hours
                turn.phase("rebase")
                base = git(REPO, "rev-parse", args.target).strip()
                rebase(tree, args.target, log)
                count = git(tree, "rev-list", "--count", f"{base}..HEAD").strip()
                if count == "0":
                    log(f"nothing to land: {branch} has no commit {args.target} lacks")
                    turn.record["result"] = "nothing to land"
                    return 0
                log(f"rebased {count} commit(s) onto {base[:10]} "
                    f"({time.monotonic() - locked:.0f}s)")
                if not worktree.own_prefix(tree):
                    with build_lock.hold("gruntz land", lock=build_lock.lock_path(tree)):
                        worktree.adopt(tree)
                turn.phase("gates")
                head = git(tree, "rev-parse", "HEAD").strip()
                try:
                    result = in_the_lane(tree, lane, base, args.trailer, log)
                except BaseException:
                    give_back(tree, head)
                    raise
                if args.check:
                    log(f"--check: {branch} is ready; {args.target} was not moved")
                    turn.record["result"] = "checked"
                else:
                    turn.phase("advance")
                    turn.record["head"] = advance(branch, args.target, base, log)
                    turn.record["result"] = "landed"
                log("seconds: " + ", ".join(f"{name} {value:.0f}" for name, value
                                            in result.get("seconds", {}).items())
                    + f"; {time.monotonic() - locked:.0f} under the lock, "
                    f"{time.monotonic() - started:.0f} in all")
                return 0
            except Stop as stop:
                turn.record["result"] = f"stopped at {stop.step}"
                raise
            finally:
                if rebasing(tree):
                    subprocess.run(["git", "rebase", "--abort"], cwd=tree,
                                   capture_output=True)
                    log("undid the unfinished rebase")
    except (Stop, worktree.WorktreeError) as stop:
        log(f"STOP {branch}: {stop}")
        log(f"{args.target} was not moved; log {log.path}")
        return 1
    finally:
        log.close()


def _terminate(signum, _frame):
    raise KeyboardInterrupt(f"signal {signum}")


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz land", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("branches", nargs="*", metavar="BRANCH")
    ap.add_argument("--queue", action="store_true",
                    help="land several branches, in the order given")
    ap.add_argument("--target", default=TARGET, metavar="BRANCH",
                    help=f"the branch to land on (default {TARGET})")
    ap.add_argument("--lane", help="the name of the lane's files in "
                    f"{PENDING}, when it is not the branch's last part")
    ap.add_argument("--dry-run", action="store_true",
                    help="print what would happen; change nothing")
    ap.add_argument("--check", action="store_true",
                    help="do everything except moving the target")
    ap.add_argument("--trailer", default=os.environ.get("GRUNTZ_COMMIT_TRAILER", ""),
                    help="a last line for the landing's commit message "
                         "(default $GRUNTZ_COMMIT_TRAILER)")
    ap.add_argument("--status", action="store_true",
                    help="the lock's holder, its queue and the last landings")
    ap.add_argument("-v", "--verbose", action="store_true",
                    help="show the output of every step, not only the log")
    ap.add_argument("--poll", type=float, default=land_queue.POLL_SECONDS,
                    help=argparse.SUPPRESS)
    args = ap.parse_args(argv)
    if args.status:
        print("\n".join(land_queue.render(land_queue.Queue.for_checkout(REPO).status())))
        return 0
    if not args.branches:
        ap.error("name a branch")
    if len(args.branches) > 1 and not (args.queue or args.dry_run):
        ap.error("several branches need --queue")
    if args.lane and len(args.branches) > 1:
        ap.error("--lane goes with one branch")
    if args.dry_run:
        try:
            for branch in args.branches:
                print("\n".join(plan(branch, args.target, args.lane or lane_name(branch))))
        except (Stop, worktree.WorktreeError) as e:
            print(f"[land] {e}", file=sys.stderr)
            return 1
        return 0
    # Started in the background, a command ignores SIGINT; a landing must end
    # by any of the three, undo its rebase and give the lock back.
    for signum in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
        signal.signal(signum, _terminate)
    for number, branch in enumerate(args.branches, 1):
        if land(branch, args):
            left = args.branches[number:]
            if left:
                print(f"[land] the queue stops here; not landed: {' '.join(left)}")
            return 1
    return 0
