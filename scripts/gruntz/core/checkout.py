"""gruntz.core.checkout - which checkout a command runs in, and what its
repository shares between worktrees.

    common_dir()   <main checkout>/.git, for the main checkout and every
                   linked worktree alike; read from the files git keeps, so a
                   compile edge does not start a git process for it
    shared_dir()   <common dir>/gruntz: the store of compile results, the
                   compile slots and the landing queue live there
    reenter(...)   start the command again with the code of the checkout the
                   caller stands in

The last one exists because several things name a checkout and they can name
different ones: the directory, $GRUNTZ_DIR, $PYTHONPATH and $WINEPREFIX. A dev shell
entered in the main checkout exports the others for the main checkout, so
`gruntz` typed in a worktree used to run the main checkout's tools on the
worktree's files (or build the main checkout). The directory always wins.
"""

from __future__ import annotations

import os
from pathlib import Path

from gruntz.core.paths import REPO

#: Set on the restarted command, so a tree without this module's code cannot
#: make the restart loop.
_REENTERED = "GRUNTZ_REENTERED"


def common_dir(repo: Path = REPO) -> Path:
    """The git directory every worktree of `repo` shares."""
    dot_git = Path(repo) / ".git"
    if dot_git.is_dir():
        return dot_git.resolve()
    try:
        text = dot_git.read_text()
    except OSError as e:
        raise RuntimeError(f"{repo} is not a git checkout: {e}") from e
    own = Path(text.partition("gitdir:")[2].strip())
    if not own.is_absolute():
        own = Path(repo) / own
    try:
        common = (own / "commondir").read_text().strip()
    except OSError:
        return own.resolve()            # a submodule: its directory is its own
    return (own / common).resolve()


def shared_dir(repo: Path = REPO) -> Path:
    return common_dir(repo) / "gruntz"


def checkout_of(path: Path) -> Path | None:
    """The gruntz checkout `path` lies in, or None."""
    path = Path(path).resolve()
    return next((p for p in (path, *path.parents)
                 if (p / "scripts/gruntz/cli.py").is_file()), None)


def reenter(argv: list[str]) -> None:
    """Replace this process by the same command run with the code of the
    checkout the current directory is in, when that is not the code running
    now. Returns when nothing has to change."""
    import sys
    here = checkout_of(Path.cwd())
    running = Path(__file__).resolve().parents[3]
    if here is None:
        return
    own = {"GRUNTZ_DIR": str(here)}
    # The shell's prefix is its checkout's; any other (a game's, a test's) is
    # somebody's deliberate choice.
    if os.environ.get("WINEPREFIX", "/build/wineprefix").endswith("/build/wineprefix"):
        own["WINEPREFIX"] = str(here / "build/wineprefix")
    if here == running or os.environ.get(_REENTERED) == str(here):
        os.environ.update(own)
        return
    env = {**os.environ, **own}
    rest = [p for p in env.get("PYTHONPATH", "").split(os.pathsep)
            if p and Path(p).resolve() != running / "scripts"]
    env["PYTHONPATH"] = os.pathsep.join([str(here / "scripts"), *rest])
    env[_REENTERED] = str(here)
    sys.stdout.flush()
    sys.stderr.flush()
    os.execve(sys.executable, [sys.executable, "-m", "gruntz", *argv], env)
