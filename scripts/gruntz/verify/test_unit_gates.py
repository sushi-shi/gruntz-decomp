"""The fast tier's per-file gates, asked of one unit's files."""

import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.verify import (bans, board, casts, compiler_artifacts, enum_domains,
                           include_order, label_style, srcscan, unit_gates)

GOOD = "#include <StdAfx.h>\n\nRVA(0x00001000, 0x10)\nint F() {\n    return 1;\n}\n"


class Files(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        for module in (unit_gates, bans, board, casts, compiler_artifacts, enum_domains,
                       include_order, label_style, srcscan):
            if hasattr(module, "REPO"):
                self.enterContext(mock.patch.object(module, "REPO", self.root))
        self.enterContext(mock.patch.object(srcscan, "SRC", self.root / "src"))
        self.enterContext(mock.patch.object(srcscan, "INCLUDE", self.root / "include"))
        self.write("src/G/Play.cpp", GOOD)
        self.write("include/G/Play.h", "class CPlay;\n")
        self.write("include/G/Kinds.h", "GZ_ENUM_BEGIN(Kind)\n    KIND_A = 0,\n"
                                        "    KIND_B = 1,\nGZ_ENUM_END(Kind)\n")
        self.write("src/G/Other.cpp", "enum Mess {\n    A_ONE = 1,\n    A_TWO = 2,\n};\n")
        self.git("init", "-q", "-b", "main")
        self.git("add", ".")
        self.git("commit", "-q", "-m", "one")
        self.git("checkout", "-q", "-b", "lane/x")

    def write(self, path, text):
        (self.root / path).parent.mkdir(parents=True, exist_ok=True)
        (self.root / path).write_text(text)

    def git(self, *argv):
        subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *argv],
                       cwd=self.root, check=True, capture_output=True)

    def ask(self, *headers):
        since = unit_gates.base()
        edited = unit_gates.changed(since)
        files = unit_gates.own_files("src/G/Play.cpp", headers, edited)
        return files, unit_gates.findings(files, edited, since)

    def test_a_clean_unit_has_its_source_and_its_header(self):
        self.assertEqual(self.ask("include/G/Play.h", "include/G/Kinds.h"),
                         (["include/G/Play.h", "src/G/Play.cpp"], []))

    def test_what_the_lane_committed_counts_and_other_units_do_not(self):
        self.write("src/G/Play.cpp", GOOD + "enum Local {\n    L_ONE = 1,\n    L_TWO = 2,\n};\n")
        self.git("commit", "-q", "-am", "two")
        _files, found = self.ask()
        self.assertEqual(len(found), 1)
        self.assertIn("src/G/Play.cpp: .cpp-local enums 0 -> 1", found[0])

    def test_an_edited_header_the_unit_includes_is_its_own(self):
        self.write("include/G/Kinds.h", "#include <StdAfx.h>\nenum Bare {\n    B_ONE = 1,\n"
                                        "    B_TWO = 2\n};\n")
        files, found = self.ask("include/G/Kinds.h")
        self.assertIn("include/G/Kinds.h", files)
        text = "\n".join(found)
        self.assertIn("bare `enum Bare` in a header", text)
        self.assertIn("header includes <StdAfx.h>", text)

    def test_every_gate_is_asked(self):
        self.write("src/G/Play.cpp", "#include <StdAfx.h>\n#include <StdAfx.h>\n\n"
                   "RVA(0x1000, 0x10)\nint F() {\n    return F();\n}\n"
                   "int G(int kind) {\n    atexit(0);\n    g_playVtbl;\n"
                   "    return kind < KIND_B;\n}\n")
        _files, found = self.ask()
        text = "\n".join(found)
        for part in ("off-canon", "'F' returns a call to itself", "manual static-init hook",
                     "banned g_*Vtbl globals", "names a MEMBER of Kind", "duplicate include(s)"):
            self.assertIn(part, text)
        self.assertTrue(all(one.startswith(("src/G/Play.cpp", "manual", "'F'")) for one in found))

    def test_without_a_main_the_last_commit_is_the_base(self):
        self.git("branch", "-D", "main")
        self.assertEqual(unit_gates.base(), "HEAD")


class Counts(unittest.TestCase):
    def test_only_a_ratcheted_rise_is_told(self):
        with mock.patch.object(board, "load_baseline", lambda: {"C-style casts": 3}), \
                mock.patch.object(board, "verbatim_sources", lambda: {"src/Original.cpp"}):
            cast = "int a = (int)b;\n"
            self.assertEqual(board.rises({"src/A.cpp": (cast, cast)}), [])
            self.assertEqual(board.rises({"src/A.cpp": (cast, "")}), [])
            self.assertEqual(board.rises({"src/Original.cpp": ("", cast)}), [])
            self.assertEqual(board.rises({"src/A.cpp": ("", cast)}), [
                "src/A.cpp: C-style casts 0 -> 1 (the tree's total may not pass 3)"])

    def test_an_exception_of_another_file_is_not_missed_here(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "A.cpp"
            path.write_text("int F() { return 1; }\n")
            self.assertEqual(compiler_artifacts.file_findings([path]), [])


if __name__ == "__main__":
    unittest.main()
