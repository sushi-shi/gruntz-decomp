"""gruntz.names_in_front.objects - what the compiles of one unit have in common.

    object --> {a function: the digest of its sections}
               [every section, in the object's order]

A function is its section and the ones that follow it (the handlers, tables and
records of its frame): their bytes and their relocations. The back end numbers
its labels and tables (`$L72240`, `$T67639`) with the counter that it numbers
names with, so a function compiled differently renumbers those of every later
one. They are static names that reach no image, and here a place behind one is
said by what it is: so far into such a section. The front end's number behind
a static's name (`_Pos$S32825`) goes too.
"""

from __future__ import annotations

import hashlib
import re
import struct
from typing import NamedTuple

from gruntz.exact.copy import LABEL, RELOCATION, STATIC, UNINITIALIZED, ObjectCopy

CODE = 0x20
#: A name made of a count, and the end of a file's or a function's own static.
PRIVATE = re.compile(r"^\$[A-Z]+\d+$")
STATICS = re.compile(r"\$S\d+$")


class Part(NamedTuple):
    """One section, without the numbers of private names."""
    owner: str                  # the function it is, or follows; else ""
    name: str
    flags: int
    symbols: tuple              # (name or its family, offset, storage class)
    contents: bytes
    relocations: tuple          # (offset, type, what it names)


def masked(name: str) -> str:
    return re.sub(r"\d+$", "", name) if PRIVATE.match(name) else STATICS.sub("$S", name)


def parts(data: bytes) -> list[Part]:
    """Every section of an object, in its order."""
    obj = ObjectCopy(data)
    by_index = {symbol.index: symbol for symbol in obj.symbols}
    out = []

    def owner(section) -> str:
        while section.parent:
            section = obj.sections[section.parent - 1]
        return section.first if section.flags & CODE else ""

    def named(index: int):
        symbol = by_index[index]
        if symbol.storage in (STATIC, LABEL) and symbol.section > 0 \
                and PRIVATE.match(symbol.name):
            section = obj.sections[symbol.section - 1]
            return masked(symbol.name), section.name, owner(section), symbol.value
        return masked(symbol.name)

    for section in obj.sections:
        at = obj._header(section.number)
        size, start, table = struct.unpack_from("<III", obj.data, at + 16)
        count, = struct.unpack_from("<H", obj.data, at + 32)
        stored = start and not section.flags & UNINITIALIZED
        out.append(Part(
            owner(section), section.name, section.flags,
            tuple((masked(s.name), s.value, s.storage) for s in section.symbols),
            bytes(obj.data[start:start + size]) if stored else struct.pack("<I", section.size),
            tuple((site, kind, named(index)) for site, index, kind in (
                struct.unpack_from("<IIH", obj.data, table + RELOCATION * k)
                for k in range(count)))))
    return out


def functions(data: bytes) -> dict[str, str]:
    """{decorated name: digest} of an object's functions."""
    found: dict[str, hashlib._Hash] = {}
    for part in parts(data):
        if part.owner:
            found.setdefault(part.owner, hashlib.sha256()).update(repr(part[1:]).encode())
    return {name: digest.hexdigest()[:16] for name, digest in found.items()}


def differences(one: bytes, other: bytes) -> list[str]:
    """What two objects of one unit do not have alike: functions by name, other
    sections by theirs, and `the order of the sections`."""
    left, right = parts(one), parts(other)
    if left == right:
        return []
    def grouped(found: list[Part]) -> dict[str, list[Part]]:
        groups: dict[str, list[Part]] = {}
        for part in found:
            groups.setdefault(part.owner or (part.symbols[0][0] if part.symbols else part.name),
                              []).append(part)
        return groups
    a, b = grouped(left), grouped(right)
    out = sorted(name for name in a.keys() | b.keys() if a.get(name) != b.get(name))
    places = [[part.owner or part.symbols for part in found] for found in (left, right)]
    return out + (["the order of the sections"] if places[0] != places[1] else [])
