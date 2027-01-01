"""gruntz.verify.tu_store - a scan of every translation unit, kept per unit.

    results = scan("decl", worker, jobs, modules=[...], processes=12)

The declaration census, the constant census and the layout harvest each parse
all project units with libclang: one to three minutes of every processor. Most
of it repeats. One edited source changes one unit, and a lane starts from a
tree whose units another worktree has parsed. So each unit's result is kept in
the repository's store (gruntz.core.store) under the digest of what the parse
read: the unit's include closure, its flags, libclang, the SDK headers and the
text of the modules that do the scan.

clang names an unnamed type by the file it stands in, so a result may quote
the checkout's own path. It is cut out where the unit is parsed: a result
names every project file relative to the checkout, whether it was stored or
not. Results are stored only when their digest is the same after the scan, and
an error is never stored.
"""

from __future__ import annotations

import gc
import os
import pickle
import zlib
from concurrent.futures import ProcessPoolExecutor
from dataclasses import fields, is_dataclass, replace
from pathlib import Path
from typing import NamedTuple

from gruntz.core import slots, store
from gruntz.core.paths import REPO
from gruntz.graph import inputs


class Job(NamedTuple):
    source: str          # repo-relative
    flags: list          # every argument of the parse
    payload: object      # what the worker is given


def relocate(value, old: str, new: str):
    """`value` with `old` replaced by `new` in every string it holds."""
    if isinstance(value, str):
        return value.replace(old, new) if old in value else value
    if isinstance(value, tuple):
        parts = [relocate(part, old, new) for part in value]
        return type(value)(*parts) if hasattr(value, "_fields") else tuple(parts)
    if isinstance(value, list):
        return [relocate(part, old, new) for part in value]
    if isinstance(value, dict):
        return {relocate(k, old, new): relocate(v, old, new)
                for k, v in value.items()}
    if isinstance(value, (set, frozenset)):
        return type(value)(relocate(part, old, new) for part in value)
    if is_dataclass(value):
        return replace(value, **{f.name: relocate(getattr(value, f.name), old, new)
                                 for f in fields(value)})
    return value


def pack(value) -> bytes:
    return zlib.compress(pickle.dumps(value, pickle.HIGHEST_PROTOCOL), 1)


def unpack(data: bytes):
    return pickle.loads(zlib.decompress(data))


def _keys(kind: str, jobs: list[Job], modules: tuple[str, ...]) -> list[str]:
    home = str(REPO)
    reading = inputs.Inputs()
    tools = inputs.tools((*modules, "verify/tu_store.py", "graph/compdb.py"))
    return [store.key(kind, tools, inputs.toolchain(), os.environ.get("LIBCLANG_PATH"),
                      job.source, [str(flag).replace(home, "@") for flag in job.flags],
                      reading.closure(job.source)) for job in jobs]


def _run(task):
    """In a worker process: one unit's result without the checkout's path."""
    worker, payload = task
    with slots.hold():
        result = worker(payload)
    home = f"{REPO}/"
    if home.encode() in pickle.dumps(result, pickle.HIGHEST_PROTOCOL):
        result = relocate(result, home, "")
    return result


def scan(kind: str, worker, jobs: list[Job], *, modules, failed,
         processes: int = 1) -> list:
    """`worker(job.payload)` of every job, in order, from the store where it
    has them. `failed(result)` says that a result is an error."""
    keys = _keys(kind, jobs, tuple(modules))
    results: list = [None] * len(jobs)
    missing = []
    # Millions of small tuples that all stay: the collector finds nothing.
    collecting = gc.isenabled()
    gc.disable()
    try:
        for index, key in enumerate(keys):
            held = store.get(kind, key)
            if held is None:
                missing.append(index)
            else:
                results[index] = unpack(held)
    finally:
        if collecting:
            gc.enable()
    if missing:
        tasks = [(worker, jobs[index].payload) for index in missing]
        if processes <= 1 or len(tasks) == 1:
            found = [_run(task) for task in tasks]
        else:
            with ProcessPoolExecutor(min(processes, len(tasks))) as pool:
                found = list(pool.map(_run, tasks))
        now = _keys(kind, [jobs[index] for index in missing], tuple(modules))
        for index, result, key in zip(missing, found, now):
            results[index] = result
            if key == keys[index] and not failed(result):
                store.put(kind, key, pack(result))
    return results


def source_of(entry: dict) -> str:
    """The repo-relative source of a compilation-database entry."""
    path = Path(str(entry["file"]).replace("\\", "/"))
    return inputs.relative(path if path.is_absolute()
                           else Path(entry.get("directory") or REPO) / path) or str(path)
