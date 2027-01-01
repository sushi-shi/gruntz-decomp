"""gruntz.exact.variables - where the uninitialised variables of an object
stand, and what has to be told for them to stand where retail's do. Pure.

cl lays them out by a hash of their names (docs/vc5/data-layout.md): the walk
over 1,024 buckets, and behind it the variables with a zero initialiser. The
code names each variable by its own symbol, so the offset of that symbol is
all that says where a variable stands.

Two things can be told of a variable:

    bucket 0x15a   it stands where a name of that bucket would: behind every
                   variable of ours of that bucket or a lower one; 0x400 is
                   the first zero initialised variable, 0x401 the second
    room 0x480     so many bytes lie between its start and the next variable's
                   (for the last one: the end of the section)

Everything else follows: the variables stand in their order, each at the next
multiple of its alignment.
"""

from __future__ import annotations

import re
from typing import NamedTuple

from gruntz.core import msvc_names
from gruntz.exact.copy import ObjectCopy, Section, UNINITIALIZED
from gruntz.verify import bss_order

#: the first bucket number behind the walk
TAIL = bss_order.GLOBAL_BUCKET_MASK + 1
BUCKET, ROOM = "bucket", "room"
_TYPE = re.compile(r"@[0-9](?:(_N|[C-KMN])A$|(W4))")
_SIZES = {"C": 1, "D": 1, "E": 1, "_N": 1, "F": 2, "G": 2, "H": 4, "I": 4,
          "J": 4, "K": 4, "M": 4, "W4": 4, "N": 8}
#: the guard of a static with a constructor: a number for a name, one byte
_GUARD = re.compile(r"^\$S[0-9]+$")


class Variable(NamedTuple):
    name: str                   # as the compiler hashes it, without numbers
    offset: int
    size: int
    align: int
    bucket: int | None          # None: the walk does not go by its name
    symbols: tuple[int, ...] = ()       # the symbol records that stand there


class Told(NamedTuple):
    """What the table says of the variables of one object."""
    buckets: dict[str, int]     # in the table's order
    rooms: dict[str, int]


def spelled(section: Section) -> dict[int, str]:
    """{index of a symbol: the variable's name in the table}: what the
    compiler hashes, without the numbers that change with any edit of the
    source. A guard has only its number; the lowest is `$S#1`."""
    names = {s.index: bss_order.hashed_name(s.name).name for s in section.symbols}
    guards = sorted((int(name[2:]), index) for index, name in names.items()
                    if _GUARD.match(name))
    out = {index: msvc_names.mask(name) for index, name in names.items()}
    out |= {index: f"$S#{place}" for place, (_n, index) in enumerate(guards, 1)}
    return out


def own_section(copy: ObjectCopy) -> Section | None:
    """The section with the unit's own uninitialised variables. The ones a
    template or an inline function brings have a section each."""
    return next((s for s in copy.sections if s.flags & UNINITIALIZED
                 and not s.selection and s.size), None)


def _size(symbol: str, offset: int, space: int, far: int) -> int:
    """A variable's own length, of the `space` up to the next one. A number
    says it by its type. Else the space is the length, except where padding
    can have made it: between two multiples of 8, and the object never names
    the last four bytes but the four in front of them."""
    hashed = bss_order.hashed_name(symbol).name
    if _GUARD.match(hashed):
        return 1
    kind = _TYPE.search(hashed)
    if kind:
        return min(_SIZES[kind[1] or kind[2]], space)
    if offset % 8 == 0 and space % 8 == 0 and far == space - 8:
        return space - 4
    return space


def read(copy: ObjectCopy) -> list[Variable]:
    """The unit's own variables in the order they stand in."""
    section = own_section(copy)
    if section is None:
        return []
    far, names = copy.reach(), spelled(section)
    starts: dict[int, list] = {}
    for symbol in section.symbols:
        starts.setdefault(symbol.value, []).append(symbol)
    offsets = sorted(starts)
    out = []
    for offset, after in zip(offsets, [*offsets[1:], section.size]):
        first = starts[offset][0]
        size = _size(first.name, offset, after - offset,
                     max(far.get(s.index, 0) for s in starts[offset]))
        hashed = bss_order.hashed_name(first.name)
        out.append(Variable(
            names[first.index], offset, size,
            8 if offset % 8 == 0 and size >= 8 else 4,
            bss_order.bucket(hashed.name)
            if hashed.scope in ("file", "class", "local") else None,
            tuple(s.index for s in starts[offset])))
    return out


def levels(line: list[Variable]) -> list[int]:
    """Where each variable of ours stands in the walk: its bucket, or the one
    in front of it for a name the walk does not go by. Where the buckets fall
    the zero initialised variables begin: TAIL, TAIL + 1, ..."""
    out, level = [], 0
    for variable in line:
        if level >= TAIL:
            level += 1
        elif variable.bucket is not None:
            level = variable.bucket if variable.bucket >= level else TAIL
        out.append(level)
    return out


def arrange(variables: list[Variable], told: Told) -> list[Variable]:
    """The variables in the order the told buckets give."""
    by_name = {v.name: v for v in variables}
    rows = [(level, 0, index, v) for index, (level, v) in
            enumerate(zip(levels(variables), variables))
            if v.name not in told.buckets]
    rows += [(level, 1, index, by_name[name]) for index, (name, level) in
             enumerate(told.buckets.items()) if name in by_name]
    return [row[3] for row in sorted(rows, key=lambda row: row[:3])]


def lay(line: list[Variable], told: Told) -> tuple[dict[str, int], int]:
    """({variable: offset}, the section's length) for an order."""
    at, offsets = 0, {}
    for variable in line:
        at = -(-at // variable.align) * variable.align
        offsets[variable.name] = at
        at += told.rooms.get(variable.name, variable.size)
    return offsets, at


def apply(copy: ObjectCopy, told: Told) -> set[str]:
    """Move the variables of an object; the told names it does not have."""
    names = {*told.buckets, *told.rooms}
    section = own_section(copy)
    if section is None:
        return names
    variables = read(copy)
    offsets, length = lay(arrange(variables, told), told)
    copy.lay(section.number, {index: offsets[v.name] for v in variables
                              for index in v.symbols}, length)
    return names - {v.name for v in variables}


def block(length: int, padded: bool) -> int:
    """The room link.exe gives a section: an incremental link adds a fifth to
    the sections of a command-line object."""
    return length + length // 5 if padded else length


def up(value: int, align: int) -> int:
    return -(-value // align) * align
