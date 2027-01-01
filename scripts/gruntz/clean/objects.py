"""Are two COFF objects the same contributions to a link?

cl 5.0 writes vtables, RTTI records and inline functions in an order that
follows the addresses of its own allocations. Comments, macros and the path of
the source all move it, so the object of a cleaned source can hold the same
sections in another order. `contributions` is an object without that order;
`functions` is the order that is the source's own.

The name of an unnamed namespace holds the path of the source and the time of
the compile; both are left out.
"""

from collections import Counter
import re
import struct

_STATIC, _FILE, _WEAK = 3, 103, 105
_COMDAT, _ANY, _ASSOCIATIVE = 0x1000, 2, 5
_UNNAMED = re.compile(r'\?%[^@]*@')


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


def functions(data):
    """The sections cl writes in the order of the source: those that are no
    COMDAT or one that may be defined only once."""
    parts, _names = _parts(data)
    return [identity for identity, selection, *_rest in parts
            if selection is None or selection not in (_ANY, _ASSOCIATIVE)]


def emission(data):
    """The object as cl wrote it: its sections and its symbols in order."""
    return _parts(data)


def difference(ours, theirs):
    """Why two objects are not the same contributions, or ''."""
    for mine, other, what in zip(contributions(ours), contributions(theirs),
                                 ('section', 'symbol')):
        extra, lost = list((mine - other).elements()), list((other - mine).elements())
        if extra or lost:
            first = (extra or lost)[0][0]
            name = first if isinstance(first, str) else ' '.join(
                [first[0], *(symbol for _value, symbol in first[1][:1])])
            return (f'{len(extra)} {what}(s) of its own and {len(lost)} missing, the first '
                    f'{name}')
    if functions(ours) != functions(theirs):
        return 'its functions stand in another order'
    return ''
