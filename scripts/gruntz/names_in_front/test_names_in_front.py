"""The pure logic of gruntz names-in-front: runs, the choice of a count, the
table round trip, the patch of the front end."""

from __future__ import annotations

import hashlib
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz import names_in_front
from gruntz.names_in_front import compiler, table, trial, verb


def found(exact_with: dict[str, set[int]], counts: int = 64,
          other: dict[str, dict[int, float]] | None = None) -> table.Found:
    """Trials in which each function is exact with the given counts and 99
    otherwise; `other` gives unfinished functions their score per count."""
    out: table.Found = {}
    for more in range(counts):
        scores = {name: 100.0 if more in fits else 99.0 for name, fits in exact_with.items()}
        for name, by_count in (other or {}).items():
            scores[name] = by_count.get(more, 90.0)
        out[more] = scores
    return out


class Runs(unittest.TestCase):
    def test_runs_and_spelling_round_trip(self):
        numbers = [3, 24, 25, 26, 40, 41]
        self.assertEqual(table.runs(numbers), [(3, 3), (24, 26), (40, 41)])
        self.assertEqual(table.spelled(numbers), "3, 24 to 26, 40 to 41")
        self.assertEqual(table.parsed(table.spelled(numbers)), numbers)
        self.assertEqual(table.spelled([]), "none")
        self.assertEqual(table.parsed("none"), [])

    def test_middle_of_the_longest_run(self):
        self.assertEqual(table.middle([1, 2, 10, 11, 12, 13, 14, 30]), 12)
        self.assertEqual(table.middle([5]), 5)
        # of two equally long runs the first
        self.assertEqual(table.middle([1, 2, 3, 7, 8, 9]), 2)

    def test_middle_prefers_a_quiet_count_of_the_same_run(self):
        numbers = list(range(10, 21))
        self.assertEqual(table.middle(numbers, frozenset({11, 17, 40})), 17)
        self.assertEqual(table.middle(numbers, frozenset({40})), 15)


class Choosing(unittest.TestCase):
    def test_no_function_turns(self):
        choice = table.Choice(found({"f": set(range(64)), "g": set()}))
        self.assertIsNone(choice.names)
        self.assertEqual(choice.never, ["g"])
        self.assertEqual(choice.apart, [])

    def test_one_function_turns(self):
        choice = table.Choice(found({"kept": set(range(64)), "f": set(range(24, 50))}))
        self.assertEqual((choice.names, choice.turns), (36, ["f"]))
        self.assertEqual(choice.fits, list(range(24, 50)))
        self.assertEqual(table.row("unit", choice),
                         {"unit": "unit", "names": "36", "fits": "24 to 49", "turns": "f"})

    def test_a_count_must_keep_what_is_exact_without_it(self):
        choice = table.Choice(found({"kept": set(range(30)), "f": set(range(24, 50))}))
        self.assertEqual(choice.fits, list(range(24, 30)))
        self.assertEqual(choice.names, 26)

    def test_no_count_keeps_everything(self):
        choice = table.Choice(found({"kept": set(range(20)), "f": set(range(24, 50))}))
        self.assertIsNone(choice.names)
        self.assertEqual(choice.blocked[24], ["kept"])
        self.assertEqual(choice.apart, ["f"])

    def test_the_count_that_turns_most(self):
        choice = table.Choice(found({"f": set(range(10, 40)), "g": set(range(30, 60))}))
        self.assertEqual((choice.fits, choice.turns), (list(range(30, 40)), ["f", "g"]))
        self.assertEqual(choice.apart, [])

    def test_functions_that_want_different_counts(self):
        choice = table.Choice(found({"f": set(range(10, 30)), "g": set(range(40, 45))}))
        self.assertEqual((choice.names, choice.turns), (19, ["f"]))
        self.assertEqual(choice.apart, ["g"])

    def test_an_unfinished_function_that_dips_moves_the_count_inside_the_run(self):
        dips = {more: 85.0 for more in range(64) if more % 2 == 0}
        choice = table.Choice(found({"f": set(range(24, 50))}, other={"u": {**dips, 0: 90.0}}))
        self.assertEqual(choice.fits, list(range(24, 50)))
        self.assertEqual((choice.names, choice.lowers), (35, []))
        all_dip = {more: 85.0 for more in range(1, 64)}
        choice = table.Choice(found({"f": set(range(24, 50))}, other={"u": all_dip}))
        self.assertEqual((choice.names, choice.lowers), (36, ["u"]))

    def test_trials_need_the_plain_source(self):
        with self.assertRaises(ValueError):
            table.Choice({3: {"f": 100.0}})

    def test_moves(self):
        self.assertFalse(table.moves({0: {"f": 99.0}, 1: {"f": 99.0}}))
        self.assertTrue(table.moves({0: {"f": 99.0}, 1: {"f": 99.5}}))

    def test_the_screen_holds_the_short_cycle_and_every_sixteenth(self):
        self.assertEqual(table.SCREEN[:17], list(range(17)))
        self.assertIn(table.PERIOD - 16, table.SCREEN)
        self.assertEqual(len(table.SCREEN), 16 + table.PERIOD // 16 - 1)


class Table(unittest.TestCase):
    def test_round_trip(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "exact" / "names-in-front.tsv"
            self.assertEqual(table.read(path), {})
            rows = [{"unit": "zeta", "names": "7", "fits": "5 to 9", "turns": "?f@@YAXXZ"},
                    {"unit": "alpha", "names": "200", "fits": "100 to 300", "turns": "?g@@YAXXZ ?h@@YAXXZ"}]
            self.assertTrue(table.write(path, rows))
            self.assertFalse(table.write(path, rows))
            self.assertEqual(list(table.read(path)), ["alpha", "zeta"])
            self.assertEqual(table.names(path), {"alpha": 200, "zeta": 7})
            self.assertEqual(table.read(path)["alpha"]["turns"].split(), ["?g@@YAXXZ", "?h@@YAXXZ"])
            self.assertTrue(table.write(path, []))
            self.assertEqual(table.read(path), {})
            self.assertEqual(table.names(path), {})
            self.assertIn("\t".join(table.COLUMNS), path.read_text())

    def test_a_count_outside_the_range_is_refused(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "t.tsv"
            for bad in ("0", str(table.PERIOD)):
                path.write_text("\t".join(table.COLUMNS) + f"\nunit\t{bad}\tnone\tf\n")
                with self.assertRaises(ValueError):
                    table.read(path)

    def test_by_table(self):
        row = {"unit": "u", "names": "7", "fits": "7", "turns": "f g"}
        self.assertEqual(table.by_table(row, {"f": 100.0, "g": 99.2, "h": 100.0}), (["f"], ["g"]))

    def test_what_match_and_build_say(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "names-in-front.tsv"
            table.write(path, [{"unit": "u", "names": "7", "fits": "7", "turns": "f g"}])
            with mock.patch.object(names_in_front, "TABLE", path):
                scores = {("u", "f"): 100.0, ("u", "g"): 99.0, ("v", "f"): 50.0}
                said = names_in_front.lines(["u", "v"], scores)
                self.assertEqual(list(said), ["u"])
                self.assertIn("1 function(s) exact only by the table: f", said["u"][0])
                self.assertIn("no longer exact with 7: g", said["u"][1])
                self.assertEqual(names_in_front.lines(["v"], scores), {})
                self.assertIn("1 unit(s) are told a count; 1 function(s)",
                              names_in_front.summary(scores)[0])


class Searching(unittest.TestCase):
    """What is saved of a search, and how it goes on."""

    class Pool:
        """Stands in for the process pool: counts what it is asked for."""

        def __init__(self):
            self.asked: list[tuple[str, int]] = []

        def map(self, _function, tasks):
            self.asked += tasks
            return [{"f": 100.0 if more >= 3 else 99.0} for _unit, more in tasks]

        def shutdown(self, **_kwargs):
            pass

    def test_saved_trials_belong_to_their_key(self):
        with tempfile.TemporaryDirectory() as directory, \
                mock.patch.object(trial, "TRIAL", Path(directory) / "trial"):
            self.assertEqual(trial.saved("u", "k"), {})
            trial.save("u", "k", {7: {"f": 99.5}, 0: {"f": 99.0}})
            self.assertEqual(trial.saved("u", "k"), {0: {"f": 99.0}, 7: {"f": 99.5}})
            self.assertEqual(trial.saved("u", "another source"), {})
            (Path(directory) / "trial" / "u.json").write_text("{ torn")
            self.assertEqual(trial.saved("u", "k"), {})

    def test_a_search_goes_on_from_what_is_saved(self):
        with tempfile.TemporaryDirectory() as directory, \
                mock.patch.object(trial, "TRIAL", Path(directory) / "trial"), \
                mock.patch.object(trial, "key", lambda unit: "k"), \
                mock.patch.object(verb, "CHUNK", 2):
            search = verb.Search(4)
            search.pool = pool = self.Pool()
            self.assertEqual(search.tried("u", [0, 1, 2]), {0: {"f": 99.0}, 1: {"f": 99.0}, 2: {"f": 99.0}})
            self.assertEqual(pool.asked, [("u", 0), ("u", 1), ("u", 2)])
            self.assertEqual(sorted(trial.saved("u", "k")), [0, 1, 2])
            again = verb.Search(4)
            again.pool = second = self.Pool()
            found = again.tried("u", [0, 1, 2, 3, 4])
            self.assertEqual(second.asked, [("u", 3), ("u", 4)])
            self.assertEqual(found[4], {"f": 100.0})

    def test_a_unit_that_does_not_move_in_the_screen_is_not_tried_further(self):
        with tempfile.TemporaryDirectory() as directory, \
                mock.patch.object(trial, "TRIAL", Path(directory) / "trial"), \
                mock.patch.object(trial, "key", lambda unit: "k"):
            search = verb.Search(4)
            search.pool = pool = self.Pool()
            pool.map = lambda _function, tasks: [{"f": 99.0} for _task in tasks]
            choice, still = search.choice("u", screen=True)
            self.assertTrue(still)
            self.assertIsNone(choice.names)
            self.assertEqual(len(trial.saved("u", "k")), len(table.SCREEN))

    def test_the_images_of_a_search_go_with_it(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            made = [root / "build/told/3/c1xx.dll", root / "build/told/7/c1xx.dll",
                    root / "build/pch/game.cpp.3.pch", root / "build/pch/game.cpp.7.pch",
                    root / "build/pch/game.cpp.pch", root / "build/told/9/c1xx.dll",
                    root / "build/told/trial/u.json"]
            for path in made:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"image")
            told = root / "names-in-front.tsv"
            table.write(told, [{"unit": "u", "names": "7", "fits": "7", "turns": "f"}])
            with mock.patch.object(trial, "REPO", root), \
                    mock.patch.object(trial, "BUILD", root / "build"), \
                    mock.patch.object(trial, "TRIAL", root / "build/told/trial"), \
                    mock.patch.object(trial, "key", lambda unit: "k"), \
                    mock.patch.object(names_in_front, "TABLE", told):
                with verb.Search(4) as search:
                    search.pool = self.Pool()
                    search.tried("v", [0, 3, 7])
            self.assertEqual([path.exists() for path in made],
                             [False, True, False, True, True, True, True])

    def test_chosen_counts(self):
        self.assertEqual(verb.chosen("5, 0,24-26"), [0, 5, 24, 25, 26])
        for bad in ("", "a", "3-", "-3"):
            with self.assertRaises(ValueError):
                verb.chosen(bad)

    def test_units_from_a_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "units.txt"
            path.write_text("# the first batch\nbutemgr basehash\n\ngruntbehavior  # large\n")
            self.assertEqual(verb.listed(str(path)), ["butemgr", "basehash", "gruntbehavior"])
            with self.assertRaises(SystemExit):
                verb.listed(str(Path(directory) / "missing.txt"))

    def test_one_line_for_a_unit(self):
        turned = table.Choice(found({"f": set(range(24, 50)), "g": {3}}))
        self.assertEqual(verb.said(turned, False),
                         "36 names more, of 24 to 49: 1 exact by it: f; want another count: g")
        nothing = table.Choice(found({"f": set()}))
        self.assertEqual(verb.said(nothing, True), "no function changes with the count")
        self.assertEqual(verb.said(nothing, False), "functions change with the count, none turns exact")
        blocked = table.Choice(found({"kept": set(range(20)), "f": set(range(24, 50))}))
        self.assertIn("24 costs kept", verb.said(blocked, False))


class FirstPass(unittest.TestCase):
    def stock(self) -> bytes:
        data = bytearray(compiler.NEXT + 64)
        struct.pack_into("<I", data, compiler.NEXT, compiler.FIRST)
        return bytes(data)

    def test_only_the_counter_changes(self):
        stock = self.stock()
        with mock.patch.object(compiler, "SHA256", hashlib.sha256(stock).hexdigest()):
            told = compiler.first_pass(stock, 37)
            self.assertEqual(struct.unpack_from("<I", told, compiler.NEXT)[0], compiler.FIRST + 37)
            self.assertEqual([i for i, (a, b) in enumerate(zip(stock, told)) if a != b], [compiler.NEXT])
            self.assertEqual(compiler.first_pass(stock, 0), stock)
            with self.assertRaises(ValueError):
                compiler.first_pass(stock, -1)

    def test_another_file_is_refused(self):
        with self.assertRaises(ValueError):
            compiler.first_pass(self.stock(), 1)

    def test_the_copy_is_made_once_and_made_again_if_it_differs(self):
        stock = self.stock()
        with tempfile.TemporaryDirectory() as directory, \
                mock.patch.object(compiler, "SHA256", hashlib.sha256(stock).hexdigest()):
            source = Path(directory) / "c1xx.dll"
            source.write_bytes(stock)
            place = compiler.told(source, Path(directory) / "told", 5)
            self.assertEqual(place, Path(directory) / "told" / "5" / "c1xx.dll")
            self.assertEqual(place.read_bytes(), compiler.first_pass(stock, 5))
            place.write_bytes(b"other")
            self.assertEqual(compiler.told(source, Path(directory) / "told", 5).read_bytes(),
                             compiler.first_pass(stock, 5))

    def test_no_count_adds_no_flag(self):
        self.assertEqual(compiler.flag(0), [])


if __name__ == "__main__":
    unittest.main()
