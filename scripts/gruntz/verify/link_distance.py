"""gruntz.verify.link_distance - in how many bytes a linked image differs from
retail, and why.

    gruntz verify link-tier --segments [--exact]       ends with this table

Two readings of the same comparison (`link_segments`):

  AT THE SAME PLACE   byte n of a segment against byte n of retail's segment.
                      This is what has to become 0. One function that is 16
                      bytes longer moves everything behind it, so nearly all
                      of it is matching code that stands a little elsewhere:
                        unmatched  in functions that are not retail's yet, and
                                   in their exception parts
                        moved      in things that are retail's and begin at
                                   another place of the segment
                        address    in things that are retail's at their place:
                                   they name something that is elsewhere
                        other      everything else
  THING BY THING      each function, string, table and variable against its
                      partner, wherever the two stand, its addresses by what
                      they name. This is what is still to be done:
                        unmatched  the differing bytes of functions that are
                                   not retail's, and what they are longer or
                                   shorter
                        order      things (with their padding) that do not
                                   stand in retail's order, and jumps
                        size       padding and storage of another length
                        other      things only one image has, data that differ

The headers, `.idata`, `.rsrc` and `.reloc` hold addresses and nothing of
their own once their entries are the same, so the second reading counts only
entries that are missing or out of place. `.bss` has no bytes in the file: its
row counts storage.
"""

from __future__ import annotations

from collections import Counter
from typing import NamedTuple

from gruntz.verify import link_segments as ls

CAUSES = ("unmatched", "moved", "address", "order", "size", "other")


class Row(NamedTuple):
    segment: str
    retail: int                 # bytes of retail's segment
    place: Counter              # cause -> bytes, at the same place
    thing: Counter              # cause -> bytes, thing by thing


def _cause(item: ls.Item, seg: str) -> str:
    """Whose fault a differing thing is: an exception table has as many bytes
    as its function has states."""
    return "unmatched" if seg == ".text" or item.kind == "ehdata" else "other"


def _differ(a: bytes, b: bytes) -> int:
    """Bytes of `a` that `b` does not have at the same offset."""
    if a == b:
        return 0
    return sum(x != y for x, y in zip(a, b)) + max(len(a) - len(b), 0)


def at_place(comp: ls.Comparison, seg: str) -> Counter:
    retail, cand = comp.retail, comp.cand
    lo, hi = retail.spans.get(seg, (0, 0))
    clo, chi = cand.spans.get(seg, (0, 0))
    ours = retail.pe.read(lo, hi - lo) or b""
    theirs = cand.pe.read(clo, chi - clo) or b""
    out: Counter = Counter()
    if seg not in ls.LAID:
        out["address"] = _differ(ours, theirs)
        return out
    for item in retail.segments.get(seg, ()):
        at = item.rva - lo
        count = _differ(ours[at:at + item.foot], theirs[at:at + item.foot])
        if item.kind in ls.SPECIAL or item.pair is None:
            cause = "address" if item.kind in ("thunks", "tables") else "other"
        elif item.verdict != "equal":
            cause = _cause(item, seg)
        elif item.pair.segment == seg and item.pair.rva - clo == at:
            cause = "address"
        else:
            cause = "moved"
        out[cause] += count
    return out


def _inside(item: ls.Item, retail: ls.Side, cand: ls.Side) -> int:
    """The bytes in which a pair's own contents differ, addresses apart."""
    _rsize, _csize, length = ls._extent(item, item.pair)
    got = ls._fields(item.rva, item.pair, length, retail, cand)
    if got is None:
        return length
    ours, theirs, *sites = got
    holes = bytearray(length)
    for offset in {site for some in sites for site in some} | ls.cut_fields(
            item.rva, item.pair.rva, length, retail, cand):
        holes[offset:offset + 4] = b"\1" * len(holes[offset:offset + 4])
    return sum(x != y and not hole for x, y, hole in zip(ours, theirs, holes))


def by_thing(comp: ls.Comparison, seg: str) -> Counter:
    out: Counter = Counter()
    if seg not in ls.LAID:
        table = comp.tables.get(seg)
        if table is not None and seg != ".reloc":
            out["order"] = 4 * (table.total - table.in_order)
            out["other"] = 4 * (table.total - table.equal) \
                if seg == ".rsrc" else 0
        return out
    retail, cand = comp.retail, comp.cand
    for item in retail.segments.get(seg, ()):
        if item.kind == "thunks":
            jumps = comp.thunks
            out["order"] += 5 * (jumps.paired - jumps.in_order)
            out["other"] += 5 * (len(jumps.retail_only) + len(jumps.extra))
            continue
        if item.kind == "gap":
            continue
        if item.pair is None:
            out["other"] += item.foot
            continue
        own, theirs = item.foot - item.fill, item.pair.foot - item.pair.fill
        if item.kind == "tables":
            out["size"] += abs(item.foot - item.pair.foot)
            continue
        if item.verdict not in ("equal", "size"):
            out[_cause(item, seg)] += _inside(item, retail, cand) \
                + abs(own - theirs)
        else:
            out["size"] += abs(own - theirs)
        if item.refs == "differ":
            out["other"] += 4
        if item.in_order:
            # what differs in length moves the padding behind it, too
            out["size"] += abs(item.fill - item.pair.fill) \
                if own == theirs else 0
        else:
            out["order"] += item.foot
    out["other"] += sum(i.foot for i in cand.segments.get(seg, ())
                        if i.pair is None and i.kind not in ls.SPECIAL)
    return out


def measure(comp: ls.Comparison) -> list[Row]:
    rows = []
    limit = min(pe.sections[0]["rptr"] for pe in (comp.retail.pe, comp.cand.pe))
    rows.append(Row("headers", limit, Counter(address=_differ(
        comp.retail.pe.data[:limit], comp.cand.pe.data[:limit])), Counter()))
    for seg in ls.SEGMENTS:
        lo, hi = comp.retail.spans.get(seg, (0, 0))
        place = Counter() if seg == ".bss" else at_place(comp, seg)
        rows.append(Row(seg, hi - lo, place, by_thing(comp, seg)))
    return rows


def unmatched(comp: ls.Comparison) -> int:
    """How many functions of the linked image are not retail's yet."""
    return sum(1 for item in comp.retail.segments.get(".text", ())
               if item.pair is not None and item.kind not in ("eh", *ls.SPECIAL)
               and item.verdict not in ("equal", "size"))


def report(comp: ls.Comparison, told: str = "") -> list[str]:
    """The table and its verdict; `told` counts the rows of the exact link."""
    rows = measure(comp)
    place, thing = ("unmatched", "moved", "address", "other"), \
        ("unmatched", "order", "size", "other")
    out = ["DISTANCE  bytes that differ from retail",
           f"  {'':<8} {'':>10} | {'at the same place':^50} | "
           f"{'thing by thing':^41}",
           f"  {'segment':<8} {'retail':>10} | {'all':>10}"
           + "".join(f"{name:>10}" for name in place)
           + f" | {'all':>9}" + "".join(f"{name:>{9 if name == 'unmatched' else 8}}"
                                        for name in thing)]
    stored = [row for row in rows if row.segment != ".bss"]
    total = Row("total", sum(row.retail for row in stored),
                sum((row.place for row in stored), Counter()),
                sum((row.thing for row in stored), Counter()))
    for row in (*stored, total,
                *(row for row in rows if row.segment == ".bss")):
        cells = [f"{sum(row.place.values()):>10,}"] + [
            f"{row.place[name]:>10,}" for name in place] \
            if row.segment != ".bss" else [f"{'storage, no bytes in the file':^50}"]
        out.append(
            f"  {row.segment:<8} {row.retail:>10,} | " + "".join(cells)
            + f" | {sum(row.thing.values()):>9,}"
            + "".join(f"{row.thing[name]:>{9 if name == 'unmatched' else 8},}"
                      for name in thing))
    functions = unmatched(comp)
    things = sum(total.thing.values())
    out.append(
        f"VERDICT  {told or 'nothing told'}: byte for byte the image differs "
        f"from retail in {sum(total.place.values()):,} of {total.retail:,} "
        f"bytes, {total.place['moved'] + total.place['address']:,} of them only "
        "because something in front has another length or place;")
    out.append(
        f"         thing by thing in {things:,} bytes, of which "
        f"{total.thing['unmatched']:,} are in the {functions:,} functions that "
        f"do not match yet, {total.thing['order']:,} out of order, "
        f"{total.thing['size'] + total.thing['other']:,} other.")
    return out
