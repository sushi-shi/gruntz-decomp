from __future__ import annotations

import struct
import unittest

from gruntz.sibling.mask import (MIN_COMPARE, find_all, image_mask,
                                 make_pattern, matches_at, reloc_mask,
                                 strip_padding)

CODE = (0x1000, 0x9000)                 # the code section, as RVAs
ABSOLUTE = (0x401000, 0x460000)         # addresses inside the image


def rel32(site: int, target: int) -> bytes:
    """The displacement stored at `site` for a branch to `target`."""
    return struct.pack("<i", target - (site + 4))


def function(start: int, callee: int, datum: int) -> bytes:
    """push ebp / mov ebp,esp / call callee / mov eax,[datum] / jne back /
    filler / ret: one call, one absolute address, one inner branch."""
    body = bytearray(b"\x55\x8b\xec")
    body += b"\xe8" + rel32(start + len(body) + 1, callee)
    body += b"\xa1" + struct.pack("<I", datum)
    body += b"\x0f\x85" + rel32(start + len(body) + 2, start + 3)
    body += bytes(range(0x10, 0x10 + 30)) + b"\xc3"
    return bytes(body)


class ImageMaskTests(unittest.TestCase):
    def test_masks_outgoing_call_and_absolute_address_only(self):
        body = function(0x2000, 0x5000, 0x412340)
        mask = image_mask(body, 0x2000, CODE, ABSOLUTE)
        self.assertEqual(mask[4:8], b"\1\1\1\1")       # call displacement
        self.assertEqual(mask[9:13], b"\1\1\1\1")      # absolute address
        self.assertEqual(sum(mask), 8)                 # the inner jne stays

    def test_branch_out_of_the_code_section_is_not_a_link_field(self):
        body = b"\xe8" + rel32(0x2001, 0x20000) + bytes(8)
        self.assertEqual(sum(image_mask(body, 0x2000, CODE, ABSOLUTE)), 0)

    def test_absolute_range_spanning_top_bytes_uses_the_exact_test(self):
        body = struct.pack("<I", 0x01000010) + struct.pack("<I", 0x02000000)
        mask = image_mask(body, 0x2000, CODE, (0x00FF0000, 0x01000020))
        self.assertEqual(bytes(mask), b"\1\1\1\1\0\0\0\0")


class PatternTests(unittest.TestCase):
    def test_relinked_copy_is_found_and_changed_copy_is_not(self):
        ours = function(0x2000, 0x5000, 0x412340)
        pattern = make_pattern(ours, image_mask(ours, 0x2000, CODE, ABSOLUTE))
        self.assertTrue(pattern.comparable)
        self.assertEqual(pattern.fixed, len(ours) - 8)

        moved = function(0x3040, 0x7000, 0x430000)     # same code, relinked
        text = bytes(0x40) + moved + bytes(0x40)
        self.assertEqual(find_all(text, pattern), [0x40])

        changed = bytearray(moved)
        changed[20] ^= 0xFF                            # one fixed byte differs
        self.assertEqual(find_all(bytes(0x40) + bytes(changed), pattern), [])

    def test_every_copy_is_reported_in_order_up_to_the_limit(self):
        body = function(0x2000, 0x5000, 0x412340)
        pattern = make_pattern(body, image_mask(body, 0x2000, CODE, ABSOLUTE))
        text = body + b"\x90" * 5 + body + b"\x90" * 9 + body
        firsts = [0, len(body) + 5, 2 * len(body) + 14]
        self.assertEqual(find_all(text, pattern), firsts)
        self.assertEqual(find_all(text, pattern, limit=2), firsts[:2])
        self.assertTrue(matches_at(text, firsts[1], pattern))
        self.assertFalse(matches_at(text, firsts[1] + 1, pattern))
        self.assertFalse(matches_at(text, len(text) - 4, pattern))

    def test_short_body_is_not_comparable(self):
        body = b"\x8b\x41\x04\xc3"
        pattern = make_pattern(body, bytearray(len(body)))
        self.assertLess(pattern.fixed, MIN_COMPARE)
        self.assertFalse(pattern.comparable)

    def test_fully_masked_body_matches_nowhere(self):
        pattern = make_pattern(b"\0\0\0\0", bytearray(b"\1\1\1\1"))
        self.assertEqual(pattern.segments, ())
        self.assertEqual(find_all(bytes(64), pattern), [])

    def test_reloc_mask_covers_four_bytes_and_clips_at_the_edges(self):
        self.assertEqual(bytes(reloc_mask(8, [2])), b"\0\0\1\1\1\1\0\0")
        self.assertEqual(bytes(reloc_mask(6, [-2, 4])), b"\1\1\0\0\1\1")

    def test_object_body_found_through_its_relocation_mask(self):
        linked = function(0x2000, 0x5000, 0x412340)
        unlinked = bytearray(linked)
        unlinked[4:8] = bytes(4)                       # call: unresolved
        unlinked[9:13] = bytes(4)                      # address: unresolved
        pattern = make_pattern(bytes(unlinked), reloc_mask(len(linked), [4, 9]))
        self.assertEqual(find_all(b"\xcc" * 16 + linked, pattern), [16])

    def test_strip_padding_drops_trailing_fill_only(self):
        self.assertEqual(strip_padding(b"\x90\xc3\x90\xcc\xcc"), b"\x90\xc3")


if __name__ == "__main__":
    unittest.main()
