"""gruntz.core.store - results that every worktree of the repository shares.

    <git common dir>/gruntz/store/<kind>/<2 hex>/<key>

A lane starts from a tree another worktree has already compiled, and a merge
compiles what the lane compiled. The store keeps such results once, by the
CONTENT of everything they were made from: `key()` digests the inputs, and a
result is only ever found under exactly the inputs that made it. Nothing is
looked up by file name, time stamp or worktree.

Kept here: base objects (gruntz.graph.cc), claim fragments
(gruntz.retail_labels.source) and the per-unit declaration and constant
scans (gruntz.verify.census).

An entry is written by one rename and carries its own digest, so an entry cut
short by a full disk or a killed process is a miss. A store that cannot be
written is no error: the caller has its result already. `prune()` keeps the
store under LIMIT, dropping what was used longest ago.

$GRUNTZ_STORE names another directory; `off` turns the store off.
"""

from __future__ import annotations

import hashlib
import os
import time
from pathlib import Path

ENV = "GRUNTZ_STORE"
LIMIT = 768 * 1024 * 1024
#: `prune_sometimes` looks at the store's size at most this often.
PRUNE_EVERY = 3600.0
_DIGEST = 32


def root() -> Path | None:
    """The store's directory, or None when it is off."""
    value = os.environ.get(ENV)
    if value == "off":
        return None
    if value:
        return Path(value)
    from gruntz.core.checkout import shared_dir
    try:
        return shared_dir() / "store"
    except RuntimeError:
        return None


def key(*parts) -> str:
    """One digest of every input, each part's own extent included."""
    digest = hashlib.sha256()
    for part in parts:
        data = part if isinstance(part, bytes) else repr(part).encode()
        digest.update(b"%d:" % len(data))
        digest.update(data)
    return digest.hexdigest()


def _path(base: Path, kind: str, name: str) -> Path:
    return base / kind / name[:2] / name


def get(kind: str, name: str) -> bytes | None:
    base = root()
    if base is None:
        return None
    path = _path(base, kind, name)
    try:
        data = path.read_bytes()
    except OSError:
        return None
    body = data[_DIGEST:]
    if hashlib.sha256(body).digest() != data[:_DIGEST]:
        path.unlink(missing_ok=True)
        return None
    try:
        os.utime(path)                 # what `prune` sorts by
    except OSError:
        pass
    return body


def put(kind: str, name: str, body: bytes) -> bool:
    """Keep `body`; False when the store is off or cannot be written."""
    base = root()
    if base is None:
        return False
    path = _path(base, kind, name)
    fresh = path.with_name(f".{name}.{os.getpid()}")
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        fresh.write_bytes(hashlib.sha256(body).digest() + body)
        fresh.replace(path)
        return True
    except OSError:
        try:
            fresh.unlink(missing_ok=True)
        except OSError:
            pass
        return False


def _entries(base: Path):
    for path in base.glob("*/*/*"):
        try:
            stat = path.stat()
        except OSError:
            continue
        yield stat.st_mtime, stat.st_size, path


def size() -> tuple[int, int]:
    """(entries, bytes)."""
    base = root()
    if base is None or not base.is_dir():
        return 0, 0
    sizes = [n for _t, n, _p in _entries(base)]
    return len(sizes), sum(sizes)


def prune(limit: int = LIMIT) -> tuple[int, int]:
    """Drop the entries used longest ago until the rest fit; (entries, bytes)
    dropped. A third of the limit is freed, so it does not run every time."""
    base = root()
    if base is None or not base.is_dir():
        return 0, 0
    found = sorted(_entries(base))
    total = sum(n for _t, n, _p in found)
    if total <= limit:
        return 0, 0
    dropped = freed = 0
    for _mtime, count, path in found:
        if total - freed <= limit * 2 // 3:
            break
        path.unlink(missing_ok=True)
        dropped, freed = dropped + 1, freed + count
    return dropped, freed


def prune_sometimes() -> None:
    """`prune`, when the last look is an hour old. Called after a build."""
    base = root()
    if base is None or not base.is_dir():
        return
    stamp = base / ".pruned"
    try:
        if stamp.exists() and time.time() - stamp.stat().st_mtime < PRUNE_EVERY:
            return
        stamp.touch()
        prune()
    except OSError:
        pass
