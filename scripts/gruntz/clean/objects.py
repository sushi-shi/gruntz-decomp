"""Are two COFF objects the same contributions to a link?

cl 5.0 writes type records, vtables and the thunks of vtables in an order that
follows the addresses of its own allocations (docs/vc5/comdat-order.md). Every
macro and every path in front of a class moves it, so the object of a cleaned
source can hold the same sections in another order, and its symbol table names
them in another one. In a unit with a precompiled header one thing more moves:
cl places the header's inline functions among the unit's own by an offset that
grows with the numbers of the source's lines, so a comment less can put one
behind the next function. `contributions` is an object without any order;
`steady` is the order that is the source's own, that of everything else.

The name of an unnamed namespace holds the path of the source and the time of
the compile; both are left out.
"""

from collections import Counter
import re
import struct

_STATIC, _FILE, _WEAK = 3, 103, 105
_COMDAT, _ANY, _ASSOCIATIVE = 0x1000, 2, 5
_UNNAMED = re.compile(r'\?%[^@]*@')
#: What cl orders by addresses, and how to say it.
RECORD, VTABLE, THUNK = 'type record', 'vtable', 'vtable thunk'
#: `sub ecx, n` and a jump: all an adjusting thunk holds.
_ADJUSTOR = re.compile(rb'(?:\x83\xe9.|\x81\xe9.{4})\xe9', re.S)


def kind(names, code=b''):
    """Which of the three the thing with these names is, or None; `code` is
    what it starts with when it is code."""
    for name in names:
        if name.startswith('??_R'):
            return RECORD
        if name.startswith(('??_7', '??_8')):
            return VTABLE
    return THUNK if _ADJUSTOR.match(code) else None


def _read(data):
    """(sections, symbols): [(name, flags, bytes, relocations)] and {table
    index: (name, value, section, type, class, aux)}."""
    machine, count, _time, table, entries, optional = struct.unpack_from('<HHIIIH', data)
    if machine != 0x14C:
        raise ValueError('not an i386 COFF object')
    strings, symbols, at = table + entries * 18, {}, 0

    def text(offset):
        return data[offset:data.index(b'\0', offset)].decode('latin-1')

    while at < entries:
        entry = table + at * 18
        raw = data[entry:entry + 8]
        name = (text(strings + struct.unpack_from('<I', raw, 4)[0]) if raw[:4] == bytes(4)
                else raw.rstrip(b'\0').decode('latin-1'))
        value, section, kind, storage, aux = struct.unpack_from('<IhHBB', data, entry + 8)
        if storage != _FILE:
            symbols[at] = (_UNNAMED.sub('?%@', name), value, section, kind, storage,
                           data[entry + 18:entry + 18 + aux * 18])
        at += 1 + aux
    sections = []
    for index in range(count):
        header = 20 + optional + index * 40
        size, start, relocations = struct.unpack_from('<III', data, header + 16)
        number, _lines, flags = struct.unpack_from('<HHI', data, header + 32)
        sections.append((data[header:header + 8].rstrip(b'\0').decode('latin-1'), flags,
                         data[start:start + size] if start else size,
                         [struct.unpack_from('<IIH', data, relocations + at * 10)
                          for at in range(number)]))
    return sections, symbols


def _identities(sections, symbols):
    """What each section is known by, and each COMDAT's selection: its name, the
    symbols defined in it, and for an associative one the section it follows."""
    defined, selection, parents = {}, {}, {}
    for name, value, section, _kind, storage, aux in symbols.values():
        if section <= 0:
            continue
        flags = sections[section - 1][1]
        if storage == _STATIC and value == 0 and aux and name == sections[section - 1][0]:
            if flags & _COMDAT:
                selection[section] = aux[14]
                parents[section] = struct.unpack_from('<H', aux, 12)[0]
        else:
            defined.setdefault(section, []).append((value, name))

    def identity(section):
        parent = (identity(parents[section]) if selection.get(section) == _ASSOCIATIVE
                  and parents[section] != section else None)
        return (sections[section - 1][0], tuple(sorted(defined.get(section, ()))), parent)

    return {at: identity(at) for at in range(1, len(sections) + 1)}, selection


def _parts(data):
    """[(identity, selection, flags, bytes, relocations)] in the object's order,
    and its symbols."""
    sections, symbols = _read(data)
    known, selection = _identities(sections, symbols)

    def target(index):
        name, value, section, _kind, storage, aux = symbols[index]
        inside = section > 0 and storage == _STATIC and aux and name == sections[section - 1][0]
        return ('section', known[section]) if inside else (name, value)

    parts = [(known[at], selection.get(at), flags, content,
              tuple((place, target(index), kind) for place, index, kind in relocations))
             for at, (_name, flags, content, relocations) in enumerate(sections, 1)]
    names = [(name, value, known[section] if section > 0 else section, kind, storage,
              symbols[struct.unpack_from('<I', aux)[0]][0] + repr(aux[4:8])
              if storage == _WEAK else '')
             for name, value, section, kind, storage, aux in symbols.values()]
    return parts, names


def contributions(data):
    """Everything the object gives a link, without the order it stands in."""
    parts, names = _parts(data)
    return Counter(parts), Counter(names)


def steady(data, precompiled=False):
    """The sections cl writes in the order of the source, in lines that each
    keep their order: all but the three kinds and what belongs to one of them.
    That is one line, and two with a `precompiled` header: the unit's own
    sections, and the inline functions it shares with others. The strings of
    those go where they go and are in neither."""
    parts, _names = _parts(data)
    free = {identity for identity, _selection, _flags, content, _relocations in parts
            if kind([symbol for _value, symbol in identity[1]],
                    content if identity[0] == '.text' else b'')}
    shared = {identity for identity, selection, *_rest in parts if selection == _ANY}

    def among(identity, known):
        return identity is not None and (identity in known or among(identity[2], known))
    line = [identity for identity, *_rest in parts if not among(identity, free)]
    if not precompiled:
        return [line]
    return [[identity for identity in line if not among(identity, shared)],
            [identity for identity in line if identity in shared and identity[0] == '.text']]


def emission(data):
    """The object as cl wrote it: its sections and its symbols in order."""
    return _parts(data)


def difference(ours, theirs, precompiled=False):
    """Why two objects of a unit are not the same contributions in an order that
    cl's addresses and offsets explain, or ''."""
    for mine, other, what in zip(contributions(ours), contributions(theirs),
                                 ('section', 'symbol')):
        extra, lost = list((mine - other).elements()), list((other - mine).elements())
        if extra or lost:
            first = (extra or lost)[0][0]
            name = first if isinstance(first, str) else ' '.join(
                [first[0], *(symbol for _value, symbol in first[1][:1])])
            return (f'{len(extra)} {what}(s) of its own and {len(lost)} missing, the first '
                    f'{name}')
    for lines in zip(steady(ours, precompiled), steady(theirs, precompiled)):
        for mine, other in zip(*lines):
            if mine != other:
                return f'{mine[0]} {mine[1][0][1] if mine[1] else ""} stands in another order'
    return ''
