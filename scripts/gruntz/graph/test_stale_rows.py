"""The warning that ends `gruntz build verify`."""

import contextlib
import io
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock

from gruntz.graph import verbs


class StaleRows(unittest.TestCase):
    def said(self, scores: dict) -> str:
        rows = [SimpleNamespace(unit="u", function="a"), SimpleNamespace(unit="u", function="b"),
                SimpleNamespace(unit="v", function="c")]
        out = io.StringIO()
        with tempfile.TemporaryDirectory() as work:
            here = Path(work)
            (here / "table.tsv").touch()
            (here / "report.json").touch()
            with mock.patch("gruntz.names_in_front.TABLE", here / "table.tsv"), \
                    mock.patch.object(verbs, "REPO", here), \
                    mock.patch.object(verbs.graph, "REPORT_JSON", "report.json"), \
                    mock.patch("gruntz.names_in_front.table.read", return_value=rows), \
                    mock.patch("gruntz.verify.scores.load", return_value=None), \
                    mock.patch("gruntz.verify.scores.functions", return_value=scores), \
                    contextlib.redirect_stdout(out):
                verbs.print_stale_rows()
        return out.getvalue()

    def test_silent_while_every_row_holds(self):
        self.assertEqual(self.said({("u", "a"): 100.0, ("u", "b"): 100.0, ("v", "c"): 100.0}), "")

    def test_the_units_whose_rows_do_not_hold(self):
        text = self.said({("u", "a"): 99.9, ("v", "c"): 100.0})
        self.assertIn("2 function(s)", text)
        self.assertIn("u 2.", text)
        self.assertNotIn("v ", text)


if __name__ == "__main__":
    unittest.main()
