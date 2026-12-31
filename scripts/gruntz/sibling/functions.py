"""gruntz.sibling.functions - the retail functions that can be compared.

Extents come from the source label macros (`RVA`, `RVA_COMPGEN`,
`RVA_DYNINIT` all state an exact size); unit, name and MAX come from
`config/match_baseline.tsv`. A baseline row without a sized label (the zlib
provider rows) has no extent here and is not listed.
"""

from __future__ import annotations

import re
from typing import NamedTuple

from gruntz.core.paths import REPO
from gruntz.retail_labels.source import blank_comments
from gruntz.verify.baseline import load as load_baseline

_SIZED_LABEL = re.compile(
    r"\b(RVA_COMPGEN|RVA_DYNINIT|RVA)\s*\(\s*(0x[0-9a-fA-F]+)\s*,"
    r"\s*(0x[0-9a-fA-F]+|\d+)")


class Function(NamedTuple):
    rva: int
    size: int
    macro: str     # the label macro that states the extent
    unit: str      # '' when no baseline row carries this rva
    name: str
    best: float | None     # MAX


def label_extents() -> dict[int, tuple[int, str]]:
    """{rva: (size, macro)} over src/ and include/, comments blanked. A plain
    `RVA` wins where two macros pin one address."""
    out: dict[int, tuple[int, str]] = {}
    for base in ("src", "include"):
        root = REPO / base
        if not root.is_dir():
            continue
        for path in sorted(root.rglob("*")):
            if path.suffix not in (".cpp", ".h") or path.name == "rva.h":
                continue
            raw = path.read_text(errors="replace")
            if "RVA" not in raw:
                continue
            for m in _SIZED_LABEL.finditer(blank_comments(raw)):
                rva, size = int(m.group(2), 16), int(m.group(3), 0)
                if size and (rva not in out or m.group(1) == "RVA"):
                    out[rva] = (size, m.group(1))
    return out


def load() -> list[Function]:
    """Every labelled function, ascending by rva, joined to its baseline row."""
    rows = {f["addr"]: (unit, name, f["best"])
            for (unit, name), f in load_baseline().items()
            if f["addr"] is not None}
    out = []
    for rva, (size, macro) in sorted(label_extents().items()):
        unit, name, best = rows.get(rva, ("", "", None))
        out.append(Function(rva, size, macro, unit, name, best))
    return out


def resolve(token: str, functions: list[Function], image_base: int) -> Function:
    """One function from a hex address (RVA or VA) or a mangled name (exact,
    else a unique substring). Raises LookupError with the reason."""
    try:
        value = int(token, 16)
    except ValueError:
        value = None
    if value is not None:
        if value >= image_base:
            value -= image_base
        hit = [f for f in functions if f.rva == value] or \
              [f for f in functions if f.rva < value < f.rva + f.size]
        if hit:
            return hit[0]
        if token.lower().startswith("0x") or not any(token in f.name
                                                     for f in functions):
            raise LookupError(f"0x{value:x} is inside no labelled function")
    hit =[f for f in functions if f.name == token] or \
          [f for f in functions if token in f.name]
    if len(hit) == 1:
        return hit[0]
    if not hit:
        raise LookupError(f"no labelled function is named {token!r}")
    shown = "\n".join(f"  0x{f.rva:x}  {f.name}" for f in hit[:12])
    raise LookupError(f"{token!r} names {len(hit)} functions:\n{shown}")
