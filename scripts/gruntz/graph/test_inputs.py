"""A digest moves with everything that decides an object, and with nothing else."""
import os
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.graph import inputs


class Digests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.write("src/A.cpp", '#include <Mod/A.h>\n#include <windows.h>\nint a;\n')
        self.write("include/Mod/A.h", '#include "B.h"\n')
        self.write("include/Mod/B.h", "struct B {};\n")
        self.write("include/Mod/Other.h", "struct Other {};\n")
        self.write("vendor/zlib/zlib.h", "int z;\n")
        for name in ("gruntz.graph.scan.REPO", "gruntz.graph.inputs.REPO"):
            self.enterContext(mock.patch(name, self.root))
        self.enterContext(mock.patch("gruntz.tool.wine.winepath",
                                     lambda p: str(p).replace(str(self.root), "G:")))

    def write(self, rel, text):
        path = self.root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def key(self, source="src/A.cpp", flags=("/O2",), **more):
        return inputs.object_key(source, list(flags),
                                 inputs=inputs.Inputs(self.root), **more)

    def test_every_reached_header_counts(self):
        before = self.key()
        self.assertEqual(self.key(), before)
        self.write("include/Mod/B.h", "struct B { int x; };\n")
        changed = self.key()
        self.assertNotEqual(changed, before)
        self.write("vendor/zlib/zlib.h", "long z;\n")
        self.assertNotEqual(self.key(), changed)

    def test_an_unrelated_header_and_a_time_stamp_do_not(self):
        before = self.key()
        self.write("include/Mod/Other.h", "struct Other { int y; };\n")
        os.utime(self.root / "src/A.cpp", (5, 5))
        self.assertEqual(self.key(), before)

    def test_flags_count_and_image_count(self):
        keys = {self.key(), self.key(flags=("/O2", "/GX")), self.key(told={"?f@@YAXXZ": (3, 0)}),
                self.key(pch=("StdAfx.h", "aa")), self.key(pch=("StdAfx.h", "bb"))}
        self.assertEqual(len(keys), 5)

    def test_a_relative_and_an_absolute_source_are_one(self):
        self.assertEqual(self.key(), self.key(self.root / "src/A.cpp"))

    def test_a_source_outside_the_tree_or_in_build_has_no_digest(self):
        self.assertIsNone(self.key("/tmp/elsewhere.cpp"))
        self.assertIsNone(self.key("build/probe.cpp"))

    def test_two_checkouts_with_the_same_drive_agree(self):
        before = self.key()
        other = self.root / "moved-to-a-longer-name"
        for rel in ("src/A.cpp", "include/Mod/A.h", "include/Mod/B.h", "vendor/zlib/zlib.h"):
            (other / rel).parent.mkdir(parents=True, exist_ok=True)
            (other / rel).write_bytes((self.root / rel).read_bytes())
        with mock.patch("gruntz.graph.scan.REPO", other), \
                mock.patch("gruntz.graph.inputs.REPO", other), \
                mock.patch("gruntz.tool.wine.winepath",
                           lambda p: str(p).replace(str(other), "G:")):
            self.assertEqual(inputs.object_key("src/A.cpp", ["/O2"],
                                               inputs=inputs.Inputs(other)), before)

    def test_a_signature_is_of_this_content(self):
        output = self.root / "build/objdiff/base/a.obj"
        self.write("build/objdiff/base/a.obj", "made from k")
        self.assertFalse(inputs.signed(output, "k"))
        inputs.sign(output, "k")
        self.assertTrue(inputs.signed(output, "k"))
        self.assertFalse(inputs.signed(output, "l"))
        output.write_text("edited by hand")
        self.assertFalse(inputs.signed(output, "k"))
        inputs.sign(output, None)
        self.assertFalse(inputs.receipt(output).exists())


if __name__ == "__main__":
    unittest.main()
