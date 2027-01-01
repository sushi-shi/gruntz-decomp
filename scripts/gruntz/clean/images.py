"""Are two linked images the same things in another order?

cl 5.0 orders type records, vtables and the thunks of vtables by addresses in
its own memory, and its symbol table mentions names in the same order
(docs/vc5/comdat-order.md). The inline functions of a precompiled header, and
with them the strings they name, have no fixed place among a unit's own functions
(gruntz.clean.objects). link.exe takes two orders from the mentions: that
of the jumps to functions whose names share a bucket (docs/vc5/thunk-order.md),
and that in which the members of the libraries arrive (docs/vc5/linker-flags.md).
`compare` proves that nothing else tells two images apart. Each link's map cuts
its image into things: what stands from one symbol to the next, and each jump of
the incremental linker's table. Then

* both images have the same things, each name as often;
* a thing has the same bytes in both, where an address counts as the thing it
  leads to. Every absolute address is in the relocation table, and that table
  has to name the same places;
* inside an object's share of the image only things of these kinds change their
  place, and only the shares of library members change theirs;
* headers, imports and resources are the same bytes.
"""

import bisect
from collections import Counter, defaultdict
from itertools import groupby
import re
import struct
from typing import NamedTuple

from gruntz.clean.objects import RECORD, THUNK, VTABLE, kind
from gruntz.exact.sections import longest

#: More kinds of things: what several objects can share, and an entry of the
#: incremental linker's table. Then what the order of the libraries' members
#: changes.
INLINE, STRING, JUMP = 'inline function', 'string', 'jump'
MEMBER, KEPT = 'library member', 'shared thing kept from another member'
_GROUP = re.compile(r'^ ([0-9a-f]{4}):([0-9a-f]{8}) [0-9a-f]{8}H (\S+)')
_PUBLIC = re.compile(r'^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})(.*)$')
#: The opcodes in front of a relative address: call, jmp, the long jcc.
_BRANCH = re.compile(rb'[\xe8\xe9]|\x0f[\x80-\x8f]')
#: What the linker and the compiler leave between two things.
_FILL = (b'', b'\0', b'\x90', b'\xcc')
#: The sections in which nothing may differ.
_FIXED = ('.idata', '.rsrc')


class Thing(NamedTuple):
    key: tuple                  # its names, and which one of these it is
    start: int
    end: int
    kind: str | None            # one of those that may move
    part: tuple                 # the group of sections it is in and its object, ''
                                # where it has none: an object's share of the link

    @property
    def pulled(self):
        """Is it a library member's?"""
        return ':' in self.part[1]


class Image:
    """A PE image cut into things by the map of its link."""

    def __init__(self, data, text):
        self.data = data
        pe, = struct.unpack_from('<I', data, 0x3C)
        count, = struct.unpack_from('<H', data, pe + 6)
        optional = pe + 24
        table = optional + struct.unpack_from('<H', data, pe + 20)[0]
        self.base, = struct.unpack_from('<I', data, optional + 28)
        self.sections = {}      # name: (first address, end, its bytes from the file)
        header = bytearray(data[:struct.unpack_from('<I', data, optional + 60)[0]])
        header[optional + 140:optional + 144] = bytes(4)    # the relocation table's length
        for at in range(table, table + count * 40, 40):
            length, start, size, place = struct.unpack_from('<IIII', data, at + 8)
            name = data[at:at + 8].rstrip(b'\0').decode('latin-1')
            self.sections[name] = (start, start + length, data[place:place + min(size, length)])
            header[at + 8:at + 12] = bytes(4)       # its lengths follow from its things
            header[at + 16:at + 24] = bytes(8)
        self.header = bytes(header)
        self.addresses = self._addresses()
        self.groups = self._groups(text)
        self.things = self._things(self._names(text))
        self._starts = [thing.start for thing in self.things]
        self.of = {thing.key: thing for thing in self.things}

    def read(self, start, end):
        """The bytes at [start, end), as the loader fills them."""
        for first, last, data in self.sections.values():
            if first <= start < last:
                held = data[start - first:end - first]
                return held + bytes(end - start - len(held))
        raise ValueError(f'nothing stands at 0x{start:x}')

    def _addresses(self):
        """Every place the relocation table names, in order. The table holds
        nothing else: written again from the places it has the same bytes."""
        held, places, at = self.sections['.reloc'][2], [], 0
        while at + 8 <= len(held):
            page, length = struct.unpack_from('<II', held, at)
            if length < 8:
                break
            places += [page + (entry & 0xFFF) for entry, in
                       struct.iter_unpack('<H', held[at + 8:at + length]) if entry]
            at += length
        table = b''
        for page, block in groupby(places, lambda place: place & ~0xFFF):
            entries = [0x3000 | place & 0xFFF for place in block]
            entries += [0] * (len(entries) % 2)
            table += struct.pack(f'<II{len(entries)}H', page, 8 + 2 * len(entries), *entries)
        if places != sorted(places) or table != held.rstrip(b'\0').ljust(len(table), b'\0'):
            raise ValueError('the relocation table is not the linker\'s')
        return places

    def _groups(self, text):
        """[(address, name)] of the sections the linker put together by name:
        .rdata is followed by .rdata$r in one section of the image."""
        starts = [start for start, _last, _data in self.sections.values()]
        found = {start: name for name, (start, _last, _data) in self.sections.items()}
        for group in map(_GROUP.match, text.splitlines()):
            if group and int(group[1], 16) <= len(starts):
                found[starts[int(group[1], 16) - 1] + int(group[2], 16)] = group[3]
        return sorted(found.items())

    def _names(self, text):
        """{address: [(name, object, is it inline)]} of the map's symbols. A
        static one goes by its object as well."""
        names, static = defaultdict(list), False
        for line in text.splitlines():
            static |= line.strip() == 'Static symbols'
            symbol = _PUBLIC.match(line)
            if symbol:
                owner = symbol[3][5:].strip()
                names[int(symbol[2], 16) - self.base].append(
                    (f'{symbol[1]} of {owner}' if static else symbol[1], owner,
                     'i' in symbol[3][:5]))
        return names

    def _things(self, names):
        addresses = set(self.addresses)
        records = {at for at, known in names.items()
                   if any(name.startswith('??_R4') for name, *_rest in known)}
        starts = {}             # first address: (its names, kind, section, object)
        for section, (first, last, _data) in self.sections.items():
            starts[first] = ((section,), None, section, '')
            for at in [at for at in names if first <= at < last]:
                known, start = tuple(sorted({name for name, *_rest in names[at]})), at
                what = (kind(known, self.read(at, at + 7) if section == '.text' else b'')
                        or (STRING if known[0].startswith('??_C@') else None)
                        or (INLINE if names[at][0][2] else None))
                if (what == VTABLE and at - 4 in addresses and at - 4 not in names
                        and self._pointer(at - 4) in records):
                    start -= 4              # the locator belongs to the vtable
                starts[start] = (known, what, section, names[at][0][1])
        self._jumps(names, starts)
        edges = sorted([*starts, *(last for _first, last, _data in self.sections.values())])
        seen, things, groups = Counter(), [], [at for at, _name in self.groups]
        for start in sorted(starts):
            known, what, _section, owner = starts[start]
            group = self.groups[bisect.bisect_right(groups, start) - 1][1]
            seen[known] += 1
            things.append(Thing((known, seen[known]), start,
                                edges[bisect.bisect_right(edges, start)], what,
                                (group, owner)))
        return things

    def _jumps(self, names, starts):
        """Each jump of the table at the head of .text is a thing named by the
        function it leads to; what stands behind the last is one more."""
        first, last, data = self.sections['.text']
        at = first
        while at < last and data[at - first] == 0xCC:
            at += 1
        table = at
        while at + 5 <= last and data[at - first] == 0xE9 and at not in names:
            target = at + 5 + struct.unpack_from('<i', data, at - first + 1)[0]
            leads = sorted(name for name, *_rest in names.get(target, [(f'0x{target:x}',)]))
            starts[at] = ((JUMP, *leads), JUMP, '.text', '')
            at += 5
        if at > table and at < last and at not in starts:
            starts[at] = (('behind the jumps',), None, '.text', '')

    def _pointer(self, at):
        return struct.unpack('<I', self.read(at, at + 4))[0] - self.base

    def place(self, address):
        """(key of the thing at an address, how far inside), or None."""
        at = bisect.bisect_right(self._starts, address) - 1
        return (self.things[at].key, address - self.things[at].start) if at >= 0 else None

    def fields(self, thing):
        """Where a thing holds absolute addresses, from its start."""
        first, last = (bisect.bisect_left(self.addresses, at) for at in (thing.start, thing.end))
        return [at - thing.start for at in self.addresses[first:last]]


def _named(key):
    """What a report calls a thing."""
    names, number = key
    if names[0] == JUMP:
        return f'the jump to {names[1]}'
    return names[0] + (f'#{number}' if number > 1 else '')


def _differs(ours, theirs, mine, other):
    """Where a thing is not its partner, or None: another byte, or an address
    that leads to another thing."""
    a, b = ours.read(mine.start, mine.end), theirs.read(other.start, other.end)
    length = min(len(a), len(b))
    for rest in (a[length:], b[length:]):
        if rest.strip(rest[:1]) or rest[:1] not in _FILL:
            return length
    fields = ours.fields(mine)
    if fields != theirs.fields(other):
        return min(set(fields) ^ set(theirs.fields(other)))
    said = set()                # the bytes that are part of an address
    for at in fields:
        x, y = (struct.unpack_from('<I', data, at)[0] - image.base
                for image, data in ((ours, a), (theirs, b)))
        if ours.place(x) != theirs.place(y) or ours.place(x) is None:
            return at
        said.update(range(at, at + 4))
    first, last, _data = ours.sections['.text']
    for branch in _BRANCH.finditer(a) if first <= mine.start < last else ():
        at = branch.end()
        if at + 4 > length or at in said:
            continue
        x, y = (ours.place(mine.start + at + 4 + struct.unpack_from('<i', a, at)[0]),
                theirs.place(other.start + at + 4 + struct.unpack_from('<i', b, at)[0]))
        if x and x == y:
            said.update(range(at, at + 4))
        elif x and y and not x[1] and not y[1]:
            return at           # the start of one thing here and of another there
    if a[:length] == b[:length]:
        return None
    return next((at for at in range(length) if a[at] != b[at] and at not in said), None)


def compare(ours, theirs):
    """(why two images are not the same things in an order that cl's addresses
    explain, what stands in another order: {kind: [names]})."""
    lost, extra = set(theirs.of) - set(ours.of), set(ours.of) - set(theirs.of)
    if lost or extra:
        return (f'{len(extra)} thing(s) of its own and {len(lost)} missing, the first '
                f'{_named(min(extra or lost, key=repr))}'), {}
    if ours.header != theirs.header:
        return 'the headers differ', {}
    for name in _FIXED:
        if ours.sections.get(name) != theirs.sections.get(name):
            return f'{name} differs', {}
    for mine in ours.things:
        if mine.part[0].startswith((*_FIXED, '.reloc')):
            continue
        at = _differs(ours, theirs, mine, theirs.of[mine.key])
        if at is not None:
            return f'{_named(mine.key)} differs at +0x{at:x}', {}
    kept = {thing.key: None for thing in ours.things
            if thing.part != theirs.of[thing.key].part}
    for key in kept:
        if not (ours.of[key].pulled and theirs.of[key].pulled):
            return f'{_named(key)} is another object\'s', {}
    lines, members = zip(*(_steady(image, kept) for image in (ours, theirs)))
    first = next((mine for mine, other in zip(*lines) if mine != other), None) or next(
        (run[0] for run in members[0] - members[1]), None)
    if first:
        return f'{_named(first)} stands in another order', {}
    return '', moved(ours, theirs, kept)


def _steady(image, kept):
    """The things that keep their order: those of the command line's objects in
    one line, and the share of each library member, which moves as a whole.
    `kept` came from another member."""
    line, members = [], Counter()
    for (_group, owner), run in groupby((thing for thing in image.things if thing.kind is None
                                         and thing.key not in kept), lambda thing: thing.part):
        keys = tuple(thing.key for thing in run)
        if ':' in owner:
            members[keys] += 1
        else:
            line += keys
    return line, members


def moved(ours, theirs, kept=()):
    """{kind: the fewest of it that change places}. The things of an object that
    keep their order cut its part into stretches: a thing moved when its stretch
    is another, or when it is outside the longest run both have of a stretch."""
    def stretches(image):
        number, found = Counter(), {}
        for thing in image.things:
            number[thing.part] += thing.kind is None
            if thing.kind:
                found[thing.key] = (thing.part, number[thing.part])
        return found

    def outside(mine, other):
        rank = {name: at for at, name in enumerate(other)}
        stay = set(longest([rank[name] for name in mine]))
        return [name for at, name in enumerate(mine) if at not in stay]

    def members(image):
        return list(dict.fromkeys(thing.part for thing in image.things if thing.pulled))
    lines = tuple(defaultdict(list) for _image in range(2))
    mine, other = stretches(ours), stretches(theirs)
    steady = {key for key in mine if other[key] == mine[key]}
    for line, found in zip(lines, (mine, other)):
        for key in found:
            if key in steady:
                line[found[key]].append(key)
    change = {key for key in mine if key not in steady and key not in kept}
    for stretch, line in lines[0].items():
        change.update(outside(line, lines[1][stretch]))
    found = defaultdict(list)
    for key in mine:
        if key in change:
            found[ours.of[key].kind].append(_named(key))
    parts = [part for part in members(ours) if part in set(members(theirs))]
    found[MEMBER] = sorted({owner for _section, owner in outside(
        parts, [part for part in members(theirs) if part in set(parts)])})
    found[KEPT] = [_named(key) for key in kept]
    return {what: found[what] for what in (RECORD, VTABLE, THUNK, INLINE, STRING, JUMP,
                                           MEMBER, KEPT) if found[what]}


def report(found):
    """`101 type records, 2 jumps (the jump to ...)`"""
    said = []
    for what, names in found.items():
        shown = f' ({", ".join(names)})' if len(names) <= 4 else ''
        said.append(f'{len(names)} {what}{"s" if len(names) > 1 else ""}{shown}')
    return ', '.join(said)
