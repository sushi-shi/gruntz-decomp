"""The wall class of many pairs: one disassembly an object, split by symbol."""
from __future__ import annotations

import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from gruntz.walls import pair_class


class Disassembly(unittest.TestCase):
    def test_a_whole_object_is_split_by_symbol(self):
        output = """\
00000000 <first>:
       0: 90                           \tnop
00000001 <$L1>:
       1: 90                           \tnop
00000002 <$dispatch$1>:
       2: 90                           \tnop
00000000 <second>:
       0: c3                           \tret
"""
        completed = mock.Mock(returncode=0, stdout=output, stderr="")
        with mock.patch.object(pair_class.subprocess, "run", return_value=completed):
            found = pair_class.object_assemblies(Path("unit.obj"), {"first", "second"})
        self.assertEqual(set(found), {"first", "second"})
        self.assertIn("1: 90", found["first"])
        self.assertNotIn("ret", found["first"])

    def test_a_skeleton_trims_padding_at_the_functions_extent(self):
        assembly = """\
00000010 <fn>:
      10: e8 00 00 00 00             \tcall\t0x15
      15: 74 01                       \tje\t0x18
      17: c3                          \tret
      18: 90                          \tnop
"""
        masked, calls, branches, returns, instructions, text = \
            pair_class.assembly_skeleton(b"\xe8\0\0\0\0\x74\x01\xc3", {}, assembly, set())
        self.assertEqual(masked, b"\xe8\0\0\0\0\x74\x01\xc3")
        self.assertEqual((calls, branches, returns, instructions), (1, 1, 1, 3))
        self.assertIn("0:\tcall 0x15", text)


class Classes(unittest.TestCase):
    def test_every_bound_row_is_classed_once(self):
        bindings = [SimpleNamespace(unit="u", name="f"), SimpleNamespace(unit="v", name="g")]
        rows = [{"unit": "v", "symbol": "g", "rva": "0x20"},
                {"unit": "u", "symbol": "f", "rva": "0x10"},
                {"unit": "u", "symbol": "unbound", "rva": "0x30"},
                {"unit": "u", "symbol": "f", "rva": ""}]
        with mock.patch("gruntz.model.resolve",
                        return_value=SimpleNamespace(functions=bindings)), \
                mock.patch.object(pair_class, "classify_pair",
                                  side_effect=lambda b, _cache, _names: (b.name + "!", {})):
            self.assertEqual(pair_class.classes(rows), {("u", "f"): "f!", ("v", "g"): "g!"})


if __name__ == "__main__":
    unittest.main()
