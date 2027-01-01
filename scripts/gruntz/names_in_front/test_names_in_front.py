"""The pure logic of gruntz names-in-front: the patch of the back end, the
table, what a search tries next and what it tells."""

from __future__ import annotations

import json
import os
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz import names_in_front
from gruntz.names_in_front import compiler, findings, objects, prove, search, table, trial, verb
from gruntz.names_in_front.compiler import Count
from gruntz.names_in_front.search import FAR, Function

OURS = Count(40000, 50000)


def tried(code, count: Count = OURS, exact=(), score=99.0, headers=None,
          ends=(0, 0)) -> Function:
    """A function searched to the end. `code(names, made)` is its code, followed
    by what `headers(shift)` gives; the codes in `exact` are retail's."""
    two, headers = code, headers or (lambda shift: "")
    def code(names, made, shift):
        return two(names, made) + headers(shift)
    function = Function(count, {(0, 0, 0): code(0, 0, 0)}, ends=ends)
    for _round in range(20):
        points = function.wanted()
        for point in points:
            function.points[point] = code(*point)
        unscored = function.unscored()
        for digest in unscored:
            function.scores[digest] = 100.0 if digest in exact else score
        if not points and not unscored:
            if function.headers is None:
                function.headers = (("?g@@3HA", 7),) if function.final()[2] else ()
            return function
    raise AssertionError("the search does not end")


class Runs(unittest.TestCase):
    def test_runs_and_spelling(self):
        numbers = [3, 24, 25, 26, 40, 41]
        self.assertEqual(table.runs(numbers), [(3, 3), (24, 26), (40, 41)])
        self.assertEqual(table.spelled(numbers), "3, 24 to 26, 40 to 41")
        self.assertEqual(table.spelled([]), "none")
        for run in ((3, 3), (24, 26), None):
            self.assertEqual(table.parsed_run(table.spelled_run(run)), run)

    def test_longest_and_around(self):
        self.assertEqual(table.longest([1, 2, 10, 11, 12, 13, 14, 30]), (10, 14))
        self.assertEqual(table.longest([1, 2, 3, 7, 8, 9]), (1, 3))      # the first of equals
        self.assertEqual(table.around(8, [1, 2, 3, 7, 8, 9]), (7, 9))


class Searching(unittest.TestCase):
    def test_a_function_that_no_count_changes_ends_with_the_first_step(self):
        function = tried(lambda names, made: "a")
        self.assertEqual(len(function.points), 5 * (table.PERIOD + len(FAR)) - 4)
        self.assertIsNone(function.settled())
        self.assertIsNone(search.row(1, "unit", "f", function))
        self.assertEqual(function.best(), (99.0, (0, 0, 0)))

    def test_names_in_front(self):
        function = tried(lambda names, made: "b" if 24 <= names % 256 < 152 else "a", exact="b")
        row = search.row(0x1000, "unit", "f", function)
        self.assertEqual(row.count, Count(40000 + (24 + 151) // 2, 0))
        self.assertEqual((row.names_fit, row.made_fit), ((40024, 40151), None))
        self.assertEqual(row.without, 99.0)

    def test_a_name_in_front(self):
        function = tried(lambda names, made: "", exact="b",
                         headers=lambda shift: "b" if 5 <= shift <= 37 else "a")
        row = search.row(0x1000, "unit", "f", function)
        self.assertEqual(function.settled(), (0, 0, 21))
        self.assertEqual((row.count, row.names_fit), (Count(0, 0, (("?g@@3HA", 7),)), None))

    def test_functions_of_a_unit_agree_on_a_name_in_front(self):
        def looks(*fits):
            return tried(lambda names, made: "", exact="b",
                         headers=lambda shift: "b" if shift in fits else "a")
        functions = {"f": looks(-3, 1, 5), "g": looks(5, 9), "h": looks(5, 1), "i": looks(77)}
        search.agree(functions)
        self.assertEqual([f.settled()[2] for f in functions.values()], [5, 5, 5, 77])

    def test_all_three(self):
        function = tried(lambda names, made: ("n" if names >= 256 else "-") + (
                             "m" if made >= 300 else "-"), exact=["nmh"],
                         headers=lambda shift: "h" if shift >= 100 else "-")
        self.assertEqual(search.row(1, "unit", "f", function).count,
                         Count(40383, 50405, (("?g@@3HA", 7),)))

    def test_keys_that_do_not_give_the_code_make_no_row(self):
        function = tried(lambda names, made: "b" if names >= 256 else "a", exact="b")
        function.sayable = False
        self.assertIsNone(search.row(0x1000, "unit", "f", function))

    def test_a_choice_that_only_another_window_has(self):
        # an odd count, but only where the own names are past a boundary
        function = tried(lambda names, made: "a" if names < 6000 else "b" if names % 2 else "c",
                         exact="b")
        names, made, _headers = function.settled()
        self.assertTrue(names > 6000 and names % 2)

    def test_the_boundary_between_two_names_of_the_function(self):
        # 20 names, and the code is retail's only while the seventh to the
        # tenth are the last that have not passed 65,536
        def code(names, made):
            return "b" if 7 <= 65536 - (40000 + names) <= 10 else "a"
        function = Function(OURS, {(0, 0, 0): "a"}, ends=(40020, 50030))
        self.assertEqual(function._across((0,)), list(range(25516, 25537)))
        self.assertEqual(function._across((1,)), list(range(15506, 15537)))
        self.assertEqual(function._across((2,)), [])
        function = tried(code, exact="b", ends=(40020, 50030))
        self.assertEqual(code(*function.settled()[:2]), "b")
        self.assertEqual(search.ends({"f": OURS, "g": Count(40020, 49000), "h": Count(40090, 50030)},
                                     "f"), (40020, 50030))

    def test_both_counts_moved_together(self):
        # both past the boundary, and then the low bits of their sum
        function = tried(lambda names, made: "a" if min(names, made) < 6000
                         else "b" if (names + made) % 8 == 2 else "c", exact="b")
        names, made, _headers = function.settled()
        self.assertEqual((min(names, made) >= 6000, (names + made) % 8), (True, 2))

    def test_made_names(self):
        function = tried(lambda names, made: "b" if made >= 400 else "a", exact="b")
        row = search.row(0x1000, "unit", "f", function)
        self.assertEqual((row.count, row.made_fit), (Count(0, 50455), (50400, 50511)))

    def test_another_window(self):
        def code(names, made):          # past 5,000 the low bits choose as well
            return "b" if names >= 5000 and 100 <= names % 512 < 200 else "c" \
                if names >= 5000 else "d" if 100 <= names % 512 < 200 else "a"
        function = tried(code, exact="b")
        row = search.row(1, "unit", "f", function)
        self.assertEqual(row.count, Count(40000 + 10 * 512 + (100 + 199) // 2, 0))
        self.assertEqual(row.names_fit, (45220, 45319))

    def test_a_function_exact_with_one_count_pins_the_other_that_moves_it_too(self):
        def code(names, made):
            return ("n" if names >= 256 else "-") + ("m" if 100 <= made < 200 else "-")
        function = tried(code, exact=["n-"])
        row = search.row(1, "unit", "f", function)
        self.assertEqual(row.count, Count(40000 + (256 + 511) // 2, 50000))
        self.assertEqual(row.made_fit, (50000, 50099))

    def test_both_counts(self):
        def code(names, made):
            return ("n" if 64 <= names < 128 else "-") + ("m" if 100 <= made < 200 else "-")
        function = tried(code, exact=["nm"])
        row = search.row(1, "unit", "f", function)
        self.assertEqual(row.count, Count(40000 + (64 + 127) // 2, 50000 + (100 + 199) // 2))
        self.assertEqual((row.names_fit, row.made_fit), ((40064, 40127), (50100, 50199)))

    def test_a_count_is_told_only_where_it_was_seen_exact(self):
        def code(names, made):          # what fits of one depends on the other
            return "b" if 10 <= names < 40 and (made < 5 or made >= names) else "a"
        function = tried(code, exact="b")
        point = function.settled()
        self.assertEqual(code(*point[:2]), "b")
        row = search.row(1, "unit", "f", function)
        for names in range(row.names_fit[0], row.names_fit[1] + 1):
            self.assertEqual(code(names - 40000, point[1]), "b")
        for made in range(row.made_fit[0], row.made_fit[1] + 1):
            self.assertEqual(code(point[0], made - 50000), "b")

    def test_a_function_without_a_name_of_its_own_has_no_count_in_front(self):
        function = tried(lambda names, made: "b" if made >= 256 else "a", Count(0, 50000), "b")
        self.assertFalse([point for point in function.points if point[0]])
        self.assertEqual(search.row(1, "unit", "f", function).count.names, 0)

    def test_a_better_score_is_no_row(self):
        function = tried(lambda names, made: "b" if names >= 256 else "a")
        function.scores["b"] = 99.9
        self.assertIsNone(search.row(1, "unit", "f", function))
        self.assertEqual(function.best(), (99.9, (256, 0, 0)))
        self.assertEqual(verb.said("f", function, None),
                         "99.00, never exact, at most 99.90 with 40256 names in front and "
                         "50000 made: f\n        see it with --try '40256:50000=f'")

    def test_of_very_many_codes_the_nearest_are_compared(self):
        function = Function(OURS, {(0, 0, 0): "a"}, {"a": 50.0}, {"a": 99})
        function.points.update({(n, 0, 0): str(n) for n in range(1, 400)})
        function.apart.update({str(n): abs(n - 200) for n in range(1, 400)})
        nearest = function.unscored()
        self.assertEqual(len(nearest), search.COMPARED)
        self.assertIn("200", nearest)
        self.assertNotIn("1", nearest)

    def test_what_is_saved_comes_back(self):
        function = tried(lambda names, made: "b" if names >= 256 else "a", exact="b")
        with mock.patch.object(trial, "save") as save:
            search.Search(1)._save("unit", "key", {"f": function})
        data = json.loads(json.dumps(save.call_args.args[1]))
        self.assertIsInstance(hash(search.loaded(data, "key")["f"].count), int)
        self.assertEqual(search.loaded(data, "key"), {"f": function})
        self.assertIsNone(search.loaded(data, "another"))
        self.assertIsNone(search.loaded(None, "key"))

    def test_one_compile_tries_many_points_of_each_function(self):
        class Pool:
            def map(self, work, tasks):
                seen.extend(tasks)
                return [work(task) for task in tasks]
        seen, search_ = [], search.Search(1)
        search_.pool = Pool()
        functions = {name: Function(OURS, {(0, 0, 0): "a"}) for name in "fg"}
        with mock.patch.object(trial, "digests", lambda task: {name: [(str(count), 9) for count in counts]
                                                for name, counts in task[1].items()}):
            search_._try(mock.Mock(unit="unit", copies={"f": 2, "g": 64}), functions,
                         {"f": [(1, 0, 0), (2, 0, 0), (3, 0, 0)], "g": [(0, 7, 0)]})
        self.assertEqual([task[1] for task in seen],
                         [{"f": [Count(40001, 50000), Count(40002, 50000)],
                           "g": [Count(40000, 50007)]}, {"f": [Count(40003, 50000)]}])
        self.assertEqual(functions["g"].points[0, 7, 0], str(Count(40000, 50007)))


    def test_a_function_that_the_second_compile_changes_gets_one_for_each_count(self):
        class Pool:
            def map(self, work, tasks):
                return [work(task) for task in tasks]
        search_ = search.Search(1)
        search_.pool = Pool()
        functions = {"f": Function(OURS, {(0, 0, 0): "a", (1, 0, 0): "wrong"}, {"a": 50.0})}
        front = mock.Mock(unit="unit", copies={"f": 64})
        with mock.patch.object(trial, "scored", lambda task: ({"f": "right"}, {"f": 60.0})):
            search_._try(front, functions, {"f": [(1, 0, 0)]})
            self.assertEqual(front.copies, {"f": 1})
            self.assertEqual(functions["f"].points, {(0, 0, 0): "a"})
            functions["f"].points[1, 0, 0] = "another"
            with self.assertRaisesRegex(RuntimeError, "not the same twice"):
                search_._try(front, functions, {"f": [(1, 0, 0)]})


class Groups(unittest.TestCase):
    def unit(self, **uniform):
        """Functions compiled one behind the other, each exact with these moves."""
        functions, rows = {}, []
        for number, (name, runs) in enumerate(uniform.items()):
            functions[name] = Function(Count(40000 + 10 * number, 50000 + 10 * number),
                                       uniform=runs)
            rows.append(table.Row(0x1000 + number, "u", name, Count(41000 + number), (1, 2), None,
                                  90.0))
        return rows, functions

    def grouped(self, rows, functions, used=()):
        groups = search.groups(functions)
        return search.grouped(rows, functions, groups, search.levelled(
            [moves for _names, moves in groups], list(used)))

    def test_one_number_for_the_functions_that_it_makes_exact(self):
        rows, functions = self.unit(f=[(5, 20)], g=[(10, 15), (30, 90)], h=[(40, 50)],
                                    i=[(12, 40)])
        f, g, h, i = self.grouped(rows, functions)
        # 12 to 15 fits f, g and i, and nothing fits more
        self.assertEqual((f.count, f.names_fit, f.leader), (Count(40013), (40012, 40015), 0x1000))
        self.assertEqual((g.count, g.leader, i.leader), (Count(), 0x1000, 0x1000))
        self.assertEqual((h.count, h.names_fit, h.leader), (Count(40065), (40060, 40070), 0x1002))
        self.assertEqual(table.numbers([f, g, h, i]), 2)
        self.assertEqual({name: count.group for name, count in
                          table.counts([f, g, h, i])["u"].items()}, {"f": 1, "g": 1, "h": 2, "i": 1})

    def test_a_function_that_no_number_makes_exact_keeps_its_row(self):
        rows, functions = self.unit(f=[(5, 20)], g=[(0, 0)], h=[])
        self.assertEqual(self.grouped(rows, functions)[1:], rows[1:])

    def test_a_number_in_front_of_everything_ends_the_search(self):
        function = Function(Count(40000, 50000), {(0, 0, 0): "a"}, {"a": 90.0},
                            uniform=[(0, 0), (5, 20), (300, 301)], reach=search.UNIFORM[0])
        self.assertEqual((function.wanted(), function.done(), function.best()),
                         ([], True, (100.0, (12, 12, 12))))
        row = search.row(0x1000, "u", "f", function)
        self.assertEqual((row.count, row.names_fit, row.leader), (Count(40012), (40005, 40020), 0x1000))
        self.assertEqual(verb.said("f", function, row),
                         "90.00, 100 with 12 names more in front of everything: f")
        function.uniform = [(0, 0)]                     # our own number is no row
        self.assertFalse(function.done())
        self.assertTrue(function.wanted())

    def test_a_unit_that_needs_two_numbers_gets_more_of_them_tried(self):
        _rows, functions = self.unit(f=[(5, 20)], g=[(10, 15)], h=[])
        self.assertEqual(search.apart(functions), {})
        functions["g"].uniform = [(300, 330)]
        self.assertEqual(list(search.apart(functions)), ["f", "g"])
        for function in functions.values():
            function.reach = search.UNIFORM[1]
        self.assertEqual(search.apart(functions), {})

    def test_the_units_share_a_number_where_one_fits(self):
        fitting = [frozenset(range(5, 21)), frozenset(range(18, 40)), frozenset(range(300, 330)),
                   frozenset({326})]
        self.assertEqual(search.levelled(fitting, []), [19, 19, 326, 326])
        self.assertEqual(search.levelled(fitting, [7]), [7, 28, 326, 326])
        self.assertEqual(search.levelled([], [7]), [])

    def test_the_numbers_of_names_that_are_missing(self):
        rows, functions = self.unit(f=[(5, 20)], g=[(10, 15)], h=[(300, 330)])
        rows = self.grouped(rows, functions)
        ours = {("u", name): function.count.names for name, function in functions.items()}
        self.assertEqual(verb.missing(rows, ours), {("u", "f"): (10, 15), ("u", "h"): (300, 330)})
        self.assertEqual(verb.alike({("u", "f"): (10, 15), ("v", "k"): (12, 40), ("u", "h"): (300, 330)}),
                         [((12, 15), [("u", "f"), ("v", "k")]), ((300, 330), [("u", "h")])])

    def test_the_findings_say_the_common_numbers(self):
        rows, functions = self.unit(f=[(5, 20), (517, 532)], g=[(10, 15), (500, 520)], h=[(40, 50)])
        ours = {("u", name): function.count.names for name, function in functions.items()}
        rows = self.grouped(rows, functions)
        text = "\n".join(findings.shared({"u": functions}, rows, ours))
        self.assertIn("| 10 to 15 | u | 10 to 15, 517 to 520 | `f` `g` |", text)
        self.assertIn("exact: 2 different numbers", text)
        # two names came in front since the search
        text = "\n".join(findings.shared({"u": functions}, rows, {
            key: names + 2 for key, names in ours.items()}))
        self.assertIn("| 8 to 13 | u | 8 to 13, 515 to 518 | `f` `g` |", text)
        self.assertEqual(findings.shared({"u": functions}, [], ours), [])

    def test_a_group_in_the_table_and_on_the_command_line(self):
        rows, functions = self.unit(f=[(5, 20)], g=[(10, 15)])
        rows = self.grouped(rows, functions)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "table.tsv"
            table.write(path, rows)
            self.assertEqual(table.read(path), rows)
        counts = table.counts(rows)["u"]
        self.assertEqual(table.told(counts), "40012:+1=f,0:+1=g")
        self.assertEqual(table.parsed(table.told(counts)), counts)

    def test_a_row_whose_leader_is_gone_tells_nothing(self):
        rows, functions = self.unit(f=[(5, 20)], g=[(10, 15)])
        self.assertEqual(table.counts(self.grouped(rows, functions)[1:]), {"u": {"g": Count()}})


class Copies(unittest.TestCase):
    def test_a_copy_that_another_run_uses_is_not_deleted(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            ours, others, old = (build / compiler.TOLD / name for name in ("ours", "others", "old"))
            for folder in (ours, others, old):
                folder.mkdir(parents=True)
            os.utime(old, (0, 0))
            os.utime(ours, (0, 0))
            with mock.patch("gruntz.core.paths.BUILD", build), \
                    mock.patch("gruntz.tool.wine.era_tool"), \
                    mock.patch.object(compiler, "told", return_value=ours / compiler.BACK_END):
                verb.discard({"u": {"f": Count(1)}})
            self.assertEqual([folder.is_dir() for folder in (ours, others, old)],
                             [True, True, False])


class Refresh(unittest.TestCase):
    def refreshed(self, rows, found, scores=(), bank=(), where=()):
        """What a refresh asks for and keeps."""
        with mock.patch.object(verb, "manifest_units", return_value=dict.fromkeys("abcdefg")), \
                mock.patch.object(verb, "addresses", return_value=dict(where)), \
                mock.patch.object(verb, "report_scores", return_value=dict(scores)), \
                mock.patch("gruntz.verify.baseline.load", return_value=dict(bank)), \
                mock.patch.object(table, "read", return_value=rows), \
                mock.patch.object(verb, "all_checked", return_value=(found, {})), \
                mock.patch.object(search, "verdicts", side_effect=lambda unit, _marks: {"never": None} if unit == "f" else {}), \
                mock.patch.object(verb, "marks", return_value={}), \
                mock.patch.object(verb, "searched", return_value=0) as searched, \
                mock.patch("builtins.print"):
            verb.refresh([], 1)
        return searched.call_args.args[:2]

    def row(self, rva, unit, name, leader=0):
        return table.Row(rva, unit, name, Count(0 if leader not in (0, rva) else 40000),
                         None, None, 90.0, leader)

    def test_only_what_stopped_fitting_is_searched(self):
        row = self.row
        asked, kept = self.refreshed(
            [row(1, "a", "spare"), row(2, "a", "fits"), row(3, "b", "first", 3),
             row(4, "b", "second", 3), row(5, "c", "wrong"), row(6, "d", "fine")],
            [("a", verb.SPARE, "spare", ""), ("b", verb.SPARE, "first", ""),
             ("c", verb.WRONG, "wrong", "")],
            {("e", "fell"): 99.0, ("f", "never"): 99.0, ("g", "open"): 99.0},
            {("e", "fell"): {"best": 100.0}, ("f", "never"): {"best": 100.0},
             ("g", "open"): {"best": 99.5}})
        # b: the function that has the number of the group needs no row, the other does
        self.assertEqual(asked, ["b", "c", "e"])
        self.assertEqual([one.function for one in kept], ["fits", "second", "wrong", "fine"])

    def test_a_renamed_function_keeps_its_row(self):
        asked, kept = self.refreshed([self.row(1, "a", "old", 1), self.row(2, "a", "other", 1)], [],
                                     where={("b", "new"): 1, ("a", "other"): 2})
        self.assertEqual([(one.unit, one.function) for one in kept], [("b", "new"), ("a", "other")])
        self.assertEqual(asked, ["a"])                      # the group is in two units now


    def test_a_verdict_holds_as_long_as_the_text_is_the_same(self):
        function = Function(Count(40000, 50000), {(0, 0, 0): "a"}, {"a": 90.0}, headers=(),
                            orders=(1, 2), reach=search.UNIFORM[0])
        exact = Function(Count(40000, 50000), {(0, 0, 0): "a"}, {"a": 90.0}, uniform=[(5, 20)])
        marks = {("unit", "f"): (1, "text"), ("unit", "g"): (2, "text")}
        with mock.patch.object(trial, "save") as save:
            search.Search(1, marks=marks)._save("unit", "key", {"f": function, "g": exact})
        saved = json.loads(json.dumps(save.call_args.args[1]))
        with mock.patch.object(trial, "saved", return_value=saved):
            self.assertEqual(search.remembered("unit", marks), {"f": function, "g": exact})
            self.assertEqual(search.verdicts("unit", marks), {"f": function})
            # renamed, edited, and gone to another unit
            self.assertEqual(search.verdicts("unit", {("unit", "h"): (1, "text")}), {"h": function})
            self.assertEqual(search.verdicts("unit", {("unit", "f"): (1, "other")}), {})
            self.assertEqual(search.verdicts("unit", {("another", "f"): (1, "text")}), {})


class Table(unittest.TestCase):
    ROWS = [table.Row(0x2000, "zeta", "?f@@YAXXZ", Count(7, 0), (5, 9), None, 99.5),
            table.Row(0x1000, "alpha", "?g@@YAXXZ", Count(200, 300, (("?g_x@@3HA", 9),)),
                      (100, 300), (300, 300), 40.0)]

    def test_round_trip(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "exact" / "names-in-front.tsv"
            self.assertEqual(table.read(path), [])
            self.assertTrue(table.write(path, self.ROWS))
            self.assertFalse(table.write(path, self.ROWS[::-1]))
            self.assertEqual(table.read(path), self.ROWS[::-1])
            self.assertEqual(table.counts(table.read(path)),
                             {"alpha": {"?g@@YAXXZ": Count(200, 300, (("?g_x@@3HA", 9),))},
                              "zeta": {"?f@@YAXXZ": Count(7, 0)}})
            self.assertTrue(table.write(path, []))
            self.assertEqual(table.read(path), [])

    def test_a_row_tells_something_once(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "table.tsv"
            table.write(path, [self.ROWS[0]._replace(count=Count(0, 0))])
            with self.assertRaisesRegex(ValueError, "tells nothing"):
                table.read(path)
            table.write(path, [self.ROWS[0]] * 2)
            with self.assertRaisesRegex(ValueError, "two rows"):
                table.read(path)

    def test_the_word_of_the_command_line(self):
        counts = table.counts(self.ROWS)["alpha"]
        self.assertEqual(table.told(counts), "200:300=?g@@YAXXZ;9=?g_x@@3HA")
        self.assertEqual(table.parsed(table.told(counts)), counts)
        self.assertEqual(table.parsed(""), {})
        for wrong in ("200=?f@@YAXXZ", "200:x=?f@@YAXXZ", "200:3", "1:2=?f@@YAXXZ;?g@@3HA"):
            with self.assertRaises(ValueError):
                table.parsed(wrong)

    def test_a_trial_can_tell_a_function_other_counts(self):
        from gruntz.graph.trial import variant
        one = variant("200:300=?g@@YAXXZ,/tmp/A.cpp")
        self.assertEqual((one.told, one.source), ({"?g@@YAXXZ": Count(200, 300)}, Path("/tmp/A.cpp")))

    def test_a_renamed_or_moved_function_keeps_its_row(self):
        new = table.renewed(self.ROWS, {0x2000: ("eta", "?h@@YAXXZ")})
        self.assertEqual([(row.unit, row.function, row.count) for row in new],
                         [("eta", "?h@@YAXXZ", Count(7, 0)), ("alpha", "?g@@YAXXZ", self.ROWS[1].count)])


class Lines(unittest.TestCase):
    def test_what_match_and_build_say(self):
        scores = {("zeta", "?f@@YAXXZ"): 100.0, ("alpha", "?g@@YAXXZ"): 98.0}
        with mock.patch.object(table, "read", return_value=Table.ROWS):
            self.assertEqual(names_in_front.lines(["zeta"], scores), {
                "zeta": [f"1 function(s) exact only by {names_in_front.TABLE_REL}: ?f@@YAXXZ"]})
            said = names_in_front.summary(scores)
            self.assertEqual(names_in_front.told_exact(scores), (1, 4))
        self.assertEqual(said[0], "[names-in-front] 1 function(s) of 2 unit(s) are exact only by "
                                  f"the 4 number(s) of {names_in_front.TABLE_REL}")
        self.assertIn("has a row and is not exact: ?g@@YAXXZ", said[1])

    def test_a_row_that_still_fits_stays_as_it_is(self):
        function = tried(lambda names, made: "b" if 24 <= names < 152 else "a", exact="b")
        old = table.Row(0x1000, "unit", "f", Count(40030, 0), (40024, 40151), None, 98.0)
        where = {("unit", "f"): 0x1000}
        self.assertEqual(verb.rows_of("unit", {"f": function}, where, {"f": old}),
                         [old._replace(without=99.0)])
        gone = old._replace(count=Count(40200, 0))
        self.assertEqual(verb.rows_of("unit", {"f": function}, where, {"f": gone})[0].count,
                         Count(40087, 0))

    def test_lost_scores(self):
        function = tried(lambda names, made: "b" if names >= 256 else "a", exact="b")
        self.assertEqual(verb.regained(function, 100.0)[0], "told")
        self.assertEqual(verb.regained(function, 99.0)[0], "back")
        self.assertEqual(verb.regained(None, 100.0)[0], "back")
        still = tried(lambda names, made: "a")
        self.assertEqual(verb.regained(still, 100.0),
                         ("no", "lost 100.00, 99.00 now, the same with every count"))

    def test_the_findings_hold_each_function_once(self):
        exact = tried(lambda names, made: "b" if names >= 256 else "a", exact="b")
        moves = tried(lambda names, made: str(names % 512 // 300))
        still = tried(lambda names, made: "a")
        row = search.row(0x1000, "u", "?exact", exact)
        text = findings.text({"u": {"?exact": exact, "?moves": moves, "?still": still}}, [row],
                             {"u": {"?exact": 100.0, "?still": 100.0}}, [],
                             {("u", "?exact"): 99.5, ("u", "?still"): 100.0, ("u", "?moves"): 98.0})
        self.assertIn("| u | `?exact` | 99.00 | names +383 | its own |", text)
        self.assertIn("**2 functions are below 100 with the table applied.** 1 of them change with a "
                      "count and are never exact, 1 change with none. 1 of the 2 were exact", text)
        self.assertIn("**The table has 1 rows and tells 1 numbers**: 1 of the 3 functions", text)
        self.assertIn("**MAX below 100: 2.** 1 are exact with a count", text)
        self.assertIn("**MAX 100 and not exact today: 1.** The table brings 0 back. 1 it does", text)

    def test_counts_of_the_command_line(self):
        self.assertEqual(verb.chosen("0,24-26,256"), [0, 24, 25, 26, 256])
        for wrong in ("", "a", "3-", "-3"):
            with self.assertRaises(ValueError):
                verb.chosen(wrong)


class BackEnd(unittest.TestCase):
    """The patch, on a program of the same shape with the same code at the
    patched places."""

    @classmethod
    def stock(cls) -> bytes:
        size = 0x60000
        data = bytearray(0x400 + size)
        struct.pack_into("<2s58xI", data, 0, b"MZ", 0x80)
        struct.pack_into("<4sHHIIIHH", data, 0x80, b"PE\0\0", 0x14C, 1, 0, 0, 0, 224, 0)
        struct.pack_into("<II", data, 0x98 + 32, 0x1000, 0x200)
        struct.pack_into("<II", data, 0x98 + 56, 0x1000 + size, 0x400)
        struct.pack_into("<8sIIII", data, 0x98 + 224, b".text", size, 0x1000, size, 0x400)
        for place, old, _on in compiler.HOOKS.values():
            at = place - compiler.IMAGE_BASE - 0x1000 + 0x400
            data[at:at + len(old) // 2] = bytes.fromhex(old)
        return bytes(data)

    def patched(self, counts):
        import hashlib
        stock = self.stock()
        with mock.patch.object(compiler, "SHA256", hashlib.sha256(stock).hexdigest()):
            return stock, compiler.back_end(stock, counts)

    def test_only_the_hooked_places_and_the_headers_change(self):
        stock, made = self.patched({"?f@@YAXXZ": Count(3, 4)})
        places = {at + k for place, old, _on in compiler.HOOKS.values()
                  for at in [place - compiler.IMAGE_BASE - 0x1000 + 0x400]
                  for k in range(len(old) // 2)}
        changed = {at for at, (a, b) in enumerate(zip(stock, made)) if a != b}
        self.assertTrue({at for at in changed if at >= 0x400} <= places)
        self.assertEqual(struct.unpack_from("<H", made, 0x86)[0], 2)
        name, size, rva, raw, at = struct.unpack_from("<8sIIII", made, 0x98 + 224 + 40)
        self.assertEqual((name, rva, raw), (b".told\0\0\0", 0x61000, len(made) - at))
        self.assertIn(b"?f@@YAXXZ\0", made[at:at + size])

    def test_each_hook_jumps_into_the_section_and_back_behind_itself(self):
        _stock, made = self.patched({})
        base = 0x461000
        labels = compiler._section(base, {}, False)[1]
        for name, (place, _old, on) in compiler.HOOKS.items():
            at = place - compiler.IMAGE_BASE - 0x1000 + 0x400
            self.assertEqual(made[at], 0xE9)
            self.assertEqual(place + 5 + struct.unpack_from("<i", made, at + 1)[0], labels[name])
            self.assertEqual(labels[f"{name}_on"], on)

    def test_the_little_assembler(self):
        code, labels = compiler.assembled("a: 90 eb >b  # words\n e9 >>a b: a1 =there", 0x1000,
                                          {"there": 0x42})
        self.assertEqual(code.hex(), "90" "eb05" "e9f8ffffff" "a142000000")
        self.assertEqual(labels["b"], 0x1008)

    def test_another_program_or_a_wrong_count_is_refused(self):
        with self.assertRaisesRegex(ValueError, "not the one of Visual C"):
            compiler.back_end(self.stock(), {})
        with self.assertRaisesRegex(ValueError, "no counts"):
            self.patched({"?f@@YAXXZ": Count(compiler.TEMPORARY, 0)})

    def test_no_row_no_flag(self):
        self.assertEqual(compiler.flag({}), [])

    def test_one_copy_for_the_same_counts(self):
        import hashlib
        with tempfile.TemporaryDirectory() as directory:
            folder, stock = Path(directory), Path(directory) / "c2.exe"
            stock.write_bytes(self.stock())
            (folder / "lib.dll").write_bytes(b"library")
            with mock.patch.object(compiler, "SHA256", hashlib.sha256(self.stock()).hexdigest()):
                one = compiler.told(stock, folder / "lib.dll", folder / "told", {"?f": Count(1, 0)})
                before = one.stat().st_mtime_ns
                self.assertEqual(compiler.told(stock, folder / "lib.dll", folder / "told",
                                               {"?f": Count(1, 0)}), one)
                other = compiler.told(stock, folder / "lib.dll", folder / "told", {"?f": Count(2, 0)})
            self.assertEqual(one.stat().st_mtime_ns, before)
            self.assertNotEqual(one.parent, other.parent)
            self.assertEqual(one.with_name(compiler.LIBRARY).read_bytes(), b"library")


class Reading(unittest.TestCase):
    def test_the_log(self):
        found = trial.logged("A.cpp\r\n33000 41000 ?f@@YAXXZ\r\n4128768 41002 _$E3\r\n")
        self.assertEqual(found, {"?f@@YAXXZ": Count(33000, 41000), "_$E3": Count(0, 41002)})

    def test_the_names_in_front_that_a_function_looks_at(self):
        found = trial.looked_at("A.cpp\r\n33000 41000 ?f@@YAXXZ\r\nF ?g_x@@3HA 120\r\n"
                                "F ?g_x@@3HA 120\r\nF _s_y 130\r\n33010 41002 _$E3\r\n")
        self.assertEqual(found, {"?f@@YAXXZ": {"?g_x@@3HA": 120, "_s_y": 130}, "_$E3": {}})

    def test_which_orders_a_name_decides(self):
        def output(a, b):
            return f"33000 41000 ?f@@YAXXZ\r\nO {a} 7\r\nO 5 9\r\nO {a} 7\r\nO 5 {b}\r\n"
        self.assertEqual(trial.ordered(output(1, 2)),
                         {"?f@@YAXXZ": {"O 1 7", "O 5 9", "O 5 2"}})
        made = [(b"", output(1, 2)), (b"", output(778, 779)), (b"", output(3, 5000))]
        with mock.patch.object(trial, "compiled", side_effect=made):
            self.assertEqual(trial.orders(None, {"?f@@YAXXZ": OURS, "?g@@YAXXZ": OURS}),
                             {"?f@@YAXXZ": (2, 1), "?g@@YAXXZ": (0, 0)})

    def test_private_names_lose_their_numbers(self):
        self.assertEqual(objects.masked("$L72240"), "$L")
        self.assertEqual(objects.masked("_x$S123"), "_x$S")
        for name in ("_$E12", "?f@@YAXXZ", "$L"):
            self.assertEqual(objects.masked(name), name)

    def test_names_come_in_front_of_every_label(self):
        text = "#include <A.h>\n\nRVA(0x00001000, 0x10)\nint f() {\n}\nRVA(0x1010, 0x10)\nint g();\n"
        self.assertEqual(prove.with_names(text, iter([2, 1])).split("\n")[2:9],
                         ["typedef int NameInFront0;", "typedef int NameInFront1;",
                          "RVA(0x00001000, 0x10)", "int f() {", "}",
                          "typedef int NameInFront2;", "RVA(0x1010, 0x10)"])

    def test_the_names_of_a_round_are_the_same_in_every_run(self):
        import itertools
        def first(number):
            return list(itertools.islice(prove._numbers("unit", number), 5))
        self.assertEqual(first(0), first(0))
        self.assertNotEqual(first(0), first(2))
        self.assertEqual(first(1)[0], prove.FAR)


SAMPLE = """
struct Node { int x, y, z; };
extern Node *root;
extern int g(int);
int plain(Node *v) { return root->x + g(v->y) + v->z; }
int sample(Node *v, Node *w) { return v->x * w->y + root->z + (w->x ^ v->z); }
"""


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class Compiled(unittest.TestCase):
    def test_a_copy_that_is_told_nothing_or_another_function_changes_nothing(self):
        from gruntz.tool import cl
        from gruntz.tool.wine import era_tool, winepath
        from gruntz.graph.cc import stabilise
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            source = folder / "sample.cpp"
            source.write_text(SAMPLE)

            def made(counts):
                copy = compiler.told(era_tool("c2.exe"), era_tool("mspdb50.dll"), folder, counts)
                return compile_([f"/B2{winepath(copy)}"])

            def listing(counts):
                copy = folder / "search" / "c2.exe"
                copy.parent.mkdir(exist_ok=True)
                copy.write_bytes(compiler.searching(era_tool("c2.exe").read_bytes(), counts))
                copy.with_name("mspdb50.dll").write_bytes(era_tool("mspdb50.dll").read_bytes())
                return cl.compile(source, folder / "sample.obj",
                                  ["/nologo", "/c", "/O2", "/MT", f"/B2{winepath(copy)}"])

            def compile_(flags):
                out = folder / "sample.obj"
                cl.compile(source, out, ["/nologo", "/c", "/O2", "/MT", *flags])
                return stabilise(out.read_bytes())
            plain = compile_([])
            self.assertEqual(made({}), plain)
            self.assertEqual(made({"?nobody@@YAXXZ": Count(5, 6)}), plain)
            # A group: both are told as much more as the first one's number is
            # from ours, in every kind of count.
            ours = trial.logged(listing({"?nobody@@YAXXZ": [Count(1)]}))
            first, second = "?plain@@YAHPAUNode@@@Z", "?sample@@YAHPAUNode@@0@Z"
            for move in (1, 4, 300):
                one = made({first: Count(ours[first].names + move, group=1),
                            second: Count(group=1)})
                each = made({name: Count(ours[name].names + move, ours[name].made + move,
                                         shift=move) for name in (first, second)})
                self.assertEqual(objects.functions(one), objects.functions(each))
            for count in (200, 300, 400, 500):
                found = objects.differences(plain, made({"?sample@@YAHPAUNode@@0@Z": Count(count)}))
                self.assertIn(found, ([], ["?sample@@YAHPAUNode@@0@Z"]))


if __name__ == "__main__":
    unittest.main()
