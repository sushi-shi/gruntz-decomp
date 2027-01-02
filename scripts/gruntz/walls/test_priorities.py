"""Which register choices are tried, and what moves a priority past another."""

import os
from pathlib import Path
import tempfile
import unittest

from gruntz.tool import ToolError
from gruntz.tool.wine import Stopped
from gruntz.walls import inline_trace, priorities, register_trace
from gruntz.walls.copies import Copy, Lost, survived
from gruntz.walls.semdiff import Line
from gruntz.walls.wholediff import align, instructions


def value(group, priority, tie=0, **more):
    return dict(dict(group=group, label=f"v{group}", kind=4, operand=100 + group, priority=priority,
                     tie=tie, round=1, near=[], chosen="esi", costs={"esi": 0, "edi": 0},
                     blocks=[]), **more)


class Choices(unittest.TestCase):
    def rows(self, ours, retail):
        def side(texts):
            return instructions([Line(4 * n, text, None) for n, text in enumerate(texts)], "f")
        return align(side(ours), side(retail))

    def test_the_registers_that_differ_in_their_32_bit_names(self):
        rows = self.rows(["mov eax,DWORD PTR [esi+0x10]", "mov cl,BYTE PTR [ebx]", "ret"],
                         ["mov eax,DWORD PTR [edi+0x10]", "mov dl,BYTE PTR [ebx]", "ret"])
        self.assertEqual(priorities.swapped(rows), {("esi", "edi"), ("ecx", "edx")})

    def test_only_what_the_rows_show_is_tried_unless_all_is_asked(self):
        one = value(1, 9, costs={"esi": 0, "edi": 0, "ebx": 0})
        allocation = dict(colors=[one, value(2, 5, chosen=None, costs=None)])
        found = priorities.candidates(allocation, {("esi", "edi")}, {}, False)
        self.assertEqual([(v["group"], r) for v, r in found], [(1, "edi")])
        self.assertEqual(len(priorities.candidates(allocation, set(), {}, True)), 2)
        self.assertEqual(priorities.candidates(allocation, set(), {1: "edi"}, True), [])


class Moves(unittest.TestCase):
    def test_past_a_value_with_another_priority(self):
        low, high = value(1, 64, 5), value(2, 70, 3)
        self.assertEqual(priorities.past(low, high), 6)          # 70 with the larger tie
        self.assertEqual(priorities.past(high, low), -6)         # 64 with the smaller tie
        self.assertEqual(priorities.past(value(1, 64, 2), high), 7)
        self.assertEqual(priorities.past(value(2, 70, 9), low), -7)

    def test_past_a_value_of_the_same_priority(self):
        first, second = value(1, 32, 17), value(2, 32, 13)
        self.assertEqual(priorities.past(first, second), -1)
        self.assertEqual(priorities.past(second, first), 1)

    def test_rivals_had_no_register_yet_and_may_be_split_before_their_turn(self):
        one = value(1, 32, near=[3, 2, 9])
        weighed = {1: one, 2: value(2, 31), 3: value(3, 8, None)}
        allocation = dict(colors=[one], rounds=[dict(weighed=weighed)])
        self.assertEqual([v["group"] for v in priorities.rivals(allocation, one)], [2, 3])

    def test_a_value_or_a_reference_more_or_less(self):
        blocks = [dict(block=1, values=1, loop=1, lines=[2, 2]),
                  dict(block=2, values=3, loop=4, lines=[3, 5])]
        weighed = {1: value(1, 8, blocks=[dict(block=1, factor=1, refs=0),
                                          dict(block=2, factor=12, refs=-1)])}
        found = priorities.weights(dict(blocks=blocks, rounds=[dict(weighed=weighed)]))
        self.assertEqual([(b["block"], v and v["group"], by) for b, v, by in found],
                         [(1, None, 1), (2, None, 1), (2, None, -1), (1, 1, 1)])
        self.assertEqual(priorities._copy_of(blocks[1], None, -1).wider, ((2, -1),))
        self.assertEqual(priorities._copy_of(blocks[0], weighed[1], 1).uses, ((1, 2, 4, 101),))

    def test_no_reference_to_a_constant_that_nothing_tells_from_another(self):
        def found(*constants):
            weighed = {group: value(group, 8, kind=kind, operand=number, label=label, blocks=[
                dict(block=block, factor=1, refs=0)])
                for group, (kind, number, label, block) in enumerate(constants, 1)}
            allocation = dict(rounds=[dict(weighed=weighed)], blocks=[
                dict(block=block, values=2, loop=1, lines=[2, 2]) for block in (1, 2)])
            return ([v["label"] for _b, v, _by in priorities.weights(allocation) if v],
                    priorities.untold(allocation))
        self.assertEqual(found((13, 0, "0", 1), (13, 5, "5", 1), (14, 5, "g_x", 1)),
                         (["0", "5", "g_x"], {}))
        self.assertEqual(found((14, 7, "g_x", 1), (14, 7, "g_x", 2)), (["g_x", "g_x"], {}))
        self.assertEqual(found((14, 7, "g_x", 1), (14, 7, "g_x", 1), (13, 1, "1", 1)),
                         (["1"], {(14, 7): {"g_x"}}))
        self.assertEqual(found((14, 7, "g_x", 1), (14, 7, "g_y", 2)), ([], {(14, 7): {"g_x", "g_y"}}))
        self.assertEqual(found((0, 0, "?", 1)), ([], {(0, 0): {"?"}}))


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class Crashes(unittest.TestCase):
    """A forced choice may be more than the back end can take."""

    def runs(self, deadly):
        self.sizes = []

        def do(task):
            _work, copies = task
            self.sizes.append(len(copies))
            if any(copy.own in deadly for copy in copies):
                raise ToolError("made no object")
            return [[copy.own] for copy in copies]
        return do

    def test_only_what_crashes_is_lost(self):
        many = [Copy(own=number) for number in range(16)]
        found = survived((None, many), self.runs({5, 11}))
        self.assertEqual([at for at, one in enumerate(found) if one is Lost.CRASHED], [5, 11])
        self.assertEqual([one for one in found if one is not Lost.CRASHED],
                         [[at] for at in range(16) if at not in (5, 11)])

    def test_a_run_without_a_crash_is_made_once(self):
        survived((None, [Copy(own=number) for number in range(16)]), self.runs(set()))
        self.assertEqual(self.sizes, [16])

    def test_a_limit_is_no_crash(self):
        def stopped(task):
            self.sizes.append(len(task[1]))
            raise Stopped("the time limit")
        self.sizes = []
        with self.assertRaises(Stopped):
            survived((None, [Copy(own=number) for number in range(16)]), stopped)
        self.assertEqual(self.sizes, [16])

    def test_what_crashed_is_never_the_nearest(self):
        self.assertEqual(priorities.left(Lost.CRASHED, []), float("inf"))
        self.assertEqual(priorities.left(None, []), 0)


class Compiler(unittest.TestCase):
    SOURCE = """extern int emit(int, int);
int Fn(int a, int b, int c) {
    int s = emit(a, b);
    while (s < c) s += emit(s, b);
    return s + a + b;
}
"""

    def trace(self, work, name, function="?Fn@@YAHHHH@Z", **decisions):
        text = inline_trace.compile_traced(
            work / "a.cpp", ["/nologo", "/c", "/O2", "/MT"], work / f"{name}.obj",
            function=function, colors=True,
            changed=inline_trace.decided(work, **decisions))
        return register_trace.function_report(text)

    def test_decisions_are_made_otherwise_and_nothing_else_is(self):
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            (work / "a.cpp").write_text(self.SOURCE)
            plain = self.trace(work, "plain")
            first, second = plain["colors"][:2]
            self.assertEqual((first["label"], first["chosen"]), ("s", "esi"))
            self.assertIn(second["group"], first["near"])
            given = self.trace(work, "given", assign=[(1, first["group"],
                                                       priorities._NUMBERS["ebx"])])
            self.assertEqual(given["colors"][0]["chosen"], "ebx")
            other = self.trace(work, "other", assign=[(2, first["group"], 4)])
            self.assertEqual(other, plain)                       # of another copy
            by = priorities.past(second, first)
            moved = self.trace(work, "moved", weigh=[(1, second["group"], by)])
            self.assertEqual(moved["colors"][0]["group"], second["group"])
            self.assertEqual(moved["colors"][0]["priority"], second["priority"] + by)
            block = next(b for b in plain["blocks"] if b["loop"] > 1)
            wider = self.trace(work, "wider", block=[(1, block["block"], 1)])
            self.assertEqual(next(b for b in wider["blocks"] if b["block"] == block["block"]),
                             dict(block, values=block["values"] + 1))
            use = self.trace(work, "use", use=[
                (1, *row) for row in priorities._copy_of(
                    block, plain["rounds"][0]["weighed"][first["group"]], 1).uses])
            row = next(c for c in use["colors"] if c["label"] == "s")
            self.assertEqual(row["priority"], first["priority"]
                             + 2 * block["values"] * block["loop"])

    def test_a_reference_goes_to_one_constant_of_the_block_that_is_named(self):
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            (work / "a.cpp").write_text("""extern int emit(int, int);
extern int seen[];
void Fn(int* p, int n) {
    for (int i = 0; i < n; i++) {
        p[0] = p[1] = 0;
        p[2] = p[3] = 77777;
        if (emit(n, i)) p = seen;
        p[4] = 0;
        p[5] = 77777;
        emit(i, n);
    }
}
""")

            def references(name, **decisions):
                traced = self.trace(work, name, function="?Fn@@YAXPAHH@Z", **decisions)
                values = {v["label"]: v for v in traced["rounds"][0]["weighed"].values()}
                return traced, values, {(label, row["block"]): row["refs"]
                                        for label, v in values.items() for row in v["blocks"]}
            plain, values, before = references("plain")
            zero, other = values["0"], values[hex(77777)]
            used = next(b for b in plain["blocks"] if b["loop"] > 1 and min(
                before["0", b["block"]], before[other["label"], b["block"]]) >= 0)
            passed = next(b for b in plain["blocks"] if b["loop"] > 1 and
                          before["0", b["block"]] < 0)
            for value in zero, other:
                _traced, _values, after = references("one", use=[
                    (1, *row) for row in priorities._copy_of(used, value, 1).uses])
                place = value["label"], used["block"]
                self.assertEqual(after, {**before, place: before[place] + priorities.REFERENCE})
            _traced, _values, after = references("none", use=[
                (1, *row) for row in priorities._copy_of(passed, zero, 1).uses])
            self.assertEqual(after, before)


if __name__ == "__main__":
    unittest.main()
