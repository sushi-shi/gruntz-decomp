"""gruntz.sibling.objects - the functions of one of our compiled objects.

Each function body is cut at the next function symbol of its section, its
trailing fill dropped, and the four bytes at every COFF relocation site
wildcarded: exactly the fields the linker fills, so the pattern finds the
body in any image linked from the same code.
"""

from __future__ import annotations

import struct
from pathlib import Path
from typing import NamedTuple

from gruntz.core.coff import IMAGE_SCN_CNT_CODE
from gruntz.delink.coffx import Obj
from gruntz.sibling.mask import Pattern, make_pattern, reloc_mask, strip_padding

_FUNCTION_TYPE = 0x20
_EXTERNAL, _STATIC = 2, 3


class ObjectFunction(NamedTuple):
    name: str
    pattern: Pattern


def object_functions(path: Path | str) -> list[ObjectFunction]:
    """Every function symbol defined in a code section, with its pattern."""
    obj = Obj(path)
    by_section: dict[int, list[tuple[int, str]]] = {}
    for index, value, section in obj.iter_symbols():
        if not 1 <= section <= obj.nsec:
            continue
        if not obj.section_table[section - 1]["characteristics"] & IMAGE_SCN_CNT_CODE:
            continue
        kind, storage = struct.unpack_from(
            "<HB", obj.buf, obj.symptr + index * 18 + 14)
        if kind == _FUNCTION_TYPE and storage in (_EXTERNAL, _STATIC):
            by_section.setdefault(section, []).append((value, obj.sym_name(index)))
    out = []
    for section, symbols in sorted(by_section.items()):
        payload = obj.section_payload(section)
        sites = sorted(obj.relocations(section))
        symbols.sort()
        for i, (value, name) in enumerate(symbols):
            later = [v for v, _n in symbols[i + 1:] if v > value]
            body = strip_padding(payload[value:later[0] if later else len(payload)])
            mask = reloc_mask(len(body), [s - value for s in sites
                                          if value - 3 <= s < value + len(body)])
            out.append(ObjectFunction(name, make_pattern(body, mask)))
    return out
