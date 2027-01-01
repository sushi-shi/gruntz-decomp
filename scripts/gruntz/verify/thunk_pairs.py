"""gruntz.verify.thunk_pairs - what `thunk-order --pairs` reports.

A slot of retail's jump table bounds a name by its bucket. The order inside a
bucket bounds it once more: the name the linker met last comes first. So where
a jump's function was met later than the one of the jump in front of it, the
two cannot share a bucket, and the bucket has grown between them, whatever the
two are called. Counted over all the jumps between two names, that growth says
how far apart the buckets of the two are at least:

    grown(k)  = how many slots t below k have met(t) < met(t + 1)
    two names p above q are possible when
        bucket(q) - bucket(p) >= grown(q) - grown(p)

A pair that is not possible holds a wrong name, although each of the two fits
its own slot. `met` is the order in which our own link meets the names, which
is retail's as far as our objects mention the same symbols in the same order;
so a pair can be wrong for that reason alone, now and then. A name in several
such pairs, or in one with a proven name, is the wrong one.
"""

from __future__ import annotations

from collections import defaultdict
from typing import NamedTuple

from gruntz.verify import thunk_order as order


class Pair(NamedTuple):
    """Two names that cannot both be right, in the order of their slots."""
    first: order.Thunk
    second: order.Thunk
    missing: int               # by how many buckets the two are too close


def met_order(own) -> dict[str, int]:
    """{decorated name: its place in the order our link met the names}."""
    from gruntz.core.msvc_names import anonymous_namespaces
    out: dict[str, int] = {}
    for index, name in enumerate(own.state.externals):
        out.setdefault(anonymous_namespaces(name), index)
    return out


def grown(places: list[int]) -> list[int]:
    """How often the bucket must have grown in front of each slot."""
    out, count = [], 0
    for index, place in enumerate(places):
        if index and places[index - 1] < place:
            count += 1
        out.append(count)
    return out


def pairs(table, met: dict[str, int], instead: dict[int, str] | None = None
          ) -> list[Pair]:
    """Every two names that fit their slots and contradict each other, under
    every possible table size. `instead` puts other names into slots; a
    function was met where it was, whatever it is called."""
    instead = instead or {}
    jumps = [t for t in table.thunks if t.name in met]
    room = grown([met[t.name] for t in jumps])
    found: dict[tuple[int, int], int] | None = None
    for size in table.sizes:
        rows = []
        for at, thunk in enumerate(jumps):
            name = instead.get(thunk.index)
            if thunk.reason or not table.judge(thunk.index, name).fits:
                continue
            value = order.symbol_hash(name) if name else thunk.hash
            rows.append((order.bucket(value, size) - room[at], at))
        here = {(at, other): level - lower
                for place, (level, at) in enumerate(rows)
                for lower, other in rows[place + 1:] if lower < level}
        found = here if found is None else {
            key: min(found[key], here[key]) for key in found.keys() & here.keys()}
    return [Pair(jumps[first], jumps[second], missing)
            for (first, second), missing in sorted((found or {}).items())]


def by_name(wrong: list[Pair]) -> list[tuple[order.Thunk, list[order.Thunk]]]:
    """(name, the names it contradicts), the one in most pairs first."""
    others = defaultdict(list)
    thunks = {}
    for pair in wrong:
        for one, other in ((pair.first, pair.second), (pair.second, pair.first)):
            thunks[one.index] = one
            others[one.index].append(other)
    return sorted(((thunks[index], against) for index, against in others.items()),
                  key=lambda row: (bool(row[0].proof), -len(row[1]),
                                   -sum(bool(t.proof) for t in row[1]),
                                   row[0].index))


def count_line(wrong: list[Pair]) -> str:
    names = {t.index: t for pair in wrong for t in (pair.first, pair.second)}
    return (f"the order inside the buckets: {len(wrong):,} pairs of names that fit "
            f"stand the wrong way round, {len(names):,} names in them, "
            f"{sum(bool(t.proof) for t in names.values())} of them proven "
            "(--pairs lists them)")


def _text(thunk, names: dict[int, str]) -> str:
    return (f"{thunk.target:#010x}  {names.get(thunk.index, thunk.name)}"
            + (f"   [{thunk.proof}]" if thunk.proof else ""))


def lines(table, met: dict[str, int], belongs=lambda thunk: True,
          instead: dict[int, str] | None = None, shown: int = 6) -> list[str]:
    """Each of our names that `belongs` selects, with what it contradicts."""
    instead = instead or {}
    wrong = pairs(table, met, instead)
    count = {thunk.index: len(against) for thunk, against in by_name(wrong)}
    out = [count_line(wrong).removesuffix(" (--pairs lists them)")]
    for thunk, against in by_name(wrong):
        if thunk.proof or not belongs(thunk):
            continue
        out.append(f"  {_text(thunk, instead)}   in {len(against)}")
        against = sorted(against, key=lambda t: (not t.proof, count[t.index], t.index))
        out += [f"      against {_text(other, instead)}"
                + (f"   in {count[other.index]}" if count[other.index] > 1 else "")
                for other in against[:shown]]
        if len(against) > shown:
            out.append(f"      ... and {len(against) - shown} more")
    if len(out) == 1:
        out.append("  none of the names asked about")
    return out
