"""gruntz.core.slots - one budget of busy processors for every worktree.

    with slots.hold():
        ... one compile ...

Each `gruntz build` used to size itself for a machine of its own, so eight
lanes put sixty compilers on twenty-four processors and every one of them
took several times as long. The heavy steps (a cl, a clang pass, one unit of
a declaration scan) now each take one of a fixed number of slots, counted
over all worktrees of the repository.

A slot is an flock(2) on `<git common dir>/gruntz/slots/<n>`. The kernel
releases it with its process, so a killed build cannot lose one. A process
that holds a slot (and every child of it) enters `hold` again without waiting.

`gruntz land` sets $GRUNTZ_SLOTS_FIRST: a landing holds up every other lane,
so it may also take the slots kept back for it. $GRUNTZ_SLOTS changes the
count (0: no limit).
"""

from __future__ import annotations

import contextlib
import fcntl
import os
import random
import time
from pathlib import Path

ENV, FIRST, HELD = "GRUNTZ_SLOTS", "GRUNTZ_SLOTS_FIRST", "GRUNTZ_SLOT_HELD"
#: Slots only a landing may take, as a share of the processors.
RESERVE = 4


def count() -> int:
    """Slots open to an ordinary build: one per processor."""
    value = os.environ.get(ENV)
    if value is not None and value.strip().isdigit():
        return int(value)
    return os.cpu_count() or 4


def _directory() -> Path | None:
    from gruntz.core.checkout import shared_dir
    try:
        return shared_dir() / "slots"
    except RuntimeError:
        return None


@contextlib.contextmanager
def hold(directory: Path | None = None):
    """Run the block while holding one slot."""
    total = count()
    directory = directory or _directory()
    if not total or directory is None or os.environ.get(HELD):
        yield
        return
    first = bool(os.environ.get(FIRST))
    names = list(range(total + (max(1, total // RESERVE) if first else 0)))
    try:
        directory.mkdir(parents=True, exist_ok=True)
    except OSError:                    # a read-only repository: no budget
        yield
        return
    handle = None
    pause = 0.01
    try:
        while handle is None:
            random.shuffle(names)
            for name in names:
                candidate = open(directory / f"{name:02d}", "a")
                try:
                    fcntl.flock(candidate, fcntl.LOCK_EX | fcntl.LOCK_NB)
                except OSError:
                    candidate.close()
                    continue
                handle = candidate
                break
            else:
                time.sleep(pause * random.uniform(0.5, 1.5))
                pause = min(pause * 1.5, 0.1)
        os.environ[HELD] = "1"
        try:
            yield
        finally:
            os.environ.pop(HELD, None)
    finally:
        if handle is not None:
            handle.close()


def busy(directory: Path | None = None) -> int:
    """How many slots are taken now."""
    directory = directory or _directory()
    taken = 0
    if directory is None or not directory.is_dir():
        return 0
    for path in directory.iterdir():
        with open(path, "a") as handle:
            try:
                fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError:
                taken += 1
    return taken
