"""Synthetic PE fragments. No executable or game data is needed."""

import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from gruntz.walls import linked_initializers as xc


class Image:
    def __init__(self):
        self.data = bytearray(256)
        self.reloc = {}
        self.pe = SimpleNamespace(section=lambda _: {"va": 0})

    def read(self, start, size):
        return bytes(self.data[start:start + size])

    def u32(self, site):
        return int.from_bytes(self.read(site, 4), "little")

    def absolute(self, site, target):
        self.reloc[site] = target
        struct.pack_into("<I", self.data, site, target + 0x400000)

    def branch(self, site, op, target):
        self.data[site] = op
        struct.pack_into("<i", self.data, site + 1, target - site - 5)

    def relocs_in(self, lo, hi):
        return sorted((s, v) for s, v in self.reloc.items() if lo <= s < hi)

    def is_text(self, addr):
        return 32 <= addr < 160

    def section_name(self, addr):
        return ".text" if self.is_text(addr) else ".data"

    def string_at(self, addr):
        return None


class LinkedInitializers(unittest.TestCase):
    def setUp(self):
        self.a, self.b = Image(), Image()
        self.owner = SimpleNamespace(rva=160, name="record", aliases=[])
        self.index = SimpleNamespace(func=lambda _: None, data_owner=lambda _: self.owner)
        self.check = xc.Comparison(self.a, self.b, self.index, {180: {"record"}}, 32, 32)

    def test_table_requires_relocated_code_and_zero_gaps(self):
        with patch.object(xc, "XCU", 4), patch.object(xc, "XCZ", 12):
            self.a.absolute(4, 32)
            self.assertEqual(xc.table(self.a), {1: 32})
            self.a.data[8] = 32
            with self.assertRaisesRegex(ValueError, "HIGHLOW"):
                xc.table(self.a)
            self.a.absolute(8, 201)
            with self.assertRaisesRegex(ValueError, "outside"):
                xc.table(self.a)

    def test_constructor_and_registration_chain(self):
        self.a.branch(32, 0xE8, 48)
        self.a.branch(37, 0xE9, 64)
        self.a.data[64] = 0x68
        self.a.absolute(65, 80)
        self.assertEqual(list(xc.stubs(self.a, 32)), [32, 48, 64, 80])
        self.a.reloc.clear()
        with self.assertRaisesRegex(ValueError, "destructor"):
            list(xc.stubs(self.a, 32))

    def test_registration_is_a_tail_jump(self):
        self.a.branch(32, 0xE8, 48)
        self.a.branch(37, 0xE8, 64)
        with self.assertRaisesRegex(ValueError, "tail jump"):
            list(xc.stubs(self.a, 32))

    def test_partial_operands_do_not_cross_the_extent(self):
        self.a.absolute(33, 160)
        self.b.absolute(49, 180)
        with self.assertRaisesRegex(ValueError, "truncated"):
            self.check.body(32, 48, 4, [])
        self.a.data[255] = 0xE9
        with self.assertRaisesRegex(ValueError, "expected"):
            xc.relative(self.a, 255)

    def test_field_addends_and_immediate_values(self):
        for img, site, record in ((self.a, 32, 160), (self.b, 48, 180)):
            img.data[site:site + 6] = bytes.fromhex("a3 00 00 00 00 c3")
            img.absolute(site + 1, record + 4)
        self.check.body(32, 48, 6, [])
        self.b.data[53] = 0x90
        with self.assertRaisesRegex(ValueError, "instruction"):
            self.check.body(32, 48, 6, [])
        self.b.reloc.clear()
        with self.assertRaisesRegex(ValueError, "sites"):
            self.check.body(32, 48, 6, [])
        self.b.absolute(49, 180)
        with self.assertRaisesRegex(ValueError, "inconsistent"):
            self.check.body(32, 48, 6, [])

    def test_public_target_shift_into_unlabelled_storage(self):
        with self.assertRaisesRegex(ValueError, "expected record"):
            self.check.reference(164, 188)

    def test_many_guards_cannot_collapse_to_one_byte(self):
        self.check.pair(160, 180)
        with self.assertRaisesRegex(ValueError, "inconsistent"):
            self.check.pair(161, 180)
        with self.assertRaisesRegex(ValueError, "inconsistent"):
            self.check.pair(160, 181)

    def test_relative_edges_allow_movement_but_keep_their_destination(self):
        self.a.branch(32, 0xE8, 80)
        self.b.branch(48, 0xE8, 144)
        self.check.body(32, 48, 5, [0])
        self.b.branch(48, 0xE8, 146)
        with self.assertRaisesRegex(ValueError, "inconsistent"):
            self.check.body(32, 48, 5, [0])
