"""Follow the .CRT$XCU pointer table in a stock link without running the image."""

from __future__ import annotations

from collections import Counter, defaultdict
from pathlib import Path
import re
import struct

from gruntz.core.pe import Pe
from gruntz.sema.disasm import decode
from gruntz.sema.gaps import XC_END, XC_START
from gruntz.sema.image import Image, retail
from gruntz.sema.index import Index

# The retail .data prefix contains XCA, XCC and XCL before the C++ records.
XCU = 0x320
XCZ = XC_END - XC_START


def map_symbols(path: Path, image: Image):
    """The MAP supplies public names and the candidate's actual table extent."""
    symbols = defaultdict(set)
    span = None
    for line in path.read_text(encoding="latin1").splitlines():
        fields = line.split()
        if len(fields) < 3 or not re.fullmatch(r"[a-fA-F0-9]{4}:[a-fA-F0-9]{8}", fields[0]):
            continue
        if fields[2] == ".CRT$XCU":
            span = int(fields[0][5:], 16), int(fields[1].rstrip("Hh"), 16)
        elif re.fullmatch(r"[a-fA-F0-9]{8}", fields[2]):
            symbols[int(fields[2], 16) - image.pe.image_base].add(fields[1])
    start = image.pe.section(".data")["va"]
    if "___xc_a" not in symbols[start] or "___xc_z" not in symbols[start + XCZ]:
        raise ValueError(f"{path}: missing or displaced C++ startup sentinels")
    if span != (XCU, XCZ - XCU):
        raise ValueError(f"{path}: .CRT$XCU start/length {span}, expected {(XCU, XCZ - XCU)}")
    return symbols


def table(image):
    start = image.pe.section(".data")["va"]
    slots = {}
    for off in range(XCU, XCZ, 4):
        site = start + off
        if site in image.reloc:
            entry = image.reloc[site]
            if not image.is_text(entry):
                raise ValueError(f"XC[{off // 4}] points outside .text")
            slots[off // 4] = entry
        elif image.u32(site) != 0:
            raise ValueError(f"XC[{off // 4}] nonzero without a HIGHLOW relocation")
    return slots


def relative(image, opcode):
    raw = image.read(opcode, 5)
    if not raw or len(raw) != 5 or raw[0] not in (0xE8, 0xE9):
        raise ValueError(f"expected a direct call or jump at {opcode:#x}")
    return opcode + 5 + struct.unpack_from("<i", raw, 1)[0]


def stubs(image, entry):
    """VC5 emits JMP ctor or CALL ctor / JMP registration. The latter pushes
    the destructor pointer in the registration helper's first instruction.
    """
    yield entry
    yield relative(image, entry)
    if image.read(entry, 1) == b"\xe8":
        if image.read(entry + 5, 1) != b"\xe9":
            raise ValueError(f"expected a tail jump to registration at {entry + 5:#x}")
        registration = relative(image, entry + 5)
        yield registration
        if image.read(registration, 1) != b"\x68" or registration + 1 not in image.reloc:
            raise ValueError(f"missing destructor operand at {registration:#x}")
        yield image.reloc[registration + 1]


def extent(idx, address):
    b = idx.func(address)
    if b and b.size:
        return b.size
    # Some MFC leaf stubs have no separate census entry. Bound only a
    # straight-line stub ending in a return or an unconditional tail jump.
    for ins in decode(address, 64):
        if ins.mnemonic in ("ret", "jmp"):
            return ins.end - address
        if ins.mnemonic.startswith("j"):
            break
    raise ValueError(f"unknown startup extent at {address:#x}")


class Comparison:
    def __init__(self, base, candidate, idx, names, first_old, first_new):
        self.base, self.candidate = base, candidate
        self.idx, self.names = idx, names
        self.first_old, self.first_new = first_old, first_new
        self.public = {symbol for group in names.values() for symbol in group}
        self.forward, self.reverse = {}, {}
        self.counts = Counter()

    def pair(self, old, new):
        if self.forward.setdefault(old, new) != new or self.reverse.setdefault(new, old) != old:
            raise ValueError(f"inconsistent reference {old:#x} -> {new:#x}")

    def reference(self, old, new):
        self.pair(old, new)
        section = self.base.section_name(old)
        if section == "?" or section != self.candidate.section_name(new):
            raise ValueError(f"target changed section at {old:#x} -> {new:#x}")
        b = self.idx.func(old) if self.base.is_text(old) else self.idx.data_owner(old)
        if b and not self.base.is_text(old):
            # Two accesses to different fields must refer to the same object.
            self.pair(b.rva, new - (old - b.rva))
        if b and b.name:
            names = self.names.get(new - (old - b.rva), set())
            expected = {b.name, *(alias.name for alias in b.aliases)}
            if (names or expected & self.public) and names.isdisjoint(expected):
                raise ValueError(f"expected {b.name} at {new:#x}, found {sorted(names)}")
        if not self.base.is_text(old):
            text = self.base.string_at(old)
            if text and text[0] == old:
                raw = self.base.read(old, len(text[1]) + 1)
                if raw and raw.endswith(b"\0") and self.candidate.read(new, len(raw)) != raw:
                    raise ValueError(f"string at {old:#x} differs at {new:#x}")

    def body(self, old, new, size, branches):
        self.pair(old, new)
        if size <= 0 or not self.candidate.is_text(new):
            raise ValueError(f"{new:#x} outside .text")
        left = self.base.read(old, size)
        right = bytearray(self.candidate.read(new, size) or b"")
        if not left or len(left) != size or len(right) != size:
            raise ValueError(f"unmapped code {old:#x} -> {new:#x}")

        def sites(im, addr):
            return [(site - addr, dst) for site, dst in im.relocs_in(addr, addr + size)]

        a, b = sites(self.base, old), sites(self.candidate, new)
        if [off for off, _ in a] != [off for off, _ in b]:
            raise ValueError(f"absolute operand sites differ at {old:#x} -> {new:#x}")
        for (off, dst), (_, target) in zip(a, b):
            if off + 4 > size:
                raise ValueError(f"truncated absolute operand at {old + off:#x}")
            self.reference(dst, target)
            right[off:off + 4] = left[off:off + 4]
        for op in branches:
            dst = relative(self.base, old + op)
            target = relative(self.candidate, new + op)
            if (dst < self.first_old) != (target < self.first_new):
                raise ValueError(f"direct call vs ILT at {old + op:#x} -> {new + op:#x}")
            if dst < self.first_old:
                dst = self.base.jmp_target(dst)
                target = self.candidate.jmp_target(target)
                if dst is None or target is None:
                    raise ValueError(f"invalid ILT jump at {old + op:#x} -> {new + op:#x}")
            self.reference(dst, target)
            right[op + 1:op + 5] = left[op + 1:op + 5]
        if left != right:
            off = next(i for i, (x, y) in enumerate(zip(left, right)) if x != y)
            raise ValueError(f"instruction differs at {old:#x}+{off:#x} -> {new:#x}+{off:#x}")
        self.counts.update(bodies=1, code_bytes=size, absolute=len(a), relative=len(branches))

    def chain(self, old, new, store):
        a = list(stubs(self.base, old))
        b = list(stubs(self.candidate, new))
        if len(a) != len(b):
            raise ValueError(f"startup helper count differs at {old:#x} -> {new:#x}")
        self.body(old, new, 5 if len(a) == 2 else 10, [0] if len(a) == 2 else [0, 5])
        if store:
            self.body(a[1], b[1], len(store.code), [])
            return
        for i in range(1, len(a)):
            size = extent(self.idx, a[i])
            if i == 2 and a[3] > a[2]:
                # The MFC census can include the destructor in the registration.
                size = min(size, a[3] - a[2])
            branches = [ins.rva - a[i] for ins in decode(a[i], size)
                        if ins.raw[:1] in (b"\xe8", b"\xe9")]
            self.body(a[i], b[i], size, branches)


def linked(path: Path, mapfile: Path | None = None):
    from gruntz.walls.initializers import retail_stores

    base, candidate, idx = retail(), Image(Pe(path)), Index()
    names = map_symbols(mapfile or path.with_suffix(".map"), candidate)
    left, right = table(base), table(candidate)
    if not left:
        raise ValueError("empty retail startup table")
    if left.keys() != right.keys():
        raise ValueError(f"startup slots differ, missing {sorted(left.keys() - right.keys())}, "
                         f"extra {sorted(right.keys() - left.keys())}")
    check = Comparison(base, candidate, idx, names, min(left.values()), min(right.values()))
    stores = {(s.slot - XC_START) // 4: s for ss in retail_stores(base, idx).values() for s in ss}
    for slot, old in left.items():
        try:
            check.chain(old, right[slot], stores.get(slot))
        except ValueError as exc:
            raise ValueError(f"XC[{slot}]: {exc}") from exc
    return dict(slots=len(left), **check.counts)
