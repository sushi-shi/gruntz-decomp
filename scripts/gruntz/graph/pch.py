"""gruntz.graph.pch - a project's precompiled header.

    [pch.gruntz]                          # config/units.toml
    header = "Gruntz/StdAfx.h"            # as the sources, /Yc and /Yu spell it
    source = "src/Gruntz/StdAfx.cpp"      # the file that only includes it

    [[unit]]
    ...
    pch = "gruntz"                        # compiled with /Yu against it

    [[unit]]
    ...
    pch = "auto"                          # compiled with /YX: no table row

A unit with `pch = "auto"` is compiled as Monolith's static library projects
were (`/YX`, the wizard's setting in every surviving .dsp): cl precompiles
every header the source includes before its first declaration, into an image
of the unit's own that is made again with each compile.

A unit with any other `pch` is compiled as its project compiled it: the header is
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

Beside each image stands `<image>.made-from`, the digest of what it was made
from (gruntz.graph.inputs). An image holds addresses and times, so its bytes
differ between two makings of one header; the digest is what an object made
from it is known by.
"""

from __future__ import annotations

import fcntl
import os
from pathlib import Path

from gruntz.core.paths import BUILD, REPO

#: Repo-relative directory of the images.
DIR = "build/pch"
#: The `pch` value of a unit whose own headers are precompiled (/YX).
AUTO = "auto"


def table(manifest: dict | None = None) -> dict[str, dict]:
    """{project: {header, source}} from config/units.toml."""
    if manifest is None:
        from gruntz.manifest import load
        manifest = load()
    return dict(manifest.get("pch", {}))


def check(manifest: dict) -> None:
    """Reject a manifest whose [pch] rows or `pch` keys cannot be built."""
    projects = table(manifest)
    if AUTO in projects:
        raise SystemExit(f"config/units.toml: [pch.{AUTO}] is reserved for /YX")
    for name, spec in projects.items():
        for key in ("header", "source"):
            if key not in spec:
                raise SystemExit(f"config/units.toml: [pch.{name}] is missing '{key}'")
        if not (REPO / spec["source"]).is_file():
            raise SystemExit(f"config/units.toml: [pch.{name}] source "
                             f"{spec['source']} does not exist")
    for unit in manifest.get("unit", []):
        name = unit.get("pch")
        if name is not None and name != AUTO and name not in projects:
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
    """The flags of a unit: `/Yu` from a project's image, or `/YX` into
    `image_file` for header AUTO (the caller gives a path that does not exist
    yet, so the compile is the one that makes the image)."""
    from gruntz.tool.wine import winepath
    where = f"/Fp{winepath(Path(image_file).resolve())}"
    return ["/YX", where] if header == AUTO else [f"/Yu{header}", where]


def made_from(image_file: Path | str) -> Path:
    image_file = Path(image_file)
    return image_file.with_name(image_file.name + ".made-from")


def image_digest(image_file: Path | str) -> str | None:
    """What an image was made from, or None when nothing says."""
    try:
        return made_from(image_file).read_text().strip() or None
    except OSError:
        return None


def create(source: Path | str, image_file: Path | str, header: str,
           flags: list[str], *, names_in_front: int = 0) -> None:
    """Precompile `header` through `source` into `image_file`.

    The image appears by one rename, so a unit compiled at the same moment
    reads either the old one or the new one and never a half-written file.
    """
    from gruntz.core import slots
    from gruntz.graph import inputs
    from gruntz.names_in_front.compiler import flag
    from gruntz.tool import cl

    image_file = Path(image_file).resolve()
    image_file.parent.mkdir(parents=True, exist_ok=True)
    rel = inputs.relative(source)
    def digest() -> str | None:
        return rel and inputs.image_key(rel, header, flags, names_in_front)
    key, label = digest(), made_from(image_file)
    staged = image_file.with_name(f".{image_file.name}.{os.getpid():08d}")
    obj = staged.with_suffix(".obj")
    try:
        with slots.hold():
            cl.compile(source, obj, [*flags, *flag(names_in_front),
                                     *create_flags(header, staged)])
        label.unlink(missing_ok=True)
        staged.replace(image_file)
        if key and digest() == key:
            label.write_text(key + "\n")
    finally:
        staged.unlink(missing_ok=True)
        obj.unlink(missing_ok=True)


def for_unit(unit: str, *, names_in_front: int = 0) -> tuple[str, Path | None] | None:
    """(header, image) that compiles `unit` as the build does, with the image
    made first when it is missing or older than what it is made from. None
    for a unit without `pch`; (AUTO, None) for a /YX unit, whose image
    `gruntz.graph.cc.compile_unit` makes beside the object it stages.

    For the tools that compile a unit outside the ninja graph: they must start
    from the same image, or they score another compiler state.
    """
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import by_unit, flag_profiles, load

    spec = by_unit()[unit]
    project = spec.get("pch")
    if project is None:
        return None
    if project == AUTO:
        return AUTO, None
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
    if found and found[0] == AUTO:
        # A fresh image per compile: one path per process, emptied first,
        # and what an earlier process left there is cleared after an hour.
        import time
        folder = BUILD / "pch" / "auto"
        folder.mkdir(parents=True, exist_ok=True)
        for old in folder.glob("*.pch"):
            if time.time() - old.stat().st_mtime > 3600:
                old.unlink(missing_ok=True)
        fresh = folder / f"{unit}.{os.getpid():08d}.pch"
        fresh.unlink(missing_ok=True)
        return use_flags(AUTO, fresh)
    return use_flags(*found) if found else []
