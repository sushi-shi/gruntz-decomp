"""gruntz.manifest - config/units.toml, the per-TU build manifest."""

from __future__ import annotations

import tomllib
from pathlib import Path

from gruntz.core.paths import CONFIG, REPO


def load(path: Path | None = None) -> dict:
    return tomllib.load(open(path or CONFIG / "units.toml", "rb"))


def units(path: Path | None = None) -> list[dict]:
    """[{unit, source, flags}] in manifest order."""
    return list(load(path).get("unit", []))


def flag_profiles(path: Path | None = None) -> dict[str, list[str]]:
    return dict(load(path).get("flags", {}))


def by_unit(path: Path | None = None) -> dict[str, dict]:
    return {u["unit"]: u for u in units(path)}


def find_unit(name: str, rows: list[dict] | None = None) -> str:
    """The unit a person means by `name`: its stem, the path of its source (or
    the end of it), or the source's base name in any case, with or without the
    extension. A header stands for the source of the same base name. Raises
    ValueError for none or several."""
    rows = units() if rows is None else rows
    if any(row["unit"] == name for row in rows):
        return name
    path = Path(name)
    if path.is_absolute() and path.is_relative_to(REPO):
        path = path.relative_to(REPO)
    wanted = path.as_posix().lower()
    if path.suffix.lower() in (".h", ".hpp", ".inl"):
        wanted = path.stem.lower()
    found = [row for row in rows for source in (row.get("source", "").lower(),)
             if f"/{source}".endswith(f"/{wanted}")
             or f"/{source.rpartition('.')[0]}".endswith(f"/{wanted}")]
    if len(found) == 1:
        return found[0]["unit"]
    if found:
        raise ValueError(f"{name!r} is the source of {len(found)} units: " + ", ".join(
            f"{row['unit']} ({row['source']})" for row in found[:6]))
    import difflib
    known = {row["unit"]: row["unit"] for row in rows}
    known.update({Path(row["source"]).stem.lower(): row["unit"] for row in rows
                  if "source" in row})
    near = dict.fromkeys(known[k] for k in difflib.get_close_matches(
        path.stem.lower(), sorted(known), n=3))
    raise ValueError(f"unknown unit {name!r}: no unit and no source in "
                     "config/units.toml has this name"
                     + (f" (did you mean: {', '.join(near)}?)" if near else ""))


def unit_name(text: str) -> str:
    """`find_unit` as the type of an argparse argument. "" stays what it is. A
    unit called otherwise than its source is named once, so that the reader
    knows which one answers."""
    import argparse
    import sys
    if not text:
        return text
    try:
        unit = find_unit(text)
    except ValueError as error:
        raise argparse.ArgumentTypeError(str(error)) from None
    if unit != text and unit != Path(text).stem.lower():
        print(f"[unit] {text} is unit {unit} ({by_unit()[unit]['source']})",
              file=sys.stderr)
    return unit


def unit_names(text: str) -> list[str]:
    """A comma-separated list of them."""
    return [unit_name(part.strip()) for part in text.split(",") if part.strip()]
