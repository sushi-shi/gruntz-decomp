"""Synthetic controls for the linked-image layout and segment comparison.

Every input is built here: a map text, an archive, two COFF objects, and two
small images. No test reads the retail image or a build output.
"""

from __future__ import annotations

import struct
import unittest

from gruntz.delink.coffx import Obj
from gruntz.verify import link_layout as ll
from gruntz.verify import link_segments as ls

BASE = 0x400000
CODE = 0x60501020           # code, execute, read, align 16, COMDAT
DATA = 0xC0300040           # initialized data, read, write, align 4


class FakePe:
    """The slice of core.pe.Pe the comparison reads."""

    def __init__(self, sections, image_base=BASE):
        self.image_base = image_base
        self.path = "synthetic"
        self.sections, self.data = [], b""
        for name, va, raw, vsize in sections:
            self.sections.append({"name": name, "va": va, "vsize": vsize,
                                  "rsize": len(raw), "rptr": len(self.data)})
            self.data += raw

    def section(self, name):
        for sec in self.sections:
            if sec["name"] == name:
                return sec
        raise KeyError(name)

    def read(self, rva, size):
        for sec in self.sections:
            if sec["va"] <= rva and rva + size <= sec["va"] + max(
                    sec["vsize"], sec["rsize"]):
                off = rva - sec["va"]
                raw = self.data[sec["rptr"]:sec["rptr"] + sec["rsize"]]
                return (raw[off:off + size] + bytes(size))[:size]
        return None


def coff(sections, symbols):
    """A minimal i386 COFF. `sections` is [(name, bytes, characteristics,
    [(site, symbol name, type)])]; `symbols` is [(name, value, secnum,
    storage class, COMDAT selection or None, associate)] - a selection makes
    the row a section-definition symbol with its aux record."""
    index, raw_index = {}, 0
    for name, _value, _sec, _scl, selection, _assoc in symbols:
        index.setdefault(name, raw_index)
        raw_index += 2 if selection is not None else 1
    head = 20 + 40 * len(sections)
    blobs, headers, cursor = [], [], head
    for name, data, chars, relocs in sections:
        rel = b"".join(struct.pack("<IIH", site, index[target], typ)
                       for site, target, typ in relocs)
        headers.append(struct.pack(
            "<8sIIIIIIHHI", name.encode(), 0, 0, len(data), cursor,
            cursor + len(data) if relocs else 0, 0, len(relocs), 0, chars))
        blobs.append(data + rel)
        cursor += len(data) + len(rel)
    table, strings = b"", b""
    for name, value, secnum, scl, selection, assoc in symbols:
        if len(name) <= 8:
            field = name.encode().ljust(8, b"\0")
        else:
            field = struct.pack("<II", 0, 4 + len(strings))
            strings += name.encode() + b"\0"
        kind = 0x20 if name.startswith(("_fn", "_$E")) else 0
        table += field + struct.pack("<IhHBB", value, secnum, kind, scl,
                                     1 if selection is not None else 0)
        if selection is not None:
            size = len(sections[secnum - 1][1])
            table += struct.pack("<IHHIHB3x", size, 0, 0, 0, assoc, selection)
    header = struct.pack("<HHIIIHH", 0x14C, len(sections), 0, cursor,
                         raw_index, 0, 0)
    return (header + b"".join(headers) + b"".join(blobs) + table
            + struct.pack("<I", 4 + len(strings)) + strings)


def call_and_load(here, callee, datum):
    """`call callee ; mov eax, [datum] ; ret` padded to 16 bytes."""
    return (b"\xE8" + struct.pack("<i", callee - (here + 5))
            + b"\xA1" + struct.pack("<I", BASE + datum) + b"\xC3" + b"\x90" * 5)


def store(datum):
    """`mov dword ptr [datum], 1 ; ret` padded to 16 bytes."""
    return (b"\xC7\x05" + struct.pack("<I", BASE + datum)
            + struct.pack("<I", 1) + b"\xC3" + b"\x90" * 5)


RETURN_42 = b"\xB8\x2A\x00\x00\x00\xC3" + b"\x90" * 10


def jump(here, target):
    return b"\xE9" + struct.pack("<i", target - (here + 5))


def candidate_image():
    """`.text`: lead-in, two thunks, fnA @0x1040, fnS @0x1060, $E1 @0x1070.
    `.data`: one startup slot, D @0x3008, E @0x300c."""
    text = bytearray(b"\xCC" * 0x80)
    text[5:10] = jump(0x1005, 0x1040)
    text[10:15] = jump(0x100A, 0x1070)
    text[0x40:0x50] = call_and_load(0x1040, 0x1060, 0x3008)
    text[0x60:0x70] = RETURN_42
    text[0x70:0x80] = store(0x3008)
    data = (struct.pack("<II", BASE + 0x100A, 0)
            + bytes.fromhex("11223344") + bytes.fromhex("55667788"))
    return FakePe([(".text", 0x1000, bytes(text), 0x80),
                   (".rdata", 0x2000, b"", 0),
                   (".data", 0x3000, data, 0x20)])


def object_a():
    return coff(
        [(".text", call_and_load(0, 5, 0)[:1] + bytes(4) + b"\xA1" + bytes(4)
          + b"\xC3" + b"\x90" * 5, CODE, [(1, "_fnS", 0x14), (6, "_D", 6)]),
         (".text", RETURN_42, CODE, []),
         (".text", b"\xC7\x05" + bytes(4) + struct.pack("<I", 1) + b"\xC3"
          + b"\x90" * 5, CODE, [(2, "_D", 6)]),
         (".data", bytes.fromhex("11223344"), DATA, []),
         (".CRT$XCU", bytes(4), DATA, [(0, "_$E1", 6)])],
        [(".text", 0, 1, 3, 2, 0), ("_fnA", 0, 1, 2, None, 0),
         (".text", 0, 2, 3, 1, 0), ("_fnS", 0, 2, 3, None, 0),
         (".text", 0, 3, 3, 1, 0), ("_$E1", 0, 3, 3, None, 0),
         ("_D", 0, 4, 2, None, 0)])


def object_b():
    return coff(
        [(".text", call_and_load(0, 5, 0), CODE, []),
         (".data", bytes.fromhex("55667788"), DATA, [])],
        [(".text", 0, 1, 3, 2, 0), ("_fnA", 0, 1, 2, None, 0),
         ("_E", 0, 2, 2, None, 0)])


MAP = """ GRUNTZ.candidate

 Timestamp is 6b367491 (Thu Dec 31 15:28:17 2026)

 Preferred load address is 00400000

 Start         Length     Name                   Class
 0001:00000000 00000080H .text                   CODE
 0003:00000000 00000008H .CRT$XCU                DATA
 0003:00000008 00000008H .data                   DATA
 0003:00000010 00000010H .bss                    DATA

  Address         Publics by Value              Rva+Base     Lib:Object

 0001:00000040       _fnA                       00401040 f   a.obj\r
 0001:00000050       ?Inline@@YAXXZ             00401050 f i libx:member.obj
 0003:00000008       _D                         00403008     a.obj
 0003:0000000c       _E                         0040300c     b.obj
 0003:00000010       _common                    00403010     <common>

 entry point at        0001:00000040
"""


def laid_out():
    pe = candidate_image()
    mapfile = ll.parse_map(MAP)
    members = {"a.obj": [ll.Member("a.obj", Obj(object_a()))],
               "b.obj": [ll.Member("b.obj", Obj(object_b()))]}
    return ll.Layout(pe, mapfile, members).run()


class MapAndArchive(unittest.TestCase):
    def test_map_groups_publics_and_owners(self):
        m = ll.parse_map(MAP)
        self.assertEqual(m.base, BASE)
        self.assertEqual(m.entry, (1, 0x40))
        self.assertEqual([(g.seg, g.off, g.size, g.name) for g in m.groups][1],
                         (3, 0, 8, ".CRT$XCU"))
        by_name = {p.name: p for p in m.publics}
        self.assertEqual(by_name["_fnA"].rva, 0x1040)
        self.assertTrue(by_name["_fnA"].function)
        self.assertFalse(by_name["_fnA"].inline)
        self.assertEqual(by_name["_fnA"].owner, "a.obj")
        inline = by_name["?Inline@@YAXXZ"]
        self.assertTrue(inline.inline)
        self.assertEqual((inline.lib, inline.obj, inline.owner),
                         ("libx", "member.obj", "libx:member.obj"))
        self.assertFalse(by_name["_D"].function)
        self.assertEqual(by_name["_common"].owner, "<common>")

    def test_archive_members_short_and_long_names(self):
        def member(name, body):
            head = (name.ljust(16) + "0".ljust(12) + "".ljust(6) + "".ljust(6)
                    + "0".ljust(8) + str(len(body)).ljust(10) + "`\n")
            return head.encode() + body + (b"\n" if len(body) & 1 else b"")
        longnames = b"build\\intel\\a_long_member_name.obj\0"
        blob = (b"!<arch>\n" + member("/", b"symbols") + member("//", longnames)
                + member("/0", b"LONG") + member("crt0.obj/", b"ODD"))
        self.assertEqual(ll.archive_members(blob),
                         [("a_long_member_name.obj", b"LONG"),
                          ("crt0.obj", b"ODD")])
        self.assertEqual(ll.archive_members(b"not an archive"), [])

    def test_thunk_table_and_reserve(self):
        pe = candidate_image()
        self.assertEqual(ll.thunk_table(pe), {0x1005: 0x1040, 0x100A: 0x1070})
        self.assertEqual(ll.thunk_reserve(pe), (0x1000, 0x1040))
        self.assertEqual(ll.thunk_span(b"\x90\x90"), (0, 0, 0))


class Masking(unittest.TestCase):
    def test_sites_come_from_the_images_own_reloc_table(self):
        block = struct.pack("<IIHH", 0x1000, 12, 0x3046, 0x0000)
        pe = FakePe([(".text", 0x1000, b"", 0x80),
                     (".reloc", 0x9000, block, len(block))])
        self.assertEqual(ls.reloc_sites(pe), [0x1046])

    def test_sites_within_wants_the_whole_field(self):
        sites = [0x10, 0x1D, 0x20]
        self.assertEqual(ls.sites_within(sites, 0x10, 0x20), [0])
        self.assertEqual(ls.sites_within(sites, 0x10, 0x21), [0, 13])
        self.assertEqual(ls.sites_within(sites, 0x11, 0x24), [12, 15])

    def test_compare_bytes_masks_only_the_holes(self):
        a = bytes.fromhex("e811111111c3")
        b = bytes.fromhex("e822222222c3")
        self.assertEqual(ls.compare_bytes(a, b, {1}), -1)
        self.assertEqual(ls.compare_bytes(a, b, set()), 1)
        self.assertEqual(ls.compare_bytes(a, b[:-1] + b"\xC2", {1}), 5)
        self.assertEqual(ls.compare_bytes(a, a + b"\x00", set()), 6)
        self.assertTrue(ll.masked_equal(a, b, [(1, 4)]))
        self.assertFalse(ll.masked_equal(a, b, [(2, 3)]))


    def test_a_function_ends_where_the_next_item_begins(self):
        # a library's one code section names few of its functions
        retail = ls.Item(0x1040, 0, ("f",), "f", foot=0x20)
        ours = ls.Item(0x1060, 0x200, ("f",), "f", foot=0x20, segment=".text")
        self.assertEqual(ls._extent(retail, ours), (0x20, 0x20, 0x20))
        datum = ls.Item(0x3000, 0x200, ("d",), "d", foot=0x20, segment=".data")
        self.assertEqual(ls._extent(ls.Item(0x3000, 0, (), "d", foot=0x20),
                                    datum)[1], 0x200)

    def test_a_field_cut_by_the_end_of_a_comparison_is_a_hole(self):
        side = ls.Side(FakePe([(".text", 0x1000, bytes(64), 64)]), [],
                       sites=[0x100D], thunks={})
        other = ls.Side(FakePe([(".text", 0x1000, bytes(64), 64)]), [],
                        sites=[0x1008], thunks={})
        self.assertEqual(ls.cut_fields(0x1000, 0x1000, 15, side, other), {13})
        self.assertEqual(ls.cut_fields(0x1000, 0x1000, 32, side, other), set())


class Order(unittest.TestCase):
    def test_longest_increasing_subsequence(self):
        self.assertEqual(ls.lis_indices([]), [])
        picked = ls.lis_indices([5, 1, 2, 9, 3, 4])
        self.assertEqual(picked, [1, 2, 4, 5])
        self.assertEqual(len(ls.lis_indices([3, 3, 3])), 1)

    def test_out_of_order_splits_into_inside_and_with_the_object(self):
        # candidate order: object B (retail 100, 110), then A whose two
        # functions are swapped (retail 20, 10), then A's third (30)
        pairs = [(1, 100, "b"), (2, 110, "b"),
                 (3, 20, "a"), (4, 10, "a"), (5, 30, "a")]
        stats, flags = ls.order_stats(pairs)
        self.assertEqual((stats.paired, stats.in_order), (5, 2))
        self.assertEqual(stats.inside_object, 1)      # the swap inside A
        self.assertEqual(stats.with_object, 2)        # one whole object moved
        self.assertEqual(stats.by_object, {"b": [2, 2], "a": [3, 2]})
        self.assertEqual((stats.objects, stats.objects_in_order), (2, 1))
        self.assertEqual(sum(flags), 2)

    def test_units_against_the_retail_link_order(self):
        order = ls.unit_sequence(
            {"a": (0, "cmdline"), "b": (1, "cmdline"), "z": (2, "lib"),
             "gone": (3, "lib")},
            {"z": 0, "a": 1, "b": 2, "new": 3})
        self.assertEqual((order.common, order.in_order), (3, 2))
        self.assertEqual(order.displaced, {"lib": 1})
        states = {row[0]: row[4] for row in order.rows}
        self.assertEqual(states, {"z": "displaced", "a": "in order",
                                  "b": "in order", "gone": "retail-only",
                                  "new": "candidate-only"})


class Pairing(unittest.TestCase):
    spans = {".text": (0x1000, 0x1100), ".data": (0x3000, 0x3010),
             ".bss": (0x3010, 0x3040)}

    def test_footprints_tile_the_segment(self):
        items = [ls.Item(0x1010, 8, ("f",), "f"), ls.Item(0x1010, 0, (), "dup"),
                 ls.Item(0x1040, 8, ("g",), "g")]
        laid = ls.lay_footprints(items, self.spans)
        rows = laid[".text"]
        self.assertEqual([(i.name, i.rva, i.foot) for i in rows],
                         [(ls.HEAD, 0x1000, 0x10), ("f", 0x1010, 0x30),
                          ("g", 0x1040, 0xC0)])
        self.assertEqual(sum(i.foot for i in rows), 0x100)
        self.assertEqual([(i.name, i.foot) for i in laid[".data"]],
                         [(ls.HEAD, 0x10)])

    def test_a_linker_table_keeps_its_own_size(self):
        items = [ls.Item(0x1000, 0x20, (ls.ILT,), ls.ILT, kind="thunks"),
                 ls.Item(0x1040, 8, ("f",), "f")]
        rows = ls.lay_footprints(items, self.spans)[".text"]
        self.assertEqual([(i.kind, i.foot) for i in rows],
                         [("thunks", 0x20), ("gap", 0x20), ("", 0xC0)])

    def test_unique_public_names_first_then_local_and_repeated_ones(self):
        retail = [ls.Item(1, 0, ("?f@@YAXXZ",), "f"),
                  ls.Item(2, 0, ("_s", ls.static_key("u", "_s$S")), "_s$S"),
                  ls.Item(3, 0, ("dup",), "dup"), ls.Item(4, 0, ("dup",), "dup")]
        cand = [ls.Item(10, 0, ("?f@@YAXXZ",), "f"),
                ls.Item(20, 0, (ls.static_key("u", "_s$S123"),), "_s$S123"),
                ls.Item(30, 0, ("dup",), "dup")]
        first = ls.pair_items(retail, cand, sure=True)
        self.assertEqual([i.name for i in first], ["f"])
        self.assertIsNone(retail[1].pair)             # TU-local: not yet
        self.assertIsNone(retail[2].pair)             # claimed twice: not yet
        second = ls.pair_items(retail, cand)
        self.assertEqual([i.name for i in second], ["_s$S", "dup"])
        self.assertIs(retail[1].pair, cand[1])
        self.assertEqual(retail[0].how, "name")
        self.assertEqual(retail[2].how, "position")
        self.assertIsNone(retail[3].pair)

    def test_static_keys_drop_the_per_object_ordinals(self):
        self.assertEqual(ls.static_key("u", "_s_table$S4711"),
                         ls.static_key("u", "_s_table$S"))
        self.assertEqual(ls.static_key("u", "_$S58$S"),
                         ls.static_key("u", "_$S201$S45547"))
        self.assertNotEqual(ls.static_key("u", "_x$S1"), ls.static_key("v", "_x$S1"))
        self.assertTrue(ls.is_local_key(ls.static_key("u", "_x")))
        self.assertFalse(ls.is_local_key("?f@@YAXXZ"))

    def test_a_local_claim_the_references_contradict_is_noted(self):
        other = ls.Item(1, 0, (), "(at 0x000001)")
        claim = ls.Item(2, 0, (ls.static_key("u", "_s$S"),), "_s$S")
        taken = ls.Item(20, 0, (ls.static_key("u", "_s$S7"),), "_s$S7")
        other.pair, taken.pair = taken, other
        other.how = taken.how = "reference"
        self.assertEqual(ls.pair_items([other, claim], [taken]), [])
        self.assertTrue(claim.note.startswith("claim conflict"))


class LayoutRecovery(unittest.TestCase):
    def test_sections_are_placed_by_anchor_reference_and_pointer_table(self):
        layout = laid_out()
        a, b = layout.chosen["a.obj"], layout.chosen["b.obj"]
        self.assertEqual(a.placed, {1: 0x1040, 2: 0x1060, 3: 0x1070,
                                    4: 0x3008, 5: 0x3000})
        self.assertEqual(a.how[1], "anchor")
        self.assertEqual(a.how[2], "reference")       # static callee
        self.assertEqual(a.how[5], "pointer")         # slot -> thunk -> $E1
        self.assertEqual(a.how[3], "reference")
        self.assertEqual(b.placed, {2: 0x300C})
        self.assertTrue(layout.lost(b, 1))            # a.obj kept the COMDAT
        self.assertFalse(layout.lost(a, 1))
        self.assertEqual(layout.conflicts, [])
        states = {state for (_group, state) in layout.census()}
        self.assertEqual(states, {"anchor", "reference", "pointer", "lost"})

    def test_a_section_that_does_not_reproduce_is_not_placed(self):
        pe = candidate_image()
        wrong = bytearray(object_a())
        at = bytes(wrong).index(RETURN_42)
        wrong[at + 1] = 0x2B                          # another constant
        members = {"a.obj": [ll.Member("a.obj", Obj(bytes(wrong)))]}
        layout = ll.Layout(pe, ll.parse_map(MAP), members).run()
        a = layout.chosen["a.obj"]
        self.assertNotIn(2, a.placed)
        self.assertEqual(a.rejected[2], "reference")

    def test_candidate_items_name_what_the_map_omits(self):
        items = {i.name: i for i in ls.candidate_items(laid_out())}
        self.assertEqual(items["_fnA"].keys, ("_fnA",))
        self.assertEqual(items["_fnS"].keys, (ls.static_key("a", "_fnS"),))
        self.assertEqual((items["_$E1"].kind, items["_$E1"].keys), ("init", ()))
        self.assertEqual((items["_fnS"].rva, items["_fnS"].size), (0x1060, 16))
        self.assertEqual(items[ls.STARTUP].rva, 0x3000)
        self.assertEqual(items["_common"].owner, "<common>")
        self.assertIsNone(items["?Inline@@YAXXZ"].member)   # map only


def retail_side(load_from=0x3010, census_init=True):
    """Retail: $E @0x1010, fnA @0x1030, fnS @0x1050 (no census row);
    one startup slot, D @0x3010, an unnamed row @0x3014."""
    text = bytearray(b"\xCC" * 0x60)
    text[5:10] = jump(0x1005, 0x1030)
    text[0x10:0x20] = store(0x3010)
    text[0x30:0x40] = call_and_load(0x1030, 0x1050, load_from)
    text[0x50:0x60] = RETURN_42
    data = (struct.pack("<II", BASE + 0x1010, 0) + bytes(8)
            + bytes.fromhex("11223344") + bytes.fromhex("55667788"))
    pe = FakePe([(".text", 0x1000, bytes(text), 0x60),
                 (".rdata", 0x2000, b"", 0),
                 (".data", 0x3000, data, 0x20)])
    items = [ls._thunk_item(pe),
             ls.Item(0x1010, 0, (), "(initializer at 0x001010)", "a", "init"),
             ls.Item(0x1030, 11, ("_fnA", ls.static_key("a", "_fnA")), "_fnA", "a"),
             ls.Item(0x3000, 0, (), "(data at 0x003000)", "", "data"),
             ls.Item(0x3010, 4, ("_D",), "_D", "a", "data"),
             ls.Item(0x3014, 0, (), "(data at 0x003014)", "", "data")]
    if not census_init:
        del items[1]
    return ls.Side(pe, items, sites=[0x1012, 0x1036, 0x3000],
                   thunks={0x1005: 0x1030})


def compared(load_from=0x3010, census_init=True):
    layout = laid_out()
    cand = ls.Side(layout.pe,
                   ls.candidate_items(layout) + [ls._thunk_item(layout.pe)],
                   sites=[0x1046, 0x1072, 0x3000], thunks=layout.thunks)
    return ls.compare(retail_side(load_from, census_init), cand, layout,
                      {"a": 0},
                      [(0, "a", 0x1030, 0x1060, "cmdline"),
                       (1, "b", 0x2000, 0x2000, "lib")])


class Comparison(unittest.TestCase):
    def test_pairs_by_name_startup_slot_and_reference(self):
        comp = compared()
        how = {i.pair.name: i.how for i in comp.retail.items if i.pair}
        self.assertEqual(how["_fnA"], "name")
        self.assertEqual(how["_$E1"], "startup slot")
        self.assertEqual(how["_fnS"], "reference")    # carved from fnA's tail
        self.assertEqual(how["_D"], "name")
        carved = next(i for i in comp.retail.items if i.pair
                      and i.pair.name == "_fnS")
        self.assertEqual(carved.rva, 0x1050)
        only = [i.name for i in comp.cand.items
                if i.pair is None and i.kind not in ls.SPECIAL]
        self.assertEqual(how["_E"], "neighbour")      # behind _D in both
        self.assertEqual(only, ["?Inline@@YAXXZ", "_common"])

    def test_an_initializer_behind_the_thunk_table_needs_no_census_row(self):
        comp = compared(census_init=False)
        init = next(i for i in comp.retail.items if i.pair
                    and i.pair.name == "_$E1")
        self.assertEqual((init.rva, init.how), (0x1010, "startup slot"))
        self.assertFalse([i for i in comp.retail.segments[".text"]
                          if i.name == ls.AFTER])

    def test_content_is_equal_under_masking_and_referents_agree(self):
        comp = compared()
        fn = next(i for i in comp.retail.items if i.name == "_fnA")
        self.assertEqual((fn.verdict, fn.refs), ("equal", "agree"))
        # without the COFF's rel32 site the call displacement would differ
        fn.pair.member = None
        ls.judge(fn, comp.retail, comp.cand)
        self.assertEqual((fn.verdict, fn.first_diff), ("equal", -1))
        comp.retail.sites.remove(0x1036)
        ls.judge(fn, comp.retail, comp.cand)
        self.assertEqual((fn.verdict, fn.first_diff), ("relocs", 6))

    def test_a_field_that_names_something_else_differs(self):
        comp = compared(load_from=0x3014)
        fn = next(i for i in comp.retail.items if i.name == "_fnA")
        self.assertEqual((fn.verdict, fn.refs), ("equal", "differ"))
        self.assertIn("candidate 0x003008 _D", fn.note)

    def test_a_field_outside_its_symbol_is_judged_by_the_symbol(self):
        # `mov eax, [_D + 4]`: one past the end of the 4-byte _D. Retail
        # has an unnamed row there, the candidate has _E.
        comp = compared(load_from=0x3014)
        fn = next(i for i in comp.retail.items if i.name == "_fnA")
        text = bytearray(call_and_load(0, 5, 0))
        text[1:5] = bytes(4)
        text[6:10] = struct.pack("<i", 4)
        member = ll.Member("a.obj", Obj(coff(
            [(".text", bytes(text), CODE, [(1, "_fnS", 0x14), (6, "_D", 6),
                                           (11, ".data", 6)]),
             (".data", bytes(4), DATA, [])],
            [(".text", 0, 1, 3, 2, 0), ("_fnA", 0, 1, 2, None, 0),
             (".data", 0, 2, 3, None, 0), ("_D", 0, 2, 2, None, 0),
             ("_fnS", 0, 0, 2, None, 0)])))
        fn.pair.member, fn.pair.secnum, fn.pair.offset = member, 1, 0
        self.assertEqual(ls.stored_addend(fn.pair, 6), 4)
        self.assertEqual(ls.stored_addend(fn.pair, 1), 0)     # rel32
        self.assertEqual(ls.stored_addend(fn.pair, 11), 0)    # a section
        self.assertTrue(ls.same_owner(fn.pair, 6, 0x3014, 0x300c,
                                      comp.retail, comp.cand))
        self.assertFalse(ls.same_owner(fn.pair, 6, 0x3018, 0x300c,
                                       comp.retail, comp.cand))

    def test_order_and_accounting(self):
        comp = compared()
        stats = comp.order[".text"]
        self.assertEqual((stats.paired, stats.in_order), (3, 2))
        self.assertEqual((stats.inside_object, stats.with_object), (1, 0))
        for seg in ls.LAID:
            rows = ls.account(comp, seg)
            lo, hi = comp.retail.spans[seg]
            self.assertEqual(sum(r[2] for r in rows), hi - lo, seg)
            lo, hi = comp.cand.spans[seg]
            self.assertEqual(sum(r[4] for r in rows), hi - lo, seg)
        text = {r[0]: r for r in ls.account(comp, ".text")}
        self.assertEqual(text[ls.ILT][2:5:2], (0x10, 0x40))
        self.assertEqual(text["candidate-only"][3], 1)
        row = next(r for r in ls.summary(comp) if r["segment"] == ".text")
        self.assertGreater(row["paired"], row["ordered"])
        self.assertTrue(any("SUMMARY" in line for line in ls.report(comp)))

    def test_an_unnamed_unreferenced_row_is_padding(self):
        side = ls.Side(FakePe([(".data", 0x3000, bytes(16), 16)]),
                       [ls.Item(0x3000, 0, ("_t",), "_t"),
                        ls.Item(0x3004, 0, (), "(data)")], sites=[], thunks={})
        self.assertEqual(ls.fold_unreferenced(side), (1, 12))

    def test_startup_slots_in_another_order_still_pair(self):
        def side(base, first, second):
            text = b"\xB8\1\0\0\0\xC3" + b"\xB8\2\0\0\0\xC3"
            table = struct.pack("<III", BASE + first, BASE + second, 0)
            return ls.Side(FakePe([(".text", base, text, 12),
                                   (".data", 0x3000, table, 12)]), [
                ls.Item(0x3000, 12, (ls.STARTUP,), ls.STARTUP, kind="tables"),
                ls.Item(base, 6, (), "one", "a", "init"),
                ls.Item(base + 6, 6, (), "two", "a", "init")],
                sites=[], thunks={})
        retail, cand = side(0x1000, 0x1000, 0x1006), side(0x1100, 0x1106, 0x1100)
        member = ll.Member("a.obj", Obj(coff(
            [(".CRT$XCU", bytes(8), DATA, [(0, "_$E2", 6), (4, "_$E1", 6)])],
            [("_$E1", 0, 0, 2, None, 0), ("_$E2", 0, 0, 2, None, 0)])))
        member.placed[1] = 0x3000

        class Chosen:
            chosen = {"a.obj": member}
        made = ls.startup_slots(retail, cand, Chosen, {}, (0x3000, 0x300c),
                                (0x3000, 0x300c))
        self.assertEqual(sorted((i.rva, i.pair.rva) for i in made),
                         [(0x1000, 0x1100), (0x1006, 0x1106)])

    def test_rows_that_fill_our_room_are_no_difference(self):
        def side(items):
            return ls.Side(FakePe([(".data", 0x3000, bytes(4), 32)]), items,
                           sites=[], thunks={})
        retail = side([ls.Item(0x3004, 4, ("_g",), "_g"),
                       ls.Item(0x3008, 8, ("_unread",), "_unread"),
                       ls.Item(0x3010, 4, ("_h",), "_h")])
        cand = side([ls.Item(0x3004, 4, ("_g",), "_g"),
                     ls.Item(0x3010, 4, ("_h",), "_h")])
        ls.pair_items(retail.items, cand.items)
        self.assertEqual(ls.fold_room(retail, cand), (1, 8))
        retail = side([ls.Item(0x3004, 4, ("_g",), "_g"),
                       ls.Item(0x3008, 4, ("_unread",), "_unread"),
                       ls.Item(0x300c, 4, ("_h",), "_h")])
        ls.pair_items(retail.items, cand.items)
        self.assertEqual(ls.fold_room(retail, cand), (0, 0))

    def test_thunks_pair_through_their_destinations(self):
        t = compared().thunks
        self.assertEqual((t.retail, t.cand, t.paired), (1, 2, 1))
        self.assertEqual(t.retail_only, [])
        self.assertEqual([(e[1], e[3]) for e in t.extra], [("_$E1", True)])

    def test_padding_by_link_class_and_between_neighbours(self):
        comp = compared()
        rows = {r[0]: r for r in ls.padding_by_class(comp, ".text")}
        self.assertEqual(rows["command-line object"][1], 3)
        self.assertEqual(ls.link_class(comp, "b.obj"), "pulled from a .LIB")
        self.assertEqual(ls.link_class(comp, "libcmt:crt0.obj"),
                         "toolchain library")
        a, b = ls.Item(0, 4, (), "a", foot=8), ls.Item(8, 4, (), "b", foot=4)
        ra, rb = ls.Item(0, 4, (), "a", foot=4), ls.Item(4, 4, (), "b", foot=4)
        a.pair, b.pair = ra, rb
        self.assertEqual(ls.padding_stats([a, b], {id(ra): rb}), (0, 1, 0, 4))
        self.assertEqual(ls.padding_stats([a, b], {}), (0, 0, 0, 0))

    def test_a_candidate_symbol_absorbs_the_rows_it_spans(self):
        blob = bytes(range(16))
        retail = ls.Side(FakePe([(".data", 0x3000, blob, 16)]),
                         [ls.Item(0x3000, 0, ("_t",), "_t"),
                          ls.Item(0x3004, 0, (), "(data)"),
                          ls.Item(0x3008, 0, (), "(data)")],
                         sites=[], thunks={})
        cand = ls.Side(FakePe([(".data", 0x5000, blob, 16)]),
                       [ls.Item(0x5000, 12, ("_t",), "_t")], sites=[], thunks={})
        ls.pair_items(retail.items, cand.items)
        ls.judge(retail.items[0], retail, cand)
        self.assertEqual(ls.absorb(retail, cand), 2)
        retail.relay()
        self.assertEqual([(i.rva, i.size, i.foot) for i in retail.items],
                         [(0x3000, 12, 16)])


class ImportThunks(unittest.TestCase):
    def side(self, base, slots, thunks, tail=None):
        """`.text` at `base`: a 16-byte routine, then one `jmp [slot]` per
        entry of `thunks`; `tail` puts such a jump inside the routine."""
        text = bytearray(b"\x90" * 16)
        sites = []
        if tail is not None:
            text[8:14] = b"\xff\x25" + struct.pack("<I", BASE + tail)
            sites.append(base + 10)
        for slot in thunks:
            sites.append(base + len(text) + 2)
            text += b"\xff\x25" + struct.pack("<I", BASE + slot)
        side = ls.Side(FakePe([(".text", base, bytes(text), len(text))]),
                       [ls.Item(base, 16, ("_routine",), "_routine", "a", "func")],
                       sites=sites, thunks={})
        side.slots = slots
        return side

    def test_thunks_pair_by_the_import_they_jump_to(self):
        retail = self.side(0x1000, {0x9000: ("K.dll", "Beta"), 0x9004: ("K.dll", "Alpha")},
                           [0x9000, 0x9004], tail=0x9004)
        cand = self.side(0x5000, {0x8000: ("k.DLL", "Alpha"), 0x8004: ("K.dll", "Beta"),
                                  0x8008: ("K.dll", "Gamma")},
                         [0x8000, 0x8004, 0x8008])
        self.assertEqual(ls.import_jumps(retail),
                         {("k.dll", "Beta"): [0x1010], ("k.dll", "Alpha"): [0x1008, 0x1016]})
        for at, name in ((0x5010, "_Alpha@0"), (0x5016, "_Beta@0"), (0x501c, "_Gamma@0")):
            cand._all.append(ls.Item(at, 0, (name,), name, "k:K.dll", "func"))
        cand.relay()
        made = ls.import_stubs(retail, cand)
        retail.relay()
        self.assertEqual([(i.rva, i.size, i.pair.name, i.pair.size, i.how, i.verdict)
                          for i in made],
                         [(0x1010, 6, "_Beta@0", 6, "import", "equal"),
                          (0x1016, 6, "_Alpha@0", 6, "import", "equal")])
        self.assertIsNone(next(i for i in cand.items if i.name == "_Gamma@0").pair)
        self.assertEqual([i.rva for i in retail.items], [0x1000, 0x1010, 0x1016])
        self.assertEqual(ls.import_stubs(retail, cand), [])


class Tables(unittest.TestCase):
    def test_imports_by_dll_order_and_slot(self):
        retail = [("KERNEL32.DLL", [("Sleep", 0x100), ("ExitProcess", 0x104)]),
                  ("USER32.DLL", [("GetDC", 0x110)])]
        cand = [("KERNEL32.DLL", [("ExitProcess", 0x200), ("Sleep", 0x204)]),
                ("USER32.DLL", [("GetDC", 0x210), ("ReleaseDC", 0x214)])]
        st = ls.import_stats(retail, cand, 0x100, 0x200)
        self.assertEqual((st.total, st.paired, st.in_order, st.equal),
                         (3, 3, 2, 1))
        self.assertIn("descriptor order identical", st.lines[0])
        self.assertTrue(any("DIFFERS in 2 DLL" in line for line in st.lines))
        self.assertTrue(any("KERNEL32.DLL: 1/2 imports" in line
                            for line in st.lines))
        self.assertIn(("USER32.DLL", "ReleaseDC", "", "0x0014",
                       "candidate-only"), st.rows)

    def test_resources_equal_or_first_difference(self):
        leaves = [("#3/#1/#1033", 0x100, b"icon"), ("#6/#7/#1033", 0x200, b"str")]
        same = ls.resource_stats(leaves, list(leaves))
        self.assertEqual((same.total, same.paired, same.equal), (2, 2, 2))
        self.assertIn("EQUAL", same.lines[-1])
        other = [leaves[0], ("#6/#7/#1033", 0x200, b"stX")]
        diff = ls.resource_stats(leaves, other)
        self.assertEqual(diff.equal, 1)
        self.assertIn("#6/#7/#1033", diff.lines[-1])
        self.assertIn("+0x2", diff.lines[-1])

    def test_relocation_sites_follow_their_items(self):
        comp = compared()
        st = comp.tables[".reloc"]
        self.assertEqual((st.total, st.paired, st.equal), (3, 3, 2))


if __name__ == "__main__":
    unittest.main()
