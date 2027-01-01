"""Compare actual VC5 code order and linked ownership with retail addresses.

    gruntz walls emission [--unit UNIT] [--map LINK.MAP] [--json]

Check the code sections of the model's named owners. A MAP additionally
identifies the copy selected by LINK. Keep observations separate from the
model so a changed first emitter cannot silently redefine the target.
"""

from __future__ import annotations

import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
import struct
import sys

from gruntz import model
from gruntz.core.coff import Coff, IMAGE_SCN_CNT_CODE
from gruntz.core.msvc_names import mask
from gruntz.core.paths import BUILD
from gruntz.manifest import unit_name
from gruntz.walls import check_unit

# LINK 5.10 prints public code as 'f' or 'f i'. Names can contain spaces
# inside the source paths used to mangle VC5 anonymous namespaces.
_PUBLIC = re.compile(
    r"^\s*[\da-f]{4}:[\da-f]{8}\s+(.+?)\s+([\da-f]{8})\s+f\s+"
    r"(?:i\s+)?(\S+\.obj)\s*$", re.I)


def public_code(lines):
    """Stable public name -> distinct (winning object, VA) pairs."""
    by_name = defaultdict(set)
    for line in lines:
        match = _PUBLIC.fullmatch(line)
        if match:
            name, address, owner = match.groups()
            unit = re.split(r"[:\\/]", owner)[-1][:-4].lower()
            by_name[mask(name)].add((unit, int(address, 16)))
    if not by_name:
        raise ValueError("no public code found in LINK map")
    return by_name


def definitions(obj):
    """Index the actual definitions, ignoring undefined and weak records."""
    positions = defaultdict(set)
    for name, value, section, storage in obj.symbols:
        if storage not in (2, 3) or section <= 0 or name.startswith("."):
            continue
        if obj.section_chars[section - 1] & IMAGE_SCN_CNT_CODE:
            positions[mask(name)].add((section, value, storage))
    return positions


def inversions(pairs):
    """Adjacent backwards steps, in the order the compiler or linker used."""
    ordered = sorted(pairs)
    return [(left, right) for (_, left), (_, right) in zip(ordered, ordered[1:])
            if left > right]


def compare(bindings, read_object, linked=None):
    """Look up each named binding by object and symbol, never by ordinal."""
    groups = defaultdict(list)
    for b in bindings:
        if b.name and b.channel in ("src", "src_compgen", "functions_zlib"):
            groups[b.unit].append(b)
    rows, backwards, winners, linked_order = [], [], [], []
    for unit, claimed in sorted(groups.items()):
        index = definitions(read_object(unit))
        emitted = []
        for b in claimed:
            key = mask(b.name)
            candidates = index.get(key, ())
            row = dict(unit=unit, symbol=b.name, rva=b.rva)
            rows.append(row)
            if len(candidates) != 1:
                row["object_error"] = "ambiguous" if candidates else "missing"
                continue
            section, offset, storage = next(iter(candidates))
            row.update(section=section, offset=offset)
            emitted.append(((section, offset), b.rva))
            if linked is None:
                continue
            if storage == 3:
                row["local"] = True
                continue
            actual = linked.get(key, ())
            if len(actual) != 1:
                row["map_error"] = "ambiguous" if actual else "missing"
                continue
            owner, va = next(iter(actual))
            row.update(link_unit=owner, va=va)
            if owner != unit:
                winners.append(b.rva)
            linked_order.append((va, b.rva))
        backwards.extend(inversions(emitted))
    result = dict(bodies=rows, object_inversions=backwards)
    if linked is not None:
        result.update(different_owner=winners, map_inversions=inversions(linked_order))
    return result


def report(result, limit):
    rows = result["bodies"]
    index = {r["rva"]: r for r in rows}

    def label(rva):
        row = index[rva]
        return f"0x{rva:06x} {row['unit']} {row['symbol']}"

    def show(title, entries):
        print(f"{title}  {len(entries)}")
        for entry in entries[:limit]:
            print("  " + entry)
        if len(entries) > limit:
            print(f"  ... {len(entries) - limit} more (--limit or --json)")

    count = sum("section" in r for r in rows)
    print(f"{count}/{len(rows)} named bodies located in raw objects")
    show("Unresolved object definitions",
         [f"{r['object_error']} {label(r['rva'])}" for r in rows if "object_error" in r])
    show("Backwards steps within objects",
         [f"{label(a)} -> {label(b)}" for a, b in result["object_inversions"]])
    if "different_owner" not in result:
        return
    local = sum("local" in r for r in rows)
    linked = sum("va" in r for r in rows)
    print(f"{linked}/{count - local} public bodies located in map ({local} object-local)")
    show("Unresolved map symbols",
         [f"{r['map_error']} {label(r['rva'])}" for r in rows if "map_error" in r])
    show("Different linked owner",
         [f"{label(a)} -> {index[a]['link_unit']}" for a in result["different_owner"]])
    show("Backwards steps in linked address order",
         [f"{label(a)} -> {label(b)}" for a, b in result["map_inversions"]])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unit", type=unit_name)
    parser.add_argument("--map", type=Path, help="VC5 map from the same build")
    parser.add_argument("--limit", type=int, default=10, help="examples per category")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    if args.limit < 0:
        parser.error("--limit must be nonnegative")
    unit = check_unit(args.unit)
    try:
        linked = None
        if args.map:
            linked = public_code(args.map.read_text(encoding="latin1").splitlines())
        functions = (f for f in model.resolve().functions if not unit or f.unit == unit)
        result = compare(functions, lambda u: Coff(BUILD / "objdiff/base" / (u + ".obj")), linked)
    except (OSError, ValueError, struct.error) as exc:
        print(f"cannot compare emission order: {exc}", file=sys.stderr)
        return 1
    if args.json:
        print(json.dumps(result, indent=2))
    else:
        report(result, args.limit)
    return 0
