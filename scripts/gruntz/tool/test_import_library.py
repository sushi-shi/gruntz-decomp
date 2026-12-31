"""The vendor import library: exports in, unsigned long-format members out."""

import struct
import tempfile
import unittest
from pathlib import Path

from gruntz.graph.archives import Archive, read_module
from gruntz.tool import import_library as il


def dll(names, title="probe.dll", base_rva=0x1000):
    """A PE image with nothing but an export directory in one section."""
    count = len(names)
    table = 40 + 4 * count
    strings, at = b"", base_rva + table
    title_at = at
    strings += title.encode() + b"\0"
    pointers = []
    for name in names:
        pointers.append(at + len(strings))
        strings += name.encode() + b"\0"
    body = struct.pack("<IIHHIIIIIII", 0, 0, 0, 0, title_at, 1, count, count, 0,
                       base_rva + 40, 0)
    body += struct.pack(f"<{count}I", *pointers) + strings
    header = 0x80
    optional = bytearray(224)
    struct.pack_into("<H", optional, 0, 0x10B)
    struct.pack_into("<I", optional, 96, base_rva)
    out = bytearray(0x200)
    out[:2] = b"MZ"
    struct.pack_into("<I", out, 0x3C, header)
    struct.pack_into("<4sHHIIIHH", out, header, b"PE\0\0", 0x14C, 1, 0, 0, 0, 224, 0)
    out[header + 24:header + 248] = optional
    struct.pack_into("<8sIIII", out, header + 248, b".edata", len(body), base_rva,
                     len(body), 0x200)
    return bytes(out) + body


NAMES = ("Plain", "_Alpha@4", "_Beta@12")


class DllExports(unittest.TestCase):
    def read(self, data):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "x.dll"
            path.write_bytes(data)
            return il.dll_exports(path)

    def test_the_name_table_in_order(self):
        self.assertEqual(self.read(dll(NAMES)), il.Exports("probe.dll", NAMES))

    def test_what_is_not_a_sorted_export_table_is_refused(self):
        for data in (b"", b"MZ" + bytes(100), dll(("_B@0", "_A@0")),
                     dll(NAMES)[:0x210]):
            with self.assertRaises(ValueError):
                self.read(data)


class Library(unittest.TestCase):
    def setUp(self):
        self.exports = il.Exports("probe.dll", NAMES)
        self._folder = tempfile.TemporaryDirectory()
        self.addCleanup(self._folder.cleanup)
        self.path = il.write(self.exports, Path(self._folder.name) / "probe.lib")

    def test_symbols_keep_a_stdcall_name_and_prefix_a_c_one(self):
        self.assertEqual(il.symbol("_Alpha@4"), "_Alpha@4")
        self.assertEqual(il.symbol("AIL_startup"), "_AIL_startup")
        self.assertEqual(il.symbol("?Get@C@@QAEHXZ"), "?Get@C@@QAEHXZ")

    def test_the_linkers_directory_lists_every_public(self):
        archive = Archive.read(self.path)
        self.assertEqual(set(archive.directory), {
            "__IMPORT_DESCRIPTOR_probe", "__NULL_IMPORT_DESCRIPTOR",
            "\x7fprobe_NULL_THUNK_DATA", "_Plain", "__imp__Plain", "_Alpha@4",
            "__imp__Alpha@4", "_Beta@12", "__imp__Beta@12"})
        module = archive.member(archive.directory["__imp__Beta@12"])
        self.assertEqual(module.label, "probe.lib(probe.dll)")
        self.assertEqual(module.imports, "_Beta@12")
        self.assertIn(("U", "__IMPORT_DESCRIPTOR_probe"), module.symbols)
        # the undecorated export is reached with, and stored without, the underscore
        self.assertEqual(archive.member(archive.directory["_Plain"]).imports, "Plain")
        # the descriptor pulls the two members that end the tables
        first = archive.member(archive.directory["__IMPORT_DESCRIPTOR_probe"])
        self.assertEqual([name for role, name in first.symbols if role == "U"],
                         ["__NULL_IMPORT_DESCRIPTOR", "\x7fprobe_NULL_THUNK_DATA"])

    def test_the_hint_is_the_place_in_the_name_table(self):
        for hint, (body, _names) in enumerate(il.members(self.exports)[3:]):
            sections = struct.unpack_from("<H", body, 2)[0]
            entries = [body[20 + 40 * i:60 + 40 * i] for i in range(sections)]
            entry = next(e for e in entries if e[:8] == b".idata$6")
            size, at = struct.unpack_from("<II", entry, 16)
            self.assertEqual(struct.unpack_from("<H", body, at)[0], hint)
            self.assertEqual(size % 2, 0)

    def test_no_member_is_signed(self):
        for body, _names in il.members(self.exports):
            self.assertNotIn(b"@comp.id", body)
            read_module(body, "member")            # and each is a whole object

    def test_the_file_is_reproducible_and_kept_when_unchanged(self):
        before = self.path.stat().st_mtime_ns
        il.write(self.exports, self.path)
        self.assertEqual(self.path.stat().st_mtime_ns, before)
        self.assertEqual(il.library(self.exports), self.path.read_bytes())

    def test_a_dll_name_too_long_for_a_member_header_is_refused(self):
        with self.assertRaises(ValueError):
            il.library(il.Exports("a-very-long-name.dll", NAMES))


if __name__ == "__main__":
    unittest.main()
