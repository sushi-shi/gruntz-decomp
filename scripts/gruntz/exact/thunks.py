"""gruntz.exact.thunks - which functions the linker has to know by another name.

The incremental jump table follows a hash of each decorated name
(docs/vc5/thunk-order.md). Retail's table is known slot by slot, the names
are not. This module decides which of our names can stay and what the others
have to be called in the copies of the objects, so that link.exe writes the
jumps in retail's order.

    bucket(slot k) <= bucket(slot k+1), and where both are one bucket the
    name of slot k was met later than the one of slot k+1

`met` is the place of a name in the order the linker met them; a stand-in
takes its function's. So with

    steps(k) = how many slots t below k have met(t) < met(t+1)

an assignment is right when bucket(k) - steps(k) never falls. The names that
stay are the heaviest run of our names in which it does not; the slots between
two of them get buckets spread over the room there is.
"""

from __future__ import annotations

from bisect import bisect_left
from typing import NamedTuple

from gruntz.verify.thunk_order import (HASH_MODULUS, bucket, feed,
                                       symbol_hash)

#: What stands behind our name in a stand-in, in front of the searched letters.
MARK = "$at$"
_LETTERS = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
#: A stand-in's hash is below this modulo twice this, so its bucket is the
#: same in every table of up to this many buckets: one symbol more or fewer
#: does not move it.
STEADY = 0x1000

#: What it costs to give a name up: one the toolchain's objects mention cannot
#: be, a stand-in the table has already is only kept to keep the table steady.
PINNED, PROVEN, FITTING, REFUTED, KEPT = 10 ** 9, 10 ** 6, 10 ** 3, 100, 1


class Slot(NamedTuple):
    """One jump of retail's table, as far as the choice needs it."""
    name: str                  # ours, decorated
    met: int                   # its place in the order the linker met names
    weight: int                # what it costs to give the name up
    told: str = ""             # the stand-in the table has for it now


def steps(slots: list[Slot]) -> list[int]:
    """For each slot, how often the bucket must have grown before it."""
    out, count = [], 0
    for index, slot in enumerate(slots):
        if index and slots[index - 1].met < slot.met:
            count += 1
        out.append(count)
    return out


def choose(slots: list[Slot], buckets: int) -> dict[int, str]:
    """{slot: the name it keeps}: our own name wherever the heaviest right
    assignment has it, else a stand-in of the present table that is still
    right. The slots left out need a new stand-in."""
    room = steps(slots)
    if not slots:
        return {}
    top = buckets - 1 - room[-1]
    points = []                              # (level, slot, weight, name)
    for index, slot in enumerate(slots):
        for name, weight in ((slot.name, slot.weight),
                             (slot.told, KEPT)):
            if not name or not weight:
                continue
            level = bucket(symbol_hash(name), buckets) - room[index]
            if 0 <= level <= top:
                points.append((level, index, weight, name))
    # heaviest non-decreasing run over (slot, level), one point a slot: a
    # Fenwick tree of the best total ending at or below each level
    levels = sorted({point[0] for point in points})
    tree = [(0, -1)] * (len(levels) + 1)

    def best(at: int) -> tuple[int, int]:
        found = (0, -1)
        while at > 0:
            found = max(found, tree[at])
            at -= at & -at
        return found

    points.sort(key=lambda point: (point[1], point[0]))
    total, back = [0] * len(points), [-1] * len(points)
    start = 0
    while start < len(points):
        end = start
        while end < len(points) and points[end][1] == points[start][1]:
            end += 1
        places = []
        for k in range(start, end):
            place = bisect_left(levels, points[k][0]) + 1
            weight, before = best(place)
            total[k], back[k] = weight + points[k][2], before
            places.append(place)
        for k, place in zip(range(start, end), places):
            while place <= len(levels):
                tree[place] = max(tree[place], (total[k], k))
                place += place & -place
        start = end
    chosen = {}
    at = best(len(levels))[1]
    while at >= 0:
        chosen[points[at][1]] = points[at][3]
        at = back[at]
    return chosen


def place(slots: list[Slot], chosen: dict[int, str], buckets: int) -> dict[int, int]:
    """{slot: bucket} for the slots without a chosen name."""
    room = steps(slots)
    kept = sorted(chosen)
    edges = [(-1, 0)] + [(k, bucket(symbol_hash(chosen[k]), buckets) - room[k])
                         for k in kept] \
        + [(len(slots), buckets - 1 - (room[-1] if room else 0))]
    out = {}
    for (before, low), (after, high) in zip(edges, edges[1:]):
        count = after - before - 1
        for number, index in enumerate(range(before + 1, after), 1):
            out[index] = room[index] + low + (high - low) * number // (count + 1)
    return out


def stand_in(name: str, wanted: int) -> str:
    """`name` with letters behind it that hash into bucket `wanted`.

    One letter moves the low bits of the hash by less than 75 and doubles what
    the letters before it did, so short endings reach only a few hundred
    buckets. Eight letters reach every one; they are tried in a scattered
    order that depends on nothing but the count of tries.
    """
    start = feed(0, name + MARK)
    modulus = 2 * STEADY
    if not 0 <= wanted < modulus:
        raise ValueError(f"no bucket {wanted}")
    last = [(letter, ord(letter) * 0x40001) for letter in _LETTERS]
    number = 0
    while True:
        number += 0x9E3779B1                   # odd: scatters the counter
        text, rest = "", number & 0xFFFFFFFFFF
        rest ^= rest >> 15
        for _ in range(7):
            rest, digit = divmod(rest, len(_LETTERS))
            text += _LETTERS[digit]
        before = feed(start, text)
        base = before + (before ^ (before >> 1))
        for letter, value in last:
            if ((base + value) & 0xFFFFFFFF) % HASH_MODULUS % modulus == wanted:
                return name + MARK + text + letter


def real_name(name: str) -> str:
    """The name a stand-in stands for."""
    return name.partition(MARK)[0]


def order_holds(slots: list[Slot], names: list[str], buckets: int) -> list[int]:
    """The slots whose name, as `names` has it, does not belong behind the
    slot in front of it."""
    at = [bucket(symbol_hash(name), buckets) for name in names]
    return [k for k in range(1, len(slots))
            if (at[k - 1], -slots[k - 1].met) >= (at[k], -slots[k].met)]


def needless(slots: list[Slot], names: list[str], buckets: int) -> list[int]:
    """The slots with a stand-in whose own name would do as well."""
    at = [(bucket(symbol_hash(name), buckets), -slot.met)
          for name, slot in zip(names, slots)]
    out = []
    for k, slot in enumerate(slots):
        if names[k] == slot.name:
            continue
        own = (bucket(symbol_hash(slot.name), buckets), -slot.met)
        if (k == 0 or at[k - 1] < own) and (k + 1 == len(slots) or own < at[k + 1]):
            out.append(k)
    return out
