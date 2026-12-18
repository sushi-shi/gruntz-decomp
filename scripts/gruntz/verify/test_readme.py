"""Score summaries use the same targets and extents as the denominator."""
from types import SimpleNamespace
import unittest

from gruntz.verify import readme, universe


def binding(name, size, channel="src", kind="", unit="drawing"):
    return SimpleNamespace(name=name, size=size, channel=channel, kind=kind, unit=unit)


class ScoreSummaryTests(unittest.TestCase):
    def summary(self, bindings, current, ledger):
        model = SimpleNamespace(functions=bindings)
        mods, tot = readme.collect_scores(model, current, ledger, {"drawing": "Image"})
        return mods, tot, readme.render_block(mods, universe.engine_universe(model), tot)

    def test_scored_initializers_and_unclaimed_names_do_not_count(self):
        bindings = [binding("paint", 30), binding("_$E4", 10, "src_dyninit"),
                    binding("runtime", 16, "functions_static_libs")]
        cur = {("drawing", name): 100.0 for name in
               ("paint", "_$E4", "$anon_data_digest_0", "runtime")}
        mods, tot, block = self.summary(bindings, cur, {})
        self.assertEqual(set(mods), {"Image"})
        self.assertEqual(mods["Image"]["tf"], 1)
        self.assertEqual((tot["cur"], tot["max"], tot["hist"]), (1, 1, 1))
        self.assertIn("1 / 1 functions exact (100.00%) &middot; 100.00% fuzzy", block)

    def test_retail_extents_weight_all_three_scores(self):
        bindings = [binding("wide", 30), binding("short", 10, "src_compgen")]
        cur = {("drawing", "wide"): 60, ("drawing", "short"): 100}
        ledger = {("drawing", "wide"): {"best": 80, "hist": 100}}
        mods, tot, block = self.summary(bindings, cur, ledger)
        self.assertEqual((tot["cur"], tot["max"], tot["hist"]), (1, 1, 2))
        self.assertEqual(mods["Image"]["max_weight"], 3400)
        self.assertIn("70.00% / 85.00% / 100.00% fuzzy", block)
        self.assertIn("1 / 2 functions exact (50.00%) &middot; 85.00% fuzzy", block)

    def test_unscored_and_unclaimed_targets_remain_in_denominator(self):
        bindings = [binding("live", 10), binding("absent", 10),
                    binding(None, 20, channel="", unit=None)]
        cur = {("drawing", "live"): 100}
        ledger = {("drawing", "absent"): {"best": 100, "hist": 100, "state": "absent"}}
        mods, tot, block = self.summary(bindings, cur, ledger)
        self.assertEqual(mods["Image"]["tf"], 2)
        self.assertEqual(tot["hist"], 1)
        self.assertIn("1 / 3 functions exact (33.33%) &middot; 25.00% fuzzy", block)
        self.assertIn("(unmatched)", block)
