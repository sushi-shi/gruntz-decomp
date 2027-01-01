from __future__ import annotations

import unittest
from unittest import mock

from gruntz.sibling import listing, shape

ABSOLUTE = (0x401000, 0x700000)


def lines(start: int, *rows: tuple[str, str], hi: int, callee=None):
    """The lines of (hex bytes, objdump's text) rows laid end to end."""
    blob = bytes.fromhex("".join(raw for raw, _text in rows))
    texts, at = [], start
    for raw, text in rows:
        data = bytes.fromhex(raw)
        texts.append(listing.Insn(at, data, text))
        at += len(data)
    code = shape.decode(blob.ljust(hi - start, b"\xc3"), start, ABSOLUTE,
                        len(rows))
    with mock.patch.object(listing, "decode", return_value=texts):
        return listing.lines(code, blob, hi, ABSOLUTE, callee)


class ParseTests(unittest.TestCase):
    def test_rows_are_read_and_a_wrapped_instruction_is_joined(self):
        text = "\n".join([
            "blob.bin:     file format binary",
            "",
            "00401000 <.data>:",
            "  401000:\t55                   \tpush   ebp",
            "  401001:\tc7 84 24 00 01 00 00 \tmov    DWORD PTR [esp+0x100],0x12345678",
            "  401008:\t78 56 34 12 ",
            "  40100c:\t75 f2                \tjne    0x401000",
        ])
        got = listing.parse(text)
        self.assertEqual([i.addr for i in got], [0x401000, 0x401001, 0x40100C])
        self.assertEqual(len(got[1].raw), 11)
        self.assertEqual(got[0].text, "push ebp")
        self.assertEqual(got[2].branch_target(), 0x401000)
        self.assertIsNone(got[1].branch_target())


class LineTests(unittest.TestCase):
    def test_link_dependent_operands_are_replaced(self):
        got = lines(0x401000,
                    ("a100205000", "mov eax,ds:0x502000"),
                    ("7403", "je 0x40100a"),
                    ("e800010000", "call 0x40110c"),
                    ("83c010", "add eax,0x10"),
                    ("c3", "ret"), hi=0x401010,
                    callee=lambda target: f"fn 0x{target - 0x400000:x}")
        self.assertEqual([x.shown for x in got],
                         ["mov eax,ds:<abs>", "je +0xa", "call <fn 0x110c>",
                          "add eax,0x10", "ret"])
        self.assertEqual([x.offset for x in got], [0, 5, 7, 12, 15])


class SideBySideTests(unittest.TestCase):
    def setUp(self):
        left = lines(0x401000,
                     ("7405", "je 0x401007"),
                     ("8b4104", "mov eax,DWORD PTR [ecx+0x4]"),
                     ("8b4908", "mov ecx,DWORD PTR [ecx+0x8]"),
                     ("03c2", "add eax,edx"),
                     ("c3", "ret"), hi=0x401010)
        right = lines(0x402000,
                      ("7406", "je 0x402008"),
                      ("8b5104", "mov edx,DWORD PTR [ecx+0x4]"),
                      ("8b490c", "mov ecx,DWORD PTR [ecx+0xc]"),
                      ("03c2", "add eax,edx"),
                      ("40", "inc eax"),
                      ("c3", "ret"), hi=0x402010)
        self.rows = listing.side_by_side(left, right, width=40)

    def test_marks(self):
        self.assertEqual([row[41] if len(row) > 41 else " "
                          for row in self.rows],
                         ["~", "|", "#", " ", ">", " "])
        self.assertTrue(self.rows[0].startswith("+0000  je +0x7"))
        self.assertTrue(self.rows[0].endswith("+0000  je +0x8"))
        self.assertEqual(self.rows[4].strip(), "> +000a  inc eax")

    def test_around_keeps_the_rows_near_a_difference(self):
        self.assertEqual(listing.around(self.rows, 40, None), self.rows)
        self.assertEqual(listing.around(self.rows, 40, 0),
                         ["...", self.rows[1], self.rows[2], "...",
                          self.rows[4], "..."])


if __name__ == "__main__":
    unittest.main()
