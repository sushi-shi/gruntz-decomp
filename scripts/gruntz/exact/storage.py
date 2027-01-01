"""gruntz.exact.storage - the fewest things to tell of uninitialised variables
so that each object's stand where retail's do. Pure; `variables` lays them.

    the objects' variables + where retail has them
        --> one bucket for a header's variable that every object repeats
        --> a bucket for each variable of one object that is still out of order
        --> a room wherever retail has more between two variables than ours
"""

from __future__ import annotations

from collections import Counter, defaultdict
from typing import NamedTuple

from gruntz.exact.variables import (TAIL, Told, Variable, arrange, block, lay,
                                    levels, up)

Places = dict[str, int]                 # variable -> retail's address


class Trouble(NamedTuple):
    """What no bucket and no room can say: the source has to."""
    unit: str
    name: str
    what: str


class Unread(NamedTuple):
    """Storage retail has behind a variable and ours has not: between `least`
    and `most` bytes, which padding cannot explain."""
    unit: str
    name: str
    least: int
    most: int


class Plan(NamedTuple):
    shared: dict[str, int]              # the buckets of every object
    told: dict[str, Told]               # each object's own rows
    trouble: list[Trouble]
    unread: list[Unread]


def heaviest(points: list[tuple[int, tuple]]) -> list[int]:
    """Indices of one longest strictly rising run of the keys of `points`."""
    from bisect import bisect_left
    ends, at, before = [], [], [-1] * len(points)
    for index, (_rva, key) in enumerate(points):
        place = bisect_left(ends, key)
        if place == len(ends):
            ends.append(key)
            at.append(index)
        else:
            ends[place], at[place] = key, index
        before[index] = at[place - 1] if place else -1
    out, index = [], at[-1] if at else -1
    while index >= 0:
        out.append(index)
        index = before[index]
    return out[::-1]


def _keys(variables: list[Variable], buckets: dict[str, int]) -> dict[str, tuple]:
    """What each variable is sorted by, as `variables.arrange` does it."""
    out = {v.name: (level, 0, index) for index, (level, v) in
           enumerate(zip(levels(variables), variables))}
    out |= {name: (level, 1, index)
            for index, (name, level) in enumerate(buckets.items())}
    return out


def _numbered(name: str) -> bool:
    return name.startswith("$S#")


def repeated(units: dict[str, tuple[list[Variable], Places]]) -> dict[str, int]:
    """{variable that several objects have (a header's static, or file statics
    of one name): the one bucket it is told in all of them}, where its own
    name's does not do. A variable that needs another bucket in one of its
    objects is not here: each object tells it then."""
    homes: dict[str, set[str]] = defaultdict(set)
    for unit, (variables, places) in units.items():
        for v in variables:
            if v.name in places and not _numbered(v.name):
                homes[v.name].add(unit)
    shared = {name for name, found in homes.items() if len(found) > 1}
    # where every object of a group stands right as it is, nothing is told
    wrong = {unit for unit, found in units.items() if order(unit, *found, {})[0]}
    shared = {name for names in _together({n: homes[n] for n in shared})
              if any(homes[n] & wrong for n in names) for name in names}
    while True:
        told: dict[str, int] = {}
        for names in _together({name: homes[name] for name in shared}):
            told |= _one_for_all(units, names)
        apart = {name for unit, found in units.items()
                 for name in order(unit, *found, told)[0] if name in told}
        if not apart:
            return dict(sorted(told.items(), key=lambda row: (row[1], row[0])))
        shared -= apart


def _together(homes: dict[str, set[str]]) -> list[set[str]]:
    """The names in groups that no object connects: the buckets of one group
    say nothing about another's."""
    groups: list[tuple[set[str], set[str]]] = []
    for name in sorted(homes):
        names, objects = {name}, set(homes[name])
        for group in [g for g in groups if g[1] & objects]:
            groups.remove(group)
            names |= group[0]
            objects |= group[1]
        groups.append((names, objects))
    return [names for names, _objects in groups]


def _one_for_all(units: dict[str, tuple[list[Variable], Places]],
                 shared: set[str]) -> dict[str, int]:
    """The buckets for `shared` with which the table gets the fewest rows."""
    natural, before = {}, defaultdict(Counter)
    wrong = defaultdict(lambda: [0] * TAIL)
    for variables, places in units.values():
        level = dict(zip((v.name for v in variables), levels(variables)))
        for one in variables:
            if one.name not in places or one.name not in shared:
                continue
            if one.bucket is not None:
                natural[one.name] = one.bucket
            for other in variables:
                if other.name not in places or other is one:
                    continue
                first = places[one.name] < places[other.name]
                if other.name in shared:
                    before[one.name][other.name] += 1 if first else -1
                    continue
                # with a bucket on the wrong side of the other variable's
                # one of the two is out of order
                edge = min(level[other.name], TAIL)
                for at in range(edge, TAIL) if first else range(edge):
                    wrong[one.name][at] += 1
    # retail's order of the shared ones: who stands in front of most others. A
    # tie goes by name: every run has to make the same table
    line = sorted(shared, key=lambda name: (-sum(
        1 for count in before[name].values() if count > 0), name))
    mixed = {unit: found for unit, found in units.items()
             if any(v.name in shared for v in found[0])}
    tried = {}
    for price in (100.0, 1.0, 0.3, 0.1, 0.03, 0.01):
        buckets = _cheapest(line, natural, wrong, price)
        told = {name: at for name, at in zip(line, buckets)
                if at != natural.get(name)}
        if buckets and tuple(buckets) not in tried:
            tried[tuple(buckets)] = len(told) + sum(
                len(order(unit, *found, told)[0])
                for unit, found in mixed.items()), told
    return min(tried.values(), key=lambda found: found[0])[1] if tried else {}


def _cheapest(line, natural, wrong, price: float) -> tuple[int, ...]:
    """The rising buckets for `line` that cost least: one a bucket that is not
    the name's own, `price` a variable it puts out of order."""
    best: list = [(0, ())] * (TAIL + 1)     # best[k] uses buckets below k
    for name in line:
        found: list = [None] * (TAIL + 1)
        for at in range(TAIL):
            here = None
            if best[at] is not None:
                cost, buckets = best[at]
                here = (cost + price * wrong[name][at]
                        + (at != natural.get(name)), (*buckets, at))
            found[at + 1] = min((x for x in (found[at], here) if x is not None),
                                default=None, key=lambda x: x[0])
        best = found
    return best[TAIL][1] if best[TAIL] else ()


def order(unit: str, variables: list[Variable], places: Places,
          shared: dict[str, int]) -> tuple[dict[str, int], list[Trouble]]:
    """The buckets to tell for one object behind the shared ones."""
    have = {v.name for v in variables}
    base = {name: at for name, at in shared.items() if name in have}
    line = sorted((v.name for v in variables if v.name in places),
                  key=places.__getitem__)
    forced: set[str] = set()
    for _round in range(len(line) + 1):
        keys = _keys(variables,
                     {n: b for n, b in base.items() if n not in forced})
        names = [name for name in line if name not in forced]
        kept = {names[index] for index in
                heaviest([(places[name], keys[name]) for name in names])}
        told, stuck, last, at = {}, None, 0, 0
        while at < len(line) and stuck is None:
            if line[at] in kept:
                last = keys[line[at]][0]
                at += 1
                continue
            end = at
            while end < len(line) and line[end] not in kept:
                end += 1
            limit = keys[line[end]][0] if end < len(line) else \
                max(TAIL, last + 1)
            for number, name in enumerate(line[at:end], 1):
                level = last + (limit - last) * number // (end - at + 1)
                if level >= limit:
                    stuck = line[end]
                    break
                told[name] = level
            at = end
        if stuck is None:
            break
        forced.add(stuck)
    merged = Told({**{n: b for n, b in base.items() if n not in told}, **told}, {})
    result = [v.name for v in arrange(variables, merged) if v.name in places]
    if result != line:
        wrong = next(a for a, b in zip(line, result) if a != b)
        return told, [Trouble(unit, wrong, "stands out of order even when told")]
    return told, []


def lengths(start: int, longest: int, padded: bool, align: int, end: int
            ) -> range:
    """The lengths up to `longest` of a section at `start` behind which
    link.exe begins the next one at `end`."""
    good = [n for n in range(longest + 1)
            if up(start + block(n, padded), align) == end]
    return range(good[0], good[-1] + 1) if good else range(0)


def rooms(unit: str, variables: list[Variable], places: Places, told: Told,
          following: int | None, align: int, padded: bool
          ) -> tuple[dict[str, int], list[Trouble], list[Unread]]:
    """The rooms to tell for one object whose order is right. `following` is
    where retail has the next section, `align` that section's alignment.

    link.exe leaves a fifth of a section free behind it. Where retail leaves
    exactly that much between two variables of ours, it is no storage: another
    object begins there, and the source has one file too few."""
    line = arrange(variables, told)
    out: dict[str, int] = {}
    trouble, unread = [], []
    home = [v for v in line if v.name in places]
    if not home:
        return out, trouble, unread
    offsets, _length = lay(line, told)
    start = places[home[0].name] - offsets[home[0].name]
    boundaries = 0
    for one, other in zip(home, home[1:]):
        offsets, _length = lay(line, Told(told.buckets, out))
        ours = offsets[other.name] - offsets[one.name]
        theirs = places[other.name] - places[one.name]
        between = line[line.index(one) + 1:line.index(other)]
        if ours == theirs:
            continue
        if ours > theirs and (between or theirs < 1):
            trouble.append(Trouble(
                unit, other.name, f"stands {ours - theirs} bytes lower in retail"
                + (f": {between[0].name} is not in this object" if between else "")))
            continue
        length = places[one.name] + one.size - start
        if padded and length >= 40 and theirs - one.size >= length // 5 and \
                up(start + block(length, padded), other.align) == places[other.name]:
            trouble.append(Trouble(
                unit, other.name, f"begins another object: {one.name} ends one "
                f"of {length} bytes and its free fifth"))
            start = places[other.name]
            boundaries += 1
            continue
        out[one.name] = theirs
        unread.append(Unread(unit, one.name,
                             max(theirs - one.size - other.align + 1, 0),
                             theirs - one.size))
    if following is None:
        return out, trouble, unread
    offsets, length = lay(line, Told(told.buckets, out))
    last = line[-1]
    if boundaries:
        length = places[home[-1].name] + home[-1].size - start
    if up(start + block(length, padded), align) == following:
        return out, trouble, unread
    good = lengths(start, following - start, padded, align, following)
    if good and good[0] > length:
        # a stranger to retail's object that stands last stays last
        final = home[-1]
        unread.append(Unread(unit, final.name, good[0] - length, good[-1] - length))
        if not boundaries:
            behind = length - offsets[final.name] - out.get(final.name, final.size)
            out[final.name] = good[0] - behind - offsets[final.name]
        return out, trouble, unread
    spare = length - last.size
    if home[-1] is not last:
        what = f"makes the object longer than retail's: {last.name} is not in it"
    elif good and good[-1] > spare:
        what = (f"is {max(good[0] - spare, 1)} to {good[-1] - spare} bytes long in "
                f"retail, not {last.size}")
    elif padded and up(start + length, 4) == following:
        what = "is followed by the next object's variables without a free " \
               "fifth: one object in retail"
    else:
        what = "is not the last variable of the object in retail"
    trouble.append(Trouble(unit, last.name, what))
    return out, trouble, unread


def plan(units: dict[str, tuple[list[Variable], Places]],
         line: list[tuple[str, int, int | None]], padded: set[str]) -> Plan:
    """What to tell of all objects. `line` is `places.Places.storage`."""
    shared = repeated(units)
    told, trouble, whole, unread = {}, [], {}, []
    for unit, (variables, places) in units.items():
        buckets, wrong = order(unit, variables, places, shared)
        trouble += wrong
        told[unit] = Told(buckets, {})
        have = {v.name for v in variables}
        whole[unit] = Told({**{name: at for name, at in shared.items()
                               if name in have and name not in buckets},
                            **buckets}, {})

    def start(unit: str) -> int | None:
        variables, places = units[unit]
        home = [v for v in variables if v.name in places]
        if not home:
            return None                 # retail has nothing of this object
        first = min(home, key=lambda v: places[v.name])
        offsets, _length = lay(arrange(variables, whole[unit]), whole[unit])
        return places[first.name] - offsets[first.name]

    row = [(unit, align, start(unit) if unit else at) for unit, align, at in line]
    row = [entry for entry in row if entry[2] is not None]
    for (unit, _align, _at), (_next, align, following) in \
            zip(row, [*row[1:], ("", 1, None)]):
        if unit:
            found, wrong, spare = rooms(unit, *units[unit], whole[unit],
                                        following, align, unit in padded)
            told[unit].rooms.update(found)
            trouble += wrong
            unread += spare
    return Plan(shared, told, trouble, unread)
