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

import bisect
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


class Copy(NamedTuple):
    """One copy of a function's code."""
    digest: str
    code: bytes                 # with nothing where a relocation stands
    relocations: int


def copies(data: bytes, wanted) -> dict[str, list[Copy]]:
    """{wanted function: each copy of its code}, in the order that a searching
    back end made them: one behind the other in one section, each with the
    function's symbol where it begins. A plain object has one copy. The code and
    its relocations count, not the handlers and tables of its frame."""
    obj = ObjectCopy(data)
    by_index = {symbol.index: symbol for symbol in obj.symbols}
    found: dict[str, list[Copy]] = {}
    for section in obj.sections:
        name = section.first
        if name not in wanted or not section.flags & CODE or section.parent:
            continue
        at = obj._header(section.number)
        size, start, table = struct.unpack_from("<III", obj.data, at + 16)
        count, = struct.unpack_from("<H", obj.data, at + 32)
        begins = sorted({s.value for s in section.symbols if s.name == name})
        named: list[list] = [[] for _ in begins]
        for k in range(count):
            site, index, kind = struct.unpack_from("<IIH", obj.data, table + RELOCATION * k)
            symbol, number = by_index[index], bisect.bisect_right(begins, site) - 1
            inside = symbol.section == section.number and symbol.storage in (STATIC, LABEL)
            named[number].append((site - begins[number], kind, masked(symbol.name),
                                  symbol.value - begins[number] if inside else 0))
        for begin, end, relocations in zip(begins, [*begins[1:], size], named):
            code = bytes(obj.data[start + begin:start + end])
            digest = hashlib.sha256(code + repr(relocations).encode()).hexdigest()[:16]
            found.setdefault(name, []).append(
                Copy(digest, _bare(code, (site for site, *_what in relocations)), len(relocations)))
    return found


def bodies(data: bytes, name: str) -> list[tuple[bytes, dict[int, tuple[str, int]]]]:
    """(the code, {site: (what its relocation names, 0)}) of each copy of `name`,
    in the form that gruntz.walls reads a function of a normalized object in: a
    place inside the function is the function's own name, and the code has the
    offset. The number of a private name is left out (`masked`)."""
    obj = ObjectCopy(data)
    by_index = {symbol.index: symbol for symbol in obj.symbols}
    section = next((s for s in obj.sections if s.first == name and s.flags & CODE
                    and not s.parent), None)
    if section is None:
        return []
    at = obj._header(section.number)
    size, start, table = struct.unpack_from("<III", obj.data, at + 16)
    count, = struct.unpack_from("<H", obj.data, at + 32)
    begins = sorted({s.value for s in section.symbols if s.name == name})
    code = bytearray(obj.data[start:start + size])
    named: list[dict] = [{} for _ in begins]
    for k in range(count):
        site, index, _kind = struct.unpack_from("<IIH", obj.data, table + RELOCATION * k)
        symbol, number = by_index[index], bisect.bisect_right(begins, site) - 1
        target = masked(symbol.name)
        if symbol.section == section.number and symbol.storage in (STATIC, LABEL):
            target = name
            inside = struct.unpack_from("<I", code, site)[0] + symbol.value - begins[number]
            struct.pack_into("<I", code, site, inside & 0xFFFFFFFF)
        named[number][site - begins[number]] = target, 0
    return [(bytes(code[begin:end]).rstrip(b"\x90\xcc"), sites)
            for begin, end, sites in zip(begins, [*begins[1:], size], named)]


def _bare(code: bytes, sites) -> bytes:
    """Code with nothing where a relocation stands, without what fills up the
    place behind it."""
    bare = bytearray(code)
    for site in sites:
        bare[site:site + 4] = bytes(len(bare[site:site + 4]))
    return bytes(bare).rstrip(b"\x90\xcc")


def retail(data: bytes) -> dict[str, bytes]:
    """{function: its bare code} of a delinked object, which has the functions of
    the unit one behind the other in one section."""
    obj = ObjectCopy(data)
    found = {}
    for section in obj.sections:
        if not section.flags & CODE:
            continue
        at = obj._header(section.number)
        size, start, table = struct.unpack_from("<III", obj.data, at + 16)
        count, = struct.unpack_from("<H", obj.data, at + 32)
        sites = sorted(struct.unpack_from("<I", obj.data, table + RELOCATION * k)[0]
                       for k in range(count))
        named = [s for s in section.symbols if s.name != section.name and s.storage != LABEL]
        for symbol, end in zip(named, [*(s.value for s in named[1:]), size]):
            inside = sites[bisect.bisect_left(sites, symbol.value):bisect.bisect_left(sites, end)]
            found[symbol.name] = _bare(bytes(obj.data[start + symbol.value:start + end]),
                                       (site - symbol.value for site in inside))
    return found


def apart(ours: bytes, theirs: bytes) -> int:
    """In how many bytes two codes differ, at the same places. Only to choose
    among many codes which are worth a comparison; 0 is the same code."""
    return sum(map(int.__ne__, ours, theirs)) + abs(len(ours) - len(theirs))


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
