"""The drivers around ninja: what a run writes, and when it configures again
(no compiler)."""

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
                mock.patch("gruntz.verify.classify.scored_rvas", lambda _scored: {self.KEY: 0x1000}), \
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


class DeletedHeader(unittest.TestCase):
    MANIFEST = ("rule cl\n  command = PYTHONPATH=/r/scripts python3 -m x\n"
                "build build/base/u.obj: cl src/U.cpp | include/Kept.h $\n"
                "    include/Gone.h scripts/gruntz/cc.py build/gen/never.id\n")

    @contextlib.contextmanager
    def tree(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for rel in ("src/U.cpp", "include/Kept.h", "scripts/gruntz/cc.py"):
                (root / rel).parent.mkdir(parents=True, exist_ok=True)
                (root / rel).write_text("")
            (root / "build").mkdir()
            (root / "build/build.ninja").write_text(self.MANIFEST)
            with mock.patch.object(verbs, "REPO", root), \
                    mock.patch.object(verbs, "toolchain_repinned", lambda: False):
                yield root

    def test_only_tracked_inputs_that_are_gone_are_named(self):
        with self.tree():
            self.assertEqual(verbs.missing_inputs(), ["include/Gone.h"])

    def test_a_missing_header_configures_again_once(self):
        with self.tree() as root:
            def emit():
                (root / "build/build.ninja").write_text(
                    self.MANIFEST.replace("    include/Gone.h ", "    "))
                return 1, 0
            with mock.patch("gruntz.graph.emit.emit", side_effect=emit) as emitted, \
                    contextlib.redirect_stdout(io.StringIO()), \
                    contextlib.redirect_stderr(io.StringIO()) as err:
                verbs.configure_if_needed()
                verbs.configure_if_needed()
            self.assertEqual(emitted.call_count, 1)
            self.assertIn("include/Gone.h", err.getvalue())

    def test_a_unit_whose_source_is_gone_is_an_answer(self):
        with self.tree() as root:
            (root / "src/U.cpp").unlink()
            with mock.patch("gruntz.graph.emit.emit", lambda: (1, 0)), \
                    contextlib.redirect_stdout(io.StringIO()), \
                    contextlib.redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as stop:
                    verbs.configure_if_needed()
            self.assertIn("config/units.toml", str(stop.exception))


if __name__ == "__main__":
    unittest.main()
