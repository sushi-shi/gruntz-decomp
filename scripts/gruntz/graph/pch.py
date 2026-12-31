"""gruntz.graph.pch - a project's precompiled header.

    [pch.gruntz]                          # config/units.toml
    header = "Gruntz/StdAfx.h"            # as the sources, /Yc and /Yu spell it
    source = "src/Gruntz/StdAfx.cpp"      # the file that only includes it

    [[unit]]
    ...
    pch = "gruntz"                        # compiled with /Yu against it

A unit with `pch` is compiled as its project compiled it: the header is
precompiled once (`/Yc`) and every unit of the project starts from that image
(`/Yu`). cl 5.0 then writes the inline bodies of the classes inside the header
behind the unit's own functions (docs/vc5/patterns/
precompiled-header-inlines-are-emitted-last.md), and the image is part of the
compiler's state for every function of the unit.

cl refuses an image made with other code generation options, and a unit that
is told a count of names (config/exact/names-in-front.tsv) needs an image
whose names carry that count too. So there is one image per
(project, flags profile, count): build/pch/<project>.<profile>[.<count>].pch.
The ninja graph makes the ones the manifest needs; `ensure` makes any other
on demand (a trial with another count), under a lock.
"""

from __future__ import annotations

import fcntl
import os
from pathlib import Path

from gruntz.core.paths import BUILD, REPO

#: Repo-relative directory of the images.
DIR = "build/pch"


def table(manifest: dict | None = None) -> dict[str, dict]:
    """{project: {header, source}} from config/units.toml."""
    if manifest is None:
        from gruntz.manifest import load
        manifest = load()
    return dict(manifest.get("pch", {}))


def check(manifest: dict) -> None:
    """Reject a manifest whose [pch] rows or `pch` keys cannot be built."""
    projects = table(manifest)
    for name, spec in projects.items():
        for key in ("header", "source"):
            if key not in spec:
                raise SystemExit(f"config/units.toml: [pch.{name}] is missing '{key}'")
        if not (REPO / spec["source"]).is_file():
            raise SystemExit(f"config/units.toml: [pch.{name}] source "
                             f"{spec['source']} does not exist")
    for unit in manifest.get("unit", []):
        name = unit.get("pch")
        if name is not None and name not in projects:
            raise SystemExit(f"config/units.toml: unit '{unit['unit']}' names the "
                             f"unknown precompiled header '{name}' "
                             f"(defined: {sorted(projects)})")


def image(project: str, profile: str, told: int = 0) -> str:
    """Repo-relative path of one image."""
    count = f".{told}" if told else ""
    return f"{DIR}/{project}.{profile}{count}.pch"


def create_flags(header: str, image_file: Path | str) -> list[str]:
    from gruntz.tool.wine import winepath
    return [f"/Yc{header}", f"/Fp{winepath(Path(image_file).resolve())}"]


def use_flags(header: str, image_file: Path | str) -> list[str]:
    from gruntz.tool.wine import winepath
    return [f"/Yu{header}", f"/Fp{winepath(Path(image_file).resolve())}"]


def create(source: Path | str, image_file: Path | str, header: str,
           flags: list[str], *, names_in_front: int = 0) -> None:
    """Precompile `header` through `source` into `image_file`.

    The image appears by one rename, so a unit compiled at the same moment
    reads either the old one or the new one and never a half-written file.
    """
    from gruntz.names_in_front.compiler import flag
    from gruntz.tool import cl

    image_file = Path(image_file).resolve()
    image_file.parent.mkdir(parents=True, exist_ok=True)
    staged = image_file.with_name(f".{image_file.name}.{os.getpid()}")
    obj = staged.with_suffix(".obj")
    try:
        cl.compile(source, obj, [*flags, *flag(names_in_front),
                                 *create_flags(header, staged)])
        staged.replace(image_file)
    finally:
        staged.unlink(missing_ok=True)
        obj.unlink(missing_ok=True)


def for_unit(unit: str, *, names_in_front: int = 0) -> tuple[str, Path] | None:
    """(header, image) that compiles `unit` as the build does, with the image
    made first when it is missing or older than what it is made from. None
    for a unit without `pch`.

    For the tools that compile a unit outside the ninja graph: they must start
    from the same image, or they score another compiler state.
    """
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import by_unit, flag_profiles, load

    spec = by_unit()[unit]
    project = spec.get("pch")
    if project is None:
        return None
    row = table(load())[project]
    image_file = REPO / image(project, spec["flags"], names_in_front)
    inputs = [REPO / row["source"],
              *(REPO / h for h in Scanner().headers(row["source"]))]
    newest = max(p.stat().st_mtime for p in inputs if p.exists())
    image_file.parent.mkdir(parents=True, exist_ok=True)
    with open(BUILD / "pch" / ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not image_file.is_file() or image_file.stat().st_mtime < newest:
            create(REPO / row["source"], image_file, row["header"],
                   flag_profiles()[spec["flags"]], names_in_front=names_in_front)
    return row["header"], image_file


def ensure(unit: str, *, names_in_front: int = 0) -> list[str]:
    """`for_unit` as the `/Yu` flags; nothing for a unit without `pch`."""
    found = for_unit(unit, names_in_front=names_in_front)
    return use_flags(*found) if found else []
