"""The sort keys of operands: the trace, what decides an order, what moves it."""

import os
from pathlib import Path
import tempfile
import unittest

from gruntz.walls import operand_keys as keys

TRACE = """begin
main 00ebb580 cb=27 handle=af flags=2a
keys 1 ?Fn@@YAHHH@Z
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


def operand(text: str, rank: int = 1) -> keys.Operand:
    """An operand of one leaf a number, hashed as the compiler does."""
    value = 0x122 if text.startswith("[") else 0
    for leaf in keys.leaves(text):
        value ^= leaf.number & 0xFFFF ^ leaf.number >> 16
    return keys.Operand(rank << 16 | value, text)


class Trace(unittest.TestCase):
    def test_every_comparison_with_its_line_and_operands(self):
        found = keys.parse(TRACE)
        self.assertEqual([(c.sorts, c.operation, c.line, len(c.operands)) for c in found],
                         [(True, 0x141, 4, 2), (True, 0x141, 9, 2), (False, 0x147, 9, 2)])
        self.assertEqual(found[0].operands[1], keys.Operand(0x100F8, "t248"))

    def test_a_refused_hook_is_an_error(self):
        with self.assertRaises(ValueError):
            keys.parse("refused c2.exe differs at a hook site\n")

    def test_only_operands_of_one_rank_are_told_apart_by_the_hash(self):
        found = keys.told_apart(keys.parse(TRACE) * 2)
        self.assertEqual([[o.text for o in order] for order in found], [["[$0 t249]", "t248"]])


class Operands(unittest.TestCase):
    def test_leaves_are_the_numbers_in_the_hash(self):
        found = keys.leaves("(141 [$0 t78:=(141 _grunt#117b4 $248)] t9)")
        self.assertEqual(found, [keys.Leaf("name", "grunt", 0x117B4),
                                 keys.Leaf("temporary", "t9", 9)])

    def test_a_number_that_stands_twice_is_out_of_the_hash(self):
        self.assertEqual(keys.leaves("(143 t9 t9)"), [])

    def test_the_spelling(self):
        for text, want in (
                ("[$17c _grunt#117b4]", "[grunt + 0x17c]"),
                ("(143 [$0 t66:=(141 _p#cf $8)] $f)", "([p + 8] * 0xf)"),
                ("(141 ?ga@@3HA#a3 $ffffffff)", "(ga + -1)"),
                ("(136 ?m_x@CFoo@@2HA#a3)", "~(CFoo::m_x)"),
                ("(14b t64 $5)", "(t64 >> 5)")):
            self.assertEqual(keys.spelled(text), want)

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

    def test_the_count_of_names_that_gives_an_order(self):
        one, other = operand("_a#10"), operand("[$0 _a#10]")
        self.assertTrue(keys.holds((other, one)))
        self.assertEqual(keys.counts_that_give([(one, other)])[0], 0x100 - 0x10)
        self.assertEqual(keys.counts_that_give([(one, other), (other, one)]), [])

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
                source, flags, traced, keys="?Fn@@YAHPAH00@Z"))
            self.assertEqual(inline_trace._comparable(plain.read_bytes()),
                             inline_trace._comparable(traced.read_bytes()))
            order = next(order for order in keys.told_apart(found)
                         if {keys.spelled(o.text) for o in order} == {"[p + 4]", "[r + 4]"})
            self.assertEqual(keys.decides(order), "name")
            turned = Path(work) / "turned.obj"
            inline_trace.compile_traced(source, flags, turned, keys="?Fn@@YAHPAH00@Z", turns=[
                (1, *pair) for pair in keys.turned(order, order[::-1])])
            self.assertNotEqual(inline_trace._comparable(plain.read_bytes()),
                                inline_trace._comparable(turned.read_bytes()))


if __name__ == "__main__":
    unittest.main()
