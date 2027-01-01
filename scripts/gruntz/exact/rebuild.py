"""gruntz.exact.rebuild - an object taken apart and written again.

`copy.ObjectCopy` changes an object's tables in place and leaves its contents
alone. The matched link (`gruntz.exact.matched`) needs more: another length of
a section, other relocations, a section or a symbol the object does not have.
Here an object is a list of parts and a list of symbol records that name each
other by reference; `data` numbers them and writes the file.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field

from gruntz.exact.copy import (EXTERNAL, HEADER, SECTION, STATIC, SYMBOL,
                               UNINITIALIZED, WEAK, ObjectCopy)


@dataclass(eq=False)
class Record:
    """One symbol with its second records."""
    name: str
    raw: bytearray                      # the first record, name included
    aux: bytearray
    part: "Part | None" = None          # None: undefined, COMMON or absolute
    names: "Record | None" = None       # what a weak external stands for
    follows: "Part | None" = None       # a section's record: its parent

    @property
    def value(self) -> int:
        return struct.unpack_from("<I", self.raw, 8)[0]

    @value.setter
    def value(self, new: int) -> None:
        struct.pack_into("<I", self.raw, 8, new)

    @property
    def storage(self) -> int:
        return self.raw[16]


@dataclass(eq=False)
class Part:
    """One section."""
    name: str
    header: bytearray
    data: bytes                         # empty for an uninitialised one
    length: int
    relocations: list[tuple[int, Record, int]] = field(default_factory=list)
    record: Record | None = None        # the one that says its length
    symbol: str = ""                    # the external function it holds


class Rebuild:
    def __init__(self, data: bytes):
        copy = ObjectCopy(data)
        self._head = bytes(data[:HEADER])
        table, = struct.unpack_from("<I", data, 8)
        count, = struct.unpack_from("<I", data, 12)
        self._strings = bytearray(data[table + SYMBOL * count:])
        self.parts: list[Part] = []
        for section in copy.sections:
            at = HEADER + SECTION * (section.number - 1)
            size, start = struct.unpack_from("<II", data, at + 16)
            bare = section.flags & UNINITIALIZED
            self.parts.append(Part(
                section.name, bytearray(data[at:at + SECTION]),
                b"" if bare else bytes(data[start:start + size]),
                section.size if bare else size))
        self._fresh: set[int] = set()           # the symbols that are new
        #: the sections that got other contents or went, with what they named
        self._filled: dict[int, tuple[Part, list[Record]]] = {}
        self.records: list[Record] = []
        numbered: dict[int, Record] = {}
        for symbol in copy.symbols:
            at = table + SYMBOL * symbol.index
            record = Record(symbol.name, bytearray(data[at:at + SYMBOL]),
                            bytearray(symbol.aux))
            if symbol.section > 0:
                record.part = self.parts[symbol.section - 1]
                if symbol.storage == EXTERNAL and not symbol.value:
                    record.part.symbol = symbol.name
            numbered[symbol.index] = record
            self.records.append(record)
        for symbol, record in zip(copy.symbols, self.records):
            if symbol.storage == WEAK and symbol.aux:
                record.names = numbered[struct.unpack_from("<I", symbol.aux)[0]]
            elif symbol.storage == STATIC and symbol.aux and record.part \
                    and symbol.name == record.part.name:
                record.part.record = record
                named, = struct.unpack_from("<H", symbol.aux, 12)
                record.follows = self.parts[named - 1] if named else None
        for part, section in zip(self.parts, copy.sections):
            where, = struct.unpack_from("<I", part.header, 24)
            count, = struct.unpack_from("<H", part.header, 32)
            part.relocations = [
                (site, numbered[index], kind) for site, index, kind in
                (struct.unpack_from("<IIH", data, where + 10 * k)
                 for k in range(count))]

    # -- finding ------------------------------------------------------------
    def external(self, name: str) -> Record:
        """The symbol of that name; a new undefined one when there is none."""
        found = next((r for r in self.records if r.name == name
                      and r.storage in (EXTERNAL, WEAK)), None)
        if found is None:
            found = self._add(name, 0, EXTERNAL, None)
            self._fresh.add(id(found))
        return found

    def at(self, part: Part, offset: int) -> Record:
        """A symbol of a section at an offset: a name there, or the section's
        own record (offset 0)."""
        named = [r for r in self.records if r.part is part and r.value == offset
                 and r is not part.record and r.storage in (EXTERNAL, STATIC)]
        return named[0] if named else part.record if not offset \
            else self._add(f"$at{offset}", offset, STATIC, part)

    # -- changing -----------------------------------------------------------
    def _add(self, name: str, value: int, storage: int, part: Part | None,
             kind: int = 0, aux: bytes = b"") -> Record:
        if len(name) <= 8:
            raw = name.encode("latin-1").ljust(8, b"\0")
        else:
            raw = struct.pack("<II", 0, len(self._strings))
            self._strings += name.encode("latin-1") + b"\0"
        record = Record(name, bytearray(raw + struct.pack(
            "<IhHBB", value, 0, kind, storage, len(aux) // SYMBOL)),
            bytearray(aux), part)
        self.records.append(record)
        return record

    def fill(self, part: Part, data: bytes,
             relocations: list[tuple[int, Record, int]]) -> None:
        """Give a section other contents. Names inside it that lie past its
        new end go to its start: nothing refers to them any more."""
        self._filled.setdefault(id(part), (part, [
            record for _site, record, _kind in part.relocations]))
        part.data, part.length = bytes(data), len(data)
        part.relocations = list(relocations)
        for record in self.records:
            if record.part is part and record.value >= max(len(data), 1):
                record.value = 0

    def lend(self, name: str, source: Part, in_front: Part | None,
             relocations: list[tuple[int, Record, int]]) -> Part:
        """A COMDAT function of another object, placed in front of a section
        of this one (None: behind all)."""
        part = Part(source.name, bytearray(source.header), source.data,
                    source.length, list(relocations))
        self.parts.insert(len(self.parts) if in_front is None
                          else self.parts.index(in_front), part)
        part.record = self._add(source.name, 0, STATIC, part,
                                aux=bytes(source.record.aux))
        part.record.follows = part
        # LINK wants the function's own symbol behind the section's
        mine = self.external(name)
        mine.part, mine.value = part, 0
        struct.pack_into("<H", mine.raw, 14, 0x20)
        self.records.remove(mine)
        self.records.append(mine)
        return part

    def drop(self, part: Part) -> None:
        """Take a section away with what belongs to it."""
        gone = [part, *(p for p in self.parts if p is not part
                        and p.record is not None and p.record.follows is part)]
        self.parts = [p for p in self.parts if p not in gone]
        self.records = [r for r in self.records if r.part not in gone]

    def prune(self, shared: set[str]) -> list[str]:
        """Drop the inline functions (`shared`: the names several objects
        define) that only the old contents called; cl would not write them."""
        asked = [record for _part, before in self._filled.values()
                 for record in before]
        gone = []
        while asked:
            record = asked.pop()
            part = record.part
            if part is None or part not in self.parts \
                    or record.name not in shared or any(
                        named is record for other in self.parts
                        if not other.name.startswith(".debug")
                        for _site, named, _kind in other.relocations):
                continue
            its = [named for _site, named, _kind in part.relocations]
            asked += its
            self._filled.setdefault(id(part), (part, its))
            self.drop(part)
            gone.append(record.name)
        return gone

    def settle(self) -> None:
        """Put the undefined symbols that the new contents name where cl
        writes one down: with the first function that needs it. link.exe asks
        the libraries in that order. One that nothing names any more goes."""
        starts = {id(part.record): part for part in self.parts}
        home: dict[int, Part | None] = {}       # record -> whose run it is in
        rank: dict[int, int] = {}               # part -> its place by records
        here = None
        for record in self.records:
            here = starts.get(id(record), here)
            if here is not None and id(here) not in rank:
                rank[id(here)] = len(rank)
            home[id(record)] = here
        named: dict[int, list[Part]] = {}
        for part in self.parts:
            for _site, record, _kind in part.relocations:
                named.setdefault(id(record), []).append(part)
        touched = {id(record): record for part, before in self._filled.values()
                   for record in (*before, *(r for _s, r, _k in part.relocations))
                   if record.part is None}
        moves: dict[int, list[Record]] = {}
        for key, record in touched.items():
            parts = sorted(named.get(key, ()), key=lambda p: rank[id(p)])
            now = home[key]
            fresh = [p for p in parts if id(p) in self._filled]
            kept = now is not None and not (
                id(now) in self._filled and now not in parts) \
                and key not in self._fresh
            if kept and (not fresh or rank[id(fresh[0])] >= rank[id(now)]):
                continue
            self.records.remove(record)
            if parts:
                moves.setdefault(id(parts[0]), []).append(record)
        for part in self.parts:
            group = moves.get(id(part), [])
            if not group:
                continue
            at = self.records.index(part.record) + 1
            while at < len(self.records) and id(self.records[at]) not in starts:
                at += 1
            # of one function's the one it names last comes first, and the
            # helper of a conversion behind all (docs/vc5/comdat-order.md)
            first = {id(r): site for site, r, _k in
                     sorted(part.relocations, key=lambda row: -row[0])}
            run = self.records[self.records.index(part.record) + 1:at]
            for record in sorted(group, key=lambda r: -first[id(r)]):
                spot = at if record.name == "__ftol" else next(
                    (self.records.index(r) for r in run
                     if r.part is None and first.get(id(r), 1 << 32)
                     < first[id(record)] or r.name == "__ftol"), at)
                self.records.insert(spot, record)
                run.append(record)
                run.sort(key=self.records.index)
                at += 1

    # -- writing ------------------------------------------------------------
    def data(self) -> bytes:
        number = {id(part): k for k, part in enumerate(self.parts, 1)}
        index, count = {}, 0
        # a record LINK reads a section's COMDAT rule from stands in front of
        # the symbols of the section
        for record in self.records:
            index[id(record)] = count
            count += 1 + len(record.aux) // SYMBOL
        cursor = HEADER + SECTION * len(self.parts)
        headers, blobs = bytearray(), bytearray()
        for part in self.parts:
            bare = struct.unpack_from("<I", part.header, 36)[0] & UNINITIALIZED
            relocations = b"".join(
                struct.pack("<IIH", site, index[id(record)], kind)
                for site, record, kind in part.relocations)
            stored = b"" if bare else part.data
            header = bytearray(part.header)
            struct.pack_into(
                "<IIIIHH", header, 16, part.length,
                cursor if stored else 0,
                cursor + len(stored) if relocations else 0, 0,
                len(part.relocations), 0)
            headers += header
            blobs += stored + relocations
            cursor += len(stored) + len(relocations)
        table = bytearray()
        for record in self.records:
            raw, aux = bytearray(record.raw), bytearray(record.aux)
            if record.part is not None:
                struct.pack_into("<h", raw, 12, number[id(record.part)])
                if record.part.record is record:
                    struct.pack_into("<IH", aux, 0, record.part.length,
                                     len(record.part.relocations))
                    struct.pack_into("<H", aux, 12, number[id(record.follows)]
                                     if record.follows else 0)
            if record.names is not None:
                struct.pack_into("<I", aux, 0, index[id(record.names)])
            table += raw + aux
        struct.pack_into("<I", self._strings, 0, len(self._strings))
        head = bytearray(self._head)
        struct.pack_into("<H", head, 2, len(self.parts))
        struct.pack_into("<IIH", head, 8, cursor, count, 0)
        return bytes(head + headers + blobs + table + self._strings)
