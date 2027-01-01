"""gruntz.exact.matched - the exact link as it would be if every function
matched.

    gruntz link --exact && gruntz link --matched

Functions that do not match yet have another length than retail's, so nearly
everything behind them stands elsewhere, and no comparison of the whole image
says whether anything else is wrong. This link answers that. It takes the
objects of the exact link, and in each function that is not retail's yet it
puts retail's bytes, the names its fields refer to, and retail's exception
parts. What still differs from retail then is not in any function.

    build/exact/obj/<unit>.obj + retail's functions --> build/matched/obj
    --> build/exe/GRUNTZ.matched.EXE

Nothing of it goes into a source, a score or another link. The places come
from the comparison of the exact image with retail
(`gruntz.verify.link_segments`): a field of a retail function names whatever
of ours is paired with the thing it points at.
"""

from __future__ import annotations

import shutil
import struct
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

from gruntz.core.paths import BUILD
from gruntz.exact import apply
from gruntz.exact.rebuild import Part, Rebuild, Record
from gruntz.tool import ToolError

OBJECTS = BUILD / "matched" / "obj"
EXE = BUILD / "exe" / "GRUNTZ.matched.EXE"
NAMED = BUILD / "delink" / "named"      # retail's functions as objects
WHOLE, CALL = 6, 20                     # relocations: an address, a distance
CHAIN = "__except_list"                 # fs:[0] as cl writes it
#: mov eax,fs:[0]; mov fs:[0],esp; mov fs:[0],ecx and its like
FS_ZERO = [b"\x64\xa1" + bytes(4), b"\x64\xa3" + bytes(4),
           *(bytes((0x64, op, 5 | reg << 3)) + bytes(4)
             for op in (0x89, 0x8B) for reg in range(8))]


@dataclass
class World:
    comparison: object
    objects: dict[str, Rebuild]
    trouble: list[str] = field(default_factory=list)
    taken: int = 0                      # functions
    lent: int = 0                       # inline functions kept elsewhere


def call_sites(unit: str) -> dict[str, list[int]]:
    """{function: [offset of each relative call's distance]}. The image does
    not say where those stand; the object the delinker made of retail does."""
    from gruntz.delink.coffx import Obj
    path = NAMED / f"{unit}.c.obj"
    if not path.is_file():
        return {}
    obj = Obj(path)
    out = {}
    for section in obj.section_table:
        if section["name"] != ".text":
            continue
        sites = sorted(
            struct.unpack_from("<I", obj.buf, section["reloc_offset"] + 10 * k)[0]
            for k in range(section["reloc_count"])
            if struct.unpack_from("<H", obj.buf, section["reloc_offset"]
                                  + 10 * k + 8)[0] == CALL)
        starts = {value for _idx, value, number in obj.iter_symbols()
                  if number == section["index"]} | {1 << 32}
        for idx, value, number in obj.iter_symbols():
            if number == section["index"]:
                end = min(start for start in starts if start > value)
                out[obj.sym_name(idx)] = [s - value for s in sites
                                          if value <= s < end]
    return out


def decoded_sites(comparison, rva: int, length: int) -> list[int]:
    """Where an exception part's calls and jumps to other code stand."""
    from gruntz.sema.disasm import decode
    out = []
    for insn in decode(rva, length):
        target = insn.branch_target()
        if target is not None and len(insn.raw) >= 5 \
                and not rva <= target < rva + length:
            out.append(insn.end - 4 - rva)
    return out


def name_in(world: World, unit: str, item, offset: int) -> tuple[Record, int] | None:
    """The symbol an object of ours has for a thing of our image, and how far
    from it `offset` lies."""
    rebuilt = world.objects[unit]
    member = item.member
    if member is None:
        return rebuilt.external(item.name), offset
    home = world.objects.get(member.unit) if ":" not in member.label else None
    if home is rebuilt:
        part = rebuilt.parts[item.secnum - 1]
        return rebuilt.at(part, item.offset), offset
    rows = [(row[0], member.obj.sym_name(k)) for k, row in
            enumerate(member.symbols) if row and row[2] == item.secnum
            and row[1] == item.offset and row[3] == 2]
    if not rows:
        return None
    # one address can have several names, and OLDNAMES.LIB gives a routine
    # its old one: what the object calls it already is the right one
    names = [name for _spelled, name in rows]
    if ":" in member.label:
        names += [name[1:] for name in names if name.startswith("__")]
    known = {r.name for r in rebuilt.records if r.part is None}
    everywhere = {r.name for other in world.objects.values()
                  for r in other.records if r.part is None}
    best = next((n for n in names if n in known), None) or next(
        (n for n in names if n in everywhere), names[0])
    return rebuilt.external(best), offset


def retail_part(world: World, unit: str, rva: int, length: int,
                calls: list[int], own: tuple[int, int, Part] | None = None
                ) -> tuple[bytes, list[tuple[int, Record, int]]]:
    """Retail's bytes at an address as an object would hold them: the fields
    with what the symbols leave to add, and the relocations that name them.
    `own` is (start, end, part): what points in there names the part."""
    from gruntz.verify import link_segments as ls
    comp = world.comparison
    retail, base = comp.retail, comp.retail.pe.image_base
    data = bytearray(retail.pe.read(rva, length))
    out = []
    fields = [(site, WHOLE) for site in
              ls.sites_within(retail.sites, rva, rva + length)]
    fields += [(site, CALL) for site in calls if 0 <= site <= length - 4]
    for site, kind in sorted(fields):
        if kind == WHOLE:
            target = struct.unpack_from("<I", data, site)[0] - base
        else:
            target = rva + site + 4 + struct.unpack_from("<i", data, site)[0]
        target = retail.thunks.get(target, target)
        found = None
        if own is not None and own[0] <= target < own[1]:
            found = world.objects[unit].at(own[2], 0), target - own[0]
        else:
            hit = retail.at(target)
            if hit and hit[0].pair is not None:
                found = name_in(world, unit, hit[0].pair, hit[1])
            elif hit is None and target in retail.slots:
                dll, name = retail.slots[target]
                found = _import(world, unit, dll, name)
        if found is None:
            world.trouble.append(f"{unit}: 0x{rva + site:06x} names 0x{target:06x}"
                                 ", which nothing of ours is paired with")
            continue
        record, rest = found
        out.append((site, record, kind))
        struct.pack_into("<i", data, site, rest)
    # the head of the exception chain is an absolute symbol for cl: no field of
    # the image, but one of those LINK reserves the relocation section for
    taken = {site for site, _record, _kind in out}
    for code in FS_ZERO:
        at = data.find(code)
        while at >= 0:
            site = at + len(code) - 4
            if site not in taken:
                out.append((site, world.objects[unit].external(CHAIN), WHOLE))
            at = data.find(code, at + 1)
    return bytes(data), sorted(out, key=lambda row: row[0])


def _import(world: World, unit: str, dll: str, name: str):
    slot = next((s for s, held in world.comparison.cand.slots.items()
                 if held == (dll, name)), None)
    public = next((p.name for p in world.comparison.layout.map.publics
                   if p.rva == slot and p.name.startswith("__imp_")), None) \
        if slot is not None else None
    return (world.objects[unit].external(public), 0) if public else None


def exception_parts(member, secnum: int) -> dict[str, int]:
    """{section name: number} of what belongs to a function's section."""
    return {section["name"]: section["index"]
            for section in member.obj.section_table
            if section["assoc"] == secnum
            and section["name"] in (".text$x", ".xdata$x")}


def take(world: World, item, calls: list[int]) -> None:
    """Retail's version of one function into our object."""
    comp = world.comparison
    ours = item.pair
    member, unit = ours.member, ours.member.unit if ours.member else ""
    if member is None or ":" in member.label or unit not in world.objects:
        world.trouble.append(f"{item.name}: no object of ours has it")
        return
    rebuilt = world.objects[unit]
    part = rebuilt.parts[ours.secnum - 1]
    if ours.offset or any(r.part is part and r.value and r.storage == 2
                          for r in rebuilt.records):
        world.trouble.append(f"{unit}: {item.name} shares its section")
        return
    length = item.foot - item.fill
    data, relocations = retail_part(world, unit, item.rva, length, calls,
                                    (item.rva, item.rva + length, part))
    rebuilt.fill(part, data, relocations)
    parts = exception_parts(member, ours.secnum)
    ehs = {i.secnum: i for i in comp.cand.items
           if i.member is member and i.secnum in parts.values()}
    for name, number in parts.items():
        eh = ehs.get(number)
        if eh is None or eh.pair is None:
            world.trouble.append(f"{unit}: {item.name}: {name} has no partner")
            continue
        start, end = eh.pair.rva, _end(comp, eh.pair)
        own = rebuilt.parts[number - 1]
        data, relocations = retail_part(
            world, unit, start, end - start,
            decoded_sites(comp, start, end - start) if name == ".text$x" else [],
            (start, end, own))
        rebuilt.fill(own, data, relocations)
    world.taken += 1


def _end(comp, item) -> int:
    """Where an exception part of retail ends. The funclets have a length; the
    tables are followed from the function's FuncInfo to the last of them,
    since what stands behind them can be room the linker left."""
    if item.segment == ".text":
        return item.rva + (item.size or item.foot - item.fill)
    pe = comp.retail.pe

    def read(rva: int, count: int) -> tuple[int, ...]:
        return struct.unpack(f"<{count}I", pe.read(rva, 4 * count))
    _magic, states, unwind, tries, blocks, ips, ip_map = read(item.rva, 7)
    ends = [item.rva + 28]
    for address, count, size in ((unwind, states, 8), (blocks, tries, 20),
                                 (ip_map, ips, 8)):
        if address and count:
            ends.append(address - pe.image_base + count * size)
    for k in range(tries):
        _low, _high, _top, catches, handlers = read(
            blocks - pe.image_base + 20 * k, 5)
        ends.append(handlers - pe.image_base + 16 * catches)
    return max(ends)


def keep_elsewhere(world: World) -> None:
    """Inline functions that retail keeps from another object than we do: a
    function there calls them that holds them expanded in ours, or one of ours
    calls them that holds them expanded in retail."""
    comp = world.comparison
    from gruntz.verify.link_distance import unmatched_user
    for item in comp.retail.segments.get(".text", ()):
        ours = item.pair
        if ours is None or item.in_order or ours.member is None \
                or ours.member.unit not in world.objects or ours.offset:
            continue
        user = unmatched_user(comp, item)
        home = world.objects.get(user.pair.member.unit) \
            if user is not None and user.pair.member else None
        if home is None:
            continue
        owner = world.objects[ours.member.unit]
        source = world.comparison_parts[ours.member.unit][ours.secnum - 1]
        unit = user.pair.member.unit
        name = source.symbol
        world.lent += 1
        if any(r.name == name and r.part is not None for r in home.records):
            if source in owner.parts:
                world.trouble.append(f"{ours.member.unit}: still calls {name}")
            continue
        behind = sorted((i.rva, i.pair.secnum) for i in
                        comp.retail.segments[".text"] if i.pair is not None
                        and i.pair.member is user.pair.member
                        and i.kind != "eh" and i.rva > item.rva)
        relocations = [(site, home.external(record.name), kind)
                       for site, record, kind in source.relocations]
        in_front = world.comparison_parts[unit][behind[0][1] - 1] \
            if behind else None
        home.lend(name, source, in_front, relocations)


def put_in_place(world: World) -> None:
    """The constants of one section that stand in another order in retail."""
    comp = world.comparison
    groups: dict[tuple, list] = defaultdict(list)
    for item in comp.cand.segments.get(".rdata", ()):
        if item.member is not None and ":" not in item.member.label \
                and item.member.unit in world.objects:
            groups[item.member.unit, item.secnum].append(item)
    for (unit, number), items in groups.items():
        if all(i.pair is None or i.pair.in_order for i in items) \
                or any(i.pair is None for i in items):
            continue
        start = min(i.pair.rva for i in items) - min(i.offset for i in items)
        new = {i.offset: i.pair.rva - start for i in items}
        if set(new) != set(new.values()):
            world.trouble.append(f"{unit}: .rdata has other things than retail's")
            continue
        rebuilt = world.objects[unit]
        part = world.comparison_parts[unit][number - 1]
        data = bytearray(part.data)
        size = {i.offset: i.size for i in items}
        for old, at in new.items():
            data[at:at + size[old]] = part.data[old:old + size[old]]
        part.data = bytes(data)
        moved = [(r, new[r.value]) for r in rebuilt.records
                 if r.part is part and r is not part.record and r.value in new]
        for record, at in moved:
            record.value = at


def objects(comparison, source: Path = apply.COPIES, out: Path = OBJECTS
            ) -> World:
    """Write the objects of the matched link."""
    from gruntz.verify import link_distance
    world = World(comparison, {p.stem: Rebuild(p.read_bytes())
                               for p in sorted(source.glob("*.obj"))})
    #: the parts by the numbers the comparison knows them by
    world.comparison_parts = {unit: list(rebuilt.parts)
                              for unit, rebuilt in world.objects.items()}
    sites: dict[str, dict] = {}
    for item in comparison.retail.segments.get(".text", ()):
        if not link_distance._differs(item):
            continue
        unit = item.pair.member.unit if item.pair.member else ""
        if unit not in sites:
            sites[unit] = call_sites(unit)
        calls = sites[unit].get(item.pair.name, sites[unit].get(item.name))
        if calls is None:
            world.trouble.append(f"{unit}: the delinked object has no "
                                 f"{item.pair.name}")
            continue
        take(world, item, calls)
    count: dict[str, int] = defaultdict(int)
    for rebuilt in world.objects.values():
        for record in rebuilt.records:
            count[record.name] += record.part is not None \
                and record.storage == 2 and record.part.name == ".text"
    shared = {name for name, number in count.items() if number > 1}
    for rebuilt in world.objects.values():
        rebuilt.prune(shared)
    put_in_place(world)
    keep_elsewhere(world)
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    for unit, rebuilt in world.objects.items():
        rebuilt.settle()
        (out / f"{unit}.obj").write_bytes(rebuilt.data())
    return world


def prepare() -> World:
    """The objects from the present exact link."""
    from gruntz.verify import link_segments
    exe = apply.EXE
    if not exe.is_file() or not exe.with_suffix(".map").is_file():
        raise ToolError("no exact image: run `gruntz link --exact` first")
    comparison = link_segments.load(exe, exact=True)
    if comparison.stale:
        raise ToolError(f"{len(comparison.stale)} object(s) are newer than the "
                        "exact image: run `gruntz link --exact` first")
    return objects(comparison)
