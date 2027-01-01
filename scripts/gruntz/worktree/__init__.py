"""gruntz worktree - a checkout for one line of work, ready to match.

    gruntz worktree new PATH -b BRANCH [--from REF] [--no-build]
    gruntz worktree adopt [PATH]
    gruntz worktree clean [PATH]
    gruntz worktree remove PATH [--delete-branch]
    gruntz worktree list

`new` runs `git worktree add` and gives the tree a build/ of its own, which
costs about as much disk as the objects in it:

  build/wineprefix   its own Wine prefix. Wine needs a registry it can write,
                     one server per prefix and the drive letters; the 560 MB
                     of Windows files are the same everywhere and are hard
                     links to the main checkout's. Drive G: is this checkout,
                     so cl is given the same spelling of every path in every
                     worktree and writes the same object
  build/exe          the retail image
  everything else    made by the tree's own `gruntz build`, which finds the
                     objects and claim fragments in the repository's store
                     (gruntz.core.store) under the content of their inputs.
                     Only a unit no worktree has compiled yet runs cl

so the first `gruntz match` there scores what a full build scores, because a
full build is what has run. Nothing under build/ is a link to another
worktree's directory, and `build` itself never is.

`adopt` gives an existing worktree (made by hand, its prefix a link to
another checkout's) a prefix of its own and drops its objects, which the next
build makes again or finds. `clean` deletes the compiler images that trials of
the names-in-front count leave by the gigabyte. `remove` refuses uncommitted or
untracked files, stops the tree's Wine server, keeps its command history in
the repository's git directory and runs `git worktree remove`. `list` names
every worktree with its branch, its distance from main, its state and the
disk only it uses.
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

from gruntz.core.paths import REPO

WINDOWS = "drive_c/windows"
#: The drive letter of the checkout in its own prefix (gruntz.tool.wine).
DRIVE = "g:"
#: Smaller files are copied: nobody gains from sharing them, and the registry
#: and the prefix's own stamps must never be shared.
SHARE_FROM = 4096
#: `list` names the trial images of a tree above this.
IMAGES = 200 * 1024 ** 2
#: `new` refuses to start with less than this free.
ROOM = 1024 ** 3


class WorktreeError(RuntimeError):
    pass


def log(message: str) -> None:
    print(f"[worktree] {message}", flush=True)


def git(folder: Path, *args: str) -> str:
    done = subprocess.run(["git", "-C", str(folder), *args], text=True,
                          capture_output=True)
    if done.returncode:
        raise WorktreeError(f"git {' '.join(args)} failed in {folder}: "
                            + (done.stderr or done.stdout).strip())
    return done.stdout


def worktrees(repo: Path | None = None) -> list[dict]:
    """`git worktree list`, the main checkout first: {path, head, branch}."""
    out, entry = [], {}
    for line in git(repo or REPO, "worktree", "list", "--porcelain").splitlines() + [""]:
        if not line:
            if entry and "bare" not in entry:
                out.append({"path": Path(entry["worktree"]),
                            "head": entry.get("HEAD", ""),
                            "branch": entry.get("branch", "").removeprefix("refs/heads/")})
            entry = {}
            continue
        name, _, value = line.partition(" ")
        entry[name] = value
    return [e for e in out if e["path"].is_dir()]


def of_branch(branch: str) -> Path | None:
    """The worktree that has `branch` checked out."""
    return next((e["path"] for e in worktrees() if e["branch"] == branch), None)


# --------------------------------------------------------------------------- #
# the Wine prefix
# --------------------------------------------------------------------------- #
def own_prefix(tree: Path) -> bool:
    """Whether the tree's prefix is a directory of its own."""
    build, prefix = tree / "build", tree / "build/wineprefix"
    return prefix.is_dir() and not prefix.is_symlink() and not build.is_symlink()


def map_drive(prefix: Path) -> None:
    """Make drive G: of `<checkout>/build/wineprefix` that checkout. The link
    is relative, so it is right wherever the checkout is moved."""
    link = prefix / "dosdevices" / DRIVE
    if link.parent.is_dir() and not link.is_symlink():
        link.symlink_to("../../..", target_is_directory=True)


def share_prefix(source: Path, prefix: Path) -> tuple[int, int]:
    """Make `prefix` from `source`: (bytes linked, bytes copied).

    Every file of the Windows directory becomes a hard link; Wine only reads
    them, and writes them when `wineboot` updates a prefix to another Wine,
    with the same bytes for everyone. What differs or is written during work
    (the registry, the stamps, the user's directories) is copied, and the
    temporary files of running compiles are left out. Built beside its place
    and renamed, so a compile never sees half a prefix.
    """
    linked = copied = 0
    fresh = prefix.with_name(f".{prefix.name}.{os.getpid()}")
    shutil.rmtree(fresh, ignore_errors=True)
    try:
        for folder, folders, names in os.walk(source):
            here = Path(folder)
            rel = here.relative_to(source)
            if here.name.lower() == "temp":
                folders[:], names = [], []
            (fresh / rel).mkdir(parents=True, exist_ok=True)
            for name in list(folders):
                if (here / name).is_symlink():
                    folders.remove(name)
                    names = [*names, name]
            for name in names:
                old, new = here / name, fresh / rel / name
                if old.is_symlink():
                    if here.name != "dosdevices" or name in ("c:", "z:"):
                        new.symlink_to(os.readlink(old))
                    continue
                size = old.stat().st_size
                if rel.as_posix().startswith(WINDOWS) and size >= SHARE_FROM:
                    try:
                        os.link(old, new)
                        linked += size
                        continue
                    except OSError:         # another file system
                        pass
                shutil.copy2(old, new)
                copied += size
        map_drive(fresh)
        if prefix.is_symlink():
            prefix.unlink()
        fresh.rename(prefix)
    except BaseException:
        shutil.rmtree(fresh, ignore_errors=True)
        raise
    return linked, copied


def stop_server(tree: Path) -> None:
    """End the Wine server of a tree's OWN prefix. A linked prefix belongs to
    another checkout, whose compiles are not ours to kill."""
    server = shutil.which("wineserver")
    if server and own_prefix(tree):
        subprocess.run([server, "-k"], check=False, stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL,
                       env=dict(os.environ, WINEPREFIX=str(tree / "build/wineprefix")))


def stage_retail(tree: Path) -> None:
    """build/exe/GRUNTZ.EXE, which the delink edge names as its input, from the
    pinned executable of the dev shell."""
    pinned, copy = os.environ.get("GRUNTZ_EXE"), tree / "build/exe/GRUNTZ.EXE"
    if pinned and not copy.exists() and Path(pinned).is_file():
        copy.parent.mkdir(parents=True, exist_ok=True)
        fresh = copy.with_name(f".{copy.name}.{os.getpid()}")
        shutil.copyfile(pinned, fresh)
        fresh.replace(copy)


def prepare() -> None:
    """For `gruntz init`: the retail image, and, before Wine makes a prefix of
    560 MB, the main checkout's Windows files for a linked worktree that has
    no prefix yet."""
    stage_retail(REPO)
    prefix = REPO / "build/wineprefix"
    if os.environ.get("WINEPREFIX") != str(prefix) or prefix.exists():
        return
    main = worktrees()[0]["path"]
    source = main / "build/wineprefix"
    if main.resolve() != REPO.resolve() and (source / "drive_c").is_dir():
        prefix.parent.mkdir(exist_ok=True)
        linked, copied = share_prefix(source.resolve(), prefix)
        log(f"Wine prefix: {mb(linked)} linked, {mb(copied)} copied")


def settle() -> None:
    """For `gruntz init`, when the prefix is there: drive G:, or the word that
    this worktree compiles through another checkout's prefix."""
    if own_prefix(REPO):
        map_drive(REPO / "build/wineprefix")
    elif (REPO / "build/wineprefix").is_symlink():
        print("[init] this worktree uses another checkout's Wine prefix and "
              "shares its server; `gruntz worktree adopt` gives it its own",
              file=sys.stderr)


# --------------------------------------------------------------------------- #
# what a new tree starts from
# --------------------------------------------------------------------------- #
def same_shell(tree: Path) -> bool:
    """Whether the tree pins the tools of the shell this command runs in."""
    here = os.environ.get("GRUNTZ_DIR")
    base = Path(here) if here else REPO
    def pins(root: Path) -> dict:
        files = [root / "flake.nix", root / "flake.lock",
                 *sorted((root / "nix").rglob("*"))]
        return {str(f.relative_to(root)): f.read_bytes() for f in files if f.is_file()}
    return shutil.which("ninja") is not None and pins(base) == pins(tree)


def run_in(tree: Path, *args: str, stream=None) -> int:
    """`gruntz ARGS` with the code and the environment of `tree`."""
    env = dict(os.environ, GRUNTZ_DIR=str(tree),
               WINEPREFIX=str(tree / "build/wineprefix"),
               PYTHONPATH=str(tree / "scripts"))
    for name in ("GRUNTZ_REENTERED", "GRUNTZ_BUILD_LOCK_PID", "GRUNTZ_SLOT_HELD"):
        env.pop(name, None)
    command = [sys.executable, "-m", "gruntz", *args]
    if not same_shell(tree):
        command = ["nix", "develop", str(tree), "--command", "gruntz", *args]
    return subprocess.run(command, cwd=tree, env=env, stdout=stream,
                          stderr=subprocess.STDOUT if stream else None).returncode


# --------------------------------------------------------------------------- #
# disk
# --------------------------------------------------------------------------- #
def disk(tree: Path) -> tuple[int, int]:
    """(bytes only this tree holds, bytes it shares by hard link)."""
    own = shared = 0
    for folder, _folders, names in os.walk(tree):
        for name in names:
            try:
                stat = os.lstat(os.path.join(folder, name))
            except OSError:
                continue
            if stat.st_nlink > 1:
                shared += stat.st_blocks * 512
            else:
                own += stat.st_blocks * 512
    return own, shared


def mb(count: int) -> str:
    return f"{count / 1024 ** 2:,.0f} MB"


# --------------------------------------------------------------------------- #
# the verbs
# --------------------------------------------------------------------------- #
def create(path: Path, branch: str | None, ref: str | None, *,
           build: bool = True) -> Path:
    """Add and prepare one worktree; the path of it."""
    started = time.monotonic()

    def phase(message: str) -> None:
        log(f"{message} ({time.monotonic() - started:.1f}s)")

    tree = Path(path).expanduser().resolve()
    trees = worktrees()
    main = trees[0]["path"]
    if tree.exists():
        raise WorktreeError(f"{tree} exists already")
    parent = next(p for p in tree.parents if p.is_dir())
    free = shutil.disk_usage(parent).free
    if free < ROOM:
        raise WorktreeError(f"{mb(free)} free on {parent}; a worktree and its "
                            f"first builds need {mb(ROOM)}. `gruntz worktree list` "
                            f"shows what the others use")
    source = main / "build/wineprefix"
    if not source.is_dir():
        raise WorktreeError(f"{main} has no Wine prefix: run `gruntz init` there")

    command = ["worktree", "add"]
    if branch:
        command += ["-b", branch]
    command.append(str(tree))
    if ref:
        command.append(ref)
    git(REPO, *command)
    phase(f"{tree} on {branch or ref}")

    (tree / "build").mkdir()
    linked, copied = share_prefix(source.resolve(), tree / "build/wineprefix")
    phase(f"Wine prefix: {mb(linked)} linked, {mb(copied)} copied")
    stage_retail(tree)
    if build:
        record = tree / "build/worktree-build.log"
        with record.open("w") as stream:
            rc = run_in(tree, "build", stream=stream)
        text = record.read_text()
        if rc:
            sys.stderr.write(text[-4000:])
            raise WorktreeError(f"the first build of {tree} failed (log: {record})")
        from gruntz.core.store import root
        phase("built" + ("" if root() else " without the store"))
    own, shared = disk(tree)
    log(f"disk: {mb(own)} of its own, {mb(shared)} shared; "
        f"{mb(shutil.disk_usage(tree).free)} free")
    return tree


def adopt(path: Path) -> None:
    """Give an existing worktree its own prefix."""
    tree = Path(path).expanduser().resolve()
    main = worktrees()[0]["path"]
    if (tree / "build").is_symlink():
        raise WorktreeError(
            f"{tree}/build is a link to {os.readlink(tree / 'build')}. Remove the "
            "link (`unlink`, never `rm -r` with a trailing slash), then run this again")
    prefix = tree / "build/wineprefix"
    if own_prefix(tree):
        map_drive(prefix)
        log(f"{tree} has its own Wine prefix")
        return
    (tree / "build").mkdir(exist_ok=True)
    linked, copied = share_prefix((main / "build/wineprefix").resolve(), prefix)
    # They hold the path cl was told through the other prefix.
    for obj in (tree / "build/objdiff/base").glob("*.obj"):
        obj.unlink()
    log(f"{tree}: Wine prefix of its own, {mb(linked)} linked, {mb(copied)} copied")


def trial_images(tree: Path) -> list[Path]:
    """Copies of the compiler and precompiled headers told a count, and scratch
    of trials. The build makes the few it needs again."""
    build = tree / "build"
    if build.is_symlink():
        return []                      # another checkout's
    return [*build.glob("told/*"), *build.glob("try/*"), *build.glob("pch/auto/*"),
            *(path for path in build.glob("pch/*.pch")
              if path.stem.rpartition(".")[2].isdigit())]


def size_of(paths: list[Path]) -> int:
    return sum(disk(path)[0] if path.is_dir() else path.lstat().st_blocks * 512
               for path in paths)


def clean(tree: Path) -> int:
    """Delete the trial images of one tree; the bytes freed."""
    found = trial_images(tree)
    freed = size_of(found)
    for path in found:
        if path.is_dir() and not path.is_symlink():
            shutil.rmtree(path, ignore_errors=True)
        else:
            path.unlink(missing_ok=True)
    return freed


def keep_history(tree: Path) -> None:
    """Move the tree's command records to the repository's git directory."""
    from gruntz.core.checkout import shared_dir
    source = tree / "build/gruntz_usage.jsonl"
    if not source.is_file():
        return
    target = shared_dir(REPO) / "usage" / f"{tree.name}.jsonl"
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open("a") as stream:
        stream.write(source.read_text())


def remove(path: Path, delete_branch: bool = False) -> None:
    tree = Path(path).expanduser().resolve()
    trees = worktrees()
    entry = next((e for e in trees if e["path"].resolve() == tree), None)
    if entry is None:
        raise WorktreeError(f"{tree} is not a worktree of {REPO}")
    if entry is trees[0]:
        raise WorktreeError("refusing to remove the main checkout")
    dirty = git(tree, "status", "--porcelain").splitlines()
    if dirty:
        raise WorktreeError(f"{tree} has uncommitted or untracked files:\n  "
                            + "\n  ".join(dirty[:15])
                            + (f"\n  ... {len(dirty) - 15} more" if len(dirty) > 15 else ""))
    keep_history(tree)
    stop_server(tree)
    # Links go first, as links, so that nothing below can follow one.
    for link in (tree / "build", tree / "build/wineprefix"):
        if link.is_symlink():
            link.unlink()
    git(REPO, "worktree", "remove", str(tree))
    log(f"removed {tree}")
    if delete_branch and entry["branch"]:
        git(REPO, "branch", "-d", entry["branch"])
        log(f"deleted branch {entry['branch']}")


def describe(entry: dict, target: str) -> dict:
    """What `list` and `gruntz lane status` say of one worktree."""
    tree = entry["path"]
    ahead = behind = None
    if entry["branch"] != target:
        try:
            behind, ahead = map(int, git(
                tree, "rev-list", "--left-right", "--count", f"{target}...HEAD").split())
        except (WorktreeError, ValueError):
            pass
    status = git(tree, "status", "--porcelain").splitlines()
    notes = []
    if (tree / "build").is_symlink():
        notes.append("build IS A LINK to " + os.readlink(tree / "build"))
    elif (tree / "build/wineprefix").is_symlink():
        notes.append("Wine prefix of another checkout (gruntz worktree adopt)")
    if git(tree, "ls-files", "build").strip():
        notes.append("build IS TRACKED")
    images = size_of(trial_images(tree))
    if images > IMAGES:
        notes.append(f"{mb(images)} of trial images (gruntz worktree clean)")
    from gruntz.core import build_lock
    holder = build_lock.holder(build_lock.lock_path(tree))
    if holder:
        notes.append(f"running `{holder.get('command')}`")
    return {**entry, "ahead": ahead, "behind": behind, "changed": len(status),
            "notes": notes}


def show(target: str = "main", *, sizes: bool = True) -> int:
    rows = [describe(entry, target) for entry in worktrees()]
    print(f"{'worktree':<28} {'branch':<34} {'ahead':>5} {'behind':>6} "
          f"{'state':<9} {'disk':>9}  notes")
    total = 0
    for row in rows:
        own = disk(row["path"])[0] if sizes else 0
        total += own
        dash = lambda value: "-" if value is None else value
        print(f"{row['path'].name:<28} {row['branch'] or row['head'][:9]:<34} "
              f"{dash(row['ahead']):>5} {dash(row['behind']):>6} "
              f"{'clean' if not row['changed'] else str(row['changed']) + ' files':<9} "
              f"{mb(own) if sizes else '':>9}  {'; '.join(row['notes'])}")
    from gruntz.core import store
    count, size = store.size()
    print(f"{len(rows)} worktrees, {mb(total)} of their own; the store holds "
          f"{count} results in {mb(size)}; "
          f"{mb(shutil.disk_usage(REPO).free)} free")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="gruntz worktree", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    verbs = parser.add_subparsers(dest="verb", required=True)
    new = verbs.add_parser("new", help="create a worktree and build it")
    new.add_argument("path", type=Path)
    new.add_argument("-b", "--branch", help="create this branch for it")
    new.add_argument("--from", dest="ref", metavar="REF",
                     help="what to check out (default: this checkout's HEAD)")
    new.add_argument("--no-build", dest="build", action="store_false",
                     help="leave the first `gruntz build` to you")
    take = verbs.add_parser("adopt", help="give a hand-made worktree its own Wine prefix")
    take.add_argument("path", type=Path, nargs="?", default=REPO)
    wipe = verbs.add_parser("clean", help="delete the compiler images of trials")
    wipe.add_argument("path", type=Path, nargs="?", default=REPO)
    drop = verbs.add_parser("remove", help="remove a clean worktree")
    drop.add_argument("path", type=Path)
    drop.add_argument("--delete-branch", action="store_true",
                      help="also `git branch -d`, which refuses unmerged work")
    listing = verbs.add_parser("list", help="every worktree, its state and its disk")
    listing.add_argument("--target", default="main")
    listing.add_argument("--no-disk", dest="sizes", action="store_false",
                         help="do not measure the disk")
    args = parser.parse_args(argv)
    try:
        if args.verb == "new":
            if not args.branch and not args.ref:
                parser.error("new needs -b BRANCH (a new branch) or --from BRANCH")
            tree = create(args.path, args.branch, args.ref, build=args.build)
            log(f"ready: cd {tree}")
        elif args.verb == "adopt":
            adopt(args.path)
        elif args.verb == "clean":
            log(f"{mb(clean(args.path.resolve()))} freed in {args.path.resolve()}")
        elif args.verb == "remove":
            remove(args.path, args.delete_branch)
        else:
            return show(args.target, sizes=args.sizes)
    except (WorktreeError, OSError) as e:
        print(f"[worktree] {e}", file=sys.stderr)
        return 1
    return 0
