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
                                   not retail's, what they are longer or
                                   shorter, a field of theirs that names
                                   something else, and what stands elsewhere
                                   because they call or name it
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
from pathlib import Path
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


def tail_of(item: ls.Item, retail: ls.Side) -> ls.Item | None:
    """The exception part an unpaired row of retail's census belongs to. The
    size of such a part is known for ours only, so where the function does not
    match, its last tables are rows of their own."""
    if item.keys or item.pair is not None or item.kind in ls.SPECIAL:
        return None
    hit = retail.at(item.rva - 1)
    before = hit[0] if hit else None
    return before if before is not None and before.kind == "ehdata" \
        and before.pair is not None and before.verdict != "equal" else None


def _with_gap(item: ls.Item, side: ls.Side) -> int:
    """A linker table and the unowned stretch behind it, which the candidate's
    map tells apart and retail's bytes do not."""
    behind = side.at(item.rva + item.foot)
    return item.foot + (behind[0].foot if behind and behind[0].kind == "gap"
                        else 0)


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
            cause = "address" if item.kind in ("thunks", "tables") \
                else "unmatched" if tail_of(item, retail) else "other"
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


class Thing(NamedTuple):
    """One thing of a segment and one reason for which it is not retail's."""
    segment: str
    cause: str
    size: int                   # bytes
    unit: str                   # the object (retail's unit where ours has none)
    retail: int                 # rva, 0 where only the candidate has the thing
    cand: int                   # rva, 0 where only retail has it
    name: str
    what: str


def _entries(comp: ls.Comparison, seg: str) -> list[Thing]:
    """The entries of a linker table that are missing or out of place."""
    table = comp.tables.get(seg)
    if table is None or seg == ".reloc":
        return []
    if seg == ".rsrc":
        return [Thing(seg, "other", 4, "gruntz.res", 0, 0, path,
                      f"{state}: {r_len} B at {r_at or '-'} in retail, "
                      f"{c_len} B at {c_at or '-'} in ours")
                for path, r_at, c_at, r_len, c_len, state in table.rows
                if state != "equal"]
    there = sorted((row for row in table.rows if row[2] and row[3]),
                   key=lambda row: int(row[2], 16))
    kept = {id(there[k]) for k in ls.lis_indices(
        [int(row[3], 16) for row in there])}
    return [Thing(seg, "order", 4, dll, 0, 0, name,
                  f"slot {r_at or '-'} in retail, {c_at or '-'} in ours")
            for row in table.rows if id(row) not in kept
            for dll, name, r_at, c_at, _state in [row]]


def _differs(item: ls.Item) -> bool:
    """Is this a function of both images that is not retail's yet?"""
    return item.pair is not None and item.kind not in ("eh", *ls.SPECIAL) \
        and (item.verdict not in ("equal", "size") or item.refs == "differ")


def unmatched_user(comp: ls.Comparison, item: ls.Item) -> ls.Item | None:
    """A function that is not retail's yet and names `item` in retail. A
    literal stands where the first function that needs it puts it, and a
    shared inline is kept from the first object that calls it, so such a
    function decides the place of what it names."""
    retail = comp.retail
    base = retail.pe.image_base
    doors = {item.rva, *(stub for stub, rva in retail.thunks.items()
                         if rva == item.rva)}
    for user in retail.segments.get(".text", ()):
        if not _differs(user):
            continue
        body = retail.pe.read(user.rva, user.foot) or b""
        for site in ls.sites_within(retail.sites, user.rva,
                                    user.rva + len(body)):
            if int.from_bytes(body[site:site + 4], "little") - base in doors:
                return user
        at = body.find(b"\xe8")
        while at >= 0:
            if user.rva + at + 5 + int.from_bytes(
                    body[at + 1:at + 5], "little", signed=True) in doors:
                return user
            at = body.find(b"\xe8", at + 1)
    return None


def things(comp: ls.Comparison, seg: str) -> list[Thing]:
    """What the second reading counts, thing by thing. An item can have two
    rows: differing bytes and a place out of order are two reasons."""
    if seg not in ls.LAID:
        return _entries(comp, seg)
    retail, cand = comp.retail, comp.cand
    out: list[Thing] = []
    for item in retail.segments.get(seg, ()):
        ours = item.pair

        def tell(cause: str, size: int, what: str) -> None:
            if size:
                out.append(Thing(seg, cause, size,
                                 ours.owner if ours else item.owner, item.rva,
                                 ours.rva if ours else 0,
                                 (ours or item).name, what))

        if item.kind == "thunks":
            jumps = comp.thunks
            tell("order", 5 * (jumps.paired - jumps.in_order),
                 "jumps out of retail's order")
            tell("other", 5 * (len(jumps.retail_only) + len(jumps.extra)),
                 "jumps only one image has")
            continue
        if item.kind == "gap":
            continue
        if ours is None:
            host = tail_of(item, retail)
            tell("unmatched" if host else "other", item.foot,
                 f"the rest of {host.name}" if host else "only retail has it")
            continue
        own, theirs = item.foot - item.fill, ours.foot - ours.fill
        if item.kind == "tables":
            r_room, c_room = _with_gap(item, retail), _with_gap(ours, cand)
            tell("size", abs(r_room - c_room),
                 f"{r_room} B in retail, {c_room} in ours")
            continue
        if item.verdict not in ("equal", "size"):
            inside = _inside(item, retail, cand)
            tell(_cause(item, seg), inside + abs(own - theirs),
                 f"{inside} of its bytes differ, the first at "
                 f"+0x{max(item.first_diff, 0):x}; {own} B in retail, "
                 f"{theirs} in ours")
        elif item.foot != ours.foot:
            tell("size", abs(own - theirs),
                 f"{own} B in retail, {theirs} in ours")
        if item.refs == "differ":
            tell("unmatched" if seg == ".text" else "other", 4, item.note)
        if not item.in_order:
            user = unmatched_user(comp, item)
            tell("unmatched" if user else "order", item.foot,
                 "out of retail's order" + (
                     f"; {user.name} names it there" if user else ""))
        elif own == theirs or item.foot == ours.foot:
            # what differs in length moves the padding behind it, too; and
            # where the next thing is as far away, no padding differs
            tell("size", abs(item.foot - ours.foot),
                 f"{item.fill} B behind it in retail, {ours.fill} in ours")
    out += [Thing(seg, "other", i.foot, i.owner, 0, i.rva, i.name,
                  "only ours has it")
            for i in cand.segments.get(seg, ())
            if i.pair is None and i.kind not in ls.SPECIAL]
    return out


def by_thing(comp: ls.Comparison, seg: str) -> Counter:
    out: Counter = Counter()
    for thing in things(comp, seg):
        out[thing.cause] += thing.size
    return out


def _rva(value: int) -> str:
    return f"0x{value:06x}" if value else "-"


def listing(comp: ls.Comparison, causes: tuple[str, ...]) -> list[str]:
    """Every row behind the second reading, by segment and cause."""
    out = [f"THINGS  the rows of `thing by thing`: {', '.join(causes)}",
           f"  {'segment':<8}{'cause':<11}{'bytes':>6}  {'retail':<10}"
           f"{'ours':<10}unit  name  (what)"]
    for seg in ls.SEGMENTS:
        for row in sorted((t for t in things(comp, seg) if t.cause in causes),
                          key=lambda t: (causes.index(t.cause), t.retail,
                                         t.cand, t.name)):
            out.append(f"  {row.segment:<8}{row.cause:<11}{row.size:>6,}  "
                       f"{_rva(row.retail):<10}{_rva(row.cand):<10}"
                       f"{row.unit or '-'}  {row.name}  ({row.what})")
    return out


def write_tsv(comp: ls.Comparison, directory: Path) -> Path:
    path = directory / "things.tsv"
    path.write_text("\n".join(
        ["\t".join(Thing._fields).replace("size", "bytes", 1)]
        + ["\t".join((row.segment, row.cause, str(row.size), row.unit,
                      _rva(row.retail), _rva(row.cand), row.name, row.what))
           for seg in ls.SEGMENTS for row in things(comp, seg)]) + "\n")
    return path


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
    return sum(map(_differs, comp.retail.segments.get(".text", ())))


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
