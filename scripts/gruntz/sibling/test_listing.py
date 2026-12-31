from __future__ import annotations

import unittest

from gruntz.sibling import listing
from gruntz.sibling.listing import CHANGED, SAME_MIX, Insn

ABSOLUTE = (0x401000, 0x700000)


def insns(start: int, *rows: tuple[str, str]) -> list[Insn]:
    """Instructions laid end to end from `start`: (hex bytes, text) each."""
    out, addr = [], start
    for raw, text in rows:
        data = bytes.fromhex(raw)
        out.append(Insn(addr, data, text))
        addr += len(data)
    return out


def lines(start: int, *rows: tuple[str, str], hi: int | None = None):
    code = insns(start, *rows)
    return listing.normalise(code, start, hi or code[-1].end, ABSOLUTE)


class ParseTests(unittest.TestCase):
    def test_rows_are_read_and_a_wrapped_instruction_is_joined(self):
        text = "\n".join([
            "blob.bin:     file format binary",
            "",
            "00401000 <.data>:",
            "  401000:\t55                   \tpush   ebp",
            "  401001:\tc7 84 24 00 01 00 00 \tmov    DWORD PTR [esp+0x100],0x12345678",
            "  401008:\t78 56 34 12 ",
            "  40100c:\tf3 a5                \trep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]",
            "  40100e:\t75 f0                \tjne    0x401000",
        ])
        got = listing.parse(text)
        self.assertEqual([i.addr for i in got],
                         [0x401000, 0x401001, 0x40100C, 0x40100E])
        self.assertEqual(len(got[1].raw), 11)
        self.assertEqual(got[1].end, 0x40100C)
        self.assertEqual(got[0].text, "push ebp")
        self.assertEqual(got[2].mnemonic, "rep movs")
        self.assertEqual(got[3].branch_target(), 0x401000)
        self.assertIsNone(got[1].branch_target())


class ExtentTests(unittest.TestCase):
    def test_code_part_stops_at_the_function_s_own_jump_table(self):
        code = insns(0x401000,
                     ("ff2485" + "10104000", "jmp DWORD PTR [eax*4+0x401010]"),
                     ("33c0", "xor eax,eax"),
                     ("c3", "ret"),
                     ("90" * 6, "nop"),
                     ("00104000", "add BYTE PTR [eax],dl"),     # table bytes
                     ("09104000", "or DWORD PTR [eax],edx"))
        kept = listing.code_part(code, 0x401000, 0x401018)
        self.assertEqual([i.text for i in kept][-2:], ["ret", "nop"])
        self.assertEqual(len(kept), 4)

    def test_code_part_keeps_everything_without_inner_references(self):
        code = insns(0x401000, ("a1" + "00205000", "mov eax,ds:0x502000"),
                     ("c3", "ret"))
        self.assertEqual(listing.code_part(code, 0x401000, 0x401006), code)

    def test_natural_end_cuts_at_fill_after_the_last_return(self):
        code = insns(0x401000,
                     ("7403", "je 0x401005"),
                     ("33c0", "xor eax,eax"),
                     ("c3", "ret"),                     # the je reaches past
                     ("b801000000", "mov eax,0x1"),
                     ("c3", "ret"),
                     *[("cc", "int3")] * 5,
                     ("55", "push ebp"),                # the next function
                     ("c3", "ret"))
        self.assertEqual(listing.natural_end(code, 0x401000, 0x401012),
                         0x401010)

    def test_natural_end_needs_fill_and_a_following_start(self):
        tight = insns(0x401000, ("c3", "ret"), ("55", "push ebp"), ("c3", "ret"))
        self.assertEqual(listing.natural_end(tight, 0x401000, 0x401003),
                         0x401003)
        alone = insns(0x401000, ("c3", "ret"), ("cc", "int3"), ("cc", "int3"))
        self.assertEqual(listing.natural_end(alone, 0x401000, 0x401003),
                         0x401003)

    def test_natural_end_accepts_long_fill_before_an_unaligned_start(self):
        code = insns(0x401000, ("c3", "ret"), *[("cc", "int3")] * 20,
                     ("ff25" + "00305000", "jmp DWORD PTR ds:0x503000"))
        self.assertEqual(listing.natural_end(code, 0x401000, 0x40101B),
                         0x401015)

    def test_overruns_sees_a_conditional_branch_past_the_end(self):
        inside = insns(0x401000, ("7402", "je 0x401004"), ("c3", "ret"))
        self.assertFalse(listing.overruns(inside, 0x401010))
        past = insns(0x401000, ("0f8400010000", "je 0x401106"), ("c3", "ret"))
        self.assertTrue(listing.overruns(past, 0x401010))
        tail = insns(0x401000, ("e900010000", "jmp 0x401105"))
        self.assertFalse(listing.overruns(tail, 0x401010))


class NormaliseTests(unittest.TestCase):
    def test_link_dependent_operands_are_replaced(self):
        code = insns(0x401000,
                     ("a1" + "00205000", "mov eax,ds:0x502000"),
                     ("7403", "je 0x40100a"),
                     ("e8" + "00010000", "call 0x40110c"),
                     ("83c010", "add eax,0x10"),
                     ("c3", "ret"))
        got = listing.normalise(code, 0x401000, 0x401010, ABSOLUTE,
                                lambda target: f"fn 0x{target - 0x400000:x}")
        self.assertEqual([l.key for l in got],
                         ["mov eax,ds:<abs>", "je <L>", "call <fn>",
                          "add eax,0x10", "ret"])
        self.assertEqual(got[1].shown, "je +0xa")
        self.assertEqual(got[2].shown, "call <fn 0x110c>")
        self.assertEqual([l.offset for l in got], [0, 5, 7, 12, 15])


class CompareTests(unittest.TestCase):
    BASE = (("8b4104", "mov eax,DWORD PTR [ecx+0x4]"),
            ("8b5108", "mov edx,DWORD PTR [ecx+0x8]"),
            ("03c2", "add eax,edx"),
            ("c3", "ret"))

    def test_register_swap_is_same_mix(self):
        swapped = (("8b5104", "mov edx,DWORD PTR [ecx+0x4]"),
                   ("8b4108", "mov eax,DWORD PTR [ecx+0x8]"),
                   ("03c2", "add eax,edx"),
                   ("c3", "ret"))
        verdict = listing.compare(lines(0x401000, *self.BASE),
                                  lines(0x402000, *swapped))
        self.assertEqual(verdict.cls, SAME_MIX)
        self.assertEqual((verdict.left, verdict.right, verdict.differ),
                         (4, 4, 2))

    def test_reordered_instructions_are_same_mix(self):
        reordered = (self.BASE[1], self.BASE[0], *self.BASE[2:])
        verdict = listing.compare(lines(0x401000, *self.BASE),
                                  lines(0x402000, *reordered))
        self.assertEqual(verdict.cls, SAME_MIX)
        self.assertEqual(verdict.differ, 1)

    def test_added_instruction_is_changed(self):
        longer = (*self.BASE[:3], ("40", "inc eax"), self.BASE[3])
        verdict = listing.compare(lines(0x401000, *self.BASE),
                                  lines(0x402000, *longer))
        self.assertEqual(verdict.cls, CHANGED)
        self.assertEqual((verdict.left, verdict.right, verdict.differ),
                         (4, 5, 1))

    def test_relinked_copy_compares_equal(self):
        here = (("e8" + "00010000", "call 0x401105"),
                ("a1" + "00205000", "mov eax,ds:0x502000"), ("c3", "ret"))
        there = (("e8" + "00030000", "call 0x408305"),
                 ("a1" + "00405000", "mov eax,ds:0x504000"), ("c3", "ret"))
        verdict = listing.compare(lines(0x401000, *here),
                                  lines(0x408000, *there))
        self.assertEqual((verdict.cls, verdict.differ, verdict.ratio),
                         (SAME_MIX, 0, 1.0))


class SideBySideTests(unittest.TestCase):
    def test_marks(self):
        left = lines(0x401000,
                     ("7405", "je 0x401007"),
                     ("8b4104", "mov eax,DWORD PTR [ecx+0x4]"),
                     ("03c2", "add eax,edx"),
                     ("c3", "ret"), hi=0x401010)
        right = lines(0x402000,
                      ("7406", "je 0x402008"),
                      ("8b5104", "mov edx,DWORD PTR [ecx+0x4]"),
                      ("03c2", "add eax,edx"),
                      ("40", "inc eax"),
                      ("c3", "ret"), hi=0x402010)
        rows = listing.side_by_side(left, right, width=40)
        self.assertEqual([row[41] if len(row) > 41 else " " for row in rows],
                         ["~", "|", " ", ">", " "])
        self.assertTrue(rows[0].startswith("+0000  je +0x7"))
        self.assertTrue(rows[0].endswith("+0000  je +0x8"))
        self.assertEqual(rows[3].strip(), "> +0007  inc eax")


if __name__ == "__main__":
    unittest.main()
