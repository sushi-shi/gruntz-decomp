from __future__ import annotations

import unittest

from gruntz.sibling.mask import make_pattern
from gruntz.sibling.tables import Gap, align, correspond, place


def body(seed: int, size: int = 40) -> bytes:
    """A distinct function body: no two seeds share 24 bytes in a row."""
    return bytes((seed * 37 + i * (seed % 7 + 3)) & 0xFF for i in range(size))


def pattern(data: bytes):
    return make_pattern(data, bytearray(len(data)))


def layout(bodies: list[bytes], base: int = 0x1000) -> tuple[bytes, list[int]]:
    """The bodies laid out 16-aligned with INT3 fill: (text, start RVAs)."""
    text, starts = bytearray(), []
    for data in bodies:
        starts.append(base + len(text))
        text += data + b"\xcc" * (-len(data) % 16 or 16)
    return bytes(text), starts


class CorrespondTests(unittest.TestCase):
    def test_single_hits_anchor_and_a_missing_body_has_none(self):
        retail = [body(1), body(2), body(3)]
        _text, rvas = layout(retail)
        sibling, placed = layout([body(9), body(1), body(8, 72), body(3)])
        hits, anchors, weak = correspond(rvas, [pattern(b) for b in retail],
                                         sibling, 0x1000)
        self.assertEqual(anchors, {0: placed[1], 2: placed[3]})
        self.assertEqual(hits[1], [])
        self.assertEqual(weak, {})

    def test_duplicate_body_takes_the_copy_its_neighbour_predicts(self):
        retail = [body(1), body(5), body(2), body(5), body(3)]
        _text, rvas = layout(retail)
        sibling, placed = layout([body(7, 200)] + retail)     # all shifted
        hits, anchors, _weak = correspond(rvas, [pattern(b) for b in retail],
                                          sibling, 0x1000)
        self.assertEqual(len(hits[1]), 2)
        self.assertEqual(anchors[1], placed[2])
        self.assertEqual(anchors[3], placed[4])

    def test_duplicate_body_without_a_matching_prediction_stays_open(self):
        retail = [body(1), body(5)]
        _text, rvas = layout(retail)
        # both copies sit far from where body(1) predicts the second function
        sibling, _placed = layout([body(1), body(7, 300), body(5), body(5)])
        hits, anchors, _weak = correspond(rvas, [pattern(b) for b in retail],
                                          sibling, 0x1000)
        self.assertEqual(len(hits[1]), 2)
        self.assertNotIn(1, anchors)

    def test_short_body_is_weak_evidence_never_an_anchor(self):
        short = b"\x8b\x41\x04\xc3"
        retail = [body(1), short, body(2)]
        _text, rvas = layout(retail)
        sibling, placed = layout([body(6, 64)] + retail)
        hits, anchors, weak = correspond(rvas, [pattern(b) for b in retail],
                                         sibling, 0x1000)
        self.assertEqual(hits[1], [])
        self.assertNotIn(1, anchors)
        self.assertEqual(weak, {1: placed[2]})


class GapTests(unittest.TestCase):
    def test_each_neighbour_predicts_by_its_own_distance(self):
        gap = Gap((0x1000, 0x5000), (0x1100, 0x5140))
        self.assertEqual(gap.predict(0x1040), [0x5040, 0x5080])
        self.assertEqual(Gap(None, (0x1100, 0x5140)).predict(0x1040), [0x5080])
        self.assertEqual(Gap(None, None).predict(0x1040), [])

    def test_bounded_needs_both_neighbours_in_order_and_near(self):
        self.assertTrue(Gap((0x1000, 0x5000), (0x1100, 0x5140)).bounded)
        self.assertFalse(Gap(None, (0x1100, 0x5140)).bounded)
        self.assertFalse(Gap((0x1000, 0x5000), (0x1100, 0x4000)).bounded)
        self.assertFalse(Gap((0x1000, 0x5000), (0x1100, 0x9000)).bounded)


class AlignTests(unittest.TestCase):
    def test_pairs_keep_order_and_skip_what_resembles_nothing(self):
        left, right = "abcd", "xacd"
        pairs = align(lambda i, j: 1.0 if left[i] == right[j] else 0.0, 4, 4)
        self.assertEqual(pairs, {0: 1, 2: 2, 3: 3})

    def test_a_crossing_pair_loses_to_the_better_total(self):
        score = {(0, 1): 0.9, (1, 0): 0.6, (1, 1): 0.5}
        pairs = align(lambda i, j: score.get((i, j), 0.0), 2, 2)
        self.assertEqual(pairs, {0: 1})

    def test_scores_at_or_below_the_floor_pair_nothing(self):
        self.assertEqual(align(lambda i, j: 0.3, 3, 3, floor=0.3), {})


class PlaceTests(unittest.TestCase):
    RETAIL = [0x1000, 0x1040, 0x1080, 0x10C0, 0x1100]
    GAP = Gap((0x1000, 0x5000), (0x1100, 0x5140))

    def never(self, _a: int, _b: int) -> float:
        self.fail("no resemblance score is needed here")

    def test_anchored_when_both_neighbours_agree_on_a_known_start(self):
        gap = Gap((0x1000, 0x5000), (0x1100, 0x5100))
        got = place([0x1080], gap, self.RETAIL,
                    [0x5000, 0x5040, 0x5080, 0x50C0, 0x5100], self.never)
        self.assertEqual(got, {0x1080: (0x5080, "anchored")})

    def test_order_pairs_equal_counts_when_resemblance_agrees(self):
        # the middle function grew by 0x40: neighbours disagree, order decides
        sibling = [0x5000, 0x5040, 0x5080, 0x5100, 0x5140]
        resembles = {(0x1040, 0x5040), (0x1080, 0x5080), (0x10C0, 0x5100)}
        got = place([0x1080, 0x10C0], self.GAP, self.RETAIL, sibling,
                    lambda a, b: 0.9 if (a, b) in resembles else 0.1)
        self.assertEqual(got, {0x1080: (0x5080, "order"),
                               0x10C0: (0x5100, "order")})

    def test_order_gives_the_leftover_slot_to_a_rewritten_function(self):
        sibling = [0x5000, 0x5040, 0x5080, 0x5100, 0x5140]
        resembles = {(0x1040, 0x5040), (0x10C0, 0x5100)}
        got = place([0x1080], self.GAP, self.RETAIL, sibling,
                    lambda a, b: 0.9 if (a, b) in resembles else 0.0)
        self.assertEqual(got, {0x1080: (0x5080, "order")})

    def test_similar_when_the_sibling_gained_a_function(self):
        sibling = [0x5000, 0x5020, 0x5040, 0x5080, 0x5100, 0x5140]
        resembles = {(0x1040, 0x5040), (0x1080, 0x5080), (0x10C0, 0x5100)}
        got = place([0x1080], self.GAP, self.RETAIL, sibling,
                    lambda a, b: 0.8 if (a, b) in resembles else 0.0)
        self.assertEqual(got, {0x1080: (0x5080, "similar")})

    def test_unplaced_when_counts_differ_and_nothing_resembles(self):
        sibling = [0x5000, 0x5040, 0x5100, 0x5140]
        resembles = {(0x1040, 0x5040), (0x10C0, 0x5100)}
        got = place([0x1080], self.GAP, self.RETAIL, sibling,
                    lambda a, b: 0.8 if (a, b) in resembles else 0.0)
        self.assertEqual(got, {0x1080: (None, "")})

    def test_equal_counts_out_of_step_do_not_fall_back_to_order(self):
        # one sibling function vanished and another appeared: pairs shift
        sibling = [0x5000, 0x5040, 0x5080, 0x50C0, 0x5140]
        resembles = {(0x1080, 0x5040), (0x10C0, 0x5080)}
        got = place([0x1040, 0x1080], self.GAP, self.RETAIL, sibling,
                    lambda a, b: 0.8 if (a, b) in resembles else 0.0)
        self.assertEqual(got, {0x1040: (None, ""),
                               0x1080: (0x5040, "similar")})

    def test_unbounded_gap_takes_the_best_start_near_the_prediction(self):
        gap = Gap((0x1000, 0x5000), None)            # last function listed
        sibling = [0x5000, 0x5040, 0x5090, 0x9000]
        scores = {0x5040: 0.55, 0x5090: 0.8, 0x9000: 1.0}
        got = place([0x1080], gap, self.RETAIL, sibling,
                    lambda _a, b: scores.get(b, 0.0))
        self.assertEqual(got, {0x1080: (0x5090, "similar")})

    def test_unbounded_gap_rejects_a_weak_resemblance(self):
        gap = Gap((0x1000, 0x5000), None)
        got = place([0x1080], gap, self.RETAIL, [0x5000, 0x5080],
                    lambda _a, _b: 0.4)
        self.assertEqual(got, {0x1080: (None, "")})


if __name__ == "__main__":
    unittest.main()
