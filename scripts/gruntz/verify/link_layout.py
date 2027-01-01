"""gruntz.verify.link_layout - where every object section landed in a linked image.

The candidate `.map` lists public symbols only. A TU-local function, a `$E`
initializer, an EH funclet group or a static datum has no row, and every
function is its own COMDAT, so a public neighbour does not place it either.
This module recovers the placement from evidence the link left behind:

  ANCHOR       a public the map attributes to an object places the section
               that defines it (`map rva - symbol value`).
  REFERENCE    a COFF relocation in a placed section names its target symbol;
               the linked field at that site holds the target's final address
               (through an incremental-link thunk when the target is code), so
               the target's section is placed too. Iterated to a fixed point.
  POINTER      a pointer table (`.CRT$X*`) is placed at the one run of slots
               in its output group whose targets its own sections fit. Units
               that copy the same header statics fit each other's slots, so a
               table with several fits waits until the others took theirs.
  SEARCH       a section between two placed sections of the same object and
               output group, when exactly one aligned position there
               reproduces its bytes and everything it references.

Every placement is VERIFIED: the object's section bytes must equal the
image's outside the relocation fields (zero-filled storage has no bytes and
rests on the reference that reached it). A COMDAT the map gives to another
object is LOST, not missing. A section placed by nothing stays unplaced and
is reported, never guessed.

Read-only: the candidate EXE, its map, the base objects and the toolchain
archives named by the map's `Lib:Object` column.
"""

from __future__ import annotations

import bisect
import re
import struct
from dataclasses import dataclass, field
from pathlib import Path

from gruntz.delink.coffx import Obj

REL_DIR32 = 0x06
REL_REL32 = 0x14
SCL_EXTERNAL, SCL_STATIC, SCL_LABEL = 2, 3, 6
COMDAT_ASSOCIATIVE = 5
SCN_CODE = 0x00000020
SCN_UNINITIALIZED = 0x00000080
SCN_LNK_REMOVE = 0x00000800
SCN_LNK_INFO = 0x00000200
SCN_DISCARDABLE = 0x02000000

_GROUP = re.compile(r"^ (\d{4}):([0-9a-f]{8}) ([0-9a-f]{8})H (\S+)\s+(\S+)")
_PUBLIC = re.compile(r"^ (\d{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})(.*)$")


@dataclass(frozen=True)
class MapGroup:
    seg: int
    off: int
    size: int
    name: str


@dataclass(frozen=True)
class MapSym:
    seg: int
    off: int
    name: str
    rva: int
    function: bool
    inline: bool
    lib: str            # '' for a command-line object
    obj: str            # member / object file name, as the map prints it

    @property
    def owner(self) -> str:
        return f"{self.lib}:{self.obj}" if self.lib else self.obj


@dataclass
class MapFile:
    base: int = 0x400000
    groups: list[MapGroup] = field(default_factory=list)
    publics: list[MapSym] = field(default_factory=list)
    entry: tuple[int, int] | None = None


def parse_map(text: str, spelled=str) -> MapFile:
    """The link 5.10 map: preferred base, the group table and Publics by Value.
    `spelled` turns a symbol table name into the one it is known by (the exact
    link's stand-ins)."""
    out = MapFile()
    in_publics = False
    for raw in text.splitlines():
        line = raw.rstrip("\r")
        if "Preferred load address is" in line:
            out.base = int(line.split()[-1], 16)
            continue
        if "Publics by Value" in line:
            in_publics = True
            continue
        if "entry point at" in line:
            seg, off = line.split()[-1].split(":")
            out.entry = (int(seg, 16), int(off, 16))
            continue
        if not in_publics:
            m = _GROUP.match(line)
            if m:
                out.groups.append(MapGroup(int(m[1], 16), int(m[2], 16),
                                           int(m[3], 16), m[4]))
            continue
        m = _PUBLIC.match(line)
        if not m:
            continue
        tail = m[5]
        flags, owner = tail[:5], tail[5:].strip()
        lib, _, obj = owner.rpartition(":") if not owner.startswith("<") \
            else ("", "", owner)
        out.publics.append(MapSym(int(m[1], 16), int(m[2], 16), spelled(m[3]),
                                  int(m[4], 16) - out.base,
                                  "f" in flags, "i" in flags, lib, obj))
    return out


def archive_members(blob: bytes) -> list[tuple[str, bytes]]:
    """[(member basename lowercased, bytes)] of a COFF archive's object members."""
    if blob[:8] != b"!<arch>\n":
        return []
    out, longnames, p = [], b"", 8
    while p + 60 <= len(blob):
        head = blob[p:p + 60]
        name = head[:16].decode("latin-1").rstrip()
        try:
            size = int(head[48:58])
        except ValueError:
            break
        body = blob[p + 60:p + 60 + size]
        p += 60 + size + (size & 1)
        if name in ("/", ""):
            continue
        if name == "//":
            longnames = body
            continue
        if name.startswith("/") and name[1:].isdigit():
            start = int(name[1:])
            end = longnames.find(b"\0", start)
            name = longnames[start:end if end >= 0 else None].decode("latin-1")
        name = name.rstrip("/")
        out.append((re.split(r"[\\/]", name)[-1].lower(), body))
    return out


class Member:
    """One contributing object: a COFF plus where its sections landed."""

    def __init__(self, label: str, obj: Obj, spelled=str):
        self.label = label
        self.obj = obj
        self.spelled = spelled                  # symbol table name -> ours
        self.placed: dict[int, int] = {}        # secnum -> rva
        self.how: dict[int, str] = {}           # secnum -> anchor|reference|...
        self.rejected: dict[int, str] = {}      # secnum -> why a placement failed
        self._symbols = None
        self._functions: set[tuple[str, int]] | None = None
        self._relocs: dict[int, list[tuple[int, int, int]]] = {}

    @property
    def unit(self) -> str:
        return self.label.rsplit(":", 1)[-1].rsplit(".", 1)[0].lower()

    @property
    def symbols(self) -> list[tuple[str, int, int, int] | None]:
        """Index-addressed (name, value, secnum, storage class); None on aux."""
        if self._symbols is None:
            o = self.obj
            table: list = [None] * o.nsym
            for idx, value, secnum in o.iter_symbols():
                scl = o.buf[o.symptr + idx * 18 + 16]
                table[idx] = (self.spelled(o.sym_name(idx)), value, secnum, scl)
            self._symbols = table
        return self._symbols

    def is_function(self, name: str, secnum: int) -> bool:
        """Does the symbol table type this symbol as a function?"""
        if self._functions is None:
            o = self.obj
            self._functions = {
                (self.spelled(o.sym_name(idx)), secnum_)
                for idx, _value, secnum_ in o.iter_symbols()
                if struct.unpack_from("<H", o.buf, o.symptr + idx * 18 + 14)[0]
                == 0x20}
        return (name, secnum) in self._functions

    def relocs(self, secnum: int) -> list[tuple[int, int, int]]:
        """[(site, symbol index, type)] in site order."""
        got = self._relocs.get(secnum)
        if got is None:
            o = self.obj
            sec = o.section_table[secnum - 1]
            ptr, count, first = sec["reloc_offset"], sec["reloc_count"], 0
            got = []
            if ptr:
                if sec["characteristics"] & 0x01000000 and count == 0xFFFF:
                    count = struct.unpack_from("<I", o.buf, ptr)[0]
                    first = 1
                for i in range(first, count):
                    got.append(struct.unpack_from("<IIH", o.buf, ptr + i * 10))
                got.sort()
            self._relocs[secnum] = got
        return got

    def section(self, secnum: int) -> dict:
        return self.obj.section_table[secnum - 1]

    def loaded(self, secnum: int) -> bool:
        """Does this section contribute bytes or address space to an image?"""
        sec = self.section(secnum)
        ch = sec["characteristics"]
        if ch & (SCN_LNK_REMOVE | SCN_LNK_INFO | SCN_DISCARDABLE):
            return False
        return bool(sec["size"])

    def defined(self, secnum: int) -> list[tuple[int, str, int]]:
        """[(value, name, storage class)] of every symbol in a section, the
        section symbol itself excluded, in address order."""
        own = self.section(secnum)["name"]
        rows = [(value, name, scl) for row in self.symbols if row
                for name, value, sn, scl in [row]
                if sn == secnum and scl in (SCL_EXTERNAL, SCL_STATIC, SCL_LABEL)
                and not (scl == SCL_STATIC and name == own)]
        rows.sort()
        return rows


def section_mask(member: Member, secnum: int) -> list[tuple[int, int]]:
    """The byte ranges the linker rewrites in one section: [(offset, 4)]."""
    return [(site, 4) for site, _idx, typ in member.relocs(secnum)
            if typ in (REL_DIR32, REL_REL32)]


def masked_equal(a: bytes, b: bytes, holes) -> bool:
    """a == b outside `holes` ([(offset, length)])."""
    if len(a) != len(b):
        return False
    if a == b:
        return True
    ma, mb = bytearray(a), bytearray(b)
    for off, n in holes:
        ma[off:off + n] = bytes(len(ma[off:off + n]))
        mb[off:off + n] = bytes(len(mb[off:off + n]))
    return ma == mb


class Layout:
    """Place the sections of every member in one linked image."""

    def __init__(self, pe, mapfile: MapFile, members: dict[str, list[Member]]):
        self.pe = pe
        self.map = mapfile
        self.members = members                 # owner label -> candidates
        self.base = pe.image_base
        self.thunks = thunk_table(pe)
        self.public = {p.name: p for p in mapfile.publics}
        self.chosen: dict[str, Member] = {}
        self.conflicts: list[str] = []
        self._anchored: list[tuple[int, str]] = []

    # -- reading the image --------------------------------------------------
    def _u32(self, rva: int) -> int | None:
        raw = self.pe.read(rva, 4)
        return struct.unpack("<I", raw)[0] if raw is not None else None

    def through_thunk(self, rva: int) -> int:
        return self.thunks.get(rva, rva)

    def group_span(self, name: str) -> tuple[int, int] | None:
        group = next((g for g in self.map.groups if g.name == name), None)
        if group is None or not 1 <= group.seg <= len(self.pe.sections):
            return None
        lo = self.pe.sections[group.seg - 1]["va"] + group.off
        return lo, lo + group.size

    def _target(self, member: Member, secnum: int, base: int,
                site: int, typ: int) -> int | None:
        """The final address of the symbol a linked relocation field names:
        the field's target less the object's own addend."""
        raw = self._u32(base + site)
        if raw is None:
            return None
        payload = member.obj.section_payload(secnum)
        addend = struct.unpack_from("<i", payload, site)[0] \
            if len(payload) >= site + 4 else 0
        if typ == REL_DIR32:
            target = (raw - self.base) & 0xFFFFFFFF
        elif typ == REL_REL32:
            target = (base + site + 4 + raw) & 0xFFFFFFFF
        else:
            return None
        if not addend:
            return self.through_thunk(target)
        return (target - addend) & 0xFFFFFFFF

    def verify(self, member: Member, secnum: int, base: int) -> bool:
        sec = member.section(secnum)
        payload = member.obj.section_payload(secnum)
        if sec["characteristics"] & SCN_UNINITIALIZED or not payload:
            return self.pe.read(base, sec["size"]) is not None
        image = self.pe.read(base, len(payload))
        return image is not None and masked_equal(
            payload, image, section_mask(member, secnum))

    # -- which sections reached the image at all ------------------------------
    def lost(self, member: Member, secnum: int) -> bool:
        """A COMDAT this object offered and the linker took from another
        object (or an associative section following such a leader)."""
        seen = set()
        while secnum not in seen:
            seen.add(secnum)
            sec = member.section(secnum)
            if sec["comdat"] == COMDAT_ASSOCIATIVE and sec["assoc"]:
                secnum = sec["assoc"]
                continue
            if not sec["comdat"] or secnum in member.placed:
                return False
            owners = {self.public[name].owner
                      for _v, name, scl in member.defined(secnum)
                      if scl == SCL_EXTERNAL and name in self.public}
            return bool(owners) and member.label not in owners
        return False

    # -- placement ----------------------------------------------------------
    def _place(self, member: Member, secnum: int, base: int, how: str) -> bool:
        if secnum in member.placed:
            if member.placed[secnum] != base:
                self.conflicts.append(
                    f"{member.label} section {secnum} placed at "
                    f"0x{member.placed[secnum]:06x} and 0x{base:06x} ({how})")
            return False
        if not member.loaded(secnum):
            return False
        if not self.verify(member, secnum, base):
            member.rejected.setdefault(secnum, how)
            return False
        member.placed[secnum] = base
        member.how[secnum] = how
        member.rejected.pop(secnum, None)
        return True

    def _closure(self, member: Member, seeds: dict[int, int]) -> dict | None:
        """Every placement `seeds` implies, or None when the image contradicts
        one: section bytes, an already placed target, or a public's map rva."""
        trial = dict(seeds)
        work = list(seeds)
        while work:
            secnum = work.pop()
            base = trial[secnum]
            if not member.loaded(secnum) or not self.verify(member, secnum, base):
                return None
            for site, idx, typ in member.relocs(secnum):
                sym = member.symbols[idx] if idx < len(member.symbols) else None
                if not sym or typ not in (REL_DIR32, REL_REL32):
                    continue
                name, value, target_sec, scl = sym
                final = self._target(member, secnum, base, site, typ)
                if final is None:
                    return None
                if scl == SCL_EXTERNAL:
                    known = self.public.get(name)
                    if known is not None and known.seg and final != known.rva:
                        return None
                    continue
                if target_sec < 1 or scl not in (SCL_STATIC, SCL_LABEL):
                    continue
                want = final - value
                have = member.placed.get(target_sec, trial.get(target_sec))
                if have is None:
                    trial[target_sec] = want
                    work.append(target_sec)
                elif have != want:
                    return None
        return trial

    def _adopt(self, member: Member, trial: dict[int, int], how: str,
               seeds=()) -> bool:
        grew = False
        for secnum, base in trial.items():
            if secnum not in member.placed:
                grew |= self._place(member, secnum, base,
                                    how if secnum in seeds else "reference")
        return grew

    def _follow(self, member: Member, start: list[int]) -> None:
        work = list(start)
        while work:
            secnum = work.pop()
            base = member.placed[secnum]
            for site, idx, typ in member.relocs(secnum):
                sym = member.symbols[idx] if idx < len(member.symbols) else None
                if not sym:
                    continue
                _name, value, target_sec, scl = sym
                if target_sec < 1 or target_sec in member.placed \
                        or scl not in (SCL_STATIC, SCL_LABEL):
                    continue
                final = self._target(member, secnum, base, site, typ)
                if final is None:
                    continue
                if self._place(member, target_sec, final - value, "reference"):
                    work.append(target_sec)

    def _anchor(self, label: str, publics: list[MapSym]) -> Member | None:
        """Pick the member behind an owner label and place its public sections."""
        best, best_hits = None, -1
        for cand in self.members.get(label, ()):
            names = {row[0] for row in cand.symbols
                     if row and row[3] == SCL_EXTERNAL and row[2] > 0}
            hits = sum(1 for p in publics if p.name in names)
            if hits > best_hits:
                best, best_hits = cand, hits
        if best is None:
            return None
        where = {row[0]: (row[2], row[1]) for row in best.symbols
                 if row and row[3] == SCL_EXTERNAL and row[2] > 0}
        started = []
        for p in publics:
            hit = where.get(p.name)
            if hit and self._place(best, hit[0], p.rva - hit[1], "anchor"):
                started.append(hit[0])
        self._follow(best, started)
        return best

    def _beside(self, rva: int) -> tuple[str, ...]:
        """The owners of the anchored sections just below and just above an
        address: contributions of one object are contiguous per output group,
        so an unplaced section of it lies beside one of its placed ones."""
        i = bisect.bisect_right(self._anchored, (rva, "\x7f"))
        return tuple(self._anchored[j][1] for j in (i - 1, i)
                     if 0 <= j < len(self._anchored))

    def _pointer_candidates(self, member: Member, secnum: int) -> list[int]:
        """Every base in the section's output group where a pointer table
        (`.CRT$X*`) and all it references fit the image."""
        sec = member.section(secnum)
        relocs = [r for r in member.relocs(secnum) if r[2] == REL_DIR32]
        span = self.group_span(sec["name"])
        if not relocs or span is None:
            return []
        site, idx, _typ = relocs[0]
        first = member.symbols[idx] if idx < len(member.symbols) else None
        if not first or first[2] < 1:
            return []
        out = []
        for slot in range(span[0] + site, span[1] - 3, 4):
            raw = self._u32(slot)
            if not raw:
                continue
            target = self.through_thunk(raw - self.base)
            have = member.placed.get(first[2])
            if have is not None and have + first[1] != target:
                continue
            if have is None and member.label not in self._beside(target):
                continue
            if self._closure(member, {secnum: slot - site}) is not None:
                out.append(slot - site)
        return out

    def _pointer_tables(self) -> None:
        """Place the pointer tables. Identical initializer sets in adjacent
        objects fit each other's slots, so a table with several fits waits
        until the others have taken theirs: one slot belongs to one object."""
        pending = {}
        taken: list[tuple[int, int]] = []
        for member in self.chosen.values():
            for sec in member.obj.section_table:
                secnum = sec["index"]
                if not sec["name"].startswith(".CRT$") \
                        or not member.loaded(secnum):
                    continue
                if secnum in member.placed:
                    taken.append((member.placed[secnum], sec["size"]))
                else:
                    pending[member.label, secnum] = (
                        member, self._pointer_candidates(member, secnum))
        progress = True
        while progress and pending:
            progress = False
            for key in list(pending):
                member, bases = pending[key]
                secnum = key[1]
                size = member.section(secnum)["size"]
                fits = []
                for base in bases:
                    if any(base < lo + n and lo < base + size for lo, n in taken):
                        continue
                    trial = self._closure(member, {secnum: base})
                    if trial is not None:
                        fits.append((base, trial))
                pending[key] = (member, [base for base, _ in fits])
                if len(fits) == 1:
                    self._adopt(member, fits[0][1], "pointer", {secnum})
                if len(fits) <= 1:
                    if secnum in member.placed:
                        taken.append((member.placed[secnum], size))
                    del pending[key]
                    progress = True

    def _search(self, member: Member) -> bool:
        """Place a section between two placed neighbours of its own object and
        output group when exactly one aligned position there reproduces it."""
        table = member.obj.section_table
        by_group: dict[str, list[int]] = {}
        for sec in table:
            if member.loaded(sec["index"]):
                by_group.setdefault(sec["name"], []).append(sec["index"])
        grew = False
        for secnums in by_group.values():
            placed_at = [i for i, s in enumerate(secnums) if s in member.placed]
            for i, secnum in enumerate(secnums):
                if secnum in member.placed or self.lost(member, secnum):
                    continue
                sec = table[secnum - 1]
                payload = member.obj.section_payload(secnum)
                fixed = len(payload) - 4 * len(section_mask(member, secnum))
                if fixed < 8:
                    continue
                below = max((j for j in placed_at if j < i), default=None)
                above = min((j for j in placed_at if j > i), default=None)
                if below is None or above is None:
                    continue
                prev = table[secnums[below] - 1]
                lo = member.placed[secnums[below]] + prev["size"]
                hi = member.placed[secnums[above]] - sec["size"]
                align = sec["alignment"]
                found = []
                for base in range(-(-lo // align) * align, hi + 1, align):
                    trial = self._closure(member, {secnum: base})
                    if trial is not None:
                        found.append(trial)
                        if len(found) > 1:
                            break
                if len(found) == 1 and self._adopt(member, found[0], "search",
                                                   {secnum}):
                    grew = True
                    placed_at = [j for j, s in enumerate(secnums)
                                 if s in member.placed]
        return grew

    def run(self) -> "Layout":
        by_owner: dict[str, list[MapSym]] = {}
        for p in self.map.publics:
            by_owner.setdefault(p.owner, []).append(p)
        for label, publics in by_owner.items():
            member = self._anchor(label, publics)
            if member is not None:
                self.chosen[label] = member
        self._anchored = sorted((rva, member.label)
                                for member in self.chosen.values()
                                for rva in member.placed.values())
        self._pointer_tables()
        for member in self.chosen.values():
            while self._search(member):
                pass
        return self

    def census(self) -> dict[tuple[str, str], list[int]]:
        """{(output group, state): [sections, bytes]} over every member, state
        one of the placement methods, `lost` or `unplaced`."""
        out: dict[tuple[str, str], list[int]] = {}
        for member in self.chosen.values():
            for sec in member.obj.section_table:
                secnum = sec["index"]
                if not member.loaded(secnum):
                    continue
                state = member.how.get(secnum) or (
                    "lost" if self.lost(member, secnum) else "unplaced")
                row = out.setdefault((sec["name"], state), [0, 0])
                row[0] += 1
                row[1] += sec["size"]
        return out


def _text_blob(pe) -> tuple[int, bytes]:
    text = pe.section(".text")
    return text["va"], pe.data[text["rptr"]:text["rptr"]
                               + min(text["rsize"], text["vsize"])]


def thunk_span(blob: bytes) -> tuple[int, int, int]:
    """(first stub, end of stubs, end of reserve) as offsets into `.text`.

    The incremental-link jump table is a short 0xCC lead-in, a run of
    `E9 rel32` stubs, then a 0xCC reserve up to the first contribution."""
    first = 0
    while first < len(blob) and blob[first] == 0xCC:
        first += 1
    end = first
    while end + 5 <= len(blob) and blob[end] == 0xE9:
        end += 5
    reserve = end
    while reserve < len(blob) and blob[reserve] == 0xCC:
        reserve += 1
    return first, end, reserve


def thunk_table(pe) -> dict[int, int]:
    """{thunk rva: destination rva} of the incremental-link jump table."""
    lo, blob = _text_blob(pe)
    first, end, _reserve = thunk_span(blob)
    return {lo + p: lo + p + 5 + struct.unpack_from("<i", blob, p + 1)[0]
            for p in range(first, end, 5)}


def thunk_reserve(pe) -> tuple[int, int]:
    """[lo, hi) of the whole table: lead-in, stubs and the 0xCC fill."""
    lo, blob = _text_blob(pe)
    return lo, lo + thunk_span(blob)[2]


def load_members(mapfile: MapFile, base_dir: Path, lib_dirs: list[Path],
                 spelled=str) -> dict[str, list[Member]]:
    """{owner label: [Member]} for every object the map names and a COFF can
    be found for. Import-library members are not COFF objects and are absent."""
    out: dict[str, list[Member]] = {}
    archives: dict[str, list[tuple[str, bytes]]] = {}
    lib_files: dict[str, Path] = {}
    for d in lib_dirs:
        if d.is_dir():
            for p in d.iterdir():
                if p.suffix.lower() == ".lib":
                    lib_files.setdefault(p.stem.lower(), p)
    for label in {p.owner for p in mapfile.publics}:
        if label.startswith("<"):
            continue
        lib, _, name = label.rpartition(":")
        try:
            if not lib:
                path = base_dir / name
                if path.is_file():
                    out[label] = [Member(label, Obj(path), spelled)]
                continue
            key = lib.lower()
            if key not in archives:
                path = lib_files.get(key)
                archives[key] = archive_members(path.read_bytes()) if path else []
            for member_name, body in archives[key]:
                if member_name == name.lower():
                    try:
                        out.setdefault(label, []).append(Member(label, Obj(body)))
                    except (ValueError, struct.error, IndexError):
                        continue
        except (ValueError, OSError, struct.error):
            continue
    return out
