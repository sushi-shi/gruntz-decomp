"""`gruntz match` writes tracked files only when it is told to (no compiler)."""

import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.graph import match_report, verbs


class Record(unittest.TestCase):
    KEY = ("u", "?F@@YAXXZ")

    def run_report(self, table: Path, **options) -> str:
        bank = {self.KEY: {"best": 98.0, "cur": 60.0, "hist": 98.0, "fp": "old",
                           "addr": 0x1000, "tries": 1, "state": ""}}
        out = io.StringIO()
        with mock.patch.object(verbs, "RECOVERY_TODO", table), \
                mock.patch.object(verbs, "REPO", table.parent), \
                mock.patch("gruntz.names_in_front.lines", lambda *_a: {}), \
                mock.patch("gruntz.verify.baseline.load", lambda: bank), \
                mock.patch("gruntz.verify.classify.model_rvas", lambda: {self.KEY: 0x1000}), \
                mock.patch("gruntz.verify.fingerprints.regenerate", lambda: 0), \
                mock.patch("gruntz.verify.fingerprints.fingerprinter",
                           lambda: (lambda *_key: "new", None, set())), \
                contextlib.redirect_stdout(out):
            verbs.print_unit_functions(["u"], {self.KEY: 60.0},
                                       match_report.Previous({}, {}), **options)
        return out.getvalue()

    def test_a_run_names_the_resets_and_writes_nothing(self):
        with tempfile.TemporaryDirectory() as directory:
            table = Path(directory) / "recovery.tsv"
            said = self.run_report(table)
            self.assertIn("[reset]", said)
            self.assertIn("--record", said)
            self.assertFalse(table.exists())

    def test_record_keeps_the_highest_lost_score(self):
        with tempfile.TemporaryDirectory() as directory:
            table = Path(directory) / "recovery.tsv"
            table.write_text("rva\tunit\tfunction\tlost_max\tcur\n"
                             "0x001000\tu\t?F@@YAXXZ\t99.5000\t70.0000\n")
            self.run_report(table, record=True)
            self.assertEqual(table.read_text().splitlines()[1:],
                             ["0x001000\tu\t?F@@YAXXZ\t99.5000\t60.0000"])


if __name__ == "__main__":
    unittest.main()
