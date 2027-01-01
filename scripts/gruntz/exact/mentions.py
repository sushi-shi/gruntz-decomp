"""gruntz.exact.mentions - the order in which an object mentions what it does
not define. Pure.

link.exe reads an object's undefined symbols in the order of its symbol table,
and that decides in which order the members of a library arrive, imports among
them (docs/vc5/linker-flags.md). cl writes an undefined symbol down where it
first needs it: with the function that names it, or, for the members of a
vtable, in the order of its classes' records
(docs/vc5/comdat-order.md). Where a function or a record of ours stands
elsewhere than retail's, its mentions do, too, and a library member arrives
at another time than in retail.

One object asks for several members of one library in one go. If retail has
those members in another order than ours, the object mentioned them in that
order, and the table says so: this symbol stands directly behind that one.
"""

from __future__ import annotations

from itertools import groupby
from typing import NamedTuple

from gruntz.exact import sections
from gruntz.exact.copy import ObjectCopy
from gruntz.exact.table import NONE


class Request(NamedTuple):
    """One member a library delivered."""
    unit: str                   # the object whose symbol asked for it
    library: str
    symbol: str                 # the symbol that did
    places: dict[str, int]      # section name -> where retail has the member
    member: str = ""            # the object that came


class Mention(NamedTuple):
    unit: str
    symbol: str
    behind: str                 # NONE: in front of every other undefined one
    rva: int


def undefined(copy: ObjectCopy) -> list[str]:
    """The names the object mentions and does not define, in its order."""
    return [symbol.name for symbol in copy.symbols if symbol.undefined]


def wanted(requests: list[Request], copies: dict[str, ObjectCopy]
           ) -> list[Mention]:
    """What has to be said so that each object asks for the members of a
    library in retail's order. `requests` are in the order of our link."""
    out: list[Mention] = []
    for (unit, _library), group in groupby(requests, lambda r: r[:2]):
        now = undefined(copies[unit]) if unit in copies else []
        # a directive of the object can ask, too, and stands in no table
        rows = [row for row in group if row.symbol in now]
        if len(rows) < 2:
            continue
        told: dict[str, Mention] = {}
        for section in sorted({name for row in rows for name in row.places}):
            have = sorted((row for row in rows if section in row.places),
                          key=lambda row: now.index(row.symbol))
            if len({row.places[section] for row in have}) < len(have):
                continue
            by_place = sorted(have, key=lambda row: row.places[section])
            line = [row.symbol for row in by_place]
            for move in sections.moves([row.symbol for row in have], line):
                start = line.index(move.first)
                end = 1 + line.index(
                    move.first if move.last == NONE else move.last)
                for row in by_place[start:end]:
                    now.remove(row.symbol)
                # behind the member in front of the block, or in front of the
                # one behind it: what fits the group's other sections
                spots = [now.index(line[start - 1]) + 1] if start else []
                spots += [now.index(line[end])] if end < len(line) else []
                block = line[start:end]
                spot = min(spots, key=lambda k: _falls(
                    rows, [*now[:k], *block, *now[k:]]))
                now[spot:spot] = block
                for at, row in enumerate(by_place[start:end], spot):
                    told[row.symbol] = Mention(
                        unit, row.symbol, now[at - 1] if at else NONE,
                        row.places[section])
        out += told.values()
    return out


def _falls(rows: list[Request], order: list[str]) -> int:
    """How often retail's places fall in the order an object would ask in."""
    rank = {symbol: number for number, symbol in enumerate(order)}
    line = sorted(rows, key=lambda row: rank[row.symbol])
    return sum(a.places[section] > b.places[section]
               for at, a in enumerate(line) for b in line[at + 1:]
               for section in a.places.keys() & b.places.keys())


def apply(copy: ObjectCopy, told: list[Mention]) -> list[Mention]:
    """Put the undefined symbols where `told` says; what the object does not
    mention."""
    lost = []
    for row in told:
        names = undefined(copy)
        if row.symbol not in names or row.behind != NONE \
                and row.behind not in names:
            lost.append(row)
        else:
            copy.mention(row.symbol, None if row.behind == NONE else row.behind)
    return lost
