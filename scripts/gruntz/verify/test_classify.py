"""One function is one row, whatever it is called in this build."""

import unittest
from types import SimpleNamespace
from unittest import mock

from gruntz.verify import classify, verbs

OLD, NEW = ("cimage", "$anon_data_aa_0"), ("cimage", "$anon_data_bb_0")


def row(best, cur, addr, fp="cpp:n1:file"):
    return {"best": best, "cur": cur, "hist": best, "tries": 1, "fp": fp,
            "addr": addr, "state": ""}


class PrivateHelpers(unittest.TestCase):
    """cl numbers them (`$E142`), so the comparison names them by content; a
    rename of what they refer to gives them another name at the same address."""

    def kinds(self, addr, pct=100.0, now="cpp:n1:file"):
        return [kind for kind, *_rest in classify.classify(
            {NEW: pct}, {OLD: row(100.0, 100.0, addr)}, lambda *_key: now, {NEW: 0x153800})]

    def test_the_gate_pairs_them_by_address(self):
        self.assertEqual(self.kinds(0x153800), ["RENAMED"])
        self.assertEqual(self.kinds(0x153800, pct=80.0), ["RENAMED", "DIP"])

    def test_without_the_address_they_are_a_loss_and_a_find(self):
        self.assertEqual(self.kinds(None), ["NEW", "LOST"])

    def test_the_bank_carries_the_scores(self):
        with mock.patch.object(verbs, "library_rvas", return_value=set()):
            rows, stats, reset, dropped = verbs.bank_rows(
                {NEW: 80.0}, {OLD: row(100.0, 100.0, 0x153800)},
                lambda *_key: "cpp:n1:file", {NEW: 0x153800})
        self.assertEqual((list(rows), stats["moved"], reset, dropped), ([NEW], 1, [], []))
        self.assertEqual((rows[NEW]["best"], rows[NEW]["cur"]), (100.0, 80.0))

    def test_the_address_is_read_where_retail_refers_to_it(self):
        from gruntz.walls import pairscan
        image = SimpleNamespace(image_base=0x400000, read=lambda rva, size: {
            0x153715: (0x553800).to_bytes(4, "little"),
            0x153735: (0x5538b0).to_bytes(4, "little")}.get(rva))
        sites = [(0x215, "$anon_data_bb_0", pairscan.DIR32, 0),
                 (0x225, "$anon_data_bb_0", pairscan.REL32, 0),
                 (0x235, "$anon_data_cc_0", pairscan.DIR32, 0)]
        with mock.patch.object(classify, "model_rvas",
                               lambda: {("cimage", "?Render@@YAXXZ"): 0x153700}), \
                mock.patch("gruntz.core.pe.image", lambda: image), \
                mock.patch("gruntz.delink.coffx.Obj", lambda _path: None), \
                mock.patch.object(pairscan, "NORM", mock.MagicMock()), \
                mock.patch.object(pairscan, "functions",
                                  lambda _obj: {"?Render@@YAXXZ": (1, 0x200, 0x300)}), \
                mock.patch.object(pairscan, "fn_relocs", lambda *_args: sites):
            rvas = classify.scored_rvas([NEW, ("cimage", "$anon_data_cc_0"),
                                         ("cimage", "?Other@@YAXXZ")])
        self.assertEqual(rvas, {("cimage", "?Render@@YAXXZ"): 0x153700, NEW: 0x153800,
                                ("cimage", "$anon_data_cc_0"): 0x1538b0})


if __name__ == "__main__":
    unittest.main()
