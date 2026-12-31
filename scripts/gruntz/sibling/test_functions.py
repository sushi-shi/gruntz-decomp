from __future__ import annotations

import unittest

from gruntz.sibling.functions import Function, _SIZED_LABEL, resolve

LIST = [
    Function(0x1000, 0x40, "RVA", "alpha", "?Run@CAlpha@@QAEHXZ", 100.0),
    Function(0x1040, 0x20, "RVA", "alpha", "?Stop@CAlpha@@QAEHXZ", 97.5),
    Function(0x1080, 0x10, "RVA_COMPGEN", "beta", "??1CBeta@@UAE@XZ", 100.0),
]


class ResolveTests(unittest.TestCase):
    def test_address_forms(self):
        self.assertEqual(resolve("0x1040", LIST, 0x400000).name,
                         "?Stop@CAlpha@@QAEHXZ")
        self.assertEqual(resolve("1040", LIST, 0x400000).rva, 0x1040)
        self.assertEqual(resolve("0x401044", LIST, 0x400000).rva, 0x1040)
        with self.assertRaises(LookupError):
            resolve("0x1070", LIST, 0x400000)

    def test_name_forms(self):
        self.assertEqual(resolve("??1CBeta@@UAE@XZ", LIST, 0x400000).rva, 0x1080)
        self.assertEqual(resolve("Stop@CAlpha", LIST, 0x400000).rva, 0x1040)
        with self.assertRaises(LookupError) as ambiguous:
            resolve("CAlpha", LIST, 0x400000)
        self.assertIn("names 2 functions", str(ambiguous.exception))
        with self.assertRaises(LookupError):
            resolve("?Nothing@@YAXXZ", LIST, 0x400000)


class LabelTests(unittest.TestCase):
    def test_every_sized_macro_is_read(self):
        text = ("RVA(0x00153810, 0x1a4)\nint F();\n"
                "RVA_COMPGEN(0x0016d6f0,\n            0x5, ??1CThing@@UAE@XZ)\n"
                "RVA_DYNINIT(0x00184b60, 0xa, s_init)\nDATA(0x00212340)\n")
        self.assertEqual(
            [(m.group(1), int(m.group(2), 16), int(m.group(3), 0))
             for m in _SIZED_LABEL.finditer(text)],
            [("RVA", 0x153810, 0x1A4), ("RVA_COMPGEN", 0x16D6F0, 5),
             ("RVA_DYNINIT", 0x184B60, 10)])


if __name__ == "__main__":
    unittest.main()
