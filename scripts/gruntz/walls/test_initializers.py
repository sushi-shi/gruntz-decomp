"""Synthetic checks of startup pointer, instruction and owner evidence."""

from types import SimpleNamespace as Record
import unittest
from unittest.mock import patch

from gruntz.walls import initializers as xc


def _object():
    def section(index, name, start, size, flags=0):
        return Record(index=index, name=name, raw_offset=start, raw_size=size, characteristics=flags)

    def edge(section, site, symbol, kind):
        return Record(section=section, site=site, symbol_index=symbol, typ=kind)

    return Record(
        data=bytes.fromhex("00000000 e900000000 33c0 a304000000 c3 9090"),
        sections=[section(1, ".CRT$XCU", 0, 4), section(2, ".text", 4, 5, xc.MEM_EXECUTE),
                  section(3, ".text", 9, 10, xc.MEM_EXECUTE), section(4, ".bss", 0, 8)],
        symbols={1: Record(section=2, value=0), 2: Record(section=3, value=0),
                 3: Record(name="_s_item$S119", section=4, value=0)},
        relocations=[edge(1, 0, 1, xc.DIR32), edge(2, 1, 2, xc.REL32),
                     edge(3, 3, 3, xc.DIR32)])


class Initializers(unittest.TestCase):
    def test_follow_startup_chain(self):
        item, = xc.object_stores(_object())
        self.assertEqual(item.name, "_s_item$S")
        self.assertEqual(item.sites, (3,))
        self.assertEqual(item.code, bytes.fromhex("33c0 a304000000 c3"))

    def test_wrong_relocation_types(self):
        for i in range(3):
            obj = _object()
            obj.relocations[i].typ = 0
            with self.subTest(edge=i), self.assertRaises(ValueError):
                list(xc.object_stores(obj))

    def test_only_known_registers_and_complete_stores(self):
        for data in ("a300000000c3", "33c0890d00000000c3", "c70500000000c3", "c3"):
            self.assertIsNone(xc._stores(bytes.fromhex(data)))
        _, sites = xc._stores(bytes.fromhex("b901000000 890d00000000 c7050400000002000000 c3"))
        self.assertEqual(sites, (7, 13))

    def test_owner_and_offsets(self):
        img = Record(reloc={0: 0x10}, is_text=lambda r: 0x10 <= r < 0x80,
                     read=lambda r, n: {0x10: bytes.fromhex("e90b000000"),
                                        0x20: bytes.fromhex("33c0a304104000c3")}[r],
                     relocs_in=lambda a, b: [(0x23, 0x1004)])
        datum = Record(unit="a", name="?s_item_01000@@3UItem@@A", rva=0x1000, size=8, also=())
        idx = Record(data_owner=lambda r: datum)
        with patch.object(xc, "XC_START", 0), patch.object(xc, "XC_END", 4):
            expected = xc.retail_stores(img, idx)["a"]
            self.assertEqual(xc.compare(expected, list(xc.object_stores(_object())))[0]["problems"], [])
            datum.size = 4
            with self.assertRaises(ValueError):
                xc.retail_stores(img, idx)

    def test_order_is_separate_from_identity(self):
        a, b, c = [xc.Initializer(n, 0, b"x", (1,)) for n in "abc"]
        diff = xc.compare([a, b, c], [c, a])
        self.assertEqual([r["problems"] for r in diff], [["order"], ["missing"], ["order"]])
        self.assertEqual([r["problems"] for r in xc.compare([a], [b, a])], [[], ["extra"]])
        with self.assertRaises(ValueError):
            xc.compare([a, a], [a])

    def test_changed_addends_and_sites(self):
        a = xc.Initializer("a", 0, bytes.fromhex("04000000"), (0,))
        b = xc.Initializer("a", 4, bytes(4), (1,))
        self.assertEqual(xc.compare([a], [b])[0]["problems"], ["sites", "code/addend"])
