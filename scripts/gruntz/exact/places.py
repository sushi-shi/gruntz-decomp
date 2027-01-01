"""gruntz.exact.places - where retail has the sections and variables of our
objects.

`gruntz verify link-tier --segments` pairs what our image holds with what
retail holds. Read per object, that says at which address of retail each
section of ours would begin, and from the addresses which of them stand in
their own object there. link.exe takes the objects one after the other, so in
retail's order the objects' numbers never fall; what stands outside that run
is in ANOTHER object in retail. No order inside an object can bring it there:
it is for the source to define it where retail does.
"""

from __future__ import annotations

from collections import defaultdict
from dataclasses import dataclass, field
from typing import NamedTuple

from gruntz.exact import variables
from gruntz.exact.copy import ObjectCopy


class Stray(NamedTuple):
    """Something of ours that retail has in another object."""
    unit: str
    section: str
    name: str
    rva: int
    home: str                   # the object whose things stand around it


@dataclass
class Places:
    #: unit -> section number -> where retail has the section's first byte
    sections: dict[str, dict[int, int]] = field(default_factory=dict)
    #: unit -> variable -> where retail has it, for the unit's own .bss
    variables: dict[str, dict[str, int]] = field(default_factory=dict)
    strays: list[Stray] = field(default_factory=list)
    #: our objects in the order of the link
    line: list[str] = field(default_factory=list)
    #: those on the command line: link.exe pads their sections
    command: set[str] = field(default_factory=set)
    #: every uninitialised section of the image in our order: (the unit, or ''
    #: for a section that is not a unit's own; its alignment; where retail has
    #: it, None for a unit's own)
    storage: list[tuple[str, int, int | None]] = field(default_factory=list)
    #: section name -> [(address, unit)] of what is at home, by address
    homes: dict[str, list[tuple[int, str]]] = field(default_factory=dict)

    def between(self, stray: "Stray") -> list[str]:
        """The objects whose things retail has between a stray and the nearest
        thing of its own object at home: if they are few, all of it is one
        object there. Empty when nothing of the object is at home."""
        rows = self.homes.get(stray.section, [])
        own = [rva for rva, unit in rows if unit == stray.unit]
        if not own:
            return []
        near = min(own, key=lambda rva: abs(rva - stray.rva))
        lo, hi = sorted((near, stray.rva))
        return list(dict.fromkeys(unit for rva, unit in rows
                                  if lo < rva < hi and unit != stray.unit))


def at_home(rows: list[tuple[int, int]]) -> list[bool]:
    """`rows` are (address in retail, number of the object in the link), by
    address; which of them lie on the longest run in which the numbers never
    fall."""
    from bisect import bisect_right
    ends, at, before = [], [], [-1] * len(rows)
    for index, (_rva, rank) in enumerate(rows):
        place = bisect_right(ends, rank)
        if place == len(ends):
            ends.append(rank)
            at.append(index)
        else:
            ends[place], at[place] = rank, index
        before[index] = at[place - 1] if place else -1
    out, index = [False] * len(rows), at[-1] if at else -1
    while index >= 0:
        out[index] = True
        index = before[index]
    return out


def split(rows: list[tuple[int, int, object]]) -> tuple[list, list[tuple]]:
    """[(address, object number, thing)] into the things at home and, as
    (thing, address, number of the object around it), the others."""
    rows = sorted(rows, key=lambda row: row[:2])
    flags = at_home([row[:2] for row in rows])
    home, away, around = [], [], rows[0][1] if rows else 0
    for (rva, rank, thing), stays in zip(rows, flags):
        if stays:
            home.append(thing)
            around = rank
        else:
            away.append((thing, rva, around))
    return home, away


def read(comparison, copies: dict[str, ObjectCopy]) -> Places:
    """The places of the sections of `copies` (our objects by unit) according
    to a `link_segments` comparison of an image that was linked from them."""
    from gruntz.graph import archives
    found = Places()
    found.command = {row.unit for row in archives.read_order()
                     if row.kind == "cmdline"}
    members = {member.unit: member for member in comparison.layout.chosen.values()
               if ":" not in member.label and member.unit in copies}
    first = {unit: min((rva for number, rva in member.placed.items()
                        if member.section(number)["name"] == ".text"),
                       default=min(member.placed.values(), default=0))
             for unit, member in members.items()}
    order = sorted(members, key=first.__getitem__)
    rank = {unit: number for number, unit in enumerate(order)}
    found.line = order

    groups: dict[str, dict] = defaultdict(dict)
    names = {unit: {v.offset: v.name for v in variables.read(copies[unit])}
             for unit in members}
    for item in comparison.cand.items:
        if item.member is None or item.pair is None \
                or item.member.unit not in rank or ":" in item.member.label:
            continue
        unit, number = item.member.unit, item.secnum
        section = copies[unit].sections[number - 1]
        own = variables.own_section(copies[unit])
        if own is not None and own.number == number:
            name = names[unit].get(item.offset)
            if name is not None:
                groups[".bss variables"][unit, name] = item.pair.rva
            continue
        groups[section.name].setdefault((unit, number),
                                        item.pair.rva - item.offset)
    for group, things in groups.items():
        home, away = split([(rva, rank[thing[0]], thing)
                            for thing, rva in things.items()])
        whole = group == ".bss variables"
        found.homes[".bss" if whole else group] = [
            (things[thing], thing[0]) for thing in home]
        for unit, what in home:
            (found.variables if whole else found.sections).setdefault(
                unit, {})[what] = things[unit, what]
        for (unit, what), rva, around in away:
            found.strays.append(Stray(
                unit, ".bss" if whole else group,
                what if whole else copies[unit].sections[what - 1].first,
                rva, order[around]))
    found.storage = _storage(comparison, copies, members)
    return found


def _storage(comparison, copies, members) -> list[tuple[str, int, int | None]]:
    starts: dict[tuple[str, int], int] = {}
    for item in comparison.cand.items:
        if item.member is not None and item.pair is not None:
            key = item.member.label, item.secnum
            starts[key] = min(starts.get(key, 1 << 32), item.pair.rva - item.offset)
    out = []
    for member in comparison.layout.chosen.values():
        unit = member.unit if members.get(member.unit) is member else ""
        own = variables.own_section(copies[unit]) if unit else None
        for number, rva in member.placed.items():
            section = member.section(number)
            if section["name"] != ".bss":
                continue
            mine = own is not None and own.number == number
            start = None if mine else starts.get((member.label, number))
            out.append((rva, unit if mine else "", section["alignment"], start))
    # storage that nothing names has no partner; a library's sections are not
    # padded, so it stands as far in front of the next one as ours does
    line, behind = [], None
    for rva, unit, align, start in sorted(out, key=lambda row: -row[0]):
        if start is None and not unit:
            start = behind and behind[1] - (behind[0] - rva)
        if unit or start is not None:
            line.append((unit, align, start))
        behind = None if unit or start is None else (rva, start)
    return line[::-1]
