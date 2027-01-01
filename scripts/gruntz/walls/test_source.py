"""Small COFF controls for candidate source annotations, without a compiler."""
from pathlib import Path, PureWindowsPath
import struct
import tempfile
import unittest
from unittest.mock import patch

from gruntz.compare.canonicalize import CoffObject
from gruntz.compare.test_function_sizes import obj
from gruntz.walls import diagnose, source


CODE = b"\xe8\0\0\0\0\x90\xc3"
NAME = "_subject"
FILE = "src/demo.cpp"


def debug_object(filename=FILE, *, lines=((4, 0), (5, 1), (6, 0x7fff)), size=len(CODE)):
    # The fixture already has two symbols. .file and one auxiliary record
    # precede the function, whose TagIndex points to .bf at index 6.
    file_aux = filename.encode("ascii").ljust(18, b"\0")
    assert len(file_aux) == 18
    return obj(CODE, relocs=((1, 1, 20),), lines=lines, extra=(
        (".file", 0, -2, 0, 103, file_aux),
        (NAME, 0, 1, 0x20, 2, struct.pack("<II10x", 6, size)),
        (".bf", 0, 1, 0, 101, struct.pack("<4xH12x", 2)),
    ))


def compared(code=CODE, *, site=1, target=1, kind=20):
    return obj(code, relocs=((site, target, kind),), extra=((NAME, 0, 1, 0x20, 2, b""),))


class CandidateLines(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        for path in (FILE, "include/draw.h"):
            p = self.root / path
            p.parent.mkdir()
            p.write_text(f"// {path}\nint f() {{\n    return g();\n}}\n")
        self.enterContext(patch.object(source, "REPO", self.root))
        self.enterContext(patch.object(source.Scanner, "headers", return_value=["include/draw.h"]))

    def test_function_anchor_and_return_to_opening_line(self):
        filename, begin, rows = source.line_records(CoffObject(debug_object()), NAME)
        self.assertEqual((filename, begin, rows), (FILE, 2, [(5, 3), (6, 2)]))
        labels = source.verified_lines(debug_object(), compared(), NAME, FILE)
        self.assertIn("[entry]", labels[0][0])
        self.assertEqual(labels[5], ["src/demo.cpp:3  return g();"])
        self.assertEqual(labels[6], ["src/demo.cpp:2  int f() {"])

    def test_header_body_uses_its_own_file_and_wine_path(self):
        labels = source.verified_lines(debug_object(r"INCLUDE\Draw.H"), compared(), NAME, FILE)
        self.assertEqual(labels[5], ["include/draw.h:3  return g();"])
        path = "Z:" + (self.root / FILE).as_posix().replace("/", "\\")
        self.assertEqual(source._owner(path, FILE), FILE)

    def test_the_files_of_a_trial_are_read_where_they_lie(self):
        work = self.root / "build/try/u.1"
        for path, text in ((FILE, "// trial\nint f() {\n    return h();\n}\n"),
                           ("include/new.h", "// new\nint n() {\n    return 1;\n}\n")):
            (work / path).parent.mkdir(parents=True)
            (work / path).write_text(text)
        (self.root / "include/new.h").write_text("")
        labels = source.verified_lines(debug_object(), compared(), NAME, FILE, work)
        self.assertEqual(labels[5], ["src/demo.cpp:3  return h();"])
        for path in (FILE, "include/new.h"):
            drive = "Z:" + (work / path).as_posix().replace("/", "\\")
            self.assertEqual(source._owner(drive, FILE, work), path)
        with self.assertRaises(ValueError):    # without the trial it is unknown
            source._owner(r"INCLUDE\New.h", FILE)

    def test_the_checkout_can_have_a_drive_of_its_own(self):
        with patch.object(source, "_drive_path", lambda _folder: PureWindowsPath("G:\\")):
            self.assertEqual(source._owner(r"G:\src\demo.cpp", FILE), FILE)
            with self.assertRaisesRegex(ValueError, "not below"):
                source._owner(r"Z:\src\demo.cpp", FILE)

    def test_refuse_unrelated_sources_and_invalid_lines(self):
        for other in ("other.cpp", "../demo.cpp", r"C:\src\demo.cpp", r"Z:\src\demo.cpp"):
            with self.subTest(other=other), self.assertRaises(ValueError):
                source.verified_lines(debug_object(other), compared(), NAME, FILE)
        with self.assertRaisesRegex(ValueError, "outside"):
            source.verified_lines(debug_object(lines=((4, 0), (5, 40))), compared(), NAME, FILE)

    def test_require_the_whole_contribution_and_every_relocation(self):
        for base in (compared(CODE + b"\x90"), compared(b"\xe8\x01" + CODE[2:]),
                     compared(site=2), compared(target=0), compared(kind=6)):
            with self.subTest(base=base[:20]), self.assertRaisesRegex(ValueError, "differ"):
                source.verified_lines(debug_object(), base, NAME, FILE)

    def test_reject_bad_anchor_missing_records_and_invalid_ranges(self):
        for raw in (debug_object(lines=((0, 0), (5, 1))), debug_object(lines=()),
                    debug_object(lines=((4, 0),)), debug_object(size=len(CODE) + 1),
                    debug_object(lines=((4, 0), (len(CODE), 1)))):
            with self.assertRaises(ValueError):
                source.line_records(CoffObject(raw), NAME)
        truncated = bytearray(debug_object())
        struct.pack_into("<H", truncated, 20 + 34, 4)
        with self.assertRaisesRegex(ValueError, "truncated"):
            source.line_records(CoffObject(truncated), NAME)

    def test_repeated_offset_keeps_each_statement_once(self):
        raw = debug_object(lines=((4, 0), (5, 1), (5, 1), (5, 2)))
        self.assertEqual(len(source.verified_lines(raw, compared(), NAME, FILE)[5]), 2)


class SourceDiff(unittest.TestCase):
    asm = "  0:\te8 00 00 00 00 \tcall 0x5\n  5:\t90 \tnop\n  6:\tc3 \tret\n"

    def test_first_difference_includes_references_before_changed_bytes(self):
        a = {1: ("_callee", 20)}
        b = {1: ("_other", 20)}
        self.assertIsNone(source.first_difference(CODE, CODE, a, a))
        self.assertEqual(source.first_difference(CODE, CODE[:-1], a, a), 6)
        self.assertEqual(source.first_difference(CODE, CODE[:-1], a, b), 1)
        self.assertEqual(source.first_difference(CODE, CODE, a, {}), 1)
        self.assertEqual(source.first_difference(CODE, CODE, a, {1: ("_callee", 6)}), 1)
        self.assertEqual(source.first_difference(CODE, b"X" + CODE, a, b), 0)

    def test_referents_preserve_site_type_and_stored_addend(self):
        rel = {1: ("_callee", 20)}
        self.assertEqual(diagnose._referents(rel, CODE), ["+0x1 REL32 _callee"])
        plus = b"\xe8\x04" + CODE[2:]
        self.assertEqual(diagnose._referents(rel, plus), ["+0x1 REL32 _callee+0x4"])
        self.assertNotEqual(diagnose._referents({1: ("_callee", 6)}, CODE),
                            diagnose._referents(rel, CODE))

    def test_highlight_containing_instruction_or_end(self):
        rel = {1: ("_callee", 20)}
        labels = {0: ["demo.cpp:2"], 5: ["demo.cpp:3"]}
        rows = source.listing(self.asm, rel, labels, 4, False, len(CODE), NAME)
        self.assertIn("demo.cpp:2", rows[0])
        self.assertIn(">> 0:", rows[1])
        self.assertIn("_callee", rows[1])
        self.assertEqual(sum(">>" in row for row in rows), 1)
        rows = source.listing(self.asm, rel, {}, len(CODE), False, len(CODE), NAME)
        self.assertIn(">> 7: [end of function]", rows[-1])
        rows = source.listing(self.asm, rel, {}, None, True, len(CODE), NAME)
        self.assertFalse(any(">>" in row for row in rows))

    def test_switch_table_is_data(self):
        asm = ("  0:\tff 24 85 08 00 00 00 \tjmp DWORD PTR [eax*4+0x8]\n"
               "  7:\t90 \tnop\n  8:\te8 00 00 00 00 \tcall 0xd\n")
        rows = source.listing(asm, {3: (NAME, 6)}, {}, 9, True, 13, NAME)
        self.assertIn(">> 8: [switch data", rows[-1])
        self.assertFalse(any("call" in row for row in rows))
