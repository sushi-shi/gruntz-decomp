from __future__ import annotations

import unittest

from gruntz.sibling import shape
from gruntz.sibling.shape import (ADDRESS, BRANCH, CALLEE, CHANGED, CONSTANT,
                                  FRAME, MEMBER, SAME_MIX, SAME_SHAPE)

ABSOLUTE = (0x401000, 0x700000)


def code(*rows: str, at: int = 0x401000, limit: int | None = None):
    return shape.decode(bytes.fromhex("".join(rows)), at, ABSOLUTE, limit)


def token(row: str) -> bytes:
    return shape.step(bytes.fromhex(row), 0)[1]


class StepTests(unittest.TestCase):
    def test_lengths(self):
        for row in ("55", "8bec", "8b4104", "8b8180000000", "8b0d00205000",
                    "8b442404", "8b842480000000", "8b048500205000",
                    "c744240801000000", "66c7010100", "0fbf4108",
                    "0f8400010000", "f644240801", "f7d8", "f7c100010000",
                    "d8442408", "dfe0", "a100205000", "66a300205000", "c20800",
                    "f3a5", "6a01", "ff248500104000", "c1e004",
                    "69c0e8030000", "6bc00a", "64a100000000", "e800010000",
                    "ebfe", "66b80100"):
            data = bytes.fromhex(row)
            with self.subTest(row):
                self.assertEqual(shape.step(data + b"\xc3" * 16, 0)[0],
                                 len(data))

    def test_a_truncated_instruction_is_none(self):
        for row in ("8b81800000", "e80001", "0f", "66", "c7442408010000"):
            self.assertIsNone(shape.step(bytes.fromhex(row), 0))

    def test_the_width_of_a_number_leaves_the_token_alone(self):
        for a, b in (("6a08", "6800010000"),                # push
                     ("8b467c", "8b8680000000"),            # [esi+disp]
                     ("8b06", "8b4604"),                    # [esi]
                     ("83c108", "81c100010000"),            # add ecx
                     ("83c008", "0500010000"),              # add eax
                     ("7402", "0f8400010000"),              # je
                     ("eb02", "e900010000"),                # jmp
                     ("6bc00a", "69c0e8030000"),            # imul
                     ("8b442404", "8b842480000000")):       # [esp+disp]
            with self.subTest(a):
                self.assertEqual(token(a), token(b))

    def test_registers_operand_kinds_and_scale_stay_in_the_token(self):
        for a, b in (("8b4604", "8b4e04"), ("8b4604", "8b4704"),
                     ("8b4604", "8d4604"), ("8bc6", "8b06"),
                     ("8b0486", "8b04c6"), ("8b0530205000", "8b4604"),
                     ("50", "51"), ("7402", "7502")):
            with self.subTest(a):
                self.assertNotEqual(token(a), token(b))


class DecodeTests(unittest.TestCase):
    def test_numbers_have_kinds(self):
        got = code("83ec10",                # sub esp,0x10
                   "8b463c",                # mov eax,[esi+0x3c]
                   "8944240c",              # mov [esp+0xc],eax
                   "a100205000",            # mov eax,[0x502000]
                   "6a05",                  # push 5
                   "e800010000",            # call, leaves the function
                   "7401",                  # je, inside
                   "c3", "c3")
        self.assertEqual([[n[0] for n in i.numbers] for i in got],
                         [[FRAME], [MEMBER], [FRAME], [ADDRESS], [CONSTANT],
                          [CALLEE], [BRANCH], [], []])
        self.assertEqual(got[1].numbers[0], (MEMBER, 0x3C, 1))
        self.assertEqual(got[1].compared, ((MEMBER, 0x3C),))
        self.assertEqual(got[3].compared, ((ADDRESS, None),))

    def test_ebp_is_the_frame_only_where_a_frame_is_made(self):
        framed = code("558bec", "8b4508", "c3")
        self.assertEqual(framed[2].numbers[0][0], FRAME)
        free = code("55", "8b4508", "c3")
        self.assertEqual(free[1].numbers[0][0], MEMBER)

    def test_code_ends_at_the_function_s_own_table(self):
        got = code("ff248508104000",        # jmp [eax*4+0x401008]
                   "c3",
                   "07104000", "07104000")
        self.assertEqual([i.size for i in got], [7, 1])

    def test_limit(self):
        self.assertEqual(len(code("50", "51", "52", limit=2)), 2)


class CompareTests(unittest.TestCase):
    BASE = ("8b463c", "8b4e40", "03c1", "89442408", "c20400")

    def compare(self, *other: str, base: tuple = BASE):
        return shape.compare(code(*base), code(*other, at=0x402000))

    def test_members_that_moved_are_the_same_shape(self):
        got = self.compare("8b4634", "8b8e80000000", "03c1", "89442408",
                           "c20400")
        self.assertEqual((got.cls, got.kind, got.differ),
                         (SAME_SHAPE, "layout", 0))
        self.assertEqual([(n.kind, n.left, n.right, n.resized)
                          for n in got.numbers],
                         [(MEMBER, 0x3C, 0x34, False),
                          (MEMBER, 0x40, 0x80, True)])

    def test_operands_in_the_other_order_are_a_second_version(self):
        got = self.compare("8b4640", "8b4e3c", "03c1", "89442408", "c20400")
        self.assertEqual((got.cls, got.kind), (SAME_SHAPE, "swap"))
        self.assertIn("1 pair of operands exchanged", got.words)

    def test_locals_in_another_order_are_a_second_version(self):
        base = ("89442408", "894c240c", "89542410", "c3")
        cycle = ("8944240c", "894c2410", "89542408", "c3")
        got = self.compare(*cycle, base=base)
        self.assertEqual((got.cls, got.kind), (SAME_SHAPE, "swap"))
        wider = ("8944240c", "894c2410", "89542414", "c3")
        self.assertEqual(self.compare(*wider, base=base).kind, "layout")

    def test_a_sum_in_the_other_order_is_operand_order(self):
        got = self.compare("8d0408", "c3", base=("8d0401", "c3"))
        self.assertEqual((got.cls, got.kind), (SAME_MIX, "swap"))
        self.assertEqual(got.words, "operand order only (1 address)")

    def test_other_registers(self):
        got = self.compare("8b4e3c", "8b4640", "03c8", "894c2408", "c20400")
        self.assertEqual((got.cls, got.kind), (SAME_MIX, "registers"))

    def test_another_order(self):
        got = self.compare("8b4e40", "8b463c", "03c1", "89442408", "c20400")
        self.assertEqual((got.cls, got.kind, got.differ),
                         (SAME_MIX, "order", 1))

    def test_an_added_instruction_is_a_revision(self):
        got = self.compare(*self.BASE[:3], "40", *self.BASE[3:])
        self.assertEqual((got.cls, got.kind, got.left, got.right, got.differ),
                         (CHANGED, "revision", 5, 6, 1))
        self.assertEqual(got.words, "only there: 1 inc")

    def test_ratio_gives_up_below_the_floor(self):
        a, b = code(*self.BASE), code("50", "51", "52", "53", "c3")
        self.assertEqual(shape.ratio(a, b, 0.4), 0.0)
        self.assertEqual(shape.ratio(a, a, 0.4), 1.0)

    def test_summary_names_the_most_frequent_first(self):
        got = self.compare("8b4634", "8b4e38", "03c1", "89442408", "c20400")
        self.assertEqual(shape.summary(got.numbers * 2, 1),
                         "member 0x3c there 0x34 (x2), 1 more")


if __name__ == "__main__":
    unittest.main()
