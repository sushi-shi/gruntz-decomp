"""The header comparison of the segment report, on synthetic images."""

import struct
import unittest

from gruntz.verify import pe_header


def image(counts, *, key=0x12345678, stamp=1, size=0x10, code=0x1000, checksum=0,
          rich=True):
    """The headers of a one-section PE image with the given Rich counts."""
    stub = bytearray(b"MZ" + bytes(0x3A) + bytes(4) + b"stub".ljust(0x40, b"."))
    block = b""
    if rich:
        words = [0x536E6144, 0, 0, 0]
        for (product, build), count in counts.items():
            words += [product << 16 | build, count]
        block = b"".join(struct.pack("<I", w ^ key) for w in words)
        block += b"Rich" + struct.pack("<I", key)
    pe = len(stub) + len(block)
    struct.pack_into("<I", stub, 0x3C, pe)
    head = struct.pack("<4sHHIIIHH", b"PE\0\0", 0x14C, 1, stamp, 0, 0, 224, 0x10E)
    optional = bytearray(224)
    struct.pack_into("<HBBI", optional, 0, 0x10B, 5, 10, code)
    struct.pack_into("<I", optional, 64, checksum)
    struct.pack_into("<I", optional, 92, 16)
    section = b".text\0\0\0" + struct.pack("<IIIIIIHHI", size, 0x1000, size, 0x400,
                                           0, 0, 0, 0, 0x60000020)
    return bytes(stub) + block + head + bytes(optional) + section


RETAIL = {(19, 8034): 12, (0, 0): 1057, (6, 1668): 1}


class HeaderTests(unittest.TestCase):
    def test_equal_images(self):
        found = pe_header.compare(image(RETAIL), image(RETAIL))
        self.assertEqual(found.differing, [])
        self.assertTrue(found.stub_equal)
        self.assertTrue(all(a == b for _one, a, b in found.counts))
        text = "\n".join(pe_header.report(found))
        self.assertIn("3 of 3 counts equal, key equal", text)
        self.assertNotIn("<-", text)

    def test_a_signed_import_library_moves_the_header_and_shows_its_count(self):
        ours = {(2, 7303): 30, **RETAIL, (0, 0): 1026}
        found = pe_header.compare(image(RETAIL), image(ours, key=0x999))
        self.assertIn("e_lfanew", {row[0] for row in found.differing})
        self.assertEqual({one: (a, b) for one, a, b in found.counts if a != b},
                         {(2, 7303): (0, 30), (0, 0): (1057, 1026)})
        text = "\n".join(pe_header.report(found))
        self.assertIn("objects of LINK 5.10  <- +30", text)
        self.assertIn("2 of 4 counts equal", text)

    def test_own_fields_are_told_from_those_that_restate_a_segment(self):
        found = pe_header.compare(image(RETAIL), image(
            RETAIL, stamp=2, checksum=5, size=0x20, code=0x2000))
        states = {name: state for name, _a, _b, state in found.differing}
        self.assertEqual(states["TimeDateStamp"], "differs")
        self.assertEqual(states["CheckSum"], "differs")
        self.assertEqual(states["SizeOfCode"], "follows the segments")
        self.assertEqual(states[".text VirtualSize"], "follows the segments")
        self.assertIn("2 differ on their own, 3 restate", "\n".join(
            pe_header.report(found)))
        rows = {row[0]: row for row in pe_header.tsv_rows(found)}
        self.assertEqual(rows["TimeDateStamp"], ("TimeDateStamp", "0x1", "0x2",
                                                 "differs"))
        self.assertEqual(rows["Rich 0/0"], ("Rich 0/0", 1057, 1057, "equal"))

    def test_an_image_without_the_block(self):
        found = pe_header.compare(image(RETAIL), image({}, rich=False))
        self.assertIsNone(found.cand)
        self.assertIn("the candidate has none", "\n".join(pe_header.report(found)))


if __name__ == "__main__":
    unittest.main()
