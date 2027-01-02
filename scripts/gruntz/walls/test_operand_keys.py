"""The sort keys of operands: the trace, what decides an order, what moves it."""

import os
from pathlib import Path
import tempfile
import unittest

from gruntz.walls import operand_keys as keys

TRACE = """begin
main 00ebb580 cb=27 handle=af flags=2a
function 1 ?Fn@@YAHHH@Z
sort 141 1004 4 280 7 12
operand 000101db 1004 [$0 t249]
operand 000100f8 1004 t248
sort 141 1004 9 280 7 12
operand 000117b5 1004 _grunt#117b4
operand 00000174 1004 $174
pair 147 1004 9 280 7 12
operand 010114bc 1004 [$0 t78:=(141 _grunt#117b4 $248)]
operand 00002000 1004 $20000000
end
"""


#: Names from 0x100 on are the function's own, from 0x1000 on made for it.
NUMBERING = keys.Numbering(0x100, 0x1000)


def operand(text: str, rank: int = 1) -> keys.Operand:
    """An operand of one leaf a number, hashed as the compiler does."""
    value, leaves = 0x122 if text.startswith("[") else 0, keys.leaves(text, NUMBERING)
    for leaf in leaves:
        value ^= leaf.number & 0xFFFF ^ leaf.number >> 16
    return keys.Operand(rank << 16 | value, text, leaves)


class Trace(unittest.TestCase):
    def test_every_comparison_with_its_line_and_operands(self):
        found = keys.parse(TRACE)
        self.assertEqual([(c.sorts, c.operation, c.line, len(c.operands)) for c in found],
                         [(True, 0x141, 4, 2), (True, 0x141, 9, 2), (False, 0x147, 9, 2)])
        self.assertEqual(found[0].operands[1], keys.Operand(
            0x100F8, "t248", (keys.Leaf("temporary", "t248", 248),)))

    def test_a_refused_hook_is_an_error(self):
        with self.assertRaises(ValueError):
            keys.parse("refused c2.exe differs at a hook site\n")

    def test_only_operands_of_one_rank_are_told_apart_by_the_hash(self):
        again = keys.parse(TRACE.replace("t248", "t900:=t248"))      # the same keys
        found = keys.told_apart(keys.parse(TRACE) + again)
        self.assertEqual([[o.text for o in order] for order in found], [["[$0 t249]", "t248"]])


class Operands(unittest.TestCase):
    def test_leaves_are_the_numbers_in_the_hash(self):
        found = keys.leaves("(141 [$0 t78:=(141 _grunt#117b4 $248)] t9)", NUMBERING)
        self.assertEqual(found, (keys.Leaf("made", "grunt", 0x117B4),
                                 keys.Leaf("temporary", "t9", 9)))

    def test_whose_a_name_is_and_what_a_told_count_makes_of_its_key(self):
        told = keys.Numbering(0x100, 0x1000, (1, 20, 300), (("?g_x@@3HA", 7),))
        found = keys.leaves("(141 ?g_x@@3HA#90 _a#99 _b#100 _c#1000 ?#3ffffe)", told)
        self.assertEqual([(leaf.kind, leaf.number) for leaf in found],
                         [("front", 7), ("front", 0x9A), ("own", 0x114), ("made", 0x112C),
                          ("fixed", 0x3FFFFE)])

    def test_a_number_that_stands_twice_is_out_of_the_hash(self):
        self.assertEqual(keys.leaves("(143 t9 t9)"), ())

    def test_the_spelling(self):
        for text, want in (
                ("[$17c _grunt#117b4]", "[grunt + 0x17c]"),
                ("(143 [$0 t66:=(141 _p#cf $8)] $f)", "([p + 8] * 0xf)"),
                ("(141 ?ga@@3HA#a3 $ffffffff)", "(ga + -1)"),
                ("(136 ?m_x@CFoo@@2HA#a3)", "~(CFoo::m_x)"),
                ("(14b t64 $5)", "(t64 >> 5)")):
            self.assertEqual(keys.spelled(text), want)

    def test_a_string_literal_is_shown_as_its_text(self):
        self.assertEqual(keys.readable("??_C@_03BLNN@abc?$AA@"), '"abc"')
        self.assertEqual(keys.readable("??_C@_0BA@KCMP@x?3?5?$CFd?0?5y?6?$AA@"), '"x: %d, y\\n"')
        self.assertEqual(keys.readable("??_C@_0CA@KCMP@" + "a" * 30 + "?$AA@"),
                         '"' + "a" * 24 + '..."')

    def test_text_that_does_not_parse_is_shown_as_it_is(self):
        self.assertEqual(keys.spelled("(141 ?"), "(141 ?")


class Orders(unittest.TestCase):
    ONE, TWO, THREE = (operand(f"t{n}") for n in (9, 8, 7))

    def test_the_pairs_an_order_turns(self):
        was, now = (self.ONE, self.TWO, self.THREE), (self.THREE, self.ONE, self.TWO)
        self.assertEqual(keys.turned(was, now),
                         [(self.ONE.key, self.THREE.key), (self.TWO.key, self.THREE.key)])
        self.assertEqual(len(keys.others(was)), 5)
        self.assertEqual(len(keys.others((*was, *was))), 5)        # six: neighbours only

    def test_a_name_or_temporaries_only(self):
        self.assertEqual(keys.decides((self.ONE, self.TWO)), "temporary")
        self.assertEqual(keys.decides((self.ONE, operand("_x#a3"))), "name")
        self.assertEqual(keys.decides((self.ONE, operand("_x#3ffffe"))), "temporary")

    def test_the_numbers_of_temporaries_that_give_an_order(self):
        # UnregisterUnit: retail has t248 in front of [t249], and both have to
        # reach 256 for it
        late, load = operand("t248"), operand("[$0 t249]")
        self.assertTrue(keys.holds((load, late)))
        self.assertFalse(keys.holds((late, load)))
        found = {shift.since: shift for shift in keys.shifts([(late, load)], [])}
        self.assertIn(8, found[248].by)
        self.assertNotIn(6, found[248].by)
        self.assertEqual(found[248].broken, 0)

    def test_a_right_order_that_turns_too_is_counted(self):
        late, load = operand("t248"), operand("[$0 t249]")
        found = keys.shifts([(late, load)], [(load, late)])
        self.assertEqual({shift.broken for shift in found}, {1})

    def test_more_names_of_each_kind(self):
        from gruntz.names_in_front.compiler import Count
        own = Count(100, 900)
        self.assertEqual(keys.more(own, ("made",), 5), Count(100, 905))
        self.assertEqual(keys.more(own, ("front", "own", "made"), 5), Count(105, 905, (), 5))
        self.assertEqual(keys.more(Count(0, 900), ("own",), 5), Count(0, 900))

    def test_the_best_of_each_way_with_the_run_around_it(self):
        from types import SimpleNamespace

        from gruntz.names_in_front.compiler import Count
        from gruntz.walls.wholediff import Row
        work = SimpleNamespace(own=Count(100, 900), told={}, name="f")

        def code(own):                  # `made` alone is right from 114 to 124
            if own.names == 100 and 114 <= own.made - 900 <= 124:
                return "right", 1
            return ("turned", 9) if own.made - 900 > 500 else ("plain", 30)

        def each(copies, do):
            codes = [code(copy.own) for copy in copies]
            rows = {"right": 1, "turned": 9, "plain": None}
            return codes if do is keys.digests else [
                rows[name] and [Row("R", None, None)] * rows[name] for name, _apart in codes]
        found = {way.name: way for way in keys.counted_ways(work, each, 30)}
        self.assertEqual(found["`made` alone"][1:4], (114, 124, 1))
        self.assertEqual(found["`made` alone"].see, "--try '100:1019=f'")
        self.assertEqual(found["`names` alone"].differ, 30)
        self.assertEqual(found["`names` and `made`"].differ, 9)
        self.assertEqual(found["in front of everything"].first, 501)

    def test_a_number_that_helps_alone_is_found_far_from_the_first_ones_too(self):
        from types import SimpleNamespace

        from gruntz.names_in_front.compiler import Count
        from gruntz.walls.wholediff import Row
        work = SimpleNamespace(own=Count(100, 900), told={}, name="f")
        for right in (range(1, 10, 2), range(400, 480, 2), range(401, 480, 2)):
            def each(copies, do):
                codes = [("right", 1) if copy.own.made - 900 in right else ("plain", 30)
                         for copy in copies]
                return codes if do is keys.digests else [
                    [Row("R", None, None)] if name == "right" else None for name, _apart in codes]
            found = {way.name: way for way in keys.counted_ways(work, each, 30)}
            self.assertEqual(found["`made` alone"].differ, 1)
            self.assertIn(found["`made` alone"].first, right)

    def test_runs(self):
        self.assertEqual(keys.runs([-3, -2, 5, 7, 8]), "-3 to -2, 5, 7 to 8")


class Lines(unittest.TestCase):
    SOURCE = ("RVA(0x00001000, 0x10)\nint Fn(\n    int a // {\n) {\n    int b = a;\n"
              "    Call(\n        b,\n        a\n    );\n}\n")

    def test_the_opening_brace_and_a_statement_of_several_lines(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "Fn.cpp"
            path.write_text(self.SOURCE)
            brace, lines = keys.opening(path, 0x1000)
            self.assertEqual(brace, 4)
            self.assertEqual(keys.statement(lines, brace + 5 - 1), "Call( b, a );")
            self.assertIsNone(keys.opening(path, 0x2000))


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class TracedBackEnd(unittest.TestCase):
    CONTROL = "int Fn(int* p, int* q, int* r) { return (p[1] & r[1]) + (q[1] | 3); }\n"

    def test_the_keys_are_what_the_compiler_sorts_by_and_a_turn_turns_them(self):
        from gruntz.walls import inline_trace
        with tempfile.TemporaryDirectory() as work:
            source = Path(work) / "control.cpp"
            source.write_text(self.CONTROL)
            flags = ["/nologo", "/c", "/O2", "/MT"]
            plain = Path(work) / "plain.obj"
            inline_trace.compile_traced(source, flags, plain)
            traced = Path(work) / "traced.obj"
            found = keys.parse(inline_trace.compile_traced(
                source, flags, traced, function="?Fn@@YAHPAH00@Z", keys=True))
            self.assertEqual(inline_trace._comparable(plain.read_bytes()),
                             inline_trace._comparable(traced.read_bytes()))
            order = next(order for order in keys.told_apart(found)
                         if {keys.spelled(o.text) for o in order} == {"[p + 4]", "[r + 4]"})
            self.assertEqual(keys.decides(order), "name")
            turned = Path(work) / "turned.obj"
            inline_trace.compile_traced(
                source, flags, turned, function="?Fn@@YAHPAH00@Z", changed=inline_trace.decided(
                    Path(work), turn=[(1, *pair) for pair in keys.turned(order, order[::-1])]))
            self.assertNotEqual(inline_trace._comparable(plain.read_bytes()),
                                inline_trace._comparable(turned.read_bytes()))


if __name__ == "__main__":
    unittest.main()
