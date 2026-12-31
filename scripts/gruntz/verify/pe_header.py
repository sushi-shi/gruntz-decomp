"""gruntz.verify.pe_header - the headers of the linked candidate against retail's.

Part of `gruntz verify link-tier --segments`. Everything in front of the first
section is the linker's own: the MS-DOS stub, the `Rich` block, the PE header
and the section table.

The `Rich` block is a parts list of the link. LINK counts the objects it
loaded by their `@comp.id` (the product and build that wrote them; 0/0 for an
object without one) and stores the counts XORed with a key it computes from the
stub and the counts. The padding behind the block follows from the key, so one
wrong count can move the PE header; the number of unsigned objects does not
enter the key.
"""

from __future__ import annotations

import datetime
import struct
from typing import NamedTuple

#: product numbers that occur in this image's block
PRODUCTS = {0: "objects without @comp.id", 1: "import records",
            2: "objects of LINK 5.10", 4: "objects of LINK 6.00",
            6: "CVTRES 5.00", 7: "Visual C++ 5.0 Basic", 8: "Visual C++ 5.0",
            10: "Visual C++ 6.0 C", 11: "Visual C++ 6.0 C++", 14: "MASM 6.13",
            18: "MASM 6.14", 19: "objects of LINK 5.12"}

_COFF = (("Machine", "H"), ("NumberOfSections", "H"), ("TimeDateStamp", "I"),
         ("PointerToSymbolTable", "I"), ("NumberOfSymbols", "I"),
         ("SizeOfOptionalHeader", "H"), ("Characteristics", "H"))
_OPTIONAL = (("Magic", "H"), ("MajorLinkerVersion", "B"), ("MinorLinkerVersion", "B"),
             ("SizeOfCode", "I"), ("SizeOfInitializedData", "I"),
             ("SizeOfUninitializedData", "I"), ("AddressOfEntryPoint", "I"),
             ("BaseOfCode", "I"), ("BaseOfData", "I"), ("ImageBase", "I"),
             ("SectionAlignment", "I"), ("FileAlignment", "I"),
             ("MajorOperatingSystemVersion", "H"), ("MinorOperatingSystemVersion", "H"),
             ("MajorImageVersion", "H"), ("MinorImageVersion", "H"),
             ("MajorSubsystemVersion", "H"), ("MinorSubsystemVersion", "H"),
             ("Win32VersionValue", "I"), ("SizeOfImage", "I"), ("SizeOfHeaders", "I"),
             ("CheckSum", "I"), ("Subsystem", "H"), ("DllCharacteristics", "H"),
             ("SizeOfStackReserve", "I"), ("SizeOfStackCommit", "I"),
             ("SizeOfHeapReserve", "I"), ("SizeOfHeapCommit", "I"),
             ("LoaderFlags", "I"), ("NumberOfRvaAndSizes", "I"))
_DIRECTORIES = ("Export", "Import", "Resource", "Exception", "Security", "BaseReloc",
                "Debug", "Architecture", "GlobalPtr", "TLS", "LoadConfig",
                "BoundImport", "IAT", "DelayImport", "ComDescriptor", "Reserved")
_SECTION = (("VirtualSize", "I"), ("VirtualAddress", "I"), ("SizeOfRawData", "I"),
            ("PointerToRawData", "I"), ("PointerToRelocations", "I"),
            ("PointerToLinenumbers", "I"), ("NumberOfRelocations", "H"),
            ("NumberOfLinenumbers", "H"), ("Characteristics", "I"))
#: fields that restate the size or place of another segment's content
_FOLLOWS_CONTENT = {"SizeOfCode", "SizeOfInitializedData", "SizeOfImage",
                    "AddressOfEntryPoint", "BaseOfData"}


class Rich(NamedTuple):
    key: int
    counts: dict               # (product, build) -> objects


def rich(data: bytes) -> Rich | None:
    """The decoded `Rich` block of a PE image, None when it has none."""
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    end = data.find(b"Rich", 0x40, pe)
    if end < 0:
        return None
    key = struct.unpack_from("<I", data, end + 4)[0]
    start = end - 4
    while start >= 0x40 and struct.unpack_from("<I", data, start)[0] ^ key != 0x536E6144:
        start -= 4                                        # 'DanS'
    if start < 0x40:
        return None
    counts = {}
    for at in range(start + 16, end, 8):
        identity, count = (value ^ key for value in struct.unpack_from("<II", data, at))
        counts[identity >> 16, identity & 0xFFFF] = count
    return Rich(key, counts)


def fields(data: bytes) -> dict[str, int]:
    """Every field of the PE header and the section table, and `e_lfanew`."""
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    out, at = {"e_lfanew": pe}, pe + 4

    def read(layout, prefix=""):
        nonlocal at
        for name, code in layout:
            out[prefix + name] = struct.unpack_from("<" + code, data, at)[0]
            at += struct.calcsize(code)
    read(_COFF)
    optional = at
    read(_OPTIONAL)
    for name in _DIRECTORIES[:out["NumberOfRvaAndSizes"]]:
        read((("VirtualAddress", "I"), ("Size", "I")), name + ".")
    at = optional + out["SizeOfOptionalHeader"]
    for _index in range(out["NumberOfSections"]):
        name = data[at:at + 8].rstrip(b"\0").decode("latin-1")
        at += 8
        read(_SECTION, name + " ")
    out["(end of the section table)"] = at
    return out


class Headers(NamedTuple):
    rows: list                 # (field, retail, candidate, state)
    counts: list               # ((product, build), retail, candidate)
    retail: Rich | None
    cand: Rich | None
    stub_equal: bool

    @property
    def differing(self) -> list:
        return [row for row in self.rows if row[3] != "equal"]


def compare(retail: bytes, cand: bytes) -> Headers:
    mine, theirs = fields(cand), fields(retail)
    names = list(theirs) + [name for name in mine if name not in theirs]
    rows = []
    for name in names:
        a, b = theirs.get(name), mine.get(name)
        # a size or place that differs because a segment's content does
        restates = name in _FOLLOWS_CONTENT or "." in name or " " in name
        rows.append((name, a, b, "equal" if a == b else
                     "follows the segments" if restates else "differs"))
    first, second = rich(retail), rich(cand)
    ids = sorted({*(first.counts if first else ()), *(second.counts if second else ())})
    counts = [(one, first.counts.get(one, 0) if first else 0,
               second.counts.get(one, 0) if second else 0) for one in ids]
    stub = min(theirs["e_lfanew"], mine["e_lfanew"], 0x80)
    return Headers(rows, counts, first, second,
                   retail[0x40:stub] == cand[0x40:stub])


def _shown(name: str, value) -> str:
    if value is None:
        return "-"
    if name == "TimeDateStamp":
        when = datetime.datetime.fromtimestamp(value, datetime.timezone.utc)
        return f"{value:#x} ({when:%Y-%m-%d %H:%M:%S} UTC)"
    return f"{value:#x}"


def report(found: Headers) -> list[str]:
    lines = ["MS-DOS stub: " + ("equal" if found.stub_equal else "DIFFERS")]
    own = [row for row in found.differing if row[3] == "differs"]
    follow = [row for row in found.differing if row[3] != "differs"]
    lines.append(f"fields: {len(found.rows) - len(found.differing)} of "
                 f"{len(found.rows)} equal; {len(own)} differ on their own, "
                 f"{len(follow)} restate a segment's size or place")
    shown = {name for name, *_rest in own} | {"e_lfanew", "TimeDateStamp", "CheckSum",
                                              "SizeOfHeaders"}
    for name, a, b, state in found.rows:
        if name in shown:
            lines.append(f"  {name:28} retail {_shown(name, a)}, candidate "
                         f"{_shown(name, b)}" + ("" if state == "equal" else "  <-"))
    if follow:
        lines.append("  restated: " + ", ".join(name for name, *_rest in follow))
    for label, block in (("retail", found.retail), ("candidate", found.cand)):
        if block is None:
            lines.append(f"Rich block: the {label} has none")
    if found.retail and found.cand:
        same = sum(1 for _one, a, b in found.counts if a == b)
        lines.append(f"Rich block: {same} of {len(found.counts)} counts equal, key "
                     + ("equal" if found.retail.key == found.cand.key else
                        f"{found.retail.key:#010x} against {found.cand.key:#010x}"))
        lines.append(f"  {'product/build':14} {'retail':>7} {'candidate':>9}")
        for (product, build), a, b in found.counts:
            lines.append(f"  {f'{product}/{build}':14} {a:7,} {b:9,}  "
                         f"{PRODUCTS.get(product, 'unknown product')}"
                         + ("" if a == b else f"  <- {b - a:+,}"))
    return lines


def tsv_rows(found: Headers) -> list[tuple]:
    rows = [(name, _hex(a), _hex(b), state) for name, a, b, state in found.rows]
    rows += [(f"Rich {product}/{build}", a, b, "equal" if a == b else "differs")
             for (product, build), a, b in found.counts]
    if found.retail and found.cand:
        rows.append(("Rich key", _hex(found.retail.key), _hex(found.cand.key),
                     "equal" if found.retail.key == found.cand.key else "differs"))
    return rows


def _hex(value) -> str:
    return "" if value is None else f"{value:#x}"
