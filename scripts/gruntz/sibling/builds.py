"""gruntz.sibling.builds - the configured builds and where their files are.

`config/siblings.toml` names each build by sha256; no path is stored in the
repo. The files are looked up under the roots given by `--root` or the
`GRUNTZ_SIBLINGS` environment variable (several roots separated like PATH).
A root is walked once: every file whose size equals a configured build's is
hashed and the result kept in build/sibling/index.json. `--rescan` walks
again; without it a file added to a root later is not seen.
"""

from __future__ import annotations

import hashlib
import json
import os
import tomllib
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import BUILD, CONFIG

CONFIG_FILE = CONFIG / "siblings.toml"
INDEX = BUILD / "sibling/index.json"
ENV = "GRUNTZ_SIBLINGS"
FAMILIES = ("gruntz", "claw", "medieval")


class Build(NamedTuple):
    key: str
    family: str
    linked: str       # link date from the PE header, YYYY-MM-DD
    sha256: str
    file: str         # the file's name where it was found; documentation
    size: int
    note: str


class ConfigError(Exception):
    """config/siblings.toml is unreadable or malformed."""


def load(path: Path = CONFIG_FILE) -> list[Build]:
    try:
        doc = tomllib.loads(path.read_text())
    except (OSError, tomllib.TOMLDecodeError) as e:
        raise ConfigError(f"{path}: {e}") from e
    out, seen = [], set()
    for entry in doc.get("build", []):
        try:
            build = Build(entry["key"], entry["family"], entry["linked"],
                          entry["sha256"].lower(), entry["file"],
                          int(entry["size"]), entry.get("note", ""))
        except (KeyError, TypeError, ValueError) as e:
            raise ConfigError(f"{path}: bad [[build]] entry ({e!r})") from e
        if build.family not in FAMILIES:
            raise ConfigError(f"{path}: {build.key}: family {build.family!r} "
                              f"is not one of {', '.join(FAMILIES)}")
        if build.key in seen or build.sha256 in seen:
            raise ConfigError(f"{path}: {build.key}: key or sha256 repeated")
        seen.update((build.key, build.sha256))
        out.append(build)
    return out


def roots(option: list[str] | None = None) -> list[Path]:
    """The roots to search: `--root` values, else $GRUNTZ_SIBLINGS."""
    raw = option or [p for p in os.environ.get(ENV, "").split(os.pathsep) if p]
    return [Path(p).expanduser() for p in raw]


def _sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def _walk(root: Path, sizes: set[int], known: dict) -> dict:
    """{relative path: [size, mtime_ns, sha256]} for the files of `root`
    whose size is a configured one; unchanged entries of `known` are reused."""
    out = {}
    for folder, _dirs, names in os.walk(root):
        for name in names:
            path = Path(folder) / name
            try:
                st = path.stat()
            except OSError:
                continue
            if st.st_size not in sizes:
                continue
            rel = str(path.relative_to(root))
            old = known.get(rel)
            if old and old[:2] == [st.st_size, st.st_mtime_ns]:
                out[rel] = old
                continue
            try:
                out[rel] = [st.st_size, st.st_mtime_ns, _sha256(path)]
            except OSError:
                continue
    return out


def _still_there(root: Path, rel: str, entry: list) -> bool:
    try:
        st = (root / rel).stat()
    except OSError:
        return False
    return [st.st_size, st.st_mtime_ns] == entry[:2]


def find(builds: list[Build], search: list[Path],
         rescan: bool = False) -> tuple[dict[str, Path], list[str]]:
    """({key: path} for the builds found, problems worth telling the user).

    Never raises for a missing root or file: both are reported.
    """
    problems: list[str] = []
    if not search:
        return {}, [f"no sibling root: set ${ENV} or pass --root DIR"]
    try:
        index = json.loads(INDEX.read_text())
    except (OSError, ValueError):
        index = {}
    sizes = {b.size for b in builds}
    stamp = sorted(b.sha256 for b in builds)
    found: dict[str, Path] = {}
    dirty = False
    for root in search:
        if not root.is_dir():
            problems.append(f"sibling root {root} is not a directory")
            continue
        slot = index.get(str(root))
        stale = (slot is None or slot.get("builds") != stamp
                 or any(not _still_there(root, rel, e)
                        for rel, e in slot["files"].items()))
        if rescan or stale:
            slot = {"builds": stamp,
                    "files": _walk(root, sizes, (slot or {}).get("files", {}))}
            index[str(root)] = slot
            dirty = True
        by_hash = {e[2]: rel for rel, e in sorted(slot["files"].items(),
                                                  reverse=True)}
        for build in builds:
            if build.key not in found and build.sha256 in by_hash:
                found[build.key] = root / by_hash[build.sha256]
    if dirty:
        try:
            INDEX.parent.mkdir(parents=True, exist_ok=True)
            tmp = INDEX.with_suffix(f".{os.getpid()}.tmp")
            tmp.write_text(json.dumps(index, indent=1, sort_keys=True))
            tmp.replace(INDEX)
        except OSError as e:
            problems.append(f"index not saved ({e})")
    return found, problems
