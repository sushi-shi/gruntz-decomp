"""What `gruntz sibling find` says of one function (no build needed)."""

import contextlib
import io
from types import SimpleNamespace
import unittest
from unittest import mock

from gruntz.sibling import tables, verbs


class Find(unittest.TestCase):
    def said(self, instructions: int) -> tuple[int, str]:
        function = SimpleNamespace(rva=0x1000, size=0x40, unit="u", name="f", best=100.0)
        build = SimpleNamespace(key="demo", family="gruntz", linked="1998-12-05")
        codes = SimpleNamespace(insns=lambda _rva: [None] * instructions)
        out = io.StringIO()
        with mock.patch.object(verbs, "_tables", return_value=(
                SimpleNamespace(image_base=0x400000), [function], [build],
                {"demo": {0x1000: {"s": tables.ABSENT}}})), \
                mock.patch.object(verbs.fns, "resolve", return_value=function), \
                mock.patch.object(tables, "retail_pattern", return_value=SimpleNamespace(
                    comparable=True, fixed=30)), \
                mock.patch.object(verbs, "Codes", return_value=codes), \
                contextlib.redirect_stdout(out):
            return verbs.find(SimpleNamespace(function="0x1000")), out.getvalue()

    def test_a_short_function_is_never_searched_for_and_that_is_said(self):
        rc, text = self.said(11)
        self.assertEqual(rc, 0)
        self.assertIn("11 instructions: a function of fewer than 12", text)

    def test_nothing_is_said_of_a_longer_one(self):
        rc, text = self.said(12)
        self.assertEqual(rc, 0)
        self.assertIn("absent", text)
        self.assertNotIn("fewer than", text)


if __name__ == "__main__":
    unittest.main()
