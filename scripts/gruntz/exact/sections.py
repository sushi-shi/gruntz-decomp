"""gruntz.exact.sections - the order of the sections of one object. Pure.

Every function, string, vtable and type record is a section of its own, and
link.exe lays the sections of one name out in the order of the object's
headers. Where cl wrote them in another order than retail's object had them,
the table moves blocks: everything from one section through another goes
directly behind a third.

A section goes by `section name:first symbol`, without the numbers the
compiler counts up (`$E12`, `$T40`, `$S7`); a second one of that name is `#2`.
An associative section (the exception parts of a function) has no name of its
own here and follows the section it belongs to.
"""

from __future__ import annotations

import re
from bisect import bisect_left
from collections import Counter, defaultdict
from typing import NamedTuple

from gruntz.core import msvc_names
from gruntz.exact.copy import ObjectCopy, Section
from gruntz.exact.table import NONE

#: sections that leave nothing in the image
_SILENT = (".debug", ".drectve")
_NUMBER = re.compile(r"(?<=\$[ET])[0-9]+")


def spelled(name: str) -> str:
    """A symbol's name without what changes with any edit of the source."""
    return _NUMBER.sub("", msvc_names.mask(name))


def keys(copy: ObjectCopy) -> dict[int, str]:
    """{section number: what it goes by}, in the order of the headers."""
    seen, out = Counter(), {}
    for section in copy.sections:
        if section.parent or section.name.startswith(_SILENT):
            continue
        key = f"{section.name}:{spelled(section.first)}"
        seen[key] += 1
        out[section.number] = key if seen[key] == 1 else f"{key}#{seen[key]}"
    return out


class Move(NamedTuple):
    first: str
    last: str                   # NONE: the block is one section
    behind: str                 # NONE: in front of all of its name


def longest(values: list[int]) -> list[int]:
    """Indices of one longest rising run of distinct `values`."""
    ends, at, before = [], [], [-1] * len(values)
    for index, value in enumerate(values):
        place = bisect_left(ends, value)
        if place == len(ends):
            ends.append(value)
            at.append(index)
        else:
            ends[place], at[place] = value, index
        before[index] = at[place - 1] if place else -1
    out, index = [], at[-1] if at else -1
    while index >= 0:
        out.append(index)
        index = before[index]
    return out[::-1]


def moves(present: list[str], wanted: list[str]) -> list[Move]:
    """The fewest block moves that turn the order `present` into `wanted`;
    both hold the same names. In the order of `wanted`."""
    if sorted(present) != sorted(wanted):
        raise ValueError("the two orders do not hold the same sections")
    at = {name: index for index, name in enumerate(present)}
    blocks: list[list[str]] = []
    for name in wanted:
        if blocks and at[blocks[-1][-1]] + 1 == at[name]:
            blocks[-1].append(name)
        else:
            blocks.append([name])
    stay = set(longest([at[block[0]] for block in blocks]))
    out, before = [], NONE
    for index, block in enumerate(blocks):
        if index not in stay:
            out.append(Move(block[0], block[-1] if len(block) > 1 else NONE,
                            before))
        before = block[-1]
    return out


def moved(line: list[str], told: list[Move]) -> tuple[list[str], list[Move]]:
    """`line`, the sections of one name, after the moves, and the moves that
    name a section it does not have."""
    lost, blocks = [], []
    at = {name: index for index, name in enumerate(line)}
    for move in told:
        last = move.first if move.last == NONE else move.last
        if move.first not in at or last not in at or at[last] < at[move.first] \
                or move.behind != NONE and move.behind not in at:
            lost.append(move)
            continue
        blocks.append((line[at[move.first]:at[last] + 1], move))
    gone = {name for block, _move in blocks for name in block}
    out = [name for name in line if name not in gone]
    for block, move in blocks:
        if move.behind == NONE:
            out[0:0] = block
        elif move.behind in out:
            place = out.index(move.behind) + 1
            out[place:place] = block
        else:                            # behind a section that moves later
            lost.append(move)
            out += block
    return out, lost


def apply(copy: ObjectCopy, told: list[Move]) -> list[Move]:
    """Put the sections of an object where `told` says; the moves that do not
    fit the object."""
    names = keys(copy)
    lines: dict[str, list[str]] = defaultdict(list)
    for number, key in names.items():
        lines[copy.sections[number - 1].name].append(key)
    lines = dict(lines)
    by_group: dict[str, list[Move]] = defaultdict(list)
    for move in told:
        by_group[move.first.partition(":")[0]].append(move)
    lost = [move for group, rows in by_group.items() if group not in lines
            for move in rows]
    for group, rows in by_group.items():
        if group in lines:
            lines[group], wrong = moved(lines[group], rows)
            lost += wrong
    number_of = {key: number for number, key in names.items()}
    copy.reorder(arrange(copy.sections, {
        group: [number_of[key] for key in line] for group, line in lines.items()}))
    return lost


def arrange(sections: list[Section], lines: dict[str, list[int]]) -> list[int]:
    """Every section number: the slots of each name filled from its line, and
    the sections that belong to one directly behind it. link.exe decides on an
    associative section when it meets its header, so it must have met the
    parent's: cl never writes them the other way round either."""
    children: dict[int, list[int]] = defaultdict(list)
    for section in sections:
        if section.parent:
            children[section.parent].append(section.number)
    own = {name: iter(line) for name, line in lines.items()}
    out = []
    for section in sections:
        if section.parent:
            continue
        number = next(own[section.name]) if section.name in own \
            else section.number
        out += [number, *children.pop(number, ())]
    if children:
        raise ValueError("an associative section without its parent")
    return out
