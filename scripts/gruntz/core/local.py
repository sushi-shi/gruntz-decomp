"""gruntz.core.local - settings of this machine, which no tracked file may hold.

    <git common dir>/gruntz/local.toml

One file for every worktree of the repository. A tool reads its own key and
has a command that writes it: `gruntz sibling --set-root DIR` writes

    sibling_roots = ["/where/the/builds/are"]
"""

from __future__ import annotations

import json
import os
import tomllib
from pathlib import Path

from gruntz.core.checkout import shared_dir

NAME = "local.toml"


def path() -> Path | None:
    """None outside of a git repository."""
    try:
        return shared_dir() / NAME
    except RuntimeError:
        return None


def load() -> dict:
    """Every setting; {} without a file. Raises ValueError for one that cannot
    be read, because a silent default would hide it."""
    where = path()
    if where is None or not where.is_file():
        return {}
    try:
        return tomllib.loads(where.read_text())
    except (OSError, tomllib.TOMLDecodeError) as error:
        raise ValueError(f"{where}: {error}") from None


def save(key: str, value: str | list[str]) -> Path:
    """Write one setting and keep the others."""
    where = path()
    if where is None:
        raise ValueError("no git repository to keep a local setting in")
    settings = {**load(), key: value}
    where.parent.mkdir(parents=True, exist_ok=True)
    fresh = where.with_suffix(f".{os.getpid()}.tmp")
    # a JSON string or list of strings is the same text in TOML
    fresh.write_text("# Settings of this machine (gruntz.core.local). Not tracked.\n"
                     + "".join(f"{name} = {json.dumps(held, ensure_ascii=False)}\n"
                               for name, held in sorted(settings.items())))
    fresh.replace(where)
    return where
