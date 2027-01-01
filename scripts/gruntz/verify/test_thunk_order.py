"""The thunk-table rule, the decorated-name reader and the judgement on them."""

import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.core import tsv
from gruntz.graph.archives import Module, search
from gruntz.tool import ToolError
from gruntz.verify import thunk_bounds as narrow
from gruntz.verify import thunk_order as order
from gruntz.verify import thunk_pairs
from gruntz.verify import thunk_probe as probe
from gruntz.verify import thunk_words
from gruntz.verify.thunk_order import Parts, Survey, Thunk


def dtor(name: str) -> str:
    return f"??1{name}@@UAE@XZ"


def method(owner: str, name: str = "Foo", type_: str = "QAEHXZ") -> str:
    return f"?{name}@{owner}@@{type_}"


def world(names, *, buckets=2000, wrong=None, libraries=(), bounds=order.PROVEN):
    """A table laid out as the linker would for `names` in `buckets` buckets;
    `wrong` maps a name to what WE call that function. Classes with a virtual
    destructor count as named by RTTI."""
    wrong = wrong or {}
    laid = sorted(names, key=lambda n: order.bucket(order.symbol_hash(n), buckets))
    rvas = {name: 0x10000 + 0x100 * k for k, name in enumerate(sorted(set(names)))}
    functions = {rvas[n]: (wrong.get(n, n), "probe") for n in rvas}
    rtti = {order.split(n).scope for n in names if n.startswith("??1")}
    table = order.build([(0x1005 + 5 * k, rvas[n]) for k, n in enumerate(laid)],
                        functions, rtti, set(libraries), bounds)
    return table, rvas


CLASSES = [f"CKnown{k}" for k in range(300)]
KNOWN = [dtor(name) for name in CLASSES]


class Rule(unittest.TestCase):
    def test_the_hash_is_the_linkers(self):
        # worked by hand: 'A' is 0x41; h = 0x41 * 0x40001, then the next byte
        first = 0x41 * 0x40001
        self.assertEqual(order.symbol_hash("A"), first % 0x1ECA9D3B)
        second = (first + (first ^ (first >> 1)) + 0x42 * 0x40001) & 0xFFFFFFFF
        self.assertEqual(order.symbol_hash("AB"), second % 0x1ECA9D3B)
        # bytes above 127 are negative
        self.assertEqual(order.symbol_hash("\xff"),
                         (-0x40001 & 0xFFFFFFFF) % 0x1ECA9D3B)

    def test_a_split_bucket_uses_one_more_bit(self):
        self.assertEqual(order.bucket(5, 1024), 5)
        self.assertEqual(order.bucket(1024 + 5, 1024), 5)
        self.assertEqual(order.bucket(1024 + 5, 1030), 1024 + 5)
        self.assertEqual(order.bucket(1024 + 6, 1030), 6)
        self.assertEqual(order.bucket(2048 + 5, 1030), 5)

    def test_the_table_grows_past_three_and_a_sixteenth_symbols_a_bucket(self):
        self.assertEqual(order.table_size(0), 0x400)
        self.assertEqual(order.table_size(1024 * 49 // 16 - 1), 1024)
        self.assertEqual(order.table_size(1024 * 49 // 16), 1025)
        for symbols in (5000, 12465, 40000):
            size = order.table_size(symbols)
            self.assertLessEqual(symbols * 16 // size, 48)
            self.assertGreater(symbols * 16 // (size - 1), 48)

    def test_a_table_size_bounds_the_number_of_symbols(self):
        for size in (1025, 4027, 4042):
            low, high = order.symbols_for(size)
            self.assertEqual({order.table_size(n) for n in range(low, high + 1)}, {size})
            self.assertNotEqual(order.table_size(low - 1), size)
            self.assertNotEqual(order.table_size(high + 1), size)

    def test_one_bucket_holds_the_latest_name_first(self):
        seen, pair = {}, None
        for k in range(9000):
            at = order.bucket(order.symbol_hash(f"_f{k}"), 1024)
            if at in seen:
                pair = seen[at], f"_f{k}"
                break
            seen[at] = f"_f{k}"
        early, late = pair
        self.assertEqual(order.table_order([early, late]), [late, early])
        self.assertEqual(order.table_order([late, early]), [early, late])
        # a later mention does not move a name
        self.assertEqual(order.table_order([early, late, early]), [late, early])

    def test_an_object_enters_definitions_before_references(self):
        first = Module("a", (("U", "_used"), ("D", "_made"), ("W", "_weak")), ("_inc",))
        second = Module("b", (("D", "_used"), ("U", "_made"), ("D", "_new")))
        state = search([first, second], [], lambda _name: None, entry="_entry")
        self.assertEqual(list(state.externals),
                         ["_inc", "_made", "_used", "_weak", "_new", "_entry"])


class OwnLink(unittest.TestCase):
    names = [f"_f{k}" for k in range(200)]

    def _table(self):
        rvas = {name: 0x100 * (k + 1) for k, name in enumerate(self.names)}
        return rvas, [rvas[n] for n in order.table_order(self.names)]

    def test_a_table_in_the_rules_order_is_reproduced(self):
        rvas, jumps = self._table()
        proof = order.compare_own(self.names, set(self.names), jumps, rvas)
        self.assertTrue(proof.holds)
        self.assertEqual((proof.same, proof.slots), (200, 200))

    def test_two_swapped_jumps_break_the_proof(self):
        rvas, jumps = self._table()
        jumps[3], jumps[150] = jumps[150], jumps[3]
        proof = order.compare_own(self.names, set(self.names), jumps, rvas)
        self.assertFalse(proof.holds)
        self.assertEqual(proof.same, 198)
        self.assertIn("slot 3", proof.first)

    def test_a_missing_jump_breaks_the_proof(self):
        rvas, jumps = self._table()
        proof = order.compare_own(self.names, set(self.names), jumps[:-1], rvas)
        self.assertFalse(proof.holds)

    def test_nothing_compared_is_no_proof(self):
        self.assertFalse(order.compare_own([], set(), [], {}).holds)
        self.assertFalse(order.Proof(0, 0, 0, 0, "no image").holds)


class Names(unittest.TestCase):
    CASES = {
        "?Select@CGrunt@@QAEHXZ": Parts("Select", "CGrunt", "QAEHXZ"),
        "?Free@@YAXPAX@Z": Parts("Free", "", "YAXPAX@Z"),
        "??0CRect@@QAE@HHHH@Z": Parts("?0", "CRect", "QAE@HHHH@Z"),
        "??_GCWnd@@UAEPAXI@Z": Parts("?_G", "CWnd", "UAEPAXI@Z"),
        "?Get@Inner@COuter@@SAHXZ": Parts("Get", "Inner@COuter", "SAHXZ"),
        "??0?$CArray@PAUROW@@PAU1@@@QAE@XZ":
            Parts("?0", "?$CArray@PAUROW@@PAU1@", "QAE@XZ"),
        "??A?$zDArray@P8CUserLogic@@AEHXZ@@QAEHH@Z":
            Parts("?A", "?$zDArray@P8CUserLogic@@AEHXZ", "QAEHH@Z"),
    }

    def test_split_and_join_are_inverse(self):
        for name, parts in self.CASES.items():
            with self.subTest(name=name):
                self.assertEqual(order.split(name), parts)
                self.assertEqual(order.join(parts), name)
        self.assertIsNone(order.split("_WinMain@16"))

    def test_owner_and_kind(self):
        self.assertEqual(order.owner("?Get@Inner@COuter@@SAHXZ"), "COuter::Inner")
        self.assertEqual(order.owner("??0?$CArray@PAUROW@@PAU1@@@QAE@XZ"), "CArray<>")
        self.assertEqual(order.owner("?Free@@YAXPAX@Z"), "")
        self.assertEqual(order.kind("?Get@C@@SAHXZ"), "static member")
        self.assertEqual(order.kind("?Get@C@@UAEHXZ"), "member function")
        self.assertEqual(order.kind("?Free@@YAXPAX@Z"), "free function")
        self.assertEqual(order.kind("??0C@@QAE@XZ"), "constructor")
        self.assertEqual(order.kind("_WinMain@16"), "C function")

    def test_respell(self):
        name = "?Select@CGrunt@@QAEHXZ"
        self.assertEqual(order.respell(name, "Pick"), "?Pick@CGrunt@@QAEHXZ")
        self.assertEqual(order.respell(name, "CUnit::Pick"), "?Pick@CUnit@@QAEHXZ")
        self.assertEqual(order.respell(name, "?X@@YAXXZ"), "?X@@YAXXZ")
        self.assertEqual(order.respell("??0CGrunt@@QAE@XZ", "CUnit::CUnit"),
                         "??0CUnit@@QAE@XZ")

    def test_rename_touches_whole_names_only(self):
        name = "?Add@CList@@QAEXPAVCItem@@W4CItemKind@@@Z"
        self.assertEqual(order.rename(name, "CItem", "CNode"),
                         "?Add@CList@@QAEXPAVCNode@@W4CItemKind@@@Z")
        self.assertEqual(order.rename(name, "CItemKind", "Kind"),
                         "?Add@CList@@QAEXPAVCItem@@W4Kind@@@Z")
        self.assertEqual(order.rename("??1CList@@QAE@XZ", "CList", "CVec"),
                         "??1CVec@@QAE@XZ")
        self.assertIsNone(order.mentions(name, "Item"))
        self.assertEqual(order.rename(name, "Missing", "X"), name)


class Signatures(unittest.TestCase):
    def test_read_and_spelled_back(self):
        for text in ("UAEHHH@Z", "QAEXXZ", "UAE?AW4Kind@@XZ", "SAPAV1@PAV1@@Z",
                     "YAHPADPBD1@Z", "QAAXPBDZZ", "UBE_N_NH@Z", "QAEXABVCString@@0H@Z",
                     "YGHPAUHWND__@@IIJ@Z"):
            with self.subTest(text=text):
                found = order.signature(text)
                self.assertIsNotNone(found)
                self.assertEqual(order.spell(found), text)
        # an argument number is written out in the reading
        self.assertEqual(order.signature("YAHPADPBD1@Z").parameters,
                         ("PAD", "PBD", "PBD"))

    def test_what_it_does_not_read_is_refused(self):
        for text in ("QAEXP6AXH@Z@Z", "QAEXV?$CArray@HH@@@Z", "garbage", "UAEH"):
            self.assertIsNone(order.signature(text), text)

    def test_variations_change_so_many_types(self):
        found = order.signature("UAEHH@Z")
        texts = {order.spell(v) for v in order.variations(found, 1)}
        self.assertIn("UAEHH@Z", texts)
        self.assertIn("UAEHJ@Z", texts)
        self.assertIn("UAEXH@Z", texts)
        self.assertIn("MAEHH@Z", texts)
        self.assertIn("UBEHH@Z", texts)
        self.assertNotIn("UAEXJ@Z", texts)
        self.assertNotIn("QAEHH@Z", texts)        # not virtual: another mangling
        self.assertIn("UAEXJ@Z", {order.spell(v) for v in order.variations(found, 2)})

    def test_numbered_names_keep_their_class_types(self):
        found = order.signature("QAEXPAVCItem@@PBV1@H@Z")
        for trial in order.variations(found, 1):
            self.assertIn("PAVCItem@@", trial.parameters)


class Judgement(unittest.TestCase):
    def test_right_names_fit_and_the_table_size_is_found(self):
        names = KNOWN + [method(f"CGame{k}") for k in range(60)]
        table, _rvas = world(names)
        self.assertIn(2000, table.sizes)
        self.assertEqual(table.in_order, len(KNOWN))
        self.assertEqual(len(table.judged), 60)
        self.assertTrue(all(table.fits(t) for t in table.judged))

    def test_a_wrong_name_is_out(self):
        good = [method(f"CGame{k}") for k in range(60)]
        wrong = {name: name.replace("?Foo@", "?Invented@") for name in good[:30]}
        table, _rvas = world(KNOWN + good, wrong=wrong)
        out = [t for t in table.judged if not table.fits(t)]
        self.assertGreaterEqual(len(out), 27)       # chance lets a few through
        self.assertTrue(all(t.name in wrong.values() for t in out))

    def test_the_stated_chance_is_the_measured_one(self):
        good = [method(f"CGame{k}") for k in range(900)]
        table, _rvas = world(KNOWN + good,
                             wrong={n: n.replace("?Foo@", "?Wrong@") for n in good})
        hits = sum(table.fits(t) for t in table.judged)
        expected = sum(table.chance(t.index) for t in table.judged)
        self.assertLess(abs(hits - expected), 4 * expected ** 0.5 + 1)
        self.assertLess(abs(order.displaced(table) - expected),
                        4 * expected ** 0.5 + 1)

    def test_accepts_agrees_with_judge(self):
        table, _rvas = world(KNOWN + [method("CGame")])
        index = table.judged[0].index
        modulus, good = table.accepts(index)
        for k in range(4000):
            name = f"?N{k}@CGame@@QAEHXZ"
            self.assertEqual(order.symbol_hash(name) % modulus in good,
                             table.judge(index, name).fits, name)

    def test_not_judged_rows_never_count_as_fitting(self):
        names = KNOWN + [method("CGame")]
        jumps = [(5 * k, 0x100 * k) for k in range(1, len(names) + 1)]
        functions = {target: (name, "probe")
                     for (_stub, target), name in zip(jumps, names)}
        functions[jumps[0][1]] = ("", "")
        table = order.build(jumps + [(9999, jumps[1][1])], functions,
                            set(CLASSES), set())
        reasons = {t.reason for t in table.thunks if t.reason}
        self.assertEqual(reasons, {"no name is claimed for its target",
                                   "several jumps lead to its body"})
        for thunk in table.thunks:
            if thunk.reason:
                self.assertNotIn(thunk, table.judged)
                self.assertTrue(order.verdict_text(table, thunk)
                                .startswith("not judged: "))

    def test_without_a_proven_name_nothing_is_judged(self):
        table, _rvas = world([method(f"CGame{k}") for k in range(5)])
        self.assertEqual(table.sizes, [])
        self.assertIn("cannot be bounded", "\n".join(
            order.summary(Survey(table, []), None)))

    def test_a_deleting_destructors_two_jumps_are_told_apart(self):
        scalar, vector = "??_GCGame@@UAEPAXI@Z", "??_ECGame@@UAEPAXI@Z"
        names = KNOWN + [scalar, vector]
        laid = sorted(names, key=lambda n: order.bucket(order.symbol_hash(n), 2000))
        rvas = {name: 0x100 * (k + 1) for k, name in enumerate(names)}
        rvas[vector] = rvas[scalar]
        functions = {rvas[n]: (n, "probe") for n in names if n != vector}
        table = order.build([(5 * k, rvas[n]) for k, n in enumerate(laid)],
                            functions, {*CLASSES, "CGame"}, set())
        self.assertEqual([t.name for t in table.thunks], laid)
        self.assertEqual(table.in_order, len(names))

    def test_a_library_name_is_proven(self):
        table, _rvas = world(KNOWN + ["?Dump@CObject@@UBEXXZ"],
                             libraries=["?Dump@CObject@@UBEXXZ"])
        self.assertEqual([t.proof for t in table.thunks
                          if "Dump" in t.name], ["library"])
        self.assertEqual(table.judged, [])


class FittingBounds(unittest.TestCase):
    """Slots bounded by the names of ours that stand in order as well."""

    def setUp(self):
        # few proven names: wide slots, as retail's are
        self.known = KNOWN[:40]
        self.good = [method(f"CGame{k}") for k in range(500)]

    def world(self, wrong=None, bounds=order.FITTING):
        return world(self.known + self.good, wrong=wrong, bounds=bounds)[0]

    def wrong_name(self):
        """(the right name, a wrong one for it that fits the wide slot)."""
        wide = self.world(bounds=order.PROVEN)
        for right in self.good:
            slot = next(t for t in wide.judged if t.name == right)
            low, high = wide.window(slot.index)
            if high - low < 40:
                continue
            for k in range(3000):
                other = right.replace("?Foo@", f"?Wrong{k}@")
                found = wide.judge(slot.index, other)
                if found.fits and abs(found.bucket - wide.judge(slot.index).bucket) > 15:
                    return right, other
        self.fail("no wrong name fits a wide slot")

    def test_right_names_bound_each_other(self):
        wide, table = self.world(bounds=order.PROVEN), self.world()
        self.assertIn(2000, table.sizes)
        self.assertTrue(all(table.fits(t) for t in table.judged))
        self.assertEqual(table.run()[0], len(self.good))
        for thunk in table.judged:
            self.assertLessEqual(table.chance(thunk.index), wide.chance(thunk.index))
            self.assertEqual(table.window(thunk.index, None, order.PROVEN),
                             wide.window(thunk.index, table.size))
        self.assertLess(sum(table.chance(t.index) for t in table.judged) * 5,
                        sum(wide.chance(t.index) for t in wide.judged))

    def test_a_wrong_name_that_fits_the_wide_slot_is_caught(self):
        right, other = self.wrong_name()
        wide, table = self.world({right: other}, order.PROVEN), self.world({right: other})
        self.assertTrue(wide.fits(wide.find(other)[0]))
        thunk = table.find(other)[0]
        self.assertFalse(table.fits(thunk))
        self.assertEqual(narrow.word(table, thunk), "suspect")
        self.assertIn("ours", narrow.resting(table, thunk))
        found = {s.thunk.name: s for s in narrow.suspects(table)}
        self.assertGreater(len(found[other].against), 1)
        # it bounds no other slot, so the right names stay in place
        self.assertEqual(set(found), {other})
        self.assertNotIn(thunk.index, table.run()[1])
        self.assertTrue(table.judge(thunk.index, right).fits)
        text = "\n".join(order.summary(Survey(table, []), None))
        self.assertIn("contradict ours: 1", text)
        self.assertRegex(text, r"against +\d+  \?Foo@")

    def test_of_two_that_exclude_each_other_neither_is_believed(self):
        wide = self.world(bounds=order.PROVEN)
        one, two = next((a.name, b.name) for a, b in zip(wide.judged, wide.judged[9:])
                        if wide.window(a.index) == wide.window(b.index)
                        and wide.judge(a.index).bucket < wide.judge(b.index).bucket)
        swapped = {one: two, two: one}
        table = world([*self.known, one, two], wrong=swapped, bounds=order.FITTING)[0]
        self.assertEqual({s.thunk.name for s in narrow.suspects(table)}, set(swapped))

    def test_a_name_outside_the_wide_slot_rests_on_proven_names(self):
        right = self.good[0]
        table = self.world({right: method("CGame0", "Elsewhere")})
        thunk = table.find("CGame0::Elsewhere")[0]
        if table.fits(thunk, order.PROVEN):
            self.skipTest("the invented name fits by chance")
        self.assertEqual(narrow.word(table, thunk), "OUT")
        self.assertNotIn("ours", narrow.resting(table, thunk))

    def test_words_use_the_narrow_slots_and_leave_the_group_out(self):
        right, other = self.wrong_name()
        for bounds in (order.PROVEN, order.FITTING):
            table = self.world({right: other}, bounds)
            aim = thunk_words.Aim(table.find(other)[0])
            words = ["Foo", *(f"Word{k}" for k in range(5000))]
            result = thunk_words.search(table, [aim], words)
            self.assertIn("Foo", [hit.word for hit in result.hits])
            if bounds == order.PROVEN:
                wide = result
        self.assertLess(len(result.hits) * 2, len(wide.hits))
        self.assertLess(result.expected * 2, wide.expected)
        self.assertIn("between proven names", "\n".join(
            thunk_words.report(table, [result], len(words))))
        # two functions asked together do not bound each other
        mates = frozenset(t.index for t in table.judged[:2])
        _modulus, alone = table.accepts(table.judged[0].index)
        _modulus, both = table.accepts(table.judged[0].index, mates)
        self.assertLessEqual(alone, both)

    def test_the_table_file_has_both_slots(self):
        table = self.world()
        found = Survey(table, [(0x9000, "?f@@YAXXZ", "other", "library object")])
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "t.tsv"
            order.write_tsv(path, found)
            _banner, header, rows = tsv.read(path)
        self.assertEqual(header[-4:], narrow.COLUMNS)
        ours = [row for row in rows if row["slot"] and not row["note"].startswith("proven")]
        for row in ours:
            self.assertLessEqual(int(row["wide_low"]), int(row["low"]))
            self.assertLessEqual(int(row["high"]), int(row["wide_high"]))
        self.assertTrue(any("ours" in row["bounds"] for row in ours))

    def test_a_proven_name_out_of_place_names_the_type_that_is_ours(self):
        right = ["?Push@CGame1@@QAEHPAUReal@@@Z", "?Pop@CGame2@@QAEHH@Z",
                 "?Add@CGame2@@QAEHH@Z", "?Add@CGame2@@QAEHJ@Z"]
        ours = {right[0]: "?Push@CGame1@@QAEHPAUInvented@@@Z",
                right[1]: "?Pop@CGame2@@QAEXH@Z",
                right[3]: "?Add@CGame2@@QAEXM@Z"}
        table = world(self.known + right, wrong=ours, bounds=order.FITTING)[0]
        rows = {"CGame1::Push": ("proven", "ours"), "CGame2::Pop": ("proven", "ours"),
                "CGame2::Add": ("proven", "ours"),
                "CGame1": ("proven", "ours"), "CGame2": ("auto:rtti", "rtti"),
                "Invented": ("pending", "ours")}
        found = dict((t.name, reason) for t, reason in narrow.misplaced(table, rows))
        self.assertEqual(found[ours[right[0]]], "still a name of ours: Invented")
        self.assertIn("no type of ours", found[ours[right[1]]])
        self.assertIn("shared with an overload", found[ours[right[3]]])


class Pairs(unittest.TestCase):
    """The order inside the buckets, which each name's own slot does not show."""

    def setUp(self):
        # the linker meets the destructors first, then the methods as listed
        self.methods = [method(f"COwn{k}") for k in range(900)]
        self.met = {name: k for k, name in enumerate([*KNOWN, *self.methods])}
        names = sorted([*KNOWN, *self.methods], key=lambda name: (
            order.bucket(order.symbol_hash(name), 2000), -self.met[name]))
        self.rvas = {name: 0x10000 + 0x100 * k for k, name in enumerate(names)}
        self.jumps = [(0x1005 + 5 * k, self.rvas[n]) for k, n in enumerate(names)]

    def table(self, wrong=None):
        functions = {rva: ((wrong or {}).get(name, name), "probe")
                     for name, rva in self.rvas.items()}
        table = order.build(self.jumps, functions, set(CLASSES), set())
        # one size: a name near the end can fall in another bucket under others
        table.sizes = [2000]
        met = {(wrong or {}).get(name, name): at for name, at in self.met.items()}
        return table, met

    def test_the_right_names_contradict_nothing(self):
        table, met = self.table()
        self.assertEqual(thunk_pairs.pairs(table, met), [])

    def test_the_growth_is_counted_over_names_that_are_wrong(self):
        self.assertEqual(thunk_pairs.grown([5, 3, 4, 1, 9, 9]), [0, 0, 1, 1, 2, 2])

    def test_a_wrong_name_that_fits_its_slot_is_found(self):
        table, met = self.table()
        caught = missed = 0
        for thunk in table.judged[::30]:
            for k in range(4000):
                name = method(f"CWrong{k}")
                if not table.judge(thunk.index, name).fits:
                    continue
                wrong = thunk_pairs.pairs(table, met, {thunk.index: name})
                caught += bool(wrong)
                missed += not wrong
                # a contradiction always involves the name that is wrong
                self.assertTrue(all(thunk in pair[:2] for pair in wrong))
                break
        self.assertGreater(caught, missed)

    def test_the_name_in_most_pairs_leads(self):
        table, met = self.table()
        a, b, c = table.judged[:3]
        wrong = [thunk_pairs.Pair(a, b, 1), thunk_pairs.Pair(b, c, 1)]
        self.assertEqual([t for t, _against in thunk_pairs.by_name(wrong)], [b, a, c])
        self.assertIn("2 pairs", thunk_pairs.count_line(wrong))


class Tools(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.right = [method(name, "OnKey", "UAEHHJ@Z") for name in CLASSES[:9]]
        cls.ours = {n: n.replace("HHJ@Z", "HHH@Z") for n in cls.right}
        cls.table, cls.rvas = world(KNOWN + cls.right, wrong=cls.ours)

    def test_a_shared_signature_is_solved(self):
        thunk = self.table.find(f"{CLASSES[0]}::OnKey")[0]
        tested, tried, hits = order.solve(self.table, thunk, 1)
        self.assertEqual(tested, 9)
        self.assertGreater(tried, 50)
        self.assertEqual(hits[0], (9, self.right[0]))
        text = "\n".join(order.solve_lines(self.table, thunk, 1))
        self.assertIn("9 of 9 fit", text)
        self.assertIn(self.right[0], text)

    def test_a_shared_name_is_solved_from_a_word_list(self):
        wrong = {n: n.replace("?OnKey@", "?Pressed@") for n in self.right}
        table, _rvas = world(KNOWN + self.right, wrong=wrong)
        thunk = table.find(f"{CLASSES[0]}::Pressed")[0]
        _tested, tried, hits = order.solve(table, thunk, 0,
                                           ["Alpha", "OnKey", "OnChar"])
        self.assertEqual(tried, 3 * 6)          # words by access and constness
        self.assertEqual([name for fits, name in hits if fits == 9], [self.right[0]])

    def test_hits_that_are_not_printed_are_in_a_file(self):
        thunk = self.table.find(f"{CLASSES[0]}::OnKey")[0]
        _tested, _tried, hits = order.solve(self.table, thunk, 1)
        with tempfile.TemporaryDirectory() as folder, \
                mock.patch("gruntz.core.paths.BUILD", Path(folder)):
            text = "\n".join(order.solve_lines(self.table, thunk, 1, top=len(hits)))
            self.assertNotIn("all of them in", text)
            for _fits, name in hits:
                self.assertIn(name, text)
            text = "\n".join(order.solve_lines(self.table, thunk, 1, top=0))
            path = Path(text.partition("all of them in ")[2].split("\n")[0])
            _banner, _header, rows = tsv.read(path)
        self.assertEqual([(int(row["fits"]), row["name"]) for row in rows], hits)

    def test_a_candidate_is_tried_on_the_whole_family(self):
        thunk = self.table.find(self.ours[self.right[3]])[0]
        text = "\n".join(order.try_names(self.table, thunk, [("", self.right[3])]))
        self.assertIn("in 9 classes: 9 fit", text)

    def test_rename_counts_before_and_after(self):
        right = [f"?Take@{name}@@QAEXPAVCUnit@@@Z" for name in CLASSES[:20]]
        table, _rvas = world(KNOWN + right, wrong={
            n: n.replace("CUnit", "CThing") for n in right})
        text = order.rename_lines(table, "CThing", "CUnit")[0]
        self.assertIn("20 function(s) mention it", text)
        self.assertIn("20 as CUnit", text)
        self.assertIn("no retail jump", order.rename_lines(table, "CGone", "X")[0])

    def test_a_class_with_a_protected_section_shows(self):
        right = [method("CDlg", f"OnCommand{k}", "IAEXXZ") for k in range(12)]
        table, _rvas = world(KNOWN + right, wrong={
            n: n.replace("IAEXXZ", "QAEXXZ") for n in right})
        out = [t for t in table.judged if not table.fits(t)]   # some land close
        self.assertGreater(len(out), 6)
        ((name, tried, chance, hits),) = order.access_fits(table)
        self.assertEqual((name, tried), ("CDlg", 2 * len(out)))
        self.assertLess(chance, 1)
        self.assertLessEqual({t.name.replace("QAEXXZ", "IAEXXZ") for t in out},
                             {other for _t, _word, other in hits})
        self.assertIn("protected", "\n".join(order.access_lines(table, "CDlg")))
        self.assertEqual(len(order.access_lines(table, "CNobody")), 1)

    def test_the_summary_groups_a_repeated_member(self):
        text = "\n".join(order.summary(Survey(self.table, []), None))
        self.assertRegex(text, r"OnKey UAEHHH@Z +9 ")

    def test_window_names_the_neighbours(self):
        thunk = self.table.find(self.ours[self.right[0]])[0]
        lines = order.window_lines(self.table, thunk)
        self.assertIn("a wrong name fits", lines[1])
        self.assertTrue(any(line.startswith("  >") for line in lines))
        self.assertGreaterEqual(sum(" rtti " in line for line in lines), 1)

    def test_find_by_rva_name_and_member(self):
        name = self.right[0]
        rva = self.rvas[name]
        for wanted in (f"{rva:#x}", self.ours[name], f"{CLASSES[0]}::OnKey"):
            self.assertEqual([t.target for t in self.table.find(wanted)], [rva])
        self.assertEqual(self.table.find("CNobody::OnKey"), [])
        with self.assertRaises(SystemExit):
            order._one(self.table, "CNobody::OnKey")

    def test_candidate_specs(self):
        self.assertEqual(order.parse_candidates(["0x1000=A,B", "C::D=?x@@YAXXZ"]),
                         {"0x1000": ["A", "B"], "C::D": ["?x@@YAXXZ"]})
        for bad in ("0x1000", "=A", "0x1000="):
            with self.assertRaises(SystemExit):
                order.parse_candidates([bad])

    def test_tsv_has_every_row_and_marks_the_unjudged(self):
        found = Survey(self.table, [(0x9000, "?f@@YAXXZ", "other", "library object")])
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "t.tsv"
            self.assertEqual(order.write_tsv(path, found), len(self.table.thunks) + 1)
            _banner, _header, rows = tsv.read(path)
        self.assertEqual({row["verdict"] for row in rows}, {"fits", "out", "not judged"})
        self.assertEqual(rows[-1]["note"], "library object")

    def test_gate(self):
        good = order.Proof(5, 5, 9, 1024)
        self.assertEqual(order.gate_findings(Survey(self.table, []), good), [])
        self.assertTrue(order.gate_findings(Survey(self.table, []),
                                            order.Proof(4, 5, 9, 1024)))
        self.assertTrue(order.gate_findings(Survey(self.table, [
            (0x9000, "?f@@YAXXZ", "u", "external in our object, but retail has "
             "no jump to it")]), good))
        empty, _rvas = world([method("CGame")])
        self.assertTrue(order.gate_findings(Survey(empty, []), good))


class Words(unittest.TestCase):
    """A word list as the name of functions that do not fit."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.list = Path(folder.name) / "words"
        self.list.write_text("# verbs\nAlpha\nTarget\nOnKey\n\nOnKey\nnot a word\n")
        self.right = [method(name, "OnKey", "UAEHHJ@Z") for name in CLASSES[:6]]
        self.pair = [method("CTwo", "GetTarget", "QAEHXZ"),
                     method("CTwo", "SetTarget", "QAEXH@Z")]
        self.fine = method("CTwo", "Fine")
        ours = {n: n.replace("?OnKey@", "?Pressed@") for n in self.right}
        ours[self.pair[0]] = method("CTwo", "First", "QAEHXZ")
        ours[self.pair[1]] = method("CTwo", "Second", "QAEXH@Z")
        self.table, _rvas = world(KNOWN + self.right + self.pair + [self.fine],
                                  wrong=ours)

    def run_words(self, **options) -> str:
        return "\n".join(thunk_words.run(self.table, source=str(self.list),
                                         **options))

    def test_the_list_is_read_once_per_word(self):
        self.assertEqual(thunk_words.read_words(str(self.list)),
                         (["Alpha", "Target", "OnKey"], 1))

    def test_a_class_is_searched_where_it_does_not_fit(self):
        text = self.run_words(owner=CLASSES[0])
        self.assertIn(self.right[0], text)
        self.assertIn("now Pressed; 6 of the 6", text)
        self.assertIn("3 word(s) on 1 function(s): 3 names tried", text)
        self.assertIn("1 hit(s); unrelated names would give 0.0", text)
        self.assertNotIn("Alpha", text)
        self.assertIn("1 line(s) of the list are no identifier", text)

    def test_patterns_make_names_of_words(self):
        text = self.run_words(owner="CTwo", patterns=["Get{Word}", "Set{Word}"])
        for name in self.pair:
            self.assertIn(name, text)
        self.assertNotIn("Fine", text)
        self.assertEqual(thunk_words.expand("on_{word}", "Key"), "on_Key")
        self.assertEqual(thunk_words.expand("Is{Word}", "open"), "IsOpen")
        for bad in ("GetWord", "Get {Word}", "{Words}"):
            with self.assertRaises(SystemExit):
                thunk_words.check_pattern(bad)

    def test_together_a_word_fits_every_slot(self):
        text = self.run_words(functions=["*::Pressed"], together=True)
        self.assertIn("OnKey: fits all 6", text)
        self.assertIn("1 group(s) of 6 functions: 3 names tried", text)
        text = self.run_words(functions=["CTwo::First=Get{Word}",
                                         "CTwo::Second=Set{Word}"], together=True)
        self.assertIn("Target: fits all 2", text)
        # one wrong slot is enough to refuse a word
        text = self.run_words(functions=["*::Pressed", "CTwo::First"], together=True)
        self.assertIn("\n0 hit(s)", text)

    def test_a_class_together_takes_the_overrides_along(self):
        self.assertIn("OnKey: fits all 6",
                      self.run_words(owner=CLASSES[2], together=True))
        self.assertIn("no function out of place has an overload",
                      self.run_words(owner="CTwo", together=True))

    def test_signatures_vary_with_the_words(self):
        right = [method(name, "OnKey", "UAEHHJ@Z") for name in CLASSES[:4]]
        table, _rvas = world(KNOWN + right, wrong={
            n: method(order.owner(n), "Pressed", "UAEHHH@Z") for n in right})
        aims = thunk_words.select(table, "*::Pressed")
        self.assertEqual(thunk_words.search(table, aims, ["OnKey"]).hits, [])
        found = thunk_words.search(table, aims, ["Alpha", "OnKey"], changes=1)
        self.assertEqual([hit.word for hit in found.hits], ["OnKey"])
        self.assertLessEqual(set(right), {n for _t, n in found.hits[0].names})

    def test_the_expected_number_is_the_measured_one(self):
        aims = [thunk_words.Aim(t) for t in self.table.judged]
        words = [f"Word{k}" for k in range(3000)]
        results = [thunk_words.search(self.table, [aim], words) for aim in aims]
        expected = sum(r.expected for r in results)
        hits = sum(len(r.hits) for r in results)
        self.assertLess(abs(hits - expected), 5 * expected ** 0.5)
        text = thunk_words.verdict(hits, expected, len(words))
        self.assertIn("chance", text)
        self.assertIn("words give one chance hit here", text)

    def test_a_long_list_of_hits_goes_to_a_file(self):
        aims = [thunk_words.Aim(self.table.find("CTwo::Second")[0])]
        words = [f"Word{k}" for k in range(20000)]
        result = thunk_words.search(self.table, aims, words)
        self.assertGreater(len(result.hits), thunk_words.SHOWN)
        with tempfile.TemporaryDirectory() as folder, \
                mock.patch("gruntz.core.paths.BUILD", Path(folder)):
            text = "\n".join(thunk_words.report(self.table, [result], len(words)))
            path = Path(text.partition("every hit: ")[2].split("\n")[0])
            self.assertEqual(len(tsv.read(path)[2]), len(result.hits))

    def test_nothing_to_search(self):
        table, _rvas = world([*KNOWN, self.fine])
        self.assertIn("nothing to search", thunk_words.run(
            table, source=str(self.list), owner="CTwo")[0])
        with self.assertRaises(SystemExit):
            thunk_words.run(table, source=str(self.list), owner="CNobody")
        with self.assertRaises(SystemExit):
            thunk_words.select(table, "CNobody::Gone")


class Probe(unittest.TestCase):
    HEADERS = ("class CFwd;\nclass CBase { int a; };\n"
               "class CGrunt : public CBase {\n int m_x; };\n"
               "struct Outer { class Inner { int b; }; };\n")

    def test_parse(self):
        scopes, name, planted, access = probe.parse(
            "protected: virtual int CGrunt::Pick(CGrunt* (*f)(int), int) const;")
        self.assertEqual((scopes, name, access), (["CGrunt"], "Pick", "protected"))
        self.assertEqual(planted, "virtual int @NAME@(CGrunt* (*f)(int), int) const")
        self.assertEqual(probe.parse("void Free(void* p)")[0], [])
        for bad in ("int x", "int Foo(int"):
            with self.assertRaises(ToolError):
                probe.parse(bad)

    def test_a_member_is_planted_in_its_class(self):
        text, name, constructor = probe.plant(
            self.HEADERS, "?Pick@CGrunt@@IAEHXZ", "CGrunt* CGrunt::Pick(int) const")
        self.assertEqual((name, constructor), ("Pick", False))
        body = text[text.index("class CGrunt"):]
        self.assertRegex(body, r"^class CGrunt : public CBase \{\nprotected: "
                               r"__declspec\(dllexport\) CGrunt\* GruntzThunkProbe\(int\) "
                               r"const \{ return \*\(CGrunt\*\*\)0; \}\nprivate:")

    def test_a_nested_class_and_a_struct(self):
        text, _name, _c = probe.plant(self.HEADERS, "", "public: void Outer::Inner::F()")
        self.assertIn("class Inner {\npublic: __declspec(dllexport) void "
                      "GruntzThunkProbe() {}\nprivate:", text)
        text, _name, _c = probe.plant(self.HEADERS, "", "private: void Outer::F()")
        self.assertIn("struct Outer {\nprivate: ", text)
        self.assertIn("{}\npublic:\n class Inner", text)

    def test_a_free_function_and_a_constructor(self):
        text, name, constructor = probe.plant(self.HEADERS, "", "int __stdcall F(int)")
        self.assertTrue(text.endswith("int __stdcall GruntzThunkProbe(int) "
                                      "{ return *(int*)0; }\n"))
        self.assertFalse(constructor)
        text, name, constructor = probe.plant(self.HEADERS, "", "CGrunt::CGrunt(int)")
        self.assertTrue(constructor)
        self.assertIn("dllexport) CGrunt(int) {}", text)

    def test_what_it_cannot_plant(self):
        for bad in ("void CNone::F()", "void CFwd::F()", "CGrunt::~CGrunt()"):
            with self.assertRaises(ToolError):
                probe.plant(self.HEADERS, "", bad)

    def test_the_result_is_read_back(self):
        symbols = [".text", "?GruntzThunkProbe@CGrunt@@QAEHPAV1@@Z", "??0CGrunt@@QAE@H@Z"]
        self.assertEqual(probe.find(symbols, "Pick", ["CGrunt"], False, set()),
                         "?Pick@CGrunt@@QAEHPAV1@@Z")
        self.assertEqual(probe.find(symbols, "CGrunt", ["CGrunt"], True, set()),
                         "??0CGrunt@@QAE@H@Z")
        with self.assertRaises(ToolError):
            probe.find(symbols, "CGrunt", ["CGrunt"], True, set(symbols))


class Externals(unittest.TestCase):
    def test_kinds_owners_and_the_symbols_nobody_else_mentions(self):
        from gruntz.verify import link_externals as ext
        modules = [
            ("a", "a", (("D", "?F@@YAXXZ"), ("D", "?g_own@@3HA"), ("D", "?g_all@@3HA"),
                        ("D", "??_C@_01A@x?$AA@"), ("D", "?s_x@C@@2HA"),
                        ("U", "_malloc"), ("U", "?H@@YAXXZ"))),
            ("eng.lib(b.obj)", "b", (("D", "?H@@YAXXZ"), ("D", "?I@@YAXXZ"),
                                     ("U", "?g_all@@3HA"), ("U", "__weak"))),
            ("libc.lib(m.obj)", "", (("D", "_malloc"),))]
        names = dict.fromkeys(name for _l, _u, symbols in modules for _r, name in symbols)
        rows, rest = ext.collect(names, modules, {"a": "cmdline", "b": "archived"},
                                 {"a": {"?F@@YAXXZ"}, "b": {"?H@@YAXXZ", "?I@@YAXXZ"}})
        kinds = {row.name: (row.kind, row.linked, row.others) for row in rows}
        self.assertEqual(kinds, {
            "?F@@YAXXZ": ("function", "cmdline", 0),
            "?g_own@@3HA": ("global", "cmdline", 0),
            "?g_all@@3HA": ("global", "cmdline", 1),
            "??_C@_01A@x?$AA@": ("string literal", "cmdline", 0),
            "?s_x@C@@2HA": ("class or function static", "cmdline", 0),
            "?H@@YAXXZ": ("function", "archived", 1),
            "?I@@YAXXZ": ("function", "archived", 0)})
        self.assertEqual(sum(rest.values()), 2)
        self.assertEqual([r.name for r in ext.alone(rows, "global")], ["?g_own@@3HA"])
        self.assertIn("ours 9, retail 5 to 6 (+3 to +4)",
                      ext.report(rows, rest, (5, 6))[0])


class CommandLine(unittest.TestCase):
    def test_bad_arguments_are_refused_before_any_work(self):
        for argv in (["--rename", "OLD"], ["--try", "CGrunt::Pick"],
                     ["--candidates", "nothing"], ["--words", "list"],
                     ["--together", "--class", "CGrunt"], ["--signatures"],
                     ["--gate", "--bounds", "fitting"], ["--bounds", "ours"]):
            with contextlib.redirect_stderr(io.StringIO()), \
                    self.assertRaises(SystemExit):
                order.main(argv)


if __name__ == "__main__":
    unittest.main()
