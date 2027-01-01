"""gruntz lane - one worker, one worktree, one list of files.

    gruntz lane new NAME FILE... [--cut] [--from REF] [--path PATH]
    gruntz lane status
    gruntz lane allow FILE... --reason TEXT
    gruntz lane check [--staged]

Workers that run beside each other must not touch the same files. `new` makes
a worktree (gruntz.worktree) on branch `lane/NAME` and writes the lane's files
into it:

    .lane/name          NAME
    .lane/files.txt     the files the lane owns, one per line
    .lane/allowed.txt   files added later, with the reason

None of it is tracked. The pre-commit hook reads the list: in a lane it lets
through those files and `config/reviews/pending/NAME.*`, and nothing else - no
README.md, no score ledger, no review list, which a landing writes. In every
worktree it refuses a tracked `build`. So `git add -A` in a lane is harmless.

`--cut` takes .cpp files and adds the headers that belong with them: of the
same stem, or included by these files only. A file that is in the list of
another lane's worktree is refused (and, as a header of a cut, left out).

`allow` is for the one-line fix in a foreign file that the lane's change needs
to compile. `check` names the files a lane touched without owning them, in its
commits (`gruntz land` asks the same) or, with --staged, in the index.
`status` lists the lanes: branch, base, commits, state, disk, files, verdicts.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

from gruntz import worktree
from gruntz.core.paths import REPO

FOLDER = ".lane"
PENDING = "config/reviews/pending"
HEADERS = (".h", ".hpp", ".inl")
_INCLUDE = re.compile(r'#\s*include\s*[<"]([A-Za-z0-9_]+/[A-Za-z0-9_./]+)[>"]')
_NAME = re.compile(r"[a-z0-9][a-z0-9-]*")


class LaneError(RuntimeError):
    pass


def name_of(tree: Path) -> str | None:
    try:
        return (tree / FOLDER / "name").read_text().strip() or None
    except OSError:
        return None


def files_of(tree: Path) -> set[str]:
    """The files the lane in `tree` may commit, without its pending files."""
    out: set[str] = set()
    for listing in ("files.txt", "allowed.txt"):
        try:
            lines = (tree / FOLDER / listing).read_text().splitlines()
        except OSError:
            continue
        out.update(line.split("\t", 1)[0].strip() for line in lines
                   if line.strip() and not line.startswith("#"))
    return out


def lanes() -> dict[str, Path]:
    """{name: worktree} of every lane that exists."""
    out = {}
    for entry in worktree.worktrees():
        name = name_of(entry["path"])
        if name:
            out[name] = entry["path"]
    return out


def strays(paths, files: set[str], name: str) -> list[str]:
    """The paths a lane touched and does not own."""
    own = f"{PENDING}/{name}."
    return sorted(path for path in paths
                  if path not in files and not path.startswith(own))


def advice(path: str) -> str:
    """What to do about one file a lane may not commit."""
    if path == "README.md":
        return "written by the landing: git restore --staged --worktree README.md"
    if path.startswith("config/reviews/"):
        return f"written by the landing from {PENDING}/<lane>.tsv"
    if path in ("config/match_baseline.tsv", "docs/todos/state-drops.tsv",
                "docs/todos/syntactic-recovery.tsv"):
        return f"written by the landing; a lane writes {PENDING}/<lane>.state-drops.tsv"
    if path == "build" or path.startswith(("build/", FOLDER)):
        return "never tracked: git rm --cached -r"
    return "another lane's: propose it, or `gruntz lane allow FILE --reason ...`"


def outside(tree: Path, target: str) -> list[str]:
    """Files the lane's commits touch outside its list; empty for a worktree
    that is no lane."""
    name = name_of(tree)
    if name is None:
        return []
    changed = worktree.git(tree, "diff", "--name-only", "--no-renames",
                           f"{target}...HEAD").split()
    return strays(changed, files_of(tree), name)


# --------------------------------------------------------------------------- #
# the cut
# --------------------------------------------------------------------------- #
def family(sources: list[str], texts: dict[str, str], taken: set[str]) -> list[str]:
    """The sources and the headers that belong with them.

    `texts` holds every project source and header. A header belongs when it
    has the stem of one of the sources (or begins with a stem of six letters
    or more), or when nothing outside the family includes it; a header drawn
    in may draw in others.
    """
    headers = [path for path in texts
               if path.endswith(HEADERS) and path.count("/") >= 2
               and Path(path).name.lower() != "stdafx.h"]
    users: dict[str, set[str]] = {path: set() for path in headers}
    for path, text in texts.items():
        for name in _INCLUDE.findall(text):
            if f"include/{name}" in users:
                users[f"include/{name}"].add(path)
    stems = {Path(path).stem.lower() for path in sources}
    mine = set(sources)
    grew = True
    while grew:
        grew = False
        for header in headers:
            if header in mine or header in taken:
                continue
            stem = Path(header).stem.lower()
            used = users[header]
            if (stem in stems or (used and used <= mine)
                    or any(len(s) >= 6 and stem.startswith(s) for s in stems)):
                mine.add(header)
                grew = True
    return sorted(mine)


def project_texts(ref: str) -> dict[str, str]:
    """{path: text} of every file below src/ and include/ at `ref`."""
    names = [path for path in worktree.git(
        REPO, "ls-tree", "-r", "--name-only", ref, "src", "include").split()
        if path.endswith((".cpp", ".c", *HEADERS))]
    done = subprocess.run(["git", "cat-file", "--batch"], cwd=REPO, check=True,
                          input="".join(f"{ref}:{name}\n" for name in names).encode(),
                          stdout=subprocess.PIPE).stdout
    out, at = {}, 0
    for name in names:
        end = done.index(b"\n", at)
        size = int(done[at:end].split()[2])
        out[name] = done[end + 1:end + 1 + size].decode("utf-8", "replace")
        at = end + 1 + size + 1
    return out


# --------------------------------------------------------------------------- #
# the verbs
# --------------------------------------------------------------------------- #
def new(name: str, files: list[str], *, cut: bool, ref: str, path: Path | None,
        build: bool) -> Path:
    if not _NAME.fullmatch(name):
        raise LaneError(f"lane name {name!r}: lower-case letters, digits and dashes")
    others = lanes()
    if name in others:
        raise LaneError(f"lane {name} exists in {others[name]}")
    tracked = set(worktree.git(REPO, "ls-tree", "-r", "--name-only", ref).split("\n"))
    unknown = [file for file in files if file not in tracked]
    if unknown:
        raise LaneError(f"not in {ref}: {', '.join(unknown)} (paths from the "
                        "checkout's top)")
    owners = {file: lane for lane, tree in others.items() for file in files_of(tree)}
    clash = [f"{file} ({owners[file]})" for file in files if file in owners]
    if clash:
        raise LaneError("in another lane's list: " + ", ".join(clash))
    if cut:
        strange = [file for file in files if not file.endswith((".cpp", ".c"))]
        if strange:
            raise LaneError(f"--cut takes source files, not {', '.join(strange)}")
        files = family(files, project_texts(ref), set(owners))
    main = worktree.worktrees()[0]["path"]
    tree = worktree.create(path or main.parent / f"{main.name}-lane-{name}",
                           f"lane/{name}", ref, build=build)
    folder = tree / FOLDER
    folder.mkdir()
    (folder / "name").write_text(name + "\n")
    (folder / "files.txt").write_text("\n".join(sorted(set(files))) + "\n")
    return tree


def allow(tree: Path, files: list[str], reason: str) -> None:
    name = name_of(tree)
    if name is None:
        raise LaneError(f"{tree} is no lane")
    for other, place in lanes().items():
        taken = files_of(place) & set(files) if other != name else set()
        if taken:
            raise LaneError(f"lane {other} owns {', '.join(sorted(taken))}: "
                            "write a proposal instead")
    with (tree / FOLDER / "allowed.txt").open("a") as stream:
        for file in files:
            stream.write(f"{file}\t{' '.join(reason.split())}\n")


def check(tree: Path, target: str, staged: bool) -> list[str]:
    name = name_of(tree)
    if name is None:
        raise LaneError(f"{tree} is no lane (no {FOLDER}/name)")
    if staged:
        paths = worktree.git(tree, "diff", "--cached", "--name-only",
                             "--no-renames").split()
        return strays(paths, files_of(tree), name)
    return outside(tree, target)


def verdict_rows(tree: Path, name: str) -> int:
    try:
        lines = (tree / PENDING / f"{name}.tsv").read_text().splitlines()
    except OSError:
        return 0
    return sum(1 for line in lines if line.strip()
               and not line.startswith(("#", "list\t")))


def status(target: str) -> int:
    found = lanes()
    if not found:
        print("no lanes (`gruntz lane new NAME FILE...`)")
        return 0
    entries = {entry["path"]: entry for entry in worktree.worktrees()}
    print(f"{'lane':<26} {'base':<10} {'ahead':>5} {'behind':>6} {'state':<9} "
          f"{'disk':>8} {'files':>5} {'verdicts':>8}  last commit")
    for name, tree in sorted(found.items()):
        row = worktree.describe(entries[tree], target)
        base = worktree.git(tree, "merge-base", target, "HEAD").strip()[:9]
        last = worktree.git(tree, "log", "-1", "--format=%cr: %s").strip()
        print(f"{name:<26} {base:<10} {row['ahead']:>5} {row['behind']:>6} "
              f"{'clean' if not row['changed'] else str(row['changed']) + ' files':<9} "
              f"{worktree.mb(worktree.disk(tree)[0]):>8} {len(files_of(tree)):>5} "
              f"{verdict_rows(tree, name):>8}  {last[:70]}")
        notes = list(row["notes"])
        stray = outside(tree, target)
        if stray:
            notes.append(f"commits touch {len(stray)} file(s) outside the lane: "
                         + ", ".join(stray[:4]))
        for note in notes:
            print(f"    {note}")
        print(f"    {row['branch']} in {tree}")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="gruntz lane", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--target", default="main", help=argparse.SUPPRESS)
    verbs = parser.add_subparsers(dest="verb", required=True)
    make = verbs.add_parser("new", help="a worktree, a branch and a file list")
    make.add_argument("name")
    make.add_argument("files", nargs="+", metavar="FILE")
    make.add_argument("--cut", action="store_true",
                      help="FILEs are sources; add the headers of their classes")
    make.add_argument("--from", dest="ref", default="main", metavar="REF")
    make.add_argument("--path", type=Path, help="where (default: beside the main "
                      "checkout, <checkout>-lane-NAME)")
    make.add_argument("--no-build", dest="build", action="store_false")
    verbs.add_parser("status", help="every lane")
    more = verbs.add_parser("allow", help="let this lane commit another file")
    more.add_argument("files", nargs="+", metavar="FILE")
    more.add_argument("--reason", required=True)
    look = verbs.add_parser("check", help="files touched outside the lane's list")
    look.add_argument("--staged", action="store_true", help="of the index")
    args = parser.parse_args(argv)
    try:
        if args.verb == "new":
            tree = new(args.name, args.files, cut=args.cut, ref=args.ref,
                       path=args.path, build=args.build)
            print(f"[lane] {args.name}: {len(files_of(tree))} file(s) in "
                  f"{tree}/{FOLDER}/files.txt")
            print(f"[lane] worker: work in {tree} on branch lane/{args.name}; "
                  "read docs/cleanup/lane-brief.md there")
        elif args.verb == "allow":
            allow(REPO, args.files, args.reason)
        elif args.verb == "check":
            found = check(REPO, args.target, args.staged)
            for path in found:
                print(f"[lane] {path}: {advice(path)}", file=sys.stderr)
            return 1 if found else 0
        else:
            return status(args.target)
    except (LaneError, worktree.WorktreeError) as e:
        print(f"[lane] {e}", file=sys.stderr)
        return 1
    return 0
