"""gruntz.verify.census - shared plumbing of the whole-tree libclang censuses.

The cleanup lists (`verify globals`, `verify names`, `verify constants
--ledger`) each parse every project translation unit.  This module owns what
they share: which translation units those are, the worker pool, and a result
cache keyed on the source tree.

Translation units come from the compilation database, which belongs to one
checkout.  A database written for ANOTHER checkout (a worktree whose `build/`
links to a sibling's) supplies only its shared flag set; the unit list then
comes from this checkout's `config/units.toml`, and every file the two
disagree on is reported.  Nothing here writes the database.
"""

from __future__ import annotations

import json
import pickle
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from gruntz.core.paths import BUILD, REPO

CDB = BUILD / "clangd/compile_commands.json"
REVIEWS = BUILD / "gen/reviews"
SOURCE_EXTENSIONS = {".cpp", ".cc", ".cxx", ".c", ".h", ".hpp", ".inl", ".rc"}


def _is_project_cpp(name: str) -> bool:
    name = name.replace("\\", "/")
    return name.startswith("src/") and name.endswith(".cpp")


def _rebase(entry: dict, old: str, new: str) -> dict:
    out = dict(entry)
    out["directory"] = new
    if "arguments" in entry:
        out["arguments"] = [arg.replace(old, new) for arg in entry["arguments"]]
    if "command" in entry:
        out["command"] = entry["command"].replace(old, new)
    return out


def _retarget(template: dict, source: str) -> dict:
    """`template` with its one source argument replaced by `source`."""
    old = template["file"]
    out = dict(template)
    out["file"] = source
    if "arguments" in template:
        out["arguments"] = [source if arg == old else arg
                            for arg in template["arguments"]]
    if "command" in template:
        out["command"] = template["command"].replace(old, source)
    return out


def manifest_sources(repo: Path = REPO) -> list[str]:
    from gruntz import manifest
    return [unit["source"] for unit in manifest.units(repo / "config/units.toml")
            if _is_project_cpp(unit["source"])]


def project_entries(cdb: Path = CDB, *, repo: Path = REPO, sources=None):
    """(entries, notes, fatal) for every project C++ translation unit.

    `notes` name each disagreement between the database and this checkout;
    `fatal` is set when a translation unit cannot be parsed at all.
    """
    if not Path(cdb).is_file():
        return [], [], f"{cdb}: no compile database; run gruntz configure"
    entries = [entry for entry in json.loads(Path(cdb).read_text())
               if _is_project_cpp(str(entry["file"]))]
    if not entries:
        return [], [], f"{cdb}: no project C++ translation units"
    wanted = list(manifest_sources(repo) if sources is None else sources)
    notes = []
    home = Path(entries[0].get("directory") or repo)
    foreign = home.resolve() != repo.resolve()
    by_file = {str(entry["file"]).replace("\\", "/"): entry for entry in entries}
    if foreign:
        entries = [_rebase(entry, str(home), str(repo)) for entry in entries]
        by_file = {str(entry["file"]).replace("\\", "/"): entry
                   for entry in entries}
        notes.append(f"{cdb} was written for {home}; its flag set is reused "
                     f"with this checkout's unit list")
    out = []
    missing = [source for source in wanted if source not in by_file]
    stale = sorted(name for name in by_file if name not in set(wanted))
    template = entries[0]
    for source in wanted:
        if not (repo / source).is_file():
            return [], notes, f"{source}: listed in config/units.toml, not on disk"
        entry = by_file.get(source)
        if entry is None:
            if not foreign:
                return [], notes, (
                    f"{source}: no compile database entry; regenerate with "
                    f"python3 -m gruntz.graph.compdb")
            entry = _retarget(template, source)
        out.append(entry)
    if missing:
        notes.append(f"{len(missing)} unit(s) of this checkout have no entry "
                     f"in the database (flags reused): "
                     + ", ".join(missing[:6]) + (" ..." if len(missing) > 6 else ""))
    if stale:
        notes.append(f"{len(stale)} database entr(ies) name no unit of this "
                     f"checkout (ignored): "
                     + ", ".join(stale[:6]) + (" ..." if len(stale) > 6 else ""))
    return out, notes, ""


def run_pool(function, payloads, jobs: int):
    """Results of `function` over `payloads`, in order."""
    if jobs <= 1:
        return [function(payload) for payload in payloads]
    with ProcessPoolExecutor(max_workers=jobs) as pool:
        return list(pool.map(function, payloads))


def source_stamp(repo: Path = REPO) -> dict:
    """Size and mtime of every project source file."""
    return {str(path.relative_to(repo)): (path.stat().st_mtime_ns, path.stat().st_size)
            for root in (repo / "src", repo / "include")
            for path in root.rglob("*")
            if path.is_file() and path.suffix in SOURCE_EXTENSIONS}


def cached(name: str, compute, *, repo: Path = REPO, extra=(), use_cache=True):
    """`compute()`, remembered under build/gen/reviews while the tree is unchanged.

    The stamp covers every project source file, this checkout's path and
    `extra` (the inputs outside `src/` and `include/`).  A tree that changes
    while `compute` runs is never cached.
    """
    path = REVIEWS / f"{name}.pkl"
    stamp = (str(repo.resolve()), source_stamp(repo), tuple(extra))
    if use_cache and path.is_file():
        try:
            with path.open("rb") as stream:
                saved_stamp, value = pickle.load(stream)
            if saved_stamp == stamp:
                return value
        except Exception:
            pass
    value = compute()
    if use_cache and (str(repo.resolve()), source_stamp(repo), tuple(extra)) == stamp:
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            temporary = path.with_suffix(".tmp")
            with temporary.open("wb") as stream:
                pickle.dump((stamp, value), stream)
            temporary.replace(path)
        except OSError:
            pass
    return value


def file_signature(path: Path) -> tuple:
    try:
        stat = Path(path).stat()
    except OSError:
        return (str(path), None)
    return (str(path), stat.st_mtime_ns, stat.st_size)
