"""gruntz.verify.link_segments - how far each segment of the linked candidate
is from retail, and why.

    gruntz verify link-tier --segments             # the report (exit 0)
    gruntz verify link-tier --segments --tsv DIR   # plus the detailed rows
    gruntz verify link-tier --segments --exact     # the same of the image of
                                                   # `gruntz link --exact`

Per-function scores are per object file. This report compares the two LINKED
images segment by segment (`.text`, `.rdata`, `.data`, the zero-filled `.bss`
tail of `.data`, `.idata`, `.rsrc`, `.reloc`) along four axes:

  SYMBOLS  every byte of a segment belongs to the item that starts at or
           before it (its FOOTPRINT: own bytes plus the padding up to the
           next item), so a segment's size is the sum of its footprints and
           the size delta splits exactly into: paired items whose footprints
           differ, items only the candidate has, items only retail has.
           Retail items are the model's claims (`gruntz.model`), the EH groups
           carved from retail, and the delink data manifest's string / RTTI /
           vtable / FP-pool identities. Candidate items are every symbol of
           every object section `link_layout` places in the image - the map's
           publics and the statics the map does not list.
  ORDER    the paired items, read in candidate address order, as a sequence
           of retail addresses: the longest increasing subsequence is what is
           already in retail's relative order. The rest splits into items out
           of order INSIDE their object (definition order) and items displaced
           with their whole object (link order / library pull order).
  CONTENT  paired items compared byte for byte with every linker-rewritten
           field masked: each image's own `.reloc` sites, plus the rel32
           fields the object's COFF relocations name. Where bytes agree, each
           masked field's TARGET is resolved in both images and compared too.
  TABLES   the incremental-link thunk table, the import directory, the
           resource tree and the base-relocation table, each in its own terms.

In front of the segments stand the headers (`gruntz.verify.pe_header`): every
PE header field, and the Rich block's counts of the objects by the tool that
wrote them.

Pairing is by name: a public by its decorated name, a TU-local symbol by
(unit, ordinal-free name). What no name reaches is paired by evidence, each
kind counted separately:

  startup slot    the `$E` helper behind a unit's k-th `.CRT$XCU` slot, kept
                  when its bytes and everything it references agree;
  reference       the target of a masked field of a byte-equal pair (a
                  string, a static, an unclaimed library routine);
  section offset  the siblings of a byte-equal symbol inside one non-COMDAT
                  section, kept when their bytes agree.

Read-only. Inputs: the retail and candidate images, the candidate map, the
base objects, the toolchain archives, the model and build/gen's data manifest.
"""

from __future__ import annotations

import bisect
import dataclasses
import re
import struct
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path

from gruntz.core import msvc_names
from gruntz.core.paths import BUILD, RETAIL
from gruntz.verify import link_layout, pe_header
from gruntz.verify.link_layout import (COMDAT_ASSOCIATIVE, REL_DIR32,
                                       REL_REL32, SCL_EXTERNAL, SCL_STATIC,
                                       SCN_CODE, Layout, Member)

SEGMENTS = (".text", ".rdata", ".data", ".bss", ".idata", ".rsrc", ".reloc")
LAID = (".text", ".rdata", ".data", ".bss")     # segments made of items
TABLES = (".idata", ".rsrc", ".reloc")
ILT = "(incremental thunk table)"
STARTUP = "(CRT startup tables)"
HEAD = "(before the first item)"
AFTER = "(after a linker table, before the next item)"
STORAGE = (".data", ".bss")     # one PE section; the split is its raw size
SPECIAL = ("thunks", "tables", "gap")

_GUARD = re.compile(r"^_?\$S[0-9]+(\$S[0-9]*)?$")
_INIT = re.compile(r"^_?\$E[0-9]+$")
_FP = re.compile(r"^\$T[0-9]+$")


# --------------------------------------------------------------------------
# items


@dataclass(eq=False)
class Item:
    """One named extent of one image."""
    rva: int
    size: int                       # own extent; 0 = unknown
    keys: tuple[str, ...]           # pairing keys, most specific first
    name: str
    owner: str = ""                 # object / library member / unit
    kind: str = ""                  # func data eh ehdata init string ...
    segment: str = ""
    foot: int = 0                   # footprint: bytes up to the next item
    fill: int = 0                   # trailing linker fill inside the footprint
    member: Member | None = None    # candidate: the placed section behind it
    secnum: int = 0
    offset: int = 0
    pair: "Item | None" = None
    how: str = ""                   # name | position | startup slot | ...
    in_order: bool = False
    verdict: str = ""               # equal | bytes | relocs | size | ''
    first_diff: int = -1
    refs: str = ""                  # agree | differ | unknown | ''
    note: str = ""


def static_key(unit: str, name: str) -> str:
    """The pairing key of a TU-local symbol: its unit plus the name with
    every per-object ordinal removed."""
    if _GUARD.match(name):
        return f"{unit}|$S"
    return f"{unit}|{msvc_names.static_key(name) or msvc_names.mask(name)}"


def segment_spans(pe) -> dict[str, tuple[int, int]]:
    """{segment: [lo, hi)} by virtual extent; `.bss` is `.data` past its raw
    bytes."""
    out = {}
    for sec in pe.sections:
        lo, raw, virt = sec["va"], sec["rsize"], sec["vsize"]
        if sec["name"] == ".data":
            stored = min(raw, virt)
            out[".data"] = (lo, lo + stored)
            out[".bss"] = (lo + stored, lo + max(virt, stored))
        else:
            out[sec["name"]] = (lo, lo + virt)
    return out


def segment_of(spans: dict[str, tuple[int, int]], rva: int) -> str:
    for name, (lo, hi) in spans.items():
        if lo <= rva < hi:
            return name
    return ""


def lay_footprints(items: list[Item], spans: dict[str, tuple[int, int]]
                   ) -> dict[str, list[Item]]:
    """Sort items into segments, drop duplicate starts (a keyed item wins),
    and set each footprint to the distance to the next item (the segment end
    for the last). A segment whose first item starts late (or that has none)
    gets a HEAD pseudo-item for the bytes before it, so the footprints always
    tile the segment. Returns {segment: items by address}."""
    out: dict[str, list[Item]] = {name: [] for name in spans}
    for item in sorted(items, key=lambda i: (i.rva, not i.keys, -i.size)):
        seg = segment_of(spans, item.rva)
        if not seg or item.kind == "gap":
            continue
        rows = out[seg]
        if rows and rows[-1].rva == item.rva:
            continue
        item.segment = seg
        rows.append(item)
    for seg, rows in out.items():
        lo, hi = spans[seg]
        if hi > lo and (not rows or rows[0].rva > lo):
            rows.insert(0, Item(lo, 0, (), HEAD, kind="gap", segment=seg))
        for item, nxt in zip(rows, rows[1:] + [None]):
            item.foot = (nxt.rva if nxt else hi) - item.rva
        for k, item in enumerate(rows):
            if item.kind in ("thunks", "tables") and 0 < item.size < item.foot:
                rows.insert(k + 1, Item(item.rva + item.size, 0, (), AFTER,
                                        kind="gap", segment=seg,
                                        foot=item.foot - item.size))
                item.foot = item.size
                break
    return out


def is_local_key(key: str) -> bool:
    """A (unit, name) key of a TU-local symbol, as `static_key` builds it."""
    return "|" in key


def pair_items(retail: list[Item], cand: list[Item], sure: bool = False
               ) -> list[Item]:
    """Join unpaired retail items to unpaired candidate items by key.

    With `sure`, only by a public name that one item on each side carries: a
    name is then an identity. Otherwise also by TU-local keys, and several
    items under one key pair in address order and are marked `position` - a
    guess, which is why the caller lets the code's own references pair what
    they can first. Returns the retail items of the new pairs."""
    index: dict[str, list[Item]] = defaultdict(list)
    for item in sorted(cand, key=lambda i: i.rva):
        for key in item.keys:
            index[key].append(item)
    crowd = Counter(key for item in retail for key in item.keys)
    pairs = []
    for item in sorted(retail, key=lambda i: i.rva):
        if item.pair is not None:
            continue
        for key in item.keys:
            bucket = index.get(key)
            if sure and (is_local_key(key) or crowd[key] > 1
                         or len(bucket or ()) > 1):
                continue
            if not bucket:
                continue
            other = next((c for c in bucket if c.pair is None), None)
            if other is None:
                taken = bucket[0]
                if is_local_key(key) and len(bucket) == 1 \
                        and taken.pair.how in ("reference", "startup slot"):
                    item.note = (
                        f"claim conflict: named like {taken.name}, which the "
                        f"code's references pair with retail "
                        f"0x{taken.pair.rva:06x} {taken.pair.name}")
                continue
            item.pair, other.pair = other, item
            item.how = other.how = "position" if (
                len(bucket) > 1 or crowd[key] > 1) else "name"
            pairs.append(item)
            break
    return pairs


# --------------------------------------------------------------------------
# order


def lis_indices(values: list[int]) -> list[int]:
    """Indices of one longest strictly increasing subsequence."""
    tails: list[int] = []
    tails_idx: list[int] = []
    prev = [-1] * len(values)
    for i, v in enumerate(values):
        k = bisect.bisect_left(tails, v)
        if k == len(tails):
            tails.append(v)
            tails_idx.append(i)
        else:
            tails[k] = v
            tails_idx[k] = i
        prev[i] = tails_idx[k - 1] if k else -1
    out = []
    i = tails_idx[-1] if tails_idx else -1
    while i >= 0:
        out.append(i)
        i = prev[i]
    return out[::-1]


@dataclass
class OrderStats:
    paired: int = 0
    in_order: int = 0
    inside_object: int = 0          # out of order within their own object
    with_object: int = 0            # displaced along with their object
    objects: int = 0
    objects_in_order: int = 0
    by_object: dict[str, list[int]] = field(default_factory=dict)
    object_in_order: dict[str, bool] = field(default_factory=dict)
    object_position: dict[str, tuple[int, int]] = field(default_factory=dict)


def order_stats(pairs: list[tuple[int, int, str]]) -> tuple[OrderStats, list[bool]]:
    """`pairs` is [(candidate rva, retail rva, owner)] of the paired items of
    one segment. Returns the statistics and, per input row, whether it lies on
    the longest increasing subsequence.

    An object's own subsequence can only be as long or longer than its share
    of the global one, so `out of order = inside its object + with its
    object` splits the remainder exactly."""
    stats = OrderStats(paired=len(pairs))
    order = sorted(range(len(pairs)), key=lambda i: pairs[i][0])
    keep = set(lis_indices([pairs[i][1] for i in order]))
    flags = [False] * len(pairs)
    for pos, i in enumerate(order):
        flags[i] = pos in keep
    stats.in_order = len(keep)
    groups: dict[str, list[int]] = defaultdict(list)
    for i in order:
        groups[pairs[i][2]].append(i)
    inside = 0
    for owner, members in groups.items():
        own = len(lis_indices([pairs[i][1] for i in members]))
        stats.by_object[owner] = [len(members), own]
        inside += len(members) - own
        stats.object_position[owner] = (min(pairs[i][0] for i in members),
                                        min(pairs[i][1] for i in members))
    stats.inside_object = inside
    stats.with_object = stats.paired - stats.in_order - inside
    owners = sorted(groups, key=lambda o: stats.object_position[o][0])
    kept = set(lis_indices([stats.object_position[o][1] for o in owners]))
    for pos, owner in enumerate(owners):
        stats.object_in_order[owner] = pos in kept
    stats.objects = len(owners)
    stats.objects_in_order = len(kept)
    return stats, flags


# --------------------------------------------------------------------------
# content


def reloc_sites(pe) -> list[int]:
    """Sorted rvas of the image's HIGHLOW base-relocation sites."""
    from gruntz.verify.link_tier import _reloc_sites
    return sorted(_reloc_sites(pe))


def sites_within(sites: list[int], lo: int, hi: int) -> list[int]:
    """Offsets (from `lo`) of the 4-byte sites lying wholly in [lo, hi)."""
    i = bisect.bisect_left(sites, lo)
    j = bisect.bisect_right(sites, hi - 4)
    return [s - lo for s in sites[i:j]]


def compare_bytes(a: bytes, b: bytes, holes) -> int:
    """Offset of the first byte where a and b differ outside the 4-byte
    `holes` (offsets), or -1 when they agree."""
    if a == b:
        return -1
    ma, mb = bytearray(a), bytearray(b)
    for off in holes:
        n = len(ma[off:off + 4])
        ma[off:off + 4] = bytes(n)
        mb[off:off + 4] = bytes(n)
    if ma == mb:
        return -1
    return next((i for i, (x, y) in enumerate(zip(ma, mb)) if x != y),
                min(len(ma), len(mb)))


class Side:
    """One image with its item index."""

    def __init__(self, pe, items: list[Item], spans=None, sites=None,
                 thunks=None):
        self.pe = pe
        self.spans = spans or segment_spans(pe)
        self.sites = reloc_sites(pe) if sites is None else sites
        self.thunks = link_layout.thunk_table(pe) if thunks is None else thunks
        self.slots: dict[int, tuple[str, str]] = {}    # IAT rva -> import
        self._all = list(items)
        self._made: dict[int, Item] = {}
        self.relay()

    def relay(self) -> None:
        """(Re)compute segments and footprints over every live item."""
        self._all += self._made.values()
        self._made = {}
        self.segments = lay_footprints(
            self._all, {name: span for name, span in self.spans.items()
                        if name not in TABLES})
        self.items = sorted((i for rows in self.segments.values() for i in rows),
                            key=lambda i: i.rva)
        self._starts = [i.rva for i in self.items]

    def drop(self, gone: set[int]) -> None:
        """Remove items (by identity) from the side; call `relay` after."""
        self._all = [i for i in self._all if id(i) not in gone]

    def at(self, rva: int) -> tuple[Item, int] | None:
        """The item whose footprint holds `rva`, and the offset into it."""
        made = self._made.get(rva)
        if made is not None:
            return made, 0
        k = bisect.bisect_right(self._starts, rva) - 1
        if k < 0:
            return None
        item = self.items[k]
        if item.kind == "gap" and k:
            # a datum that straddles the raw edge of .data owns its tail
            before = self.items[k - 1]
            extent = before.size or (before.pair.size if before.pair else 0)
            if rva < before.rva + extent:
                return before, rva - before.rva
        return (item, rva - item.rva) if rva < item.rva + max(item.foot, 1) \
            else None

    def free_at(self, rva: int) -> bool:
        """Could a new item start here: past the known extent of a sized
        item, anywhere inside an unnamed, unpaired, unsized one, or anywhere
        in the stretch behind a linker table?"""
        hit = self.at(rva)
        if hit is None:
            return False
        host, offset = hit
        if self.slack(host):
            return True
        if not offset or host.kind in SPECIAL:
            return False
        extent = host.size or (host.pair.size if host.pair else 0)
        if extent:
            return offset >= extent
        return not host.keys and host.pair is None

    @staticmethod
    def slack(item: Item) -> bool:
        """Is this the stretch behind a linker table? No item owns it: the
        first object's contribution starts there, census row or not."""
        return item.kind == "gap" and item.name == AFTER

    def carve(self, rva: int, like: Item) -> Item | None:
        """A new item at an address no census row starts at."""
        if not self.free_at(rva):
            return None
        host = self.at(rva)[0]
        item = Item(rva, 0, (), f"(at 0x{rva:06x}: {like.name})", host.owner,
                    like.kind, segment=host.segment, foot=1)
        self._made[rva] = item
        return item

    def uncarve(self, item: Item) -> None:
        self._made.pop(item.rva, None)


def rel32_offsets(item: Item, length: int) -> list[int]:
    """Offsets inside a candidate item of the rel32 fields its object's COFF
    relocations name."""
    if item.member is None:
        return []
    return [site - item.offset for site, _idx, typ in
            item.member.relocs(item.secnum)
            if typ == REL_REL32 and 0 <= site - item.offset <= length - 4]


def _fields(r_rva: int, citem: Item, length: int, retail: Side, cand: Side):
    """(retail bytes, candidate bytes, retail sites, candidate sites, rel32
    offsets) of a candidate item laid over a retail address, or None."""
    rb = retail.pe.read(r_rva, length)
    cb = cand.pe.read(citem.rva, length)
    if rb is None or cb is None:
        return None
    return (rb, cb,
            sites_within(retail.sites, r_rva, r_rva + length),
            sites_within(cand.sites, citem.rva, citem.rva + length),
            rel32_offsets(citem, length))


def _extent(ritem: Item, citem: Item) -> tuple[int, int, int]:
    """(retail size, candidate size, bytes to compare) of a pair. A retail
    item of unknown size is compared over the candidate's own extent; when
    neither is known, over the shorter footprint."""
    csize = citem.size or citem.foot
    if citem.segment == ".text" and 0 < citem.foot < csize:
        # a library object names only some of the functions in its one code
        # section: what the map places inside this extent is another item
        csize = citem.foot
    rsize = ritem.size or (csize if citem.size or ritem.foot <= 1
                           else ritem.foot)
    return rsize, csize, min(rsize, csize)


def cut_fields(r_rva: int, c_rva: int, length: int, retail: Side, cand: Side
               ) -> set[int]:
    """Offsets of the fields the end of a comparison cuts through."""
    tail = max(length - 3, 0)
    return {tail + site for side, rva in ((retail, r_rva), (cand, c_rva))
            for site in sites_within(side.sites, rva + tail, rva + length + 3)}


def judge(ritem: Item, retail: Side, cand: Side) -> None:
    """Fill verdict / first_diff of one paired retail item (and mirror them
    on its candidate)."""
    citem = ritem.pair
    rsize, csize, length = _extent(ritem, citem)
    verdict, first = "equal", -1
    zero = ritem.segment == ".bss" and citem.segment == ".bss"
    if ritem.segment != citem.segment and not (
            ritem.segment in STORAGE and citem.segment in STORAGE):
        verdict = "segment"
    elif zero:
        # room behind a variable is no part of it: what retail's footprint
        # holds is not too long
        if ritem.size and citem.size and not rsize <= csize < max(
                rsize + 16, ritem.foot + 1):
            verdict = "size"
    else:
        got = _fields(ritem.rva, citem, length, retail, cand)
        if got is None:
            verdict = "unreadable"
        else:
            rb, cb, rs, cs, rel = got
            first = compare_bytes(rb, cb, set(rs) | set(cs) | set(rel) | cut_fields(
                ritem.rva, citem.rva, length, retail, cand))
            if first >= 0:
                verdict = "bytes"
            elif rs != cs:
                verdict, first = "relocs", min(set(rs) ^ set(cs))
            elif ritem.size and citem.size and csize < rsize:
                verdict = "size"
    ritem.verdict = citem.verdict = verdict
    ritem.first_diff = citem.first_diff = first


def field_targets(r_rva: int, citem: Item, length: int, retail: Side,
                  cand: Side) -> list[tuple[int, int, int]]:
    """[(field offset, retail target rva, candidate target rva)] of every
    masked field, incremental thunks resolved. A vtable also yields the RTTI
    locator slot the compiler puts just before it."""
    got = _fields(r_rva, citem, length, retail, cand)
    if got is None:
        return []
    rb, cb, sites, _cs, rel = got
    out = [(off, struct.unpack_from("<I", rb, off)[0] - retail.pe.image_base,
            struct.unpack_from("<I", cb, off)[0] - cand.pe.image_base)
           for off in sites]
    out += [(off, r_rva + off + 4 + struct.unpack_from("<i", rb, off)[0],
             citem.rva + off + 4 + struct.unpack_from("<i", cb, off)[0])
            for off in rel]
    if citem.name.startswith("??_7") and citem.offset >= 4:
        r4, c4 = retail.pe.read(r_rva - 4, 4), cand.pe.read(citem.rva - 4, 4)
        if r4 and c4 and sites_within(retail.sites, r_rva - 4, r_rva) \
                and sites_within(cand.sites, citem.rva - 4, citem.rva):
            out.append((-4, struct.unpack("<I", r4)[0] - retail.pe.image_base,
                        struct.unpack("<I", c4)[0] - cand.pe.image_base))
    return [(off, retail.thunks.get(r, r), cand.thunks.get(c, c))
            for off, r, c in out]


def targets(ritem: Item, retail: Side, cand: Side):
    return field_targets(ritem.rva, ritem.pair,
                         _extent(ritem, ritem.pair)[2], retail, cand)


def _describe(hit: tuple[Item, int] | None) -> str:
    if hit is None:
        return "nothing known"
    item, offset = hit
    text = f"0x{item.rva:06x} {item.name}" + (f"+0x{offset:x}" if offset else "")
    if item.pair is not None and item.pair.name != item.name:
        text += f" (paired with {item.pair.name})"
    elif item.pair is None:
        text += " (unpaired)"
    return text


def stored_addend(citem: Item, off: int) -> int:
    """The addend the candidate's object stores in an absolute field: the
    distance from the symbol its relocation names. 0 when there is none, or
    when the relocation names a section and not a symbol in it."""
    if citem.member is None:
        return 0
    member, site = citem.member, citem.offset + off
    idx = next((i for s, i, typ in member.relocs(citem.secnum)
                if s == site and typ == REL_DIR32), None)
    if idx is None:
        return 0
    row = member.symbols[idx] if idx < len(member.symbols) else None
    if row is None:
        return 0
    name, value, secnum, scl = row
    if scl == SCL_STATIC and secnum > 0 and not value \
            and name == member.section(secnum)["name"]:
        return 0
    raw = member.obj.section_payload(citem.secnum)[site:site + 4]
    return struct.unpack("<i", raw)[0] if len(raw) == 4 else 0


def same_owner(citem: Item, off: int, rt: int, ct: int, retail: Side,
               cand: Side) -> bool:
    """Does a field that addresses outside its symbol (one past the end of an
    array, or before its start) name the same symbol at the same distance in
    both images? The address itself lies in whatever each image placed next
    to the symbol, so the symbol is found by taking the object's addend off."""
    addend = stored_addend(citem, off)
    if not addend:
        return False
    r, c = retail.at(rt - addend), cand.at(ct - addend)
    return bool(r and c and not r[1] and not c[1] and r[0].pair is c[0])


def judge_referents(ritem: Item, retail: Side, cand: Side) -> None:
    """Do the masked fields of a byte-equal pair name the same things?
    `agree`: every field resolves to a pair (or to the same import), or
    addresses outside one paired symbol at the same distance from its start.
    `differ`: a field resolves, on either side, to an item whose partner is
    something else, or to another import. `unknown`: a field lands in
    unpaired items on both sides."""
    citem = ritem.pair
    worst, where = "agree", ""
    for off, rt, ct in targets(ritem, retail, cand):
        r, c = retail.at(rt), cand.at(ct)
        if r and c and r[0].pair is c[0] and r[1] == c[1]:
            continue
        if c and c[0] is citem and rt - ritem.rva == c[1]:
            continue                # into itself, at the same offset
        if same_owner(citem, off, rt, ct, retail, cand):
            continue
        if r is None and c is None:
            ours, theirs = retail.slots.get(rt), cand.slots.get(ct)
            if ours == theirs:
                continue
            worst = "differ"
            where = (f"+0x{off:x}: retail import {ours} | candidate import "
                     f"{theirs}")
            break
        clash = (r and r[0].pair is not None) or (c and c[0].pair is not None)
        if clash or worst == "agree":
            where = (f"+0x{off:x}: retail {_describe(r)} | candidate "
                     f"{_describe(c)}")
        if clash:
            worst = "differ"
            break
        worst = "unknown"
    ritem.refs = citem.refs = worst
    if where:
        ritem.note = citem.note = where


# --------------------------------------------------------------------------
# pairing by evidence


def agrees(rt: int, ct: int, retail: Side, cand: Side, depth: int = 3) -> bool:
    """Would the things at two corresponding addresses pair without
    contradicting what is already known? Unpaired code or data on both sides
    must agree byte for byte, and so must what it references in turn."""
    c, r = cand.at(ct), retail.at(rt)
    if c is None or r is None:
        return c is None and r is None
    citem, inside = c
    if citem.pair is not None:
        return r[0] is citem.pair and r[1] == inside
    if citem.kind in SPECIAL:
        return False
    start = rt - inside
    r = retail.at(start)
    if r is None:
        return False
    if (r[0].pair is not None or r[1]) and not retail.free_at(start):
        return False
    if citem.segment == ".bss":
        return True
    length = citem.size or citem.foot
    got = _fields(start, citem, length, retail, cand)
    if got is None:
        return False
    rb, cb, rs, cs, rel = got
    if rs != cs or compare_bytes(rb, cb, set(rs) | set(rel)) >= 0:
        return False
    if depth <= 0:
        return True
    return all(agrees(r2, c2, retail, cand, depth - 1)
               for _off, r2, c2 in field_targets(start, citem, length,
                                                 retail, cand))


def adopt(rt: int, ct: int, retail: Side, cand: Side, how: str,
          proven: bool = True) -> Item | None:
    """Pair the items two corresponding fields point at, when the candidate
    one is unpaired and retail has (or can carve) an unpaired item at the
    corresponding address. A pair the field does not itself prove (it points
    into the items, or the correspondence is inferred) is kept only when the
    bytes agree. Returns the retail item of a new pair, judged."""
    c = cand.at(ct)
    if c is None or c[0].pair is not None or c[0].kind in SPECIAL:
        return None
    citem, inside = c
    rt -= inside
    r = retail.at(rt)
    if r is None:
        return None
    carved = bool(r[1]) or retail.slack(r[0])
    ritem = retail.carve(rt, citem) if carved else r[0]
    if ritem is None or ritem.pair is not None or ritem.kind in SPECIAL:
        return None
    ritem.pair, citem.pair = citem, ritem
    judge(ritem, retail, cand)
    if (inside or not proven) and ritem.verdict != "equal":
        ritem.pair = citem.pair = None
        ritem.verdict = citem.verdict = ""
        ritem.first_diff = citem.first_diff = -1
        if carved:
            retail.uncarve(ritem)
        return None
    ritem.how = citem.how = how
    return ritem


def filled_slots(side: Side, table_rva: int, table_end: int
                 ) -> dict[int, int]:
    """{slot index: function rva} of a startup table, thunks resolved."""
    raw = side.pe.read(table_rva, table_end - table_rva) or b""
    out = {}
    for slot in range(len(raw) // 4):
        value = struct.unpack_from("<I", raw, 4 * slot)[0]
        if value:
            rva = value - side.pe.image_base
            out[slot] = side.thunks.get(rva, rva)
    return out


def startup_slots(retail: Side, cand: Side, layout: Layout,
                  first_slot: dict[str, int], r_table: tuple[int, int],
                  c_table: tuple[int, int]) -> list[Item]:
    """Pair the `$E` helpers behind corresponding startup-table slots.

    Where both tables fill the same slots, every object has the same number
    of initialisers at the same place and its slots of retail's are its own
    numbers. Otherwise `first_slot` is each unit's first slot index in
    retail's table (the `xcu:` evidence of link_order.tsv) and the unit's
    retail run ends where the next unit's starts. Inside the run a slot is
    first held against the one in its place and then, in order, against the
    ones left over: two initialisers can stand in another order. A slot pair
    is kept when the helpers' bytes, and everything they reference in turn,
    agree."""
    ours, theirs = filled_slots(retail, *r_table), filled_slots(cand, *c_table)
    same = ours.keys() == theirs.keys()
    bounds = sorted(set(first_slot.values()))
    out = []
    for member in layout.chosen.values():
        own = []
        for sec in member.obj.section_table:
            base = member.placed.get(sec["index"])
            if sec["name"] == ".CRT$XCU" and base is not None:
                own += [(base + site - c_table[0]) // 4
                        for site, _idx, typ in member.relocs(sec["index"])
                        if typ == REL_DIR32]
        own = [slot for slot in own if slot in theirs]
        if same:
            run = own
        elif ":" not in member.label and member.unit in first_slot:
            first = first_slot[member.unit]
            k = bisect.bisect_right(bounds, first)
            run = [slot for slot in sorted(ours)
                   if first <= slot < (bounds[k] if k < len(bounds)
                                       else 1 + max(ours))]
        else:
            continue
        left = list(zip(own, run)) + [(c, r) for c in own for r in run]
        done: set[tuple[str, int]] = set()
        for c, r in left:
            if ("c", c) in done or ("r", r) in done \
                    or not agrees(ours[r], theirs[c], retail, cand):
                continue
            new = adopt(ours[r], theirs[c], retail, cand, "startup slot",
                        proven=False)
            if new is not None:
                out.append(new)
                done |= {("c", c), ("r", r)}
    return out


THUNK = 6       # jmp dword ptr [slot]


def import_jumps(side: Side) -> dict[tuple[str, str], list[int]]:
    """{(dll, import): [rva]} of every `jmp [slot]` in `.text` whose operand
    is a relocated field naming one of the image's own IAT slots. That is
    each import thunk, and the few library routines that end in such a jump."""
    lo, hi = side.spans.get(".text", (0, 0))
    blob = side.pe.read(lo, hi - lo) or b""
    sites = set(side.sites)
    out: dict[tuple[str, str], list[int]] = defaultdict(list)
    at = blob.find(b"\xff\x25")
    while at >= 0:
        if lo + at + 2 in sites and at + THUNK <= len(blob):
            slot = struct.unpack_from("<I", blob, at + 2)[0] - side.pe.image_base
            if slot in side.slots:
                dll, name = side.slots[slot]
                out[dll.lower(), name].append(lo + at)
        at = blob.find(b"\xff\x25", at + 1)
    return out


def import_stubs(retail: Side, cand: Side) -> list[Item]:
    """Pair the import thunks of the two images through their import tables.

    The candidate's thunks are symbols of its import-library members.
    Retail's have no census row, and nothing references the ones every
    caller bypasses with `call [slot]`, so they are carved here. Where an
    import has several jumps, on either side, the one standing in a run of
    thunks is tried first. A paired thunk gets its size, which is what lets
    the next one of its run start behind it."""
    def runs_first(jumps: dict) -> dict:
        every = sorted(a for rvas in jumps.values() for a in rvas)
        in_run = {a for k, a in enumerate(every)
                  if (k and every[k - 1] == a - THUNK)
                  or (k + 1 < len(every) and every[k + 1] == a + THUNK)}
        return {key: sorted(rvas, key=lambda a: (a not in in_run, a))
                for key, rvas in jumps.items()}

    ours, theirs = runs_first(import_jumps(retail)), runs_first(import_jumps(cand))
    work = []
    for key, rvas in ours.items():
        starts = [a for a in theirs.get(key, ())
                  if (cand.at(a) or (None, 1))[1] == 0]
        if starts:
            work.append((rvas, starts[0]))
    out = []
    for rvas, c_rva in sorted(work, key=lambda w: w[0][0]):
        citem = cand.at(c_rva)[0]
        for r_rva in rvas:
            if citem.pair is None:
                new = adopt(r_rva, c_rva, retail, cand, "import")
                if new is not None:
                    out.append(new)
            if citem.pair is not None:
                if citem.pair.rva == r_rva:
                    citem.size = citem.pair.size = THUNK
                break
    return out


def by_section(retail: Side, cand: Side) -> list[Item]:
    """Inside one non-COMDAT section the compiler fixed every offset, and a
    library member both links took from the same archive lands as one block
    per output group. Where one symbol of such a block has a byte-equal
    retail pair, its unpaired siblings pair at the same distances - kept when
    their bytes agree (or, for a library member's zero-filled storage, on the
    distance alone)."""
    groups: dict[tuple, list[Item]] = defaultdict(list)
    for item in cand.items:
        if item.member is None:
            continue
        sec = item.member.section(item.secnum)
        if ":" in item.member.label:
            groups[id(item.member), sec["name"]].append(item)
        elif not sec["comdat"]:
            groups[id(item.member), item.secnum].append(item)
    out = []
    for rows in groups.values():
        anchor = next((i for i in rows if i.pair is not None
                       and i.verdict == "equal"), None)
        if anchor is None:
            continue
        library = ":" in anchor.member.label
        for item in rows:
            if item.pair is not None:
                continue
            zero = item.segment == ".bss"
            if zero and not library:
                continue
            new = adopt(anchor.pair.rva + item.rva - anchor.rva, item.rva,
                        retail, cand, "section offset", proven=zero)
            if new is not None:
                out.append(new)
    return out


def by_neighbour(retail: Side, cand: Side) -> list[Item]:
    """What the census of retail does not know and no reference leads to - a
    library routine nobody calls, a table behind a string - stands beside
    the same neighbour as in our image. An unpaired candidate item is laid at
    its distance from the paired one before or behind it and kept when the
    bytes, and everything they name, agree. Bytes that could be padding prove
    nothing, and uninitialised storage has none."""
    out = []
    for seg, rows in cand.segments.items():
        if seg == ".bss":
            continue
        for k, item in enumerate(rows):
            if item.pair is not None or item.kind in SPECIAL or not item.size:
                continue
            if not (cand.pe.read(item.rva, item.size)
                    or b"").strip(b"\0\xcc\x90"):
                continue
            for near in (rows[k - 1] if k else None,
                         rows[k + 1] if k + 1 < len(rows) else None):
                if near is None or near.pair is None \
                        or near.verdict != "equal" or near.kind in SPECIAL:
                    continue
                rt = near.pair.rva + item.rva - near.rva
                if not agrees(rt, item.rva, retail, cand):
                    continue
                new = adopt(rt, item.rva, retail, cand, "neighbour",
                            proven=False)
                if new is not None:
                    out.append(new)
                    break
    return out


def propagate(seeds: list[Item], retail: Side, cand: Side) -> None:
    """From every byte-equal pair, pair what its masked fields point at, and
    the siblings of each new pair's section, to a fixed point."""
    work = list(seeds)
    while work:
        while work:
            ritem = work.pop()
            if ritem.verdict != "equal" or ritem.segment == ".bss":
                continue
            for off, rt, ct in targets(ritem, retail, cand):
                # a field may address outside the symbol it names; the
                # symbol starts the object's addend before the target
                addend = stored_addend(ritem.pair, off)
                new = adopt(rt - addend, ct - addend, retail, cand,
                            "reference")
                if new is not None:
                    work.append(new)
        work = by_section(retail, cand)


def absorb(retail: Side, cand: Side) -> int:
    """One candidate symbol can span several retail census rows (an EH data
    blob, a table the census split, a label inside a library routine). Where
    the candidate's whole extent is byte-equal to retail and no row it covers
    is paired with anything, those rows are interior addresses of the pair,
    not items. Zero-filled storage has no bytes to compare; there only
    unnamed rows are taken. Returns the number of rows absorbed."""
    gone: set[int] = set()
    for k, ritem in enumerate(retail.items):
        citem = ritem.pair
        if citem is None or citem.kind in SPECIAL or ritem.verdict != "equal":
            continue
        want = citem.size
        if not want or want <= (ritem.size or ritem.foot):
            continue
        inner = []
        j = k + 1
        while j < len(retail.items) and retail.items[j].rva < ritem.rva + want:
            inner.append(retail.items[j])
            j += 1
        if not inner or any(i.pair is not None or i.kind in SPECIAL
                            for i in inner):
            continue
        if ritem.segment == ".bss":
            if any(i.keys for i in inner):
                continue
        else:
            got = _fields(ritem.rva, citem, want, retail, cand)
            if got is None:
                continue
            rb, cb, rs, cs, rel = got
            if rs != cs or compare_bytes(rb, cb, set(rs) | set(rel)) >= 0:
                continue
        ritem.size = want
        gone.update(id(i) for i in inner)
    if gone:
        retail.drop(gone)
    return len(gone)


def fold_unreferenced(retail: Side) -> tuple[int, int]:
    """An unnamed, unpaired retail data row that no relocation in the image
    points into is not addressed by anything: padding, or dead storage. Such
    rows join the padding of the item before them, as the same bytes do on
    the candidate side, where only symbols are items. Returns (rows, bytes)."""
    base = retail.pe.image_base
    aimed = sorted({struct.unpack("<I", raw)[0] - base for raw in
                    (retail.pe.read(site, 4) for site in retail.sites) if raw})
    gone, size = set(), 0
    for seg in (".rdata", ".data", ".bss"):
        for item in retail.segments.get(seg, ()):
            if item.keys or item.pair is not None or item.kind in SPECIAL:
                continue
            k = bisect.bisect_left(aimed, item.rva)
            if k < len(aimed) and aimed[k] < item.rva + item.foot:
                continue
            gone.add(id(item))
            size += item.foot
    if gone:
        retail.drop(gone)
    return len(gone), size


def fold_room(retail: Side, cand: Side) -> tuple[int, int]:
    """Retail rows behind a paired item that fill exactly the room our image
    has behind its partner, with the same bytes: the end of an array that code
    compares a pointer with, an address in front of an array that starts at
    index one, a static object whose symbol the compiler dropped because
    nothing reads it. Our object cannot name them, and nothing differs. A
    named row is taken in zero-filled storage only. Returns (rows, bytes)."""
    gone, size = set(), 0
    for seg in LAID:
        rows = retail.segments.get(seg, [])
        for k, item in enumerate(rows):
            if item.pair is None or item.kind in SPECIAL:
                continue
            room, inner = item.pair.foot - item.foot, []
            for row in rows[k + 1:]:
                if room <= 0 or row.pair is not None or row.kind in SPECIAL \
                        or (row.keys and seg != ".bss"):
                    break
                inner.append(row)
                room -= row.foot
            if room or not inner:
                continue
            if seg != ".bss":
                got = _fields(item.rva + item.foot, dataclasses.replace(
                    item.pair, rva=item.pair.rva + item.foot,
                    offset=item.pair.offset + item.foot),
                    item.pair.foot - item.foot, retail, cand)
                if got is None:
                    continue
                rb, cb, rs, cs, rel = got
                if rs != cs or compare_bytes(rb, cb, set(rs) | set(rel)) >= 0:
                    continue
            gone.update(id(row) for row in inner)
            size += sum(row.foot for row in inner)
    if gone:
        retail.drop(gone)
    # the other way round for storage nothing names: retail's room holds it
    ours = set()
    rows = cand.segments.get(".bss", [])
    for item, behind in zip(rows, rows[1:]):
        if item.pair is not None and behind.pair is None and behind.size \
                and behind.kind not in SPECIAL \
                and item.foot + behind.foot == item.pair.foot:
            ours.add(id(behind))
    if ours:
        cand.drop(ours)
        cand.relay()
    return len(gone), size


# --------------------------------------------------------------------------
# retail items


def read_manifest(path: Path) -> list[tuple[str, str, int, int]]:
    """[(name, unit, rva, size)] of the delink data manifest, one row per
    (name, rva)."""
    if not path.is_file():
        return []
    out, seen = [], set()
    for line in path.read_text().splitlines()[1:]:
        f = line.split("\t")
        if len(f) < 10 or (f[0], f[2]) in seen:
            continue
        seen.add((f[0], f[2]))
        out.append((f[0], f[1].rsplit(".", 1)[0], int(f[2], 16), int(f[3], 16)))
    return out


def retail_items(model, manifest, pe, eh_groups, sized=()) -> list[Item]:
    """The retail image's items: every census row (named by its winning
    claim), EH groups in place of their funclet rows, and the manifest's
    identities for rows the model leaves unnamed. `sized` names the channels
    whose claimed size is exact; other rows have an unknown extent."""
    items: dict[int, Item] = {}
    table = link_layout.thunk_reserve(pe)
    eh_spans = sorted((g.start, g.end) for g in eh_groups)
    starts = [lo for lo, _hi in eh_spans]

    def in_group(rva: int) -> bool:
        k = bisect.bisect_right(starts, rva) - 1
        return k >= 0 and rva < eh_spans[k][1]

    for b in model.functions:
        if b.kind == "pad" or table[0] <= b.rva < table[1]:
            continue
        if b.kind == "eh" and in_group(b.rva):
            continue
        keys: tuple[str, ...] = ()
        kind = "eh" if b.kind == "eh" else "func"
        if b.name:
            names = [b.name] + [a.name for a in b.aliases if a.name
                                and a.channel != "src_dyninit"]
            keys = tuple(names) + ((static_key(b.unit, b.name),)
                                   if b.unit else ())
        elif any(a.channel == "src_dyninit" for a in b.aliases):
            kind = "init"
        label = "initializer" if kind == "init" else b.kind or "function"
        items[b.rva] = Item(
            b.rva, b.size if b.channel in sized else 0, keys,
            b.name or f"({label} at 0x{b.rva:06x})", b.unit, kind)
    for g in eh_groups:
        unit = "" if g.unit == "(lib)" else g.unit
        for tag, rva, size, kind in (
                ("__ehfunclets$", g.start, g.end - g.start, "eh"),
                ("__ehdata$", g.funcinfo, 0, "ehdata")):
            if not rva:
                continue
            key = tag + g.owner
            items[rva] = Item(rva, size, (key,) + ((f"{unit}|{key}",)
                                                   if unit else ()),
                              key, unit, kind)
    for b in model.data:
        if b.rva in items or b.kind == "pad":
            continue
        keys = ()
        if b.name:
            keys = (b.name,) + ((static_key(b.unit, b.name),) if b.unit else ())
        items[b.rva] = Item(b.rva, b.size if b.channel in sized else 0, keys,
                            b.name or f"({b.kind or 'data'} at 0x{b.rva:06x})",
                            b.unit, b.kind or "data")
    for name, unit, rva, size in manifest:
        have = items.get(rva)
        if (have is not None and have.keys) or name.startswith("$gap_") \
                or name.startswith("__eh"):
            continue
        if _FP.match(name):
            raw = pe.read(rva, size)
            keys, kind = (f"{unit}|$T:{raw.hex() if raw else ''}",), "fp"
        else:
            keys = (name,) + ((static_key(unit, name),) if unit else ())
            kind = "string" if name.startswith("??_C@") else "data"
        items[rva] = Item(rva, size, keys, name, unit, kind)
    return list(items.values())


def retail_eh_groups(model, pe):
    """EH groups of every named retail function, library members included."""
    from gruntz.delink import eh_band
    names = {b.rva: (b.name, b.unit or "(lib)", b.size)
             for b in model.functions if b.name and b.kind in ("", "helper")}
    try:
        return eh_band.groups(pe.path, names)
    except ValueError:
        return []


# --------------------------------------------------------------------------
# candidate items


def _leader(member: Member, secnum: int) -> tuple[str, bool] | None:
    """(name, is static) of the function an associative section follows."""
    seen = set()
    while secnum not in seen:
        seen.add(secnum)
        sec = member.section(secnum)
        if sec["comdat"] == COMDAT_ASSOCIATIVE and sec["assoc"]:
            secnum = sec["assoc"]
            continue
        rows = [(value, name, scl) for value, name, scl in member.defined(secnum)
                if scl in (SCL_EXTERNAL, SCL_STATIC)]
        if not rows:
            return None
        return rows[0][1], rows[0][2] == SCL_STATIC
    return None


def candidate_items(layout: Layout) -> list[Item]:
    """Every symbol of every placed section, plus the map publics no placed
    section accounts for (members without a COFF, COMMONs). The `.CRT$X*`
    pointer tables are one item."""
    out: list[Item] = []
    covered: set[int] = set()
    crt = [span for span in (layout.group_span(g.name) for g in
                             layout.map.groups if g.name.startswith(".CRT$"))
           if span]
    crt_span = (min(lo for lo, _ in crt), max(hi for _, hi in crt)) if crt \
        else (0, 0)
    if crt:
        out.append(Item(crt_span[0], crt_span[1] - crt_span[0], (STARTUP,),
                        STARTUP, kind="tables"))
    for member in layout.chosen.values():
        unit = member.unit
        for secnum, base in member.placed.items():
            sec = member.section(secnum)
            name = sec["name"]
            if name.startswith(".CRT$"):
                continue
            code = bool(sec["characteristics"] & SCN_CODE)
            if name in (".text$x", ".xdata$x"):
                lead = _leader(member, secnum)
                if lead:
                    key = ("__ehfunclets$" if code else "__ehdata$") + lead[0]
                    out.append(Item(
                        base, sec["size"],
                        (f"{unit}|{key}",) if lead[1] else (key,), key,
                        member.label, "eh" if code else "ehdata",
                        member=member, secnum=secnum))
                    covered.add(base)
                    continue
            rows = member.defined(secnum)
            if code:
                rows = [r for r in rows if r[2] == SCL_EXTERNAL
                        or (r[2] == SCL_STATIC and member.is_function(r[1], secnum))]
            else:
                rows = [r for r in rows if r[2] in (SCL_EXTERNAL, SCL_STATIC)]
            offsets = sorted({value for value, _n, _s in rows})
            for value in offsets:
                names = [(n, s) for v, n, s in rows if v == value]
                nxt = next((o for o in offsets if o > value), sec["size"])
                size = nxt - value
                keys = []
                for n, scl in names:
                    if scl == SCL_EXTERNAL:
                        keys.append(n)
                    elif _INIT.match(n):
                        continue            # paired by startup slot only
                    elif _FP.match(n) and not code:
                        raw = layout.pe.read(base + value, size)
                        keys.append(f"{unit}|$T:{raw.hex() if raw else ''}")
                    else:
                        keys.append(static_key(unit, n))
                first = names[0][0]
                kind = "init" if code and _INIT.match(first) else (
                    "func" if code else
                    "string" if first.startswith("??_C@") else "data")
                out.append(Item(base + value, size, tuple(keys), first,
                                member.label, kind, member=member,
                                secnum=secnum, offset=value))
                covered.add(base + value)
            # A vtable's COMDAT starts with its RTTI locator slot; like
            # retail's claim, the item starts at the table itself.
            if not offsets or offsets[0] > 4:
                out.append(Item(base, offsets[0] if offsets else sec["size"],
                                (), f"({name} of {member.label})",
                                member.label, "anonymous", member=member,
                                secnum=secnum))
                covered.add(base)
    for p in layout.map.publics:
        if p.seg and p.rva not in covered \
                and not crt_span[0] <= p.rva < crt_span[1]:
            covered.add(p.rva)
            out.append(Item(p.rva, 0, (p.name,), p.name, p.owner,
                            "func" if p.function else "data"))
    return out


# --------------------------------------------------------------------------
# the tables: thunks, imports, resources, relocations


@dataclass
class ThunkStats:
    retail: int = 0
    cand: int = 0
    paired: int = 0
    in_order: int = 0
    retail_only: list[tuple[int, str]] = field(default_factory=list)
    extra: list[tuple[int, str, str, bool]] = field(default_factory=list)
    rows: list[tuple] = field(default_factory=list)
    reserve: tuple[int, int] = (0, 0)     # table bytes: retail, candidate


def thunk_stats(retail: Side, cand: Side) -> ThunkStats:
    """Compare the two incremental-link jump tables through the items their
    stubs jump to. An extra candidate stub is one whose destination either
    pairs with a retail item no retail stub reaches (`True`) or has no retail
    counterpart at all (`False`)."""
    st = ThunkStats(len(retail.thunks), len(cand.thunks))
    r_index: dict[int, list[int]] = defaultdict(list)
    r_named = []
    for k, (stub, dest) in enumerate(sorted(retail.thunks.items())):
        hit = retail.at(dest)
        item = hit[0] if hit and not hit[1] else None
        r_named.append((stub, dest, item))
        if item is not None:
            r_index[id(item)].append(k)
    seen_r, seq = set(), []
    for stub, dest in sorted(cand.thunks.items()):
        hit = cand.at(dest)
        citem = hit[0] if hit and not hit[1] else None
        partner = citem.pair if citem is not None else None
        free = [k for k in r_index.get(id(partner), ()) if k not in seen_r] \
            if partner is not None else []
        k = free[0] if free else None
        name = citem.name if citem else f"0x{dest:06x}"
        owner = citem.owner if citem else ""
        if k is None:
            st.extra.append((stub, name, owner, partner is not None))
            st.rows.append(("candidate-only", "", stub, name, owner))
            continue
        seen_r.add(k)
        seq.append(k)
        st.rows.append(("paired", r_named[k][0], stub, name, owner))
    st.paired = len(seq)
    st.in_order = len(lis_indices(seq))
    for k, (stub, dest, item) in enumerate(r_named):
        if k not in seen_r:
            name = item.name if item else f"0x{dest:06x}"
            st.retail_only.append((stub, name))
            st.rows.append(("retail-only", stub, "", name, ""))
    rlo, rhi = link_layout.thunk_reserve(retail.pe)
    clo, chi = link_layout.thunk_reserve(cand.pe)
    st.reserve = (rhi - rlo, chi - clo)
    return st


def _directory(pe, index: int) -> tuple[int, int]:
    d = pe.data
    off = struct.unpack_from("<I", d, 0x3C)[0] + 24 + 96 + 8 * index
    return struct.unpack_from("<II", d, off)


def _cstr(pe, rva: int) -> str:
    out = bytearray()
    while True:
        raw = pe.read(rva + len(out), 1)
        if not raw or raw == b"\0" or len(out) > 512:
            return out.decode("latin-1")
        out += raw


def imports(pe) -> list[tuple[str, list[tuple[str, int]]]]:
    """[(dll, [(import name or #ordinal, IAT slot rva)])] in descriptor order,
    each DLL's imports in lookup-table order."""
    rva, _size = _directory(pe, 1)
    out = []
    while rva:
        raw = pe.read(rva, 20)
        if raw is None:
            break
        lookup, _stamp, _chain, name, iat = struct.unpack("<IIIII", raw)
        if not name and not iat:
            break
        rows = []
        table = lookup or iat
        k = 0
        while True:
            cell = pe.read(table + 4 * k, 4)
            value = struct.unpack("<I", cell)[0] if cell else 0
            if not value:
                break
            label = f"#{value & 0xFFFF}" if value & 0x80000000 \
                else _cstr(pe, value + 2)
            rows.append((label, iat + 4 * k))
            k += 1
        out.append((_cstr(pe, name).upper(), rows))
        rva += 20
    return out


@dataclass
class TableStats:
    """One table segment in the summary's terms: entries of retail that are
    paired, in retail's relative order, and identical."""
    total: int = 0
    paired: int = 0
    in_order: int = 0
    equal: int = 0
    lines: list[str] = field(default_factory=list)
    rows: list[tuple] = field(default_factory=list)


def import_stats(r: list, c: list, r_base: int = 0, c_base: int = 0
                 ) -> TableStats:
    """DLL order, import order inside each DLL, and IAT slot placement, from
    two `imports()` lists and the two `.idata` section starts."""
    st = TableStats()
    r_dlls, c_dlls = [d for d, _ in r], [d for d, _ in c]
    st.lines.append(
        f"DLLs: retail {len(r_dlls)}, candidate {len(c_dlls)}; descriptor "
        f"order {'identical' if r_dlls == c_dlls else 'DIFFERS'}")
    if r_dlls != c_dlls:
        common = [d for d in c_dlls if d in r_dlls]
        kept = len(lis_indices([r_dlls.index(d) for d in common]))
        st.lines.append(
            f"  {kept}/{len(r_dlls)} DLLs in retail's relative order; "
            f"retail-only {sorted(set(r_dlls) - set(c_dlls))}, "
            f"candidate-only {sorted(set(c_dlls) - set(r_dlls))}")
    c_slots = {(d, n): slot for d, rows in c for n, slot in rows}
    c_order = {key: k for k, key in enumerate(
        (d, n) for d, rows in c for n, _ in rows)}
    r_flat = [(d, n, slot) for d, rows in r for n, slot in rows]
    st.total = len(r_flat)
    moved_dlls = []
    for dll, rows in r:
        c_rows = next((rows2 for d2, rows2 in c if d2 == dll), None)
        names = [n for n, _ in rows]
        if c_rows is None:
            continue
        c_names = [n for n, _ in c_rows]
        if names != c_names:
            both = [n for n in c_names if n in names]
            kept = len(lis_indices([names.index(n) for n in both]))
            moved_dlls.append(
                f"  {dll}: {kept}/{len(names)} imports in retail's order; "
                f"retail-only {len(set(names) - set(c_names))}, "
                f"candidate-only {len(set(c_names) - set(names))}")
    seq = []
    for dll, name, slot in r_flat:
        there = c_slots.get((dll, name))
        if there is None:
            st.rows.append((dll, name, f"0x{slot - r_base:04x}", "", "retail-only"))
            continue
        st.paired += 1
        seq.append(c_order[dll, name])
        same = slot - r_base == there - c_base
        st.equal += same
        st.rows.append((dll, name, f"0x{slot - r_base:04x}",
                        f"0x{there - c_base:04x}", "same slot" if same else "moved"))
    r_keys = {(d, n) for d, n, _ in r_flat}
    extra = sorted(k for k in c_slots if k not in r_keys)
    for dll, name in extra:
        st.rows.append((dll, name, "", f"0x{c_slots[dll, name] - c_base:04x}",
                        "candidate-only"))
    st.in_order = len(lis_indices(seq))
    st.lines.append(
        f"imports: retail {st.total}, candidate {len(c_slots)}; paired "
        f"{st.paired}, candidate-only {len(extra)}, retail-only "
        f"{st.total - st.paired}")
    st.lines.append("import order inside each DLL: " + (
        "identical" if not moved_dlls
        else f"DIFFERS in {len(moved_dlls)} DLL(s)"))
    st.lines += moved_dlls[:8]
    st.lines.append(
        f"IAT: {st.in_order}/{st.total} slots in retail's relative order, "
        f"{st.equal}/{st.total} at the same offset in the section")
    return st


def resources(pe) -> list[tuple[str, int, bytes]]:
    """[(type/name/language path, offset of the data in the section, bytes)]
    of every resource leaf, in directory order."""
    rva, _size = _directory(pe, 2)
    out: list[tuple[str, int, bytes]] = []
    if not rva:
        return out

    def label(value: int) -> str:
        if value & 0x80000000:
            raw = pe.read(rva + (value & 0x7FFFFFFF), 2)
            n = struct.unpack("<H", raw)[0] if raw else 0
            text = pe.read(rva + (value & 0x7FFFFFFF) + 2, 2 * n) or b""
            return text.decode("utf-16-le", "replace")
        return f"#{value}"

    def walk(offset: int, path: str, depth: int) -> None:
        head = pe.read(rva + offset, 16)
        if head is None or depth > 4:
            return
        named, ids = struct.unpack_from("<HH", head, 12)
        for k in range(named + ids):
            entry = pe.read(rva + offset + 16 + 8 * k, 8)
            if entry is None:
                return
            ident, where = struct.unpack("<II", entry)
            here = f"{path}/{label(ident)}" if path else label(ident)
            if where & 0x80000000:
                walk(where & 0x7FFFFFFF, here, depth + 1)
                continue
            leaf = pe.read(rva + where, 16)
            if leaf is None:
                continue
            data_rva, size = struct.unpack_from("<II", leaf)
            out.append((here, data_rva - rva, pe.read(data_rva, size) or b""))

    walk(0, "", 0)
    return out


def resource_stats(r: list, c: list) -> TableStats:
    """Two `resources()` lists leaf by leaf: same path, same order, same
    place, same bytes."""
    st = TableStats()
    c_index = {path: (k, off, data) for k, (path, off, data) in enumerate(c)}
    st.total = len(r)
    seq, first = [], ""
    for path, off, data in r:
        there = c_index.get(path)
        if there is None:
            st.rows.append((path, f"0x{off:x}", "", len(data), "", "retail-only"))
            first = first or f"{path}: absent from the candidate"
            continue
        st.paired += 1
        seq.append(there[0])
        state = "equal"
        if there[2] != data:
            state = "bytes differ"
            where = next((i for i, (x, y) in enumerate(zip(data, there[2]))
                          if x != y), min(len(data), len(there[2])))
            first = first or (f"{path}: {len(data)} vs {len(there[2])} bytes, "
                              f"first difference at +0x{where:x}")
        elif there[1] != off:
            state = "moved"
            first = first or (f"{path}: data at +0x{off:x} in retail, "
                              f"+0x{there[1]:x} in the candidate")
        st.equal += state == "equal"
        st.rows.append((path, f"0x{off:x}", f"0x{there[1]:x}", len(data),
                        len(there[2]), state))
    r_paths = {path for path, _o, _d in r}
    for path, off, data in c:
        if path not in r_paths:
            st.rows.append((path, "", f"0x{off:x}", "", len(data),
                            "candidate-only"))
            first = first or f"{path}: only in the candidate"
    st.in_order = len(lis_indices(seq))
    st.lines.append(
        f"leaves: retail {st.total}, candidate {len(c)}; paired {st.paired}, "
        f"in retail's order {st.in_order}, same offset and bytes {st.equal}")
    st.lines.append("resource tree: " + (
        "EQUAL (every leaf at the same offset with the same bytes)"
        if st.equal == st.total == len(c) else f"first difference: {first}"))
    return st


def reloc_stats(retail: Side, cand: Side) -> TableStats:
    """Base relocations through the items their sites lie in: a retail site
    is paired when its item is, in order when that item is, and equal when
    the pair is byte-equal (which requires identical site offsets)."""
    st = TableStats(total=len(retail.sites))
    per: dict[str, list[int]] = defaultdict(lambda: [0, 0])
    for site in retail.sites:
        per[segment_of(retail.spans, site)][0] += 1
        hit = retail.at(site)
        item = hit[0] if hit else None
        if item is None or item.pair is None:
            continue
        st.paired += 1
        st.in_order += item.in_order
        st.equal += item.verdict == "equal"
    for site in cand.sites:
        per[segment_of(cand.spans, site)][1] += 1
    st.lines.append(f"HIGHLOW sites: retail {len(retail.sites):,}, candidate "
                    f"{len(cand.sites):,} ({len(cand.sites) - len(retail.sites):+,})")
    for seg in sorted(per):
        r, c = per[seg]
        st.lines.append(f"  sites in {seg or '(none)':<7} retail {r:>7,}  "
                        f"candidate {c:>7,}  {c - r:>+7,}")
        st.rows.append((seg, r, c, c - r))
    st.lines.append(
        f"retail sites inside paired items: {st.paired:,}; inside byte-equal "
        f"pairs (identical site offsets): {st.equal:,}")
    return st


# --------------------------------------------------------------------------
# link order of the `.text` contributions


def read_link_order(path: Path) -> list[tuple[int, str, int, int, str]]:
    """[(seq, unit, start, end, class)] of link_order.tsv's banded rows."""
    out = []
    if not path.is_file():
        return out
    for line in path.read_text().splitlines():
        if line.startswith("#") or not line.strip():
            continue
        f = line.split("\t")
        if len(f) >= 5 and f[0].isdecimal() and f[2].startswith("0x"):
            out.append((int(f[0]), f[1], int(f[2], 16), int(f[3], 16), f[4]))
    return out


@dataclass
class UnitOrder:
    rows: list[tuple] = field(default_factory=list)
    common: int = 0
    in_order: int = 0
    displaced: dict[str, int] = field(default_factory=dict)
    homes: Counter = field(default_factory=Counter)
    home_same: int = 0
    home_other: int = 0


def unit_sequence(r_seq: dict[str, tuple[int, str]],
                  c_rank: dict[str, int]) -> UnitOrder:
    """Retail's measured unit sequence ({unit: (seq, class)}) against the
    candidate's ({unit: rank}): which units keep retail's relative order."""
    out = UnitOrder()
    common = sorted((u for u in c_rank if u in r_seq), key=c_rank.get)
    keep = set(lis_indices([r_seq[u][0] for u in common]))
    out.common, out.in_order = len(common), len(keep)
    for pos, unit in enumerate(common):
        cls = r_seq[unit][1]
        if pos not in keep:
            out.displaced[cls] = out.displaced.get(cls, 0) + 1
        out.rows.append((unit, r_seq[unit][0], c_rank[unit], cls,
                         "in order" if pos in keep else "displaced"))
    for unit in sorted(set(r_seq) - set(c_rank)):
        out.rows.append((unit, r_seq[unit][0], "", r_seq[unit][1], "retail-only"))
    for unit in sorted(set(c_rank) - set(r_seq)):
        out.rows.append((unit, "", c_rank[unit], "", "candidate-only"))
    return out


def unit_order(link_order, cand: Side, layout: Layout) -> UnitOrder:
    """Object bands of `.text`: the unit sequence, and for every paired
    function whether the object that kept it is the unit whose retail band
    holds it."""
    starts: dict[str, int] = {}
    for member in layout.chosen.values():
        if ":" in member.label:
            continue
        own = [rva for sec, rva in member.placed.items()
               if member.section(sec)["name"] == ".text"]
        if own:
            starts[member.unit] = min(own)
    out = unit_sequence(
        {unit: (seq, cls) for seq, unit, _lo, _hi, cls in link_order},
        {u: k for k, u in enumerate(sorted(starts, key=starts.get))})
    bands = sorted((lo, hi, unit) for _s, unit, lo, hi, _c in link_order)
    lows = [lo for lo, _hi, _u in bands]
    for item in cand.segments.get(".text", ()):
        if item.pair is None or item.kind != "func" or ":" in item.owner \
                or item.member is None:
            continue
        k = bisect.bisect_right(lows, item.pair.rva) - 1
        if k < 0 or item.pair.rva > bands[k][1]:
            continue
        if bands[k][2] == item.member.unit:
            out.home_same += 1
        else:
            out.home_other += 1
            out.homes[bands[k][2], item.member.unit] += 1
    return out


# --------------------------------------------------------------------------
# the comparison


@dataclass
class Comparison:
    retail: Side
    cand: Side
    layout: Layout
    order: dict[str, OrderStats] = field(default_factory=dict)
    how: Counter = field(default_factory=Counter)
    classes: dict[str, str] = field(default_factory=dict)
    absorbed: int = 0
    folded: tuple[int, int] = (0, 0)
    room: tuple[int, int] = (0, 0)
    stale: list[str] = field(default_factory=list)
    thunks: ThunkStats | None = None
    units: UnitOrder | None = None
    tables: dict[str, TableStats] = field(default_factory=dict)
    headers: pe_header.Headers | None = None


def _thunk_item(pe) -> Item:
    lo, hi = link_layout.thunk_reserve(pe)
    return Item(lo, hi - lo, (ILT,), ILT, kind="thunks")


def startup_evidence(path: Path) -> dict[str, int]:
    """{unit: first startup-table slot} from link_order.tsv's `xcu:<n>`."""
    out = {}
    if not path.is_file():
        return out
    for line in path.read_text().splitlines():
        if line.startswith("#") or not line.strip():
            continue
        f = line.split("\t")
        m = re.search(r"xcu:(\d+)", f[7]) if len(f) > 7 else None
        if m:
            out[f[1]] = int(m[1])
    return out


def set_fill(retail: Side, cand: Side) -> None:
    """How much of each footprint is padding. In `.text` that is the run of
    0xCC the linker left at its end (incremental padding and reserves). In
    the data segments padding is not distinguishable from zero data, so it is
    what follows the item's own bytes: the candidate's COFF extent, and for a
    byte-equal retail partner the same extent."""
    for side in (retail, cand):
        lo, hi = side.spans.get(".text", (0, 0))
        blob = side.pe.read(lo, hi - lo) or b""
        for item in side.segments.get(".text", ()):
            if item.kind in SPECIAL:
                continue
            end = item.rva + item.foot - lo
            p, floor = end, item.rva - lo
            while p > floor and blob[p - 1] == 0xCC:
                p -= 1
            item.fill = end - p
    for seg in (".rdata", ".data", ".bss"):
        for item in cand.segments.get(seg, ()):
            if item.kind not in SPECIAL:
                item.fill = item.foot - min(item.size or item.foot, item.foot)
        for item in retail.segments.get(seg, ()):
            if item.kind in SPECIAL:
                continue
            own = item.size or item.foot
            if item.pair is not None and item.pair.size \
                    and (item.verdict == "equal" or not item.size):
                own = item.pair.size
            item.fill = item.foot - min(own, item.foot)


def link_class(comp: "Comparison", owner: str) -> str:
    """How retail linked the unit behind a candidate owner label."""
    if owner.startswith("<"):
        return "linker-allocated"
    if ":" in owner:
        return "toolchain library"
    unit = owner.rsplit(".", 1)[0]
    return {"cmdline": "command-line object", "lib": "pulled from a .LIB"}.get(
        comp.classes.get(unit, ""), "no link_order.tsv row")


def padding_by_class(comp: "Comparison", seg: str) -> list[tuple[str, int, int, int]]:
    """[(retail link class, pairs, retail padding, candidate padding)] over
    the paired items of a segment."""
    rows: dict[str, list[int]] = defaultdict(lambda: [0, 0, 0])
    for item in comp.retail.segments.get(seg, ()):
        if item.pair is None or item.kind in SPECIAL:
            continue
        row = rows[link_class(comp, item.pair.owner)]
        row[0] += 1
        row[1] += item.fill
        row[2] += item.pair.fill
    return sorted((k, n, r, c) for k, (n, r, c) in rows.items())


def comdat_alternatives(comp: Comparison) -> int:
    """For a paired COMDAT function whose kept copy differs from retail: does
    a copy another object offered (and the linker dropped) match retail?"""
    layout, retail = comp.layout, comp.retail
    lost: dict[str, list[tuple[Member, int]]] = defaultdict(list)
    wanted = {i.pair.name for i in retail.segments.get(".text", ())
              if i.pair is not None and i.verdict == "bytes"
              and i.pair.member is not None}
    if not wanted:
        return 0
    for member in layout.chosen.values():
        for sec in member.obj.section_table:
            secnum = sec["index"]
            if not sec["comdat"] or secnum in member.placed \
                    or not sec["characteristics"] & SCN_CODE:
                continue
            for value, name, scl in member.defined(secnum):
                if scl == SCL_EXTERNAL and not value and name in wanted:
                    lost[name].append((member, secnum))
    found = 0
    for ritem in retail.segments.get(".text", ()):
        citem = ritem.pair
        if citem is None or ritem.verdict != "bytes" or citem.name not in lost:
            continue
        good = []
        for member, secnum in lost[citem.name]:
            payload = member.obj.section_payload(secnum)
            n = min(len(payload), ritem.size or len(payload))
            rb = retail.pe.read(ritem.rva, n)
            if rb is None:
                continue
            holes = {site for site, _i, typ in member.relocs(secnum)
                     if typ in (REL_DIR32, REL_REL32)}
            holes |= set(sites_within(retail.sites, ritem.rva, ritem.rva + n))
            if compare_bytes(rb, payload[:n], holes) < 0:
                good.append(member.label)
        if good:
            found += 1
            ritem.note = citem.note = (
                f"COMDAT selection: the copy kept from {citem.owner} differs; "
                f"the dropped copy in {', '.join(sorted(good)[:4])} matches "
                f"retail")
    return found


def compare(retail: Side, cand: Side, layout: Layout, first_slot=None,
            link_order=()) -> Comparison:
    """Pair, judge and order two sides whose items are laid."""
    r_data = retail.segments.get(".data", [])
    c_tables = next((i for i in cand.items if i.kind == "tables"), None)
    if r_data and c_tables is not None and not r_data[0].keys \
            and r_data[0].kind != "gap":
        # retail's startup tables are the unnamed row that opens .data
        r_data[0].keys, r_data[0].name, r_data[0].kind = (STARTUP,), STARTUP, "tables"
        # the census splits the tables where an incremental link padded each
        # `.CRT$X*` group; the unnamed rows that follow, up to about the
        # candidate's table size, are the later groups
        more = set()
        for item in r_data[1:]:
            if item.keys or item.kind in SPECIAL \
                    or item.rva - r_data[0].rva > c_tables.size + 0x100:
                break
            more.add(id(item))
        if more:
            retail.drop(more)
            retail.relay()
    comp = Comparison(retail, cand, layout)
    comp.classes = {unit: cls for _s, unit, _lo, _hi, cls in link_order}
    # Unique public names first, then what the code itself points at, and
    # only then TU-local and repeated names: a header static every unit
    # copies, or a census label reused for look-alike library routines, says
    # less about identity than the references to it do.
    seeds = [i for i in pair_items(retail.items, cand.items, sure=True)
             if i.kind not in SPECIAL]
    for item in seeds:
        judge(item, retail, cand)
    if c_tables is not None and r_data and r_data[0].kind == "tables":
        seeds += startup_slots(
            retail, cand, layout, first_slot or {},
            *((i.rva, i.rva + i.foot) for i in (r_data[0], c_tables)))
    propagate(seeds, retail, cand)
    retail.relay()
    for item in pair_items(retail.items, cand.items):
        judge(item, retail, cand)
    # A late pair, or a census row found to be interior to one, can free
    # the address an earlier reference pointed at: repeat until nothing moves.
    for _round in range(6):
        pairs = [i for i in retail.items if i.pair is not None
                 and i.kind not in SPECIAL]
        propagate(pairs, retail, cand)
        retail.relay()
        # a thunk run starts where the routine before it ends, which is
        # known only once that routine has its pair
        propagate(import_stubs(retail, cand), retail, cand)
        retail.relay()
        propagate(by_neighbour(retail, cand), retail, cand)
        retail.relay()
        taken = absorb(retail, cand)
        comp.absorbed += taken
        retail.relay()
        if not taken and len(pairs) == sum(
                1 for i in retail.items if i.pair is not None
                and i.kind not in SPECIAL):
            break
    comp.folded = fold_unreferenced(retail)
    retail.relay()
    comp.room = fold_room(retail, cand)
    retail.relay()
    set_fill(retail, cand)
    for item in retail.items:
        if item.pair is None:
            continue
        comp.how[item.how] += 1
        if item.kind in SPECIAL:
            continue
        judge(item, retail, cand)
        if item.verdict == "equal" and item.segment != ".bss":
            judge_referents(item, retail, cand)
    comdat_alternatives(comp)
    for seg in LAID:
        rows = [i for i in cand.segments.get(seg, ())
                if i.pair is not None and i.kind not in SPECIAL
                and (i.pair.segment == seg or (seg in STORAGE
                                               and i.pair.segment in STORAGE))]
        stats, flags = order_stats([(i.rva, i.pair.rva, i.owner) for i in rows])
        for item, flag in zip(rows, flags):
            item.in_order = item.pair.in_order = flag
        comp.order[seg] = stats
    comp.thunks = thunk_stats(retail, cand)
    for item in retail.items:
        if item.pair is None or item.kind not in ("thunks", "tables"):
            continue
        if item.kind == "thunks":
            t = comp.thunks
            same = t.retail == t.cand == t.paired == t.in_order \
                and t.reserve[0] == t.reserve[1]
        else:
            n = item.foot
            rb, cb = retail.pe.read(item.rva, n), cand.pe.read(item.pair.rva, n)
            same = item.foot == item.pair.foot and rb is not None \
                and cb is not None and compare_bytes(rb, cb, set(sites_within(
                    retail.sites, item.rva, item.rva + n))) < 0
        item.verdict = item.pair.verdict = "equal" if same else "bytes"
    comp.units = unit_order(link_order, cand, layout)
    comp.tables[".reloc"] = reloc_stats(retail, cand)
    return comp


def image_tables(comp: Comparison) -> None:
    """The import directory and the resource tree of the two images."""
    retail, cand = comp.retail, comp.cand
    comp.tables[".idata"] = import_stats(
        imports(retail.pe), imports(cand.pe),
        retail.spans.get(".idata", (0, 0))[0], cand.spans.get(".idata", (0, 0))[0])
    comp.tables[".rsrc"] = resource_stats(resources(retail.pe),
                                          resources(cand.pe))


def own_members(mapfile, archives: Path):
    """A member of an archive `gruntz link` built from our objects is that
    base object. Its map label loses the library, so it is read from the base
    directory and classed by its link_order.tsv row, like any other unit."""
    own = {p.stem.lower() for p in archives.glob("*.lib")} \
        if archives.is_dir() else set()
    mapfile.publics = [dataclasses.replace(p, lib="") if p.lib.lower() in own
                       else p for p in mapfile.publics]
    return mapfile


def load(cand_exe: Path | None = None, cand_map: Path | None = None,
         exact: bool = False, matched: bool = False) -> Comparison:
    """Build the comparison from the standard build outputs; `exact` reads the
    image of `gruntz link --exact`, whose objects are told copies and whose
    functions can have stand-in names; `matched` the one of `gruntz link
    --matched`."""
    import os
    from gruntz.core.pe import Pe, image
    from gruntz.model import _SIZE_AUTHORITY, resolve
    base_dir, spelled = BUILD / "objdiff/base", str
    sources = [*base_dir.glob("*.obj")]
    if exact or matched:
        from gruntz.exact import apply, table, thunks
        from gruntz.exact import matched as bodies
        home = bodies if matched else apply
        cand_exe = cand_exe or home.EXE
        base_dir = bodies.OBJECTS if matched else apply.COPIES
        spelled = thunks.real_name
        sources.append(table.TABLE)
    cand_exe = cand_exe or BUILD / "exe/GRUNTZ.candidate.EXE"
    cand_map = cand_map or cand_exe.with_suffix(".map")
    retail_pe, cand_pe = image(), Pe(cand_exe)
    mapfile = own_members(
        link_layout.parse_map(cand_map.read_text(errors="replace"), spelled),
        cand_exe.with_suffix(".archives"))
    dirs = [cand_exe.with_suffix(".archives"), BUILD / "lib"]
    for env in ("MSVC_DIR", "DXSDK_DIR"):
        root = os.environ.get(env)
        if root:
            dirs += [Path(root) / "lib", Path(root) / "Lib"]
    members = link_layout.load_members(mapfile, base_dir, dirs, spelled)
    layout = Layout(cand_pe, mapfile, members).run()
    linked = cand_exe.stat().st_mtime
    stale = sorted(
        {p.owner for p in mapfile.publics if not p.lib and p.obj.endswith(".obj")
         and not (base_dir / p.obj).is_file()}
        | {p.name for p in sources if p.is_file() and p.stat().st_mtime > linked})
    model = resolve()
    r_items = retail_items(
        model, read_manifest(BUILD / "gen/delink_data_manifest.tsv"), retail_pe,
        retail_eh_groups(model, retail_pe), _SIZE_AUTHORITY)
    r_items.append(_thunk_item(retail_pe))
    c_items = candidate_items(layout)
    c_items.append(_thunk_item(cand_pe))
    retail, cand = Side(retail_pe, r_items), Side(cand_pe, c_items)
    for side in (retail, cand):
        side.slots = {slot: (dll, name) for dll, rows in imports(side.pe)
                      for name, slot in rows}
    comp = compare(retail, cand, layout,
                   startup_evidence(RETAIL / "link_order.tsv"),
                   read_link_order(RETAIL / "link_order.tsv"))
    image_tables(comp)
    comp.headers = pe_header.compare(retail_pe.data, cand_pe.data)
    comp.stale = stale
    return comp


# --------------------------------------------------------------------------
# accounting and report


def _raw_sizes(pe) -> dict[str, int]:
    out = {s["name"]: s["rsize"] for s in pe.sections}
    data = next((s for s in pe.sections if s["name"] == ".data"), None)
    if data:
        out[".bss"] = max(data["vsize"] - data["rsize"], 0)
    return out


def account(comp: Comparison, seg: str) -> list[tuple[str, int, int, int, int]]:
    """[(category, retail items, retail bytes, candidate items, candidate
    bytes)] - footprints, so each column sums to the segment's size."""
    r = comp.retail.segments.get(seg, [])
    c = comp.cand.segments.get(seg, [])
    rows = []

    def part(label, rp, cp):
        rr, cc = [i for i in r if rp(i)], [i for i in c if cp(i)]
        if rr or cc:
            rows.append((label, len(rr), sum(i.foot for i in rr),
                         len(cc), sum(i.foot for i in cc)))

    def live(i):
        return i.kind not in SPECIAL

    for kind, label in (("thunks", ILT), ("tables", STARTUP),
                        ("gap", "outside any item")):
        part(label, lambda i, k=kind: i.kind == k, lambda i, k=kind: i.kind == k)
    rr = [i for i in r if live(i) and i.pair is not None]
    cc = [i for i in c if live(i) and i.pair is not None]
    rows.append(("paired: own bytes", len(rr), sum(i.foot - i.fill for i in rr),
                 len(cc), sum(i.foot - i.fill for i in cc)))
    rows.append(("paired: padding after them", 0, sum(i.fill for i in rr),
                 0, sum(i.fill for i in cc)))
    part("candidate-only", lambda i: False,
         lambda i: live(i) and i.pair is None)
    part("retail-only, named", lambda i: live(i) and i.pair is None and i.keys,
         lambda i: False)
    part("retail-only, unnamed rows",
         lambda i: live(i) and i.pair is None and not i.keys, lambda i: False)
    return rows


def summary(comp: Comparison) -> list[dict]:
    """One row per segment: sizes and the three shares, weighted by retail
    footprint bytes (table segments: by entry)."""
    raw_r, raw_c = _raw_sizes(comp.retail.pe), _raw_sizes(comp.cand.pe)
    out = []
    for seg in SEGMENTS:
        rs = comp.retail.spans.get(seg, (0, 0))
        cs = comp.cand.spans.get(seg, (0, 0))
        row = {"segment": seg, "retail": rs[1] - rs[0], "cand": cs[1] - cs[0],
               "raw_retail": raw_r.get(seg, 0), "raw_cand": raw_c.get(seg, 0)}
        if seg in LAID:
            total = row["retail"] or 1
            items = [i for i in comp.retail.segments.get(seg, ())
                     if i.pair is not None]
            row["paired"] = 100.0 * sum(i.foot for i in items) / total
            row["ordered"] = 100.0 * sum(
                i.foot for i in items
                if i.in_order or i.kind in ("thunks", "tables")) / total
            row["equal"] = 100.0 * sum(i.foot for i in items
                                       if i.verdict == "equal") / total
            row["unit"] = "bytes"
        else:
            st = comp.tables.get(seg)
            total = (st.total if st else 0) or 1
            row["paired"] = 100.0 * (st.paired if st else 0) / total
            row["ordered"] = 100.0 * (st.in_order if st else 0) / total
            row["equal"] = 100.0 * (st.equal if st else 0) / total
            row["unit"] = {".idata": "imports", ".rsrc": "leaves",
                           ".reloc": "sites"}[seg]
        out.append(row)
    return out


def _short(name: str, width: int = 62) -> str:
    return name if len(name) <= width else name[:width - 3] + "..."


def _owner_group(owner: str) -> str:
    """Library members roll up to their library; objects stand alone."""
    return owner.split(":")[0] + ".lib" if ":" in owner else (owner or "(none)")


_VERDICTS = {"bytes": "bytes differ", "relocs": "relocation sites differ",
             "size": "candidate smaller", "segment": "different segment",
             "unreadable": "unreadable"}


def report_segment(comp: Comparison, seg: str, top: int) -> list[str]:
    out = []
    rs, cs = comp.retail.spans[seg], comp.cand.spans[seg]
    size_r, size_c = rs[1] - rs[0], cs[1] - cs[0]
    out.append(f"== {seg}  retail {size_r:,} B, candidate {size_c:,} B "
               f"({size_c - size_r:+,})")
    out.append("  SYMBOLS (footprint bytes; each column sums to the segment)")
    out.append(f"    {'':<28} {'retail':>8} {'bytes':>10}   {'cand':>8} "
               f"{'bytes':>10} {'delta':>9}")
    tr = tc = 0
    for label, rn, rb, cn, cb in account(comp, seg):
        tr, tc = tr + rb, tc + cb
        out.append(f"    {label:<28} {rn or '':>8} {rb:>10,}   {cn or '':>8} "
                   f"{cb:>10,} {cb - rb:>+9,}")
    out.append(f"    {'total':<28} {'':>8} {tr:>10,}   {'':>8} {tc:>10,} "
               f"{tc - tr:>+9,}")
    r = [i for i in comp.retail.segments[seg] if i.kind not in SPECIAL]
    c = [i for i in comp.cand.segments[seg] if i.kind not in SPECIAL]
    how = Counter(i.how for i in r if i.pair is not None)
    out.append("    paired by: " + ", ".join(
        f"{k} {v:,}" for k, v in how.most_common()))
    only_c = [i for i in c if i.pair is None]
    if only_c:
        groups: dict[str, list[int]] = defaultdict(lambda: [0, 0])
        kinds: Counter = Counter()
        for i in only_c:
            g = groups[_owner_group(i.owner)]
            g[0] += 1
            g[1] += i.foot
            kinds[i.kind] += i.foot
        out.append("    candidate-only by object/library: " + "; ".join(
            f"{k} {n} ({b:,} B)" for k, (n, b) in sorted(
                groups.items(), key=lambda kv: -kv[1][1])[:top]))
        out.append("    candidate-only by kind: " + ", ".join(
            f"{k} {b:,} B" for k, b in kinds.most_common()))
        out.append("    largest candidate-only:")
        for i in sorted(only_c, key=lambda i: -i.foot)[:top]:
            out.append(f"      {i.foot:>7,} B  {_short(i.name)}  [{i.owner}]")
    only_r = [i for i in r if i.pair is None]
    if only_r:
        out.append("    largest retail-only:")
        for i in sorted(only_r, key=lambda i: -i.foot)[:top]:
            out.append(f"      {i.foot:>7,} B  0x{i.rva:06x} {_short(i.name)}"
                       + (f"  [{i.owner}]" if i.owner else ""))
    grown = sorted((i for i in r if i.pair is not None
                    and i.foot != i.pair.foot),
                   key=lambda i: i.pair.foot - i.foot)
    if grown:
        half = max(top // 2, 1)
        out.append(f"    paired footprints that differ: {len(grown):,} "
                   f"(net {sum(i.pair.foot - i.foot for i in grown):+,} B); "
                   f"the extremes, candidate - retail:")
        for i in dict.fromkeys(grown[:half] + grown[-half:]):
            out.append(f"      {i.pair.foot - i.foot:>+8,} B  "
                       f"{_short(i.pair.name)}  [{i.pair.owner}]")
    st = comp.order[seg]
    if st.paired:
        out.append(f"  ORDER  {st.in_order:,}/{st.paired:,} paired items in "
                   f"retail's relative order ({100.0 * st.in_order / st.paired:.1f}%)")
        out.append(f"    out of order {st.paired - st.in_order:,}: "
                   f"{st.inside_object:,} inside their object (definition "
                   f"order), {st.with_object:,} with their object (link / "
                   f"pull order)")
        out.append(f"    objects: {st.objects_in_order}/{st.objects} in "
                   f"retail's relative order")
        worst = sorted(((n - own, o, n) for o, (n, own) in st.by_object.items()
                        if n > own), reverse=True)[:top]
        if worst:
            out.append("    most items out of order inside one object: "
                       + "; ".join(f"{o} {d}/{n}" for d, o, n in worst))
    paired = [i for i in r if i.pair is not None]
    verdicts = Counter(i.verdict for i in paired)
    label = "byte-equal under masking" + (
        " (zero-filled pairs: size-compatible)" if seg == ".bss" else "")
    out.append(f"  CONTENT  {verdicts['equal']:,}/{len(paired):,} paired items "
               f"{label}")
    rest = [(v, n) for v, n in verdicts.most_common() if v != "equal"]
    if rest:
        out.append("    not equal: " + ", ".join(
            f"{_VERDICTS.get(v, v)} {n:,}" for v, n in rest))
    if seg != ".bss":
        refs = Counter(i.refs for i in paired if i.verdict == "equal")
        out.append(f"    referents of the masked fields: agree "
                   f"{refs['agree']:,}, differ {refs['differ']:,}, "
                   f"unresolved {refs['unknown']:,}")
    clash = [i for i in paired if i.refs == "differ"]
    for i in clash[:top]:
        out.append(f"      {_short(i.pair.name, 48)}  {i.note}")
    if len(clash) > top:
        out.append(f"      ... {len(clash) - top:,} more (symbols.tsv, "
                   f"referents = differ)")
    picked = [i for i in paired if i.note.startswith("COMDAT selection")]
    if picked:
        out.append(f"    COMDAT selection: {len(picked)} differing function(s) "
                   f"have a matching copy in an object the linker did not "
                   f"take it from")
        for i in picked[:top]:
            out.append(f"      {_short(i.pair.name, 48)}: {i.note[18:]}")
    differing = [i for i in paired if i.verdict not in ("equal", "")]
    for i in differing[:top]:
        out.append(f"      0x{i.rva:06x} -> 0x{i.pair.rva:06x} "
                   f"{_VERDICTS.get(i.verdict, i.verdict)}"
                   + (f" at +0x{i.first_diff:x}" if i.first_diff >= 0 else "")
                   + f"  {_short(i.pair.name, 52)}  [{i.pair.owner}]")
    if len(differing) > top:
        out.append(f"      ... {len(differing) - top:,} more (symbols.tsv)")
    out.append("  PADDING by how retail linked the owning unit "
               "(paired items; retail B, candidate B):")
    for cls, n, rb, cb in padding_by_class(comp, seg):
        out.append(f"    {cls:<24} {n:>6,} items {rb:>9,} {cb:>9,} {cb - rb:>+9,}")
    if seg in (".rdata", ".data"):
        out += _padding_lines(comp, seg)
    return out


def padding_stats(rows: list[Item], r_next: dict[int, Item]
                  ) -> tuple[int, int, int, int]:
    """(same, wider, narrower, net bytes) over consecutive candidate items
    that are also consecutive in retail: the gap after the first one."""
    same = wider = narrower = net = 0
    for a, b in zip(rows, rows[1:]):
        if a.pair is None or b.pair is None or not a.size \
                or r_next.get(id(a.pair)) is not b.pair:
            continue
        gap_c, gap_r = a.foot - a.size, a.pair.foot - a.size
        same += gap_c == gap_r
        wider += gap_c > gap_r
        narrower += gap_c < gap_r
        net += gap_c - gap_r
    return same, wider, narrower, net


def _padding_lines(comp: Comparison, seg: str) -> list[str]:
    rows = [i for i in comp.cand.segments[seg] if i.kind != "gap"]
    retail = comp.retail.segments[seg]
    same, wider, narrower, net = padding_stats(
        rows, {id(a): b for a, b in zip(retail, retail[1:])})
    total = same + wider + narrower
    if not total:
        return []
    return [f"    {total:,} neighbour pairs adjacent in both images: same gap "
            f"{same:,}, wider in the candidate {wider:,}, narrower "
            f"{narrower:,} (net {net:+,} B)"]


def report_text_extras(comp: Comparison, top: int) -> list[str]:
    out = []
    t = comp.thunks
    out.append(f"  THUNK TABLE  retail {t.retail:,} stubs in {t.reserve[0]:,} B,"
               f" candidate {t.cand:,} stubs in {t.reserve[1]:,} B")
    out.append(f"    paired {t.paired:,} ({t.in_order:,} in retail's relative "
               f"order); retail-only {len(t.retail_only):,}; candidate-only "
               f"{len(t.extra):,}")
    if t.extra:
        known = sum(1 for e in t.extra if e[3])
        out.append(f"    candidate-only stubs: {known:,} jump to a function "
                   f"retail has but reaches without a stub, "
                   f"{len(t.extra) - known:,} to a candidate-only function")
        classes = {row[0]: row[3] for row in comp.units.rows if row[3]}
        by_class: Counter = Counter()
        by_owner: Counter = Counter()
        for _stub, _name, owner, _known in t.extra:
            unit = owner.rsplit(".", 1)[0] if ":" not in owner else ""
            by_class[classes.get(unit, "library member" if ":" in owner
                                 else "no link_order.tsv row")] += 1
            by_owner[owner or "(unknown)"] += 1
        out.append("    by retail link class of the owning unit: " + ", ".join(
            f"{k} {v:,}" for k, v in by_class.most_common()))
        out.append("    by object: " + "; ".join(
            f"{k} {v}" for k, v in by_owner.most_common(top)))
    u = comp.units
    if u.common:
        out.append(f"  OBJECT BANDS  {u.in_order}/{u.common} units in retail's "
                   f"link order (config/retail/link_order.tsv); displaced: "
                   + (", ".join(f"{k} {v}" for k, v in sorted(u.displaced.items()))
                      or "none"))
        only_r = sum(1 for row in u.rows if row[4] == "retail-only")
        only_c = sum(1 for row in u.rows if row[4] == "candidate-only")
        if only_r or only_c:
            out.append(f"    units only in link_order.tsv: {only_r}; objects "
                       f"with no link_order.tsv row: {only_c}")
        total = u.home_same + u.home_other
        if total:
            out.append(f"    COMDAT homes: {u.home_other:,}/{total:,} paired "
                       f"functions were kept from an object other than the "
                       f"unit whose retail band holds them")
            out.append("      most frequent (retail band <- kept from): "
                       + "; ".join(f"{a} <- {b} {n}" for (a, b), n in
                                   u.homes.most_common(max(top // 2, 1))))
    return out


def report(comp: Comparison, top: int = 10) -> list[str]:
    out = []
    if comp.stale:
        out.append(f"STALE CANDIDATE: {len(comp.stale)} base object(s) are "
                   f"newer than the image or gone ("
                   + ", ".join(comp.stale[:6])
                   + (" ..." if len(comp.stale) > 6 else "")
                   + "). Their sections are placed only where the image still "
                   "has their bytes; re-run `gruntz link` for a true reading.")
    lay = comp.layout
    states: Counter = Counter()
    for (_group, state), (n, _b) in lay.census().items():
        states[state] += n
    out.append("candidate layout: object sections placed by "
               + ", ".join(f"{k} {v:,}" for k, v in states.most_common()
                           if k not in ("lost", "unplaced"))
               + f"; {states['lost']:,} duplicate COMDAT sections the linker "
               f"dropped; {states['unplaced']:,} unplaced; "
               f"{len(lay.conflicts)} conflicts")
    out.append("pairs: " + ", ".join(f"{k} {v:,}" for k, v in
                                     comp.how.most_common())
               + (f"; {comp.absorbed:,} retail census rows are interior to "
                  f"a candidate symbol that spans them" if comp.absorbed else ""))
    if comp.folded[0]:
        out.append(f"{comp.folded[0]:,} unnamed retail data rows "
                   f"({comp.folded[1]:,} B) that no relocation points into "
                   f"count as padding after the item before them")
    if comp.room[0]:
        out.append(f"{comp.room[0]:,} retail data rows ({comp.room[1]:,} B) "
                   f"are the room our image has behind the same item")
    conflicts = [i for i in comp.retail.items
                 if i.note.startswith("claim conflict")]
    if conflicts:
        out.append(f"claim conflicts: {len(conflicts)} TU-local retail claims "
                   f"name a symbol the code's references place elsewhere "
                   f"(symbols.tsv, note), e.g.")
        for i in conflicts[:3]:
            out.append(f"  0x{i.rva:06x} {_short(i.name, 50)} [{i.owner}]: "
                       f"{i.note[16:]}")
    twice = Counter(i.keys[0] for i in comp.retail.items
                    if i.keys and not is_local_key(i.keys[0])
                    and i.kind not in SPECIAL)
    twice = {k: n for k, n in twice.items() if n > 1}
    if twice:
        out.append(f"retail names claimed at several addresses: {len(twice)} "
                   f"({sum(twice.values())} rows), e.g. "
                   + ", ".join(f"{_short(k, 40)} x{n}" for k, n in
                               sorted(twice.items(), key=lambda kv: -kv[1])[:3]))
    out.append("")
    if comp.headers is not None:
        out.append("== headers  - what the linker writes in front of .text")
        out += ["  " + line for line in pe_header.report(comp.headers)]
        out.append("")
    for seg in LAID:
        out += report_segment(comp, seg, top)
        if seg == ".text":
            out += report_text_extras(comp, top)
        out.append("")
    for seg, title in ((".idata", "imports"), (".rsrc", "resources"),
                       (".reloc", "base relocations")):
        rs = comp.retail.spans.get(seg, (0, 0))
        cs = comp.cand.spans.get(seg, (0, 0))
        out.append(f"== {seg}  retail {rs[1] - rs[0]:,} B, candidate "
                   f"{cs[1] - cs[0]:,} B ({cs[1] - cs[0] - rs[1] + rs[0]:+,})"
                   f"  - {title}")
        out += ["  " + line for line in
                (comp.tables[seg].lines if seg in comp.tables else ())]
        out.append("")
    out.append("SUMMARY (virtual sizes; shares are of retail's bytes, or of "
               "its table entries)")
    out.append(f"  {'segment':<8} {'retail':>10} {'candidate':>10} {'delta':>9} "
               f"{'raw delta':>10} {'paired':>8} {'in order':>9} {'equal':>8}  of")
    for row in summary(comp):
        out.append(
            f"  {row['segment']:<8} {row['retail']:>10,} {row['cand']:>10,} "
            f"{row['cand'] - row['retail']:>+9,} "
            f"{row['raw_cand'] - row['raw_retail']:>+10,} "
            f"{row['paired']:>7.1f}% {row['ordered']:>8.1f}% "
            f"{row['equal']:>7.1f}%  {row['unit']}")
    if comp.headers is not None:
        found = comp.headers
        out.append(f"  headers  {len(found.rows) - len(found.differing)} of "
                   f"{len(found.rows)} fields equal; Rich block "
                   f"{sum(1 for _i, a, b in found.counts if a == b)} of "
                   f"{len(found.counts)} counts equal")
    out.append("  paired: footprint bytes of retail items that have a "
               "candidate partner; in order: of those on the longest")
    out.append("  increasing subsequence; equal: of those byte-equal under "
               "relocation masking (.bss: size-compatible).")
    return out


def write_tsv(comp: Comparison, directory: Path) -> list[Path]:
    """The detailed rows behind the report."""
    directory.mkdir(parents=True, exist_ok=True)
    made = []

    def emit(name: str, header: list[str], rows) -> None:
        path = directory / name
        path.write_text("\t".join(header) + "\n" + "".join(
            "\t".join(str(f) for f in row) + "\n" for row in rows))
        made.append(path)

    def hexa(v):
        return f"0x{v:06x}" if v != "" else ""

    emit("segments.tsv",
         ["segment", "retail_virtual", "candidate_virtual", "retail_raw",
          "candidate_raw", "paired_pct", "in_order_pct", "equal_pct", "unit"],
         [(r["segment"], r["retail"], r["cand"], r["raw_retail"], r["raw_cand"],
           f"{r['paired']:.2f}", f"{r['ordered']:.2f}", f"{r['equal']:.2f}",
           r["unit"]) for r in summary(comp)])
    emit("accounting.tsv",
         ["segment", "category", "retail_items", "retail_bytes",
          "candidate_items", "candidate_bytes"],
         [(seg,) + row for seg in LAID for row in account(comp, seg)])
    rows = []
    for seg in LAID:
        for i in comp.retail.segments.get(seg, ()):
            c = i.pair
            rows.append((
                seg, "paired" if c is not None else (
                    "retail-only" if i.keys else "retail-unnamed"),
                i.name, i.kind, i.owner, hexa(i.rva), i.size, i.foot, i.fill,
                c.name if c else "", c.owner if c else "",
                hexa(c.rva) if c else "", c.size if c else "",
                c.foot if c else "", c.fill if c else "",
                i.how, int(i.in_order) if c else "", i.verdict,
                f"0x{i.first_diff:x}" if i.first_diff >= 0 else "",
                i.refs, i.note))
        for c in comp.cand.segments.get(seg, ()):
            if c.pair is None:
                rows.append((seg, "candidate-only", "", c.kind, "", "", "", "",
                             "", c.name, c.owner, hexa(c.rva), c.size, c.foot,
                             c.fill, "", "", "", "", "", c.note))
    emit("symbols.tsv",
         ["segment", "status", "retail_name", "kind", "retail_unit",
          "retail_rva", "retail_size", "retail_footprint", "retail_fill",
          "candidate_name", "candidate_object", "candidate_rva",
          "candidate_size", "candidate_footprint", "candidate_fill",
          "paired_by", "in_order", "content", "first_difference", "referents",
          "note"], rows)
    emit("objects.tsv",
         ["segment", "object", "paired_items", "in_order_inside",
          "object_in_order", "candidate_first_rva", "retail_first_rva"],
         [(seg, owner, n, own, int(st.object_in_order[owner]),
           hexa(st.object_position[owner][0]),
           hexa(st.object_position[owner][1]))
          for seg, st in comp.order.items()
          for owner, (n, own) in sorted(
              st.by_object.items(), key=lambda kv: st.object_position[kv[0]][0])])
    emit("units.tsv",
         ["unit", "retail_seq", "candidate_rank", "retail_class", "state"],
         comp.units.rows)
    emit("thunks.tsv",
         ["state", "retail_stub", "candidate_stub", "target", "candidate_object"],
         [(s, hexa(r), hexa(c), n, o) for s, r, c, n, o in comp.thunks.rows])
    emit("imports.tsv",
         ["dll", "import", "retail_iat_offset", "candidate_iat_offset", "state"],
         comp.tables[".idata"].rows)
    emit("resources.tsv",
         ["path", "retail_offset", "candidate_offset", "retail_bytes",
          "candidate_bytes", "state"], comp.tables[".rsrc"].rows)
    emit("relocations.tsv", ["segment", "retail_sites", "candidate_sites",
                             "delta"], comp.tables[".reloc"].rows)
    if comp.headers is not None:
        emit("headers.tsv", ["field", "retail", "candidate", "state"],
             pe_header.tsv_rows(comp.headers))
    emit("layout.tsv", ["output_group", "state", "sections", "bytes"],
         [(group, state, n, b) for (group, state), (n, b) in
          sorted(comp.layout.census().items())])
    return made


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser(
        prog="gruntz verify link-tier --segments", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tsv", type=Path, metavar="DIR",
                    help="also write the detailed rows into DIR")
    ap.add_argument("--top", type=int, default=10,
                    help="rows per list in the report (default 10)")
    ap.add_argument("--exe", type=Path,
                    help="candidate image (default build/exe/GRUNTZ.candidate.EXE;"
                         " its map is the same path with .map)")
    ap.add_argument("--exact", action="store_true",
                    help="the image of `gruntz link --exact`, whose objects "
                         "were told config/exact/link-marks.tsv")
    ap.add_argument("--matched", action="store_true",
                    help="the image of `gruntz link --matched`: the exact one "
                         "with retail's version of every function that does "
                         "not match yet")
    ap.add_argument("--things", nargs="?", const="order,size,other",
                    metavar="CAUSES",
                    help="list what the distance table counts thing by thing; "
                         "CAUSES of unmatched,order,size,other (default: all "
                         "but unmatched)")
    a = ap.parse_args(argv)
    causes = tuple(c for c in (a.things or "").split(",") if c)
    kind = "matched" if a.matched else "exact" if a.exact else "candidate"
    exe = a.exe or BUILD / f"exe/GRUNTZ.{kind}.EXE"
    if not exe.is_file() or not exe.with_suffix(".map").is_file():
        print(f"link-segments: no candidate image and map at {exe} - run "
              f"`gruntz link{'' if kind == 'candidate' else f' --{kind}'}` "
              "first", file=sys.stderr)
        return 0
    comp = load(exe, exact=a.exact, matched=a.matched)
    told = ""
    if a.exact or a.matched:
        from gruntz.exact import apply
        told = apply.told_last()
        told = f"with {told} told" if told else ""
    from gruntz.verify import link_distance
    print("\n".join(report(comp, a.top)))
    print()
    print("\n".join(link_distance.report(comp, told)))
    if causes:
        print()
        print("\n".join(link_distance.listing(comp, causes)))
    if a.tsv:
        made = write_tsv(comp, a.tsv) + [link_distance.write_tsv(comp, a.tsv)]
        print(f"\nwrote {len(made)} tables to {a.tsv}/: "
              + ", ".join(p.name for p in made))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
