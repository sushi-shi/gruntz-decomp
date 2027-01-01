"""The drivers around ninja: what a run writes, and when it configures again
(no compiler)."""

import contextlib
import io
import os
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


class Trials(unittest.TestCase):
    """One bad source of several does not hide the others."""

    def run_tries(self, names, broken=()):
        from gruntz.graph import trial
        from gruntz.tool import ToolError

        @contextlib.contextmanager
        def tried(_unit, one):
            if one.source.name in broken:
                raise ToolError("cl produced no object (rc=2): error C2059")
            yield one.source
        out, err = io.StringIO(), io.StringIO()
        with tempfile.TemporaryDirectory() as directory:
            files = [trial.variant(str(Path(directory) / name)) for name in names]
            for one in files:
                one.source.write_text("")
            with mock.patch.object(trial, "tried", tried), \
                    contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                found, failed = trial.each("u", files, "match", lambda made: made.name)
        return [(number, used) for number, _path, used in found], failed, err.getvalue()

    def test_a_source_that_does_not_compile_is_reported_and_passed_over(self):
        found, failed, err = self.run_tries(["a", "b", "c"], broken=("b",))
        self.assertEqual((found, failed), ([(1, "a"), (3, "c")], 1))
        self.assertRegex(err, r"\[match\] .*/b: cl produced no object")
        self.assertIn("C2059", err)

    def test_a_missing_file_is_named_before_any_compile(self):
        from gruntz.graph import trial
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            here = trial.variant(__file__)
            self.assertTrue(trial.missing([here, trial.variant(
                f"include/A.h={__file__},include/B.h=/no/such")], "match"))
            self.assertFalse(trial.missing([here], "match"))
        self.assertIn("no such file: /no/such", err.getvalue())

    def test_what_a_trial_replaces(self):
        from gruntz.graph.trial import variant
        self.assertEqual(variant("/t/A.cpp")[1:3], (Path("/t/A.cpp"), {}))
        self.assertEqual(variant("src/G/A.cpp=/t/a,./include/G/A.h=/t/b")[1:3],
                         (None, {"src/G/A.cpp": Path("/t/a"), "include/G/A.h": Path("/t/b")}))
        self.assertEqual(variant("/t/A.cpp,include/G/A.h=b")[1:3],
                         (Path("/t/A.cpp"), {"include/G/A.h": Path("b")}))
        for bad, why in (("/t/A.h", "include/.../A.h=/t/A.h"), ("a.cpp,b.cpp", "two sources"),
                         ("vendor/zlib/zlib.h=x", "under include/ or src/"),
                         ("include/G/A.h=", "PLACE=FILE"), ("../include/A.h=x", "PLACE=FILE")):
            with self.assertRaisesRegex(ValueError, why):
                variant(bad)

    def test_a_unit_takes_what_it_reads(self):
        from gruntz.graph import trial
        rows = {"u": {"unit": "u", "source": "src/G/U.cpp"}}
        scanner = mock.Mock()
        scanner.return_value.headers.return_value = ["include/G/U.h", "include/G/Both.h"]
        with mock.patch("gruntz.manifest.by_unit", lambda: rows), \
                mock.patch("gruntz.graph.scan.Scanner", scanner):
            def takes(text):
                source, headers = trial.part_of("u", trial.variant(text))
                return source and str(source), sorted(headers)
            self.assertEqual(takes("include/G/U.h=a,include/G/Other.h=b"),
                             (None, ["include/G/U.h"]))
            self.assertEqual(takes("src/G/U.cpp=c,include/G/New.h=d"),
                             ("c", ["include/G/New.h"]))
            self.assertEqual(takes("src/G/V.cpp=c"), (None, []))

    def test_the_replaced_headers_are_searched_first_and_only_then(self):
        from gruntz.graph import trial
        with mock.patch.dict(os.environ, {"CL": "/W3"}), \
                mock.patch("gruntz.tool.wine.winepath", lambda path: f"G:{path}"):
            with trial._searched_first(Path("/w/include")):
                self.assertEqual(os.environ["CL"], "/IG:/w/include /W3")
            self.assertEqual(os.environ["CL"], "/W3")
            with trial._searched_first(None):
                self.assertEqual(os.environ["CL"], "/W3")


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
