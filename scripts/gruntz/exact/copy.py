"""gruntz.exact.copy - what the exact link changes in the copy of an object.

    an object of the compiler                 its copy for the exact link
    | .text a | .text b | .text c |           | .text c | .text a | .text b |   the section HEADERS change places
    | .bss   `x` at 0, `y` at 4   |           | .bss   `y` at 0, `x` at 0x40 |  a symbol's offset, the section's length
    | symbol `?Ours@@YAXXZ`       |           | symbol `?Ours@@YAXXZ$at$k3F` |  a name in the symbol table
    | undefined `_a`, `_b`, `_c`  |           | undefined `_c`, `_a`, `_b`   |  the order of what it mentions

Everything happens in the object's tables. No byte of a section's contents
moves or changes, and every relocation keeps its site, its type and the
symbol it names: a header that changes its place still points at the same
bytes of the file, a new name is appended to the string table, and where a
symbol record moves, the relocations say its new number. `contents` reads
back exactly what has to stay, which is how `gruntz.exact.apply` proves each
copy before it is linked.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field

HEADER, SECTION, SYMBOL = 20, 40, 18
EXTERNAL, STATIC, LABEL, WEAK = 2, 3, 6, 105
CODE, UNINITIALIZED, COMDAT = 0x20, 0x80, 0x1000
ASSOCIATIVE = 5
ABSOLUTE = 6                    # a relocation with a whole address
RELOCATION = 10                 # the length of a record


@dataclass
class Symbol:
    index: int                  # of its record: what a relocation names
    name: str
    value: int
    section: int                # one-based; 0 undefined or COMMON
    storage: int
    aux: bytes

    @property
    def undefined(self) -> bool:
        """Mentioned here and defined elsewhere. A COMMON has a length."""
        return not self.section and (self.storage == WEAK or not self.value
                                     and self.storage == EXTERNAL)


@dataclass
class Section:
    number: int                 # one-based, as the symbols name it
    name: str
    flags: int
    size: int
    selection: int = 0          # how LINK chooses among COMDATs; 0 = no COMDAT
    parent: int = 0             # the section an associative one follows
    symbols: list[Symbol] = field(default_factory=list)    # by offset

    @property
    def first(self) -> str:
        """The name the section goes by: the symbol that stands first in it."""
        return self.symbols[0].name if self.symbols else ""


class ObjectCopy:
    """One i386 object whose tables can be changed."""

    def __init__(self, data: bytes):
        self.data = bytearray(data)
        machine, count, _time, table, symbols, optional, _flags = \
            struct.unpack_from("<HHIIIHH", data, 0)
        if machine != 0x14C:
            raise ValueError("not an i386 COFF object")
        self._headers = HEADER + optional
        self._count, self._table = count, table
        self._strings = table + SYMBOL * symbols
        self._records = symbols
        if not table or self._strings + 4 > len(data):
            raise ValueError("no symbol table")
        end = self._strings + struct.unpack_from("<I", data, self._strings)[0]
        if end != len(data):
            raise ValueError("something follows the string table")
        #: a symbol's number now -> the one the compiler gave it
        self._given: dict[int, int] = {}
        self.symbols = list(self._read_symbols())
        self.sections = self._read_sections()

    # -- reading ------------------------------------------------------------
    def _text(self, offset: int) -> str:
        at = self._strings + offset
        return self.data[at:self.data.index(b"\0", at)].decode("latin-1")

    def _read_symbols(self):
        index = 0
        while index < self._records:
            at = self._table + SYMBOL * index
            raw = bytes(self.data[at:at + 8])
            name = self._text(struct.unpack_from("<I", raw, 4)[0]) \
                if raw[:4] == b"\0\0\0\0" else raw.rstrip(b"\0").decode("latin-1")
            value, section, _type, storage, extra = \
                struct.unpack_from("<IhHBB", self.data, at + 8)
            aux = bytes(self.data[at + SYMBOL:at + SYMBOL * (1 + extra)])
            yield Symbol(index, name, value, section, storage, aux)
            index += 1 + extra

    def _read_sections(self) -> list[Section]:
        out = []
        for number in range(1, self._count + 1):
            at = self._header(number)
            raw = bytes(self.data[at:at + 8]).rstrip(b"\0").decode("latin-1")
            name = self._text(int(raw[1:])) if raw.startswith("/") else raw
            size, = struct.unpack_from("<I", self.data, at + 16)
            flags, = struct.unpack_from("<I", self.data, at + 36)
            out.append(Section(number, name, flags, size))
        for symbol in self.symbols:
            if not 1 <= symbol.section <= self._count:
                continue
            section = out[symbol.section - 1]
            if symbol.storage == STATIC and symbol.aux \
                    and symbol.name == section.name:
                length, _r, _l, _sum, parent, selection = \
                    struct.unpack_from("<IHHIHB", symbol.aux)
                section.size, section.selection = length, selection
                section.parent = parent if selection == ASSOCIATIVE else 0
            elif symbol.storage in (EXTERNAL, STATIC, LABEL):
                section.symbols.append(symbol)
        for section in out:
            section.symbols.sort(key=lambda s: (s.value, s.storage == LABEL,
                                                s.index))
        return out

    def _header(self, number: int) -> int:
        return self._headers + SECTION * (number - 1)

    def reach(self) -> dict[int, int]:
        """{index of a symbol: the farthest byte behind its start that the
        object's own code or data names}, from the relocations."""
        out: dict[int, int] = {}
        for number in range(1, self._count + 1):
            at = self._header(number)
            start, table = struct.unpack_from("<II", self.data, at + 20)
            count, = struct.unpack_from("<H", self.data, at + 32)
            for k in range(count if table and start else 0):
                site, index, kind = struct.unpack_from("<IIH", self.data,
                                                       table + 10 * k)
                if kind == ABSOLUTE:
                    far, = struct.unpack_from("<i", self.data, start + site)
                    out[index] = max(out.get(index, 0), far)
        return out

    def contents(self) -> list[tuple]:
        """What no change may touch: for each section, whatever its number, its
        name, flags, contents and relocation records, in the file's order of
        contents. A record names its symbol by the number the compiler gave."""
        out = []
        for number in range(1, self._count + 1):
            at = self._header(number)
            size, start, relocations, _lines, count = \
                struct.unpack_from("<IIIIH", self.data, at + 16)
            flags, = struct.unpack_from("<I", self.data, at + 36)
            stored = start and not flags & UNINITIALIZED
            fields = []
            for k in range(count):
                site, index, kind = struct.unpack_from(
                    "<IIH", self.data, relocations + 10 * k)
                fields.append((site, self._given.get(index, index), kind))
            out.append((start, relocations, bytes(self.data[at:at + 8]), flags,
                        bytes(self.data[start:start + size]) if stored else b"",
                        tuple(fields)))
        return sorted(out)

    # -- changing -----------------------------------------------------------
    def rename(self, names: dict[str, str]) -> set[str]:
        """Give the external symbols in `names` another name, wherever the
        object defines or mentions them; the names that were found."""
        found, added, offsets = set(), bytearray(), {}
        end = len(self.data) - self._strings
        for symbol in self.symbols:
            new = names.get(symbol.name) \
                if symbol.storage in (EXTERNAL, WEAK) else None
            if new is None:
                continue
            found.add(symbol.name)
            if new not in offsets:
                offsets[new] = end + len(added)
                added += new.encode("latin-1") + b"\0"
            struct.pack_into("<II", self.data, self._table + SYMBOL * symbol.index,
                             0, offsets[new])
            symbol.name = new
        if added:
            self.data += added
            struct.pack_into("<I", self.data, self._strings, end + len(added))
        return found

    def mention(self, name: str, behind: str | None) -> None:
        """Put the record of an undefined symbol directly behind another one's
        (None: in front of the first), and say the new numbers wherever a
        relocation or a weak external names one."""
        records = [s for s in self.symbols if s.name != name or not s.undefined]
        mine, = [s for s in self.symbols if s.name == name and s.undefined]
        at = next(k for k, s in enumerate(records) if s.undefined
                  and behind in (None, s.name)) + (behind is not None)
        records.insert(at, mine)
        table, new = bytearray(), {}
        for symbol in records:
            new[symbol.index] = len(table) // SYMBOL
            start = self._table + SYMBOL * symbol.index
            table += self.data[start:start + SYMBOL + len(symbol.aux)]
        # a weak external's second record names the symbol it stands for
        for symbol in records:
            if symbol.storage == WEAK and symbol.aux:
                tag = SYMBOL * (new[symbol.index] + 1)
                struct.pack_into("<I", table, tag, new[
                    struct.unpack_from("<I", table, tag)[0]])
        for number in range(1, self._count + 1):
            head = self._header(number)
            where, = struct.unpack_from("<I", self.data, head + 24)
            count, = struct.unpack_from("<H", self.data, head + 32)
            for k in range(count):
                index, = struct.unpack_from("<I", self.data, where + 10 * k + 4)
                struct.pack_into("<I", self.data, where + 10 * k + 4, new[index])
        self.data[self._table:self._strings] = table
        self._given = {number: self._given.get(old, old)
                       for old, number in new.items()}
        self.symbols = list(self._read_symbols())
        self.sections = self._read_sections()

    def reorder(self, numbers: list[int]) -> None:
        """Put the section headers in the order `numbers` names them by their
        present numbers, and say the new numbers wherever a symbol or an
        associative section names one."""
        if sorted(numbers) != list(range(1, self._count + 1)):
            raise ValueError("not an order of the object's sections")
        headers = [bytes(self.data[self._header(n):self._header(n) + SECTION])
                   for n in numbers]
        self.data[self._headers:self._headers + SECTION * self._count] = \
            b"".join(headers)
        new = {old: at for at, old in enumerate(numbers, 1)}
        for symbol in self.symbols:
            if symbol.section < 1:
                continue
            at = self._table + SYMBOL * symbol.index
            section = self.sections[symbol.section - 1]
            if symbol.storage == STATIC and symbol.aux \
                    and symbol.name == section.name:
                # the record of a section: an associative one names its parent
                # here, and cl writes its own number for every other COMDAT
                named, = struct.unpack_from("<H", symbol.aux, 12)
                if named:
                    struct.pack_into("<H", self.data, at + SYMBOL + 12, new[named])
                    symbol.aux = bytes(self.data[at + SYMBOL:
                                                 at + SYMBOL + len(symbol.aux)])
            struct.pack_into("<h", self.data, at + 12, new[symbol.section])
            symbol.section = new[symbol.section]
        self.sections = self._read_sections()

    def lay(self, number: int, offsets: dict[int, int], length: int) -> None:
        """Move the variables of an uninitialised section: `offsets` maps the
        index of a symbol to its new offset; `length` is the section's."""
        section = self.sections[number - 1]
        if not section.flags & UNINITIALIZED:
            raise ValueError(f"section {number} has contents")
        for symbol in section.symbols:
            if symbol.index in offsets:
                symbol.value = offsets[symbol.index]
                struct.pack_into("<I", self.data, self._table
                                 + SYMBOL * symbol.index + 8, symbol.value)
        at = self._header(number)
        struct.pack_into("<I", self.data, at + 16, length)
        for symbol in self.symbols:
            if symbol.section == number and symbol.storage == STATIC \
                    and symbol.aux and symbol.name == section.name:
                struct.pack_into("<I", self.data, self._table
                                 + SYMBOL * (symbol.index + 1), length)
                symbol.aux = struct.pack("<I", length) + symbol.aux[4:]
        section.size = length
        section.symbols.sort(key=lambda s: (s.value, s.index))
