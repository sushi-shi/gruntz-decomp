"""Synthetic external symbols and library plans for the incremental link."""

from contextlib import redirect_stdout
import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from gruntz.graph import archives, link
from gruntz.tool import ToolError


def _definition(name):
    return name, 0, 1, 2


def _use(name):
    return name, 0, 0, 2


class ArchivePulls(unittest.TestCase):
    def test_first_outstanding_request_and_transitive_reference(self):
        symbols = {
            "caller": [_use("local"), _use("a"), _use("b"), _use("a")],
            "helper": [_definition("local"), _use("a")],
            "one": [_definition("local"), _definition("a"), _use("c")],
            "two": [_definition("b")],
            "three": [_definition("c")],
        }
        got = list(archives.first_uses(["caller", "helper"], ["one", "three", "two"], symbols))
        self.assertEqual(got, [archives.Pull("one", "caller", "a", 1),
                               archives.Pull("three", "one", "c", 3),
                               archives.Pull("two", "caller", "b", 2)])

    def test_static_common_and_weak_symbols_do_not_trigger_pulls(self):
        symbols = {
            "caller": [("m", 8, 0, 2), ("n", 0, 0, 3), ("w", 0, 0, 105)],
            "member": [_definition("m"), _definition("n"), _definition("w")],
        }
        pull, = archives.first_uses(["caller"], ["member"], symbols)
        self.assertEqual(pull.position, -1)

    def test_partition_requires_exact_library_membership(self):
        with tempfile.TemporaryDirectory() as tmp:
            table = Path(tmp) / "order"
            groups = Path(tmp) / "groups"
            table.write_text("# order\n2\tb\t0\t0\tlib\n0\ta\t0\t0\tcmdline\n")
            for text in ("", "b\tb\n", "a\tb\n"):
                groups.write_text(text)
                with self.subTest(text=text), self.assertRaises(ToolError):
                    archives.layout(table, groups)
            groups.write_text("# member\nb\n")
            order, members = archives.layout(table, groups)
            self.assertEqual(order["a"], (0, "cmdline"))
            self.assertEqual(members, {"b": "band01.lib"})

    def test_bad_order_rows_and_non_object_inputs_are_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            table, groups = root / "order", root / "groups"
            groups.write_text("")
            for bad in ("1\tb", "x\tb\t0\t0\tcmdline", "1\tx\t0\t0\tunknown",
                        "0\tb\t0\t0\tcmdline", "1\ta\t0\t0\tcmdline"):
                table.write_text("0\ta\t0\t0\tcmdline\n" + bad)
                with self.subTest(row=bad), self.assertRaisesRegex(ToolError, "order:2"):
                    archives.layout(table, groups)
            table.write_text("0\ta\t0\t0\tcmdline\n\tb\t0\t0\tcomdat-owner\n")
            layout = archives.layout(table, groups)
            self.assertEqual(layout, ({"a": (0, "cmdline")}, {}))
            obj = root / "a.obj"
            obj.write_bytes(b"short")
            with patch.object(archives, "layout", return_value=layout), \
                    self.assertRaisesRegex(ToolError, "a.obj"):
                archives.partition([obj], root / "report")

    def test_partition_keeps_requested_order_and_reports_a_contradiction(self):
        cmd = [Path("x.obj"), Path("y.obj")]
        libs = [Path("a.obj"), Path("b.obj")]
        layout = ({"y": (0, "cmdline"), "x": (1, "cmdline"), "b": (2, "lib"),
                   "a": (3, "lib")}, {"a": "test.lib", "b": "test.lib"})
        symbols = {"x": [], "y": [_use("a"), _use("b")],
                   "a": [_definition("a")], "b": [_definition("b")]}
        with tempfile.TemporaryDirectory() as tmp, patch.object(archives, "layout", return_value=layout), \
                patch.object(archives, "Coff") as read, redirect_stdout(io.StringIO()):
            from types import SimpleNamespace
            read.side_effect = lambda p: SimpleNamespace(symbols=symbols[p.stem])
            report = Path(tmp) / "pulls.tsv"
            line, plan = archives.partition(cmd + libs, report)
            self.assertEqual(line, cmd[::-1])
            self.assertEqual(plan, [("test.lib", libs)])
            self.assertIn("earlier request in same archive", report.read_text())
            self.assertEqual(archives.partition(cmd + libs, report, ordered=True)[0], cmd)

    def test_dry_run_keeps_old_archive_and_searches_runtime_first(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(link, "winepath", side_effect=str), \
                patch.object(link, "collect_objs"), patch.object(link, "era_tool") as era, \
                patch.object(archives, "partition") as plan, patch("gruntz.graph.implib.on_disk", return_value=[]), \
                redirect_stdout(io.StringIO()):
            root = Path(tmp)
            lib = root / "test.archives" / "band01.lib"
            lib.parent.mkdir()
            lib.write_bytes(b"old")
            plan.return_value = ([root / "game.obj"], [(lib.name, [root / "other.obj"])])
            info = link.candidate(root / "test.exe", root, engine_lib=True, dry_run=True)
            lines = info["rsp"].read_text().splitlines()
            self.assertLess(lines.index("libcmt.lib"), lines.index(f'"{lib}"'))
            self.assertLess(lines.index(f'"{lib}"'), lines.index("kernel32.lib"))
            self.assertEqual(lib.read_bytes(), b"old")
            era.assert_not_called()

    def test_direct_link_includes_the_built_resource_unless_overridden(self):
        import sys
        from gruntz import graph
        from gruntz.graph import verbs
        with patch.object(verbs, "configure_if_needed"), patch.object(verbs, "ninja", return_value=0), \
                patch.object(verbs, "manifest_targets", return_value={graph.RESOURCE_RES}), \
                patch.object(link, "main", return_value=0), patch.object(sys, "argv", []):
            verbs.link_main(["--engine-lib", "--", "/verbose:lib"])
            self.assertEqual(sys.argv[1:], ["--res", graph.RESOURCE_RES,
                                            "--engine-lib", "--", "/verbose:lib"])
            for args in (["--res", "test.res"], ["--res=test.res"]):
                verbs.link_main(args)
                self.assertEqual(sys.argv[1:], args)
