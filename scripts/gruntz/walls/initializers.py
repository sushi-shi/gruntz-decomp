"""Check constant stores reached from the C++ startup table.

    gruntz walls initializers [--unit UNIT] [--json]
    gruntz walls initializers --linked EXE [--map MAP] [--json]

Compare the raw VC5 objects with retail. Follow each startup pointer and
its jump, then pair straight-line stores by destination object within a TU.
Check declaration order independently of the bytes. A helper's compiler
ordinal and the order of its destination in .bss are both irrelevant here.
"""

from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
import json
from pathlib import Path
import struct
import sys

from gruntz import manifest
from gruntz.compare.canonicalize import CoffObject, DIR32, MEM_EXECUTE
from gruntz.core import msvc_names
from gruntz.core.paths import BUILD
from gruntz.manifest import unit_name
from gruntz.sema.gaps import XC_END, XC_START
from gruntz.sema.image import retail
from gruntz.sema.index import Index
from gruntz.walls import check_unit

REL32 = 0x14


@dataclass(frozen=True)
class Initializer:
    name: str
    slot: int
    code: bytes
    sites: tuple[int, ...]
    body_rva: int | None = None


def _identity(name: str) -> str:
    return msvc_names.static_key(name) or msvc_names.mask(name)


def _stores(data: bytes) -> tuple[bytes, tuple[int, ...]] | None:
    """Recognize only immediate values, cleared registers and absolute dword stores."""
    known, sites = set(), []
    i = 0
    while i < len(data):
        op = data[i]
        if op == 0xC3:
            return (data[:i + 1], tuple(sites)) if sites else None
        if i + 1 >= len(data):
            return None
        mod = data[i + 1]
        if 0xB8 <= op <= 0xBF:                       # mov reg, imm32
            known.add(op - 0xB8)
            i += 5
        elif op in (0x31, 0x33) and mod >= 0xC0 and (mod >> 3 & 7) == (mod & 7):
            known.add(mod & 7)                       # xor reg, reg
            i += 2
        elif op == 0xC7 and mod == 5:                # mov [addr], imm32
            sites.append(i + 2)
            i += 10
        elif op == 0xA3 and 0 in known:              # mov [addr], eax
            sites.append(i + 1)
            i += 5
        elif op == 0x89 and mod & 0xC7 == 5 and mod >> 3 in known:
            sites.append(i + 2)                      # mov [addr], reg
            i += 6
        else:
            return None
    return None


def retail_stores(img, idx):
    groups = defaultdict(list)
    for slot in range(XC_START, XC_END, 4):
        entry = img.reloc.get(slot)
        if entry is None:
            if img.u32(slot) != 0:
                raise ValueError(f"unverified startup pointer at 0x{slot:x}")
            continue
        if not img.is_text(entry):
            raise ValueError(f"non-code startup target at 0x{slot:x}")
        jump = img.read(entry, 5)
        if not jump or jump[0] != 0xE9:
            continue
        dst = entry + 5 + struct.unpack_from("<i", jump, 1)[0]
        if not img.is_text(dst):
            raise ValueError(f"non-code startup jump at 0x{entry:x}")
        decoded = _stores(img.read(dst, 64) or b"")
        if not decoded:
            continue
        body, sites = decoded
        relocs = img.relocs_in(dst, dst + len(body))
        if tuple(site - dst for site, _ in relocs) != sites:
            raise ValueError(f"unverified absolute operands at 0x{dst:x}")
        owner = idx.data_owner(relocs[0][1])
        if not owner or not owner.unit or not owner.name or owner.also:
            raise ValueError(f"missing unique storage owner at 0x{dst:x}")
        code = bytearray(body)
        for site, target in relocs:
            if not owner.rva <= target <= owner.rva + owner.size - 4:
                raise ValueError(f"stores span multiple objects at 0x{dst:x}")
            struct.pack_into("<I", code, site - dst, target - owner.rva)
        groups[owner.unit].append(Initializer(_identity(owner.name), slot, bytes(code), sites, dst))
    return groups


def object_stores(obj: CoffObject):
    """Follow .CRT$XCU DIR32 -> thunk REL32 -> stores DIR32 in COFF order."""
    refs = defaultdict(list)
    for rec in obj.relocations:
        refs[rec.section].append(rec)

    def text(rec):
        symbol = obj.symbols[rec.symbol_index]
        if symbol.section <= 0 or symbol.value:
            return b"", ()
        sec = obj.sections[symbol.section - 1]
        if not sec.characteristics & MEM_EXECUTE:
            return b"", ()
        return (obj.data[sec.raw_offset:sec.raw_offset + sec.raw_size],
                sorted(refs[sec.index], key=lambda r: r.site))

    for section in obj.sections:
        if section.name != ".CRT$XCU":
            continue
        slots = sorted(refs[section.index], key=lambda r: r.site)
        if [r.site for r in slots] != list(range(0, section.raw_size, 4)):
            raise ValueError("unverified .CRT$XCU contribution")
        for slot in slots:
            offset = section.raw_offset + slot.site
            if (slot.typ != DIR32 or slot.site % 4 or slot.site + 4 > section.raw_size
                    or obj.data[offset:offset + 4] != bytes(4)):
                raise ValueError(f"invalid startup pointer at +0x{slot.site:x}")
            thunk, edges = text(slot)
            if not thunk.startswith(b"\xe9\0\0\0\0") or len(edges) != 1:
                continue
            if edges[0].typ != REL32 or edges[0].site != 1:
                raise ValueError(f"invalid startup jump at +0x{slot.site:x}")
            data, targets = text(edges[0])
            decoded = _stores(data)
            if not decoded:
                continue
            body, sites = decoded
            if (tuple(r.site for r in targets) != sites or any(r.typ != DIR32 for r in targets)
                    or len({r.symbol_index for r in targets}) != 1):
                raise ValueError(f"unverified store operands at +0x{slot.site:x}")
            datum = obj.symbols[targets[0].symbol_index]
            if datum.section <= 0 or obj.sections[datum.section - 1].characteristics & MEM_EXECUTE:
                raise ValueError(f"missing storage for {datum.name}")
            yield Initializer(_identity(datum.name), slot.site, body, sites)


def compare(expected, emitted):
    """Compare by owner first. A missing entry does not reorder the others."""
    def unique(rows):
        counts = Counter(item.name for item in rows)
        repeated = [name for name, count in counts.items() if count > 1]
        if repeated:
            raise ValueError(f"ambiguous initializer owners {repeated}")
        return {item.name: item for item in rows}

    target, base = unique(expected), unique(emitted)
    common = [name for name in target if name in base]
    order = [name for name in base if name in target]
    reordered = {a for a, b in zip(common, order) if a != b}
    result = []
    for name in list(target) + [n for n in base if n not in target]:
        left, right = target.get(name), base.get(name)
        problems = []
        if not left:
            problems.append("extra")
        elif not right:
            problems.append("missing")
        else:
            if name in reordered:
                problems.append("order")
            if left.sites != right.sites:
                problems.append("sites")
            if left.code != right.code:
                problems.append("code/addend")
        result.append(dict(name=name, retail_slot=left.slot if left else None,
                           retail_body=left.body_rva if left else None,
                           object_offset=right.slot if right else None,
                           problems=problems))
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--unit", type=unit_name)
    mode.add_argument("--linked", type=Path, metavar="EXE",
                      help="compare linked startup slots, code and targets with retail")
    parser.add_argument("--map", type=Path, help="VC5 map for --linked (default beside EXE)")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    if args.linked:
        from gruntz.sema import SemaError
        from gruntz.walls.linked_initializers import linked
        try:
            result = linked(args.linked, args.map)
        except (OSError, KeyError, ValueError, struct.error, SemaError) as exc:
            print(f"linked initializer comparison failed: {exc}", file=sys.stderr)
            return 1
        if args.json:
            print(json.dumps(result, indent=2))
        else:
            print("{slots} startup slots, {bodies} bodies, {code_bytes} code bytes, "
                  "{absolute} absolute operands and {relative} relative edges agree".format(**result))
        return 0
    if args.map:
        parser.error("--map requires --linked")
    unit = check_unit(args.unit)
    label = "retail"
    try:
        by_unit = retail_stores(retail(), Index())
        units = [unit] if unit else sorted({u["unit"] for u in manifest.units()} | set(by_unit))
        rows = []
        for u in units:
            label = u
            path = BUILD / "objdiff/base" / (u + ".obj")
            emitted = list(object_stores(CoffObject(path.read_bytes())))
            rows.extend(dict(unit=u, **row) for row in compare(by_unit.get(u, []), emitted))
    except (OSError, ValueError) as exc:
        print(f"initializer comparison failed for {label}: {exc}",
              file=sys.stderr)
        return 2
    differences = [row for row in rows if row["problems"]]
    if args.json:
        print(json.dumps(rows, indent=2))
    else:
        def address(n):
            return "-" if n is None else hex(n)

        for row in rows if unit else differences:
            detail = " ".join(row["problems"]) or "agree"
            print(row["unit"], row["name"], "XC", address(row["retail_slot"]),
                  "body", address(row["retail_body"]), "object", address(row["object_offset"]),
                  detail)
        print(f"{len(rows)} constant-store initializers, {len(differences)} differences")
    return int(bool(differences))
