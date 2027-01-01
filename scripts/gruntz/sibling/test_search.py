from __future__ import annotations

import unittest
from collections import Counter

from gruntz.sibling import codes, search, shape
from gruntz.sibling.codes import Codes

BASE = 0x400000
#: One-byte and two-byte instructions; a body is a run of them chosen by seed.
WORDS = ("40", "41", "42", "43", "8bc1", "8bd0", "03c2", "2bc8", "33d2", "f7d8",
         "d1e0", "99", "50", "51", "52", "58", "59", "5a", "85c0", "0bc2")


def body(seed: int, count: int = 30, offset: int = 0x10) -> bytes:
    """`count` instructions; one in five reads a member near `offset`."""
    out = bytearray()
    state = seed * 7919 + 13
    for i in range(count - 1):
        state = (state * 1103515245 + 12345) & 0x7FFFFFFF
        if i % 5 == 4:
            out += bytes((0x8B, 0x46, offset + i))      # mov eax,[esi+N]
        else:
            out += bytes.fromhex(WORDS[(state >> 16) % len(WORDS)])
    return bytes(out) + b"\xc3"


class Image:
    """What `Codes` and `ShapeIndex` need of a program."""

    def __init__(self, bodies: list[bytes], rva: int = 0x1000):
        self.image_base, self.text_rva = BASE, rva
        self.absolute_range = (BASE + 0x1000, BASE + 0x100000)
        text, self._starts = bytearray(), []
        for data in bodies:
            self._starts.append(rva + len(text))
            text += data + b"\xcc" * (-len(data) % 16 or 16)
        self.text = bytes(text)

    def starts(self):
        return self._starts

    def body(self, rva, size):
        off = rva - self.text_rva
        return self.text[off:off + size]

    def next_start(self, rva, extra=()):
        later = [s for s in (*self._starts, *extra) if s > rva]
        return min(later, default=self.text_rva + len(self.text))


def setup(here: list[bytes], there: list[bytes]):
    retail, sibling = Image(here), Image(there)
    ours = Codes(retail, dict(zip(retail.starts(), map(len, here))), [])
    return retail.starts(), sibling.starts(), ours, Codes(sibling, {}, []), \
        sibling


def by_shape(rvas, ours, theirs, sibling, missing, anchors=None):
    wanted = {rva: search.tokens(ours.insns(rva)) for rva in rvas}
    return search.by_shape({r: wanted[r] for r in missing},
                           Counter(wanted.values()),
                           search.ShapeIndex(sibling, theirs),
                           search.Neighbours(anchors or {}))


class ShapeSearchTests(unittest.TestCase):
    def test_a_member_at_another_offset_is_found(self):
        rvas, starts, ours, theirs, sibling = setup(
            [body(1), body(2)], [body(5), body(2, offset=0x24), body(6)])
        got = by_shape(rvas, ours, theirs, sibling, [rvas[1]])
        self.assertEqual(got[rvas[1]].rva, starts[1])
        self.assertEqual(got[rvas[1]].confidence, search.LIKELY)

    def test_a_long_shape_found_once_is_sure(self):
        rvas, starts, ours, theirs, sibling = setup(
            [body(2, 80)], [body(5), body(2, 80, 0x18)])
        got = by_shape(rvas, ours, theirs, sibling, rvas)
        self.assertEqual(got[rvas[0]].confidence, search.SURE)

    def test_a_short_function_is_never_claimed(self):
        rvas, starts, ours, theirs, sibling = setup(
            [body(2, search.MIN_INSTRUCTIONS - 1)],
            [body(2, search.MIN_INSTRUCTIONS - 1, 0x18)])
        self.assertEqual(by_shape(rvas, ours, theirs, sibling, rvas,
                                  {rvas[0] + 0x40: starts[0] + 0x40}), {})

    def test_a_middling_one_needs_a_neighbour(self):
        size = search.MIN_INSTRUCTIONS + 2
        rvas, starts, ours, theirs, sibling = setup(
            [body(1), body(2, size)], [body(1), body(2, size, 0x18)])
        self.assertEqual(by_shape(rvas, ours, theirs, sibling, [rvas[1]]), {})
        got = by_shape(rvas, ours, theirs, sibling, [rvas[1]],
                       {rvas[0]: starts[0]})
        self.assertEqual(got[rvas[1]], search.Hit(
            starts[1], "shape, beside its neighbour", search.SURE))

    def test_two_places_without_a_neighbour_are_no_hit(self):
        rvas, _starts, ours, theirs, sibling = setup(
            [body(2)], [body(2, offset=0x18), body(5), body(2, offset=0x1C)])
        self.assertEqual(by_shape(rvas, ours, theirs, sibling, rvas), {})

    def test_a_place_with_another_function_s_bytes_is_not_offered(self):
        rvas, starts, ours, theirs, sibling = setup(
            [body(2)], [body(5), body(2, offset=0x18)])
        wanted = {rvas[0]: search.tokens(ours.insns(rvas[0]))}
        self.assertEqual(search.by_shape(
            wanted, Counter(wanted.values()),
            search.ShapeIndex(sibling, theirs), search.Neighbours({}),
            {starts[1]}), {})

    def test_twins_side_by_side_keep_their_order(self):
        twins = [body(1), body(2, offset=0x10), body(2, offset=0x14)]
        rvas, starts, ours, theirs, sibling = setup(
            twins, [body(1), body(2, offset=0x20), body(2, offset=0x24)])
        got = by_shape(rvas, ours, theirs, sibling, rvas[1:],
                       {rvas[0]: starts[0]})
        self.assertEqual([got[r].rva for r in rvas[1:]], starts[1:])


class ContentSearchTests(unittest.TestCase):
    def find(self, here, there, missing, anchors=None, taken=()):
        rvas, starts, ours, theirs, _sibling = setup(here, there)
        got = search.by_content(
            [rvas[i] for i in missing], ours, theirs,
            search.ContentIndex(rvas, ours),
            search.ContentIndex(starts, theirs),
            search.Neighbours({rvas[a]: starts[b]
                               for a, b in (anchors or {}).items()}),
            {starts[i] for i in taken})
        return {rvas.index(r): (starts.index(h.rva), h.confidence)
                for r, h in got.items()}

    def revised(self, seed: int, count: int = 70) -> bytes:
        """The body with two more instructions in the middle."""
        data = body(seed, count)
        cut = sum(i.size for i in shape.decode(data, 0, (1, 2), 30))
        return data[:cut] + b"\x46\x47" + data[cut:]

    def test_a_revision_is_found(self):
        got = self.find([body(1), body(2, 70)],
                        [body(4), self.revised(2), body(5)], [1])
        self.assertEqual(got, {1: (1, search.SURE)})

    def test_nothing_is_claimed_when_it_is_not_there(self):
        self.assertEqual(self.find([body(1), body(2, 70)],
                                   [body(4, 70), body(5, 70)], [1]), {})

    def test_a_place_that_is_taken_is_not_offered(self):
        self.assertEqual(self.find([body(2, 70)], [self.revised(2)], [0],
                                   taken=(0,)), {})

    def test_the_place_of_a_nearer_relative_is_not_claimed(self):
        # function 1 is a distant twin of function 0, whose copy this is
        twin = self.revised(2)
        self.assertEqual(self.find([body(2, 70), twin], [body(2, 70)], [1]), {})


class ExtentTests(unittest.TestCase):
    """What ends a function whose size nobody states."""

    def decode(self, text: str):
        return shape.decode(bytes.fromhex(text), 0x401000, (0x401000, 0x700000))

    def test_natural_end_cuts_at_fill_after_the_last_return(self):
        # je over the first ret; the next function follows the fill
        insns = self.decode("7403" "33c0" "c3" "b801000000" "c3" + "cc" * 5
                            + "55" "c3")
        self.assertEqual(codes.natural_end(insns, 0x401000, 0x401012), 0x401010)

    def test_natural_end_needs_fill_and_a_following_start(self):
        tight = self.decode("c3" "55" "c3")
        self.assertEqual(codes.natural_end(tight, 0x401000, 0x401003), 0x401003)
        alone = self.decode("c3" "cc" "cc")
        self.assertEqual(codes.natural_end(alone, 0x401000, 0x401003), 0x401003)

    def test_natural_end_accepts_long_fill_before_an_unaligned_start(self):
        insns = self.decode("c3" + "cc" * 20 + "ff2500305000")
        self.assertEqual(codes.natural_end(insns, 0x401000, 0x40101B), 0x401015)

    def test_overruns_sees_a_conditional_branch_past_the_end(self):
        self.assertFalse(codes.overruns(self.decode("7402" "c3"), 0x401010))
        self.assertTrue(codes.overruns(self.decode("0f8400010000" "c3"),
                                       0x401010))
        self.assertFalse(codes.overruns(self.decode("e900010000"), 0x401010))

    def test_the_alignment_in_front_of_a_table_is_no_code(self):
        # jmp [eax*4+table]; ret; lea ecx,[ecx+0]; table
        data = bytes.fromhex("ff2485" "0b104000" "c3" "8d4900"
                             "07104000" "07104000")
        image = Image([data])
        got = Codes(image, {0x1000: len(data)}, []).insns(0x1000)
        self.assertEqual([i.size for i in got], [7, 1])


if __name__ == "__main__":
    unittest.main()
