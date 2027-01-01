from __future__ import annotations

import os
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.core import local
from gruntz.sibling import builds
from gruntz.sibling.image import ImageError, Program
from gruntz.delink.coffx import Obj
from gruntz.sibling.objects import object_codes, object_functions

BASE = 0x400000


def pe(text: bytes, rdata: bytes = b"") -> bytes:
    """A minimal PE32 image: .text at RVA 0x1000, .rdata at RVA 0x3000."""
    sections = [(b".text", 0x1000, text)]
    if rdata:
        sections.append((b".rdata", 0x3000, rdata))
    header = bytearray(0x400)
    header[:2] = b"MZ"
    struct.pack_into("<I", header, 0x3C, 0x40)
    header[0x40:0x44] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", header, 0x44, 0x14C, len(sections),
                     0x36686D00, 0, 0, 0xE0, 0x10F)
    optional = 0x40 + 24
    struct.pack_into("<H", header, optional, 0x10B)
    struct.pack_into("<I", header, optional + 28, BASE)
    struct.pack_into("<I", header, optional + 56, 0x5000)       # SizeOfImage
    out, raw = bytes(), 0x400
    for i, (name, rva, data) in enumerate(sections):
        struct.pack_into("<8sIIII", header, optional + 0xE0 + 40 * i,
                         name, len(data), rva, len(data), raw)
        out += data
        raw += len(data)
    return bytes(header) + out


def code(size: int = 0x100) -> bytearray:
    return bytearray(b"\xcc" * size)


def put(text: bytearray, off: int, data: bytes) -> None:
    text[off:off + len(data)] = data


def rel32(site_rva: int, target_rva: int) -> bytes:
    return struct.pack("<i", target_rva - (site_rva + 4))


class ProgramTests(unittest.TestCase):
    def open(self, image: bytes) -> Program:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        path = Path(tmp.name) / "image.exe"
        path.write_bytes(image)
        return Program(path)

    def test_header_fields_and_ranges(self):
        prog = self.open(pe(bytes(0x40)))
        self.assertEqual(prog.linked, "1998-12-04")
        self.assertEqual(prog.code_range, (0x1000, 0x1040))
        self.assertEqual(prog.absolute_range, (0x401000, 0x405000))
        self.assertEqual(prog.body(0x1010, 8), bytes(8))
        self.assertEqual(prog.body(0x1038, 16), b"")

    def test_not_a_program_is_reported_not_raised_raw(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        path = Path(tmp.name) / "junk.exe"
        path.write_bytes(b"MZ" + bytes(0x200))
        with self.assertRaises(ImageError):
            Program(path)
        with self.assertRaises(ImageError):
            Program(Path(tmp.name) / "absent.exe")

    def test_thunk_table_with_an_unused_slot(self):
        text = code()
        put(text, 0, b"\xcc" * 5)                              # unused slot
        put(text, 5, b"\xe9" + rel32(0x1006, 0x1040))
        put(text, 10, b"\xe9" + rel32(0x100B, 0x1080))
        put(text, 15, b"\x55\x8b\xec")                         # not a thunk
        put(text, 0x40, b"\x55\xc3")
        put(text, 0x80, b"\x55\xc3")
        prog = self.open(pe(bytes(text)))
        self.assertEqual(prog.thunk_end, 0x100F)
        self.assertEqual(prog.through_thunk(0x1005), 0x1040)
        self.assertEqual(prog.through_thunk(0x1000), 0x1000)   # unused slot
        self.assertEqual(prog.through_thunk(0x1040), 0x1040)   # not a thunk
        self.assertEqual(prog.starts(), [0x1040, 0x1080])

    def test_no_thunk_table(self):
        prog = self.open(pe(b"\x55\x8b\xec\xc3" + b"\xcc" * 12))
        self.assertEqual(prog.thunk_end, 0x1000)

    def test_starts_from_calls_pointers_and_fill_boundaries(self):
        text = code(0x200)
        put(text, 0x00, b"\x55\xe8" + rel32(0x1002, 0x1040) + b"\xc3")
        put(text, 0x40, b"\x33\xc0\xc3")                   # called
        put(text, 0x80, b"\x8b\xc1\xc3")                   # vtable slot only
        put(text, 0xC0, b"\x8b\xc2\xc3")                   # nothing refers
        # a call into the middle of code is not a start: nothing ends before
        put(text, 0x100, b"\x55" * 0x30 + b"\xc3")
        put(text, 0x140, b"\xe8" + rel32(0x1141, 0x1120) + b"\xc3")
        # a 16-aligned jump table after fill is not a start
        put(text, 0x180, b"\xff\x24\x85" + struct.pack("<I", BASE + 0x1190)
            + b"\xc3")
        put(text, 0x190, struct.pack("<II", BASE + 0x1187, BASE + 0x1187))
        rdata = struct.pack("<II", BASE + 0x1080, 0x12345678)
        prog = self.open(pe(bytes(text), rdata))
        self.assertEqual(prog.starts(),
                         [0x1040, 0x1080, 0x10C0, 0x1100, 0x1140, 0x1180])
        self.assertEqual(prog.next_start(0x1040), 0x1080)
        self.assertEqual(prog.next_start(0x1040, [0x1060]), 0x1060)
        self.assertEqual(prog.next_start(0x1180), 0x1200)  # the section end


def coff(text: bytes, symbols: list[tuple[str, int, int, int]],
         relocations: list[int]) -> bytes:
    """One .text section; symbols are (name, value, type, storage class)."""
    names = bytearray(b"\0\0\0\0")
    table = bytearray()
    for name, value, kind, storage in [(".text", 0, 0, 3), *symbols]:
        raw = name.encode()
        if len(raw) <= 8:
            field = raw.ljust(8, b"\0")
        else:
            field = struct.pack("<II", 0, len(names))
            names += raw + b"\0"
        table += field + struct.pack("<IhHBB", value, 1, kind, storage, 0)
    struct.pack_into("<I", names, 0, len(names))
    raw_at = 20 + 40
    reloc_at = raw_at + len(text)
    symbols_at = reloc_at + 10 * len(relocations)
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, symbols_at,
                         len(symbols) + 1, 0, 0)
    section = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(text), raw_at,
                          reloc_at, 0, len(relocations), 0, 0x60500020)
    relocs = b"".join(struct.pack("<IIH", site, 0, 6) for site in relocations)
    return header + section + text + relocs + bytes(table) + bytes(names)


class ObjectTests(unittest.TestCase):
    def test_functions_are_cut_at_the_next_symbol_and_relocs_masked(self):
        first = b"\x55\x8b\xec\xe8\0\0\0\0\x5d\xc3"            # reloc at 4
        second = b"\xa1\0\0\0\0\x40\xc3"                        # reloc at 17
        text = first + b"\x90" * 6 + second + b"\xcc" * 9
        blob = coff(text, [("?First@CThing@@QAEHXZ", 0, 0x20, 2),
                           ("$L100", 3, 0, 6),                 # a label
                           ("_second", 16, 0x20, 3)], [4, 17])
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        path = Path(tmp.name) / "unit.obj"
        path.write_bytes(blob)
        got = {f.name: f.pattern for f in object_functions(path)}
        self.assertEqual(sorted(got), ["?First@CThing@@QAEHXZ", "_second"])
        one = got["?First@CThing@@QAEHXZ"]
        self.assertEqual((one.size, one.fixed), (10, 6))
        self.assertEqual(one.segments, ((0, b"\x55\x8b\xec\xe8"),
                                        (8, b"\x5d\xc3")))
        two = got["_second"]
        self.assertEqual((two.size, two.fixed), (7, 3))
        self.assertEqual(two.segments, ((0, b"\xa1"), (5, b"\x40\xc3")))


    def test_codes_are_decoded_as_an_image_s_are(self):
        # mov eax,[esi+8]; call outside; mov ecx,[datum]; jmp [eax*4+table];
        # ret; the table
        text = (b"\x8b\x46\x08\xe8\0\0\0\0\x8b\x0d\0\0\0\0"
                b"\xff\x24\x85\0\0\0\0\xc3" b"\0\0\0\0")
        blob = coff(text, [("_first", 0, 0x20, 2), ("$L7", 22, 0, 6)], [])
        relocations = {4: ("_other", 20), 10: ("_datum", 6), 17: ("$L7", 6),
                       22: ("_first", 6)}
        with mock.patch.object(Obj, "typed_relocations",
                               return_value=relocations):
            got = object_codes(blob)["_first"]
        self.assertEqual([[n[0] for n in i.numbers] for i in got],
                         [["member"], ["callee"], ["address"], ["address"], []])
        self.assertEqual([i.size for i in got], [3, 5, 6, 7, 1])


TOML = """
[[build]]
key = "demo"
family = "gruntz"
linked = "1998-12-05"
file = "GruntDem.exe"
size = 11
sha256 = "{demo}"

[[build]]
key = "claw"
family = "claw"
linked = "1997-09-20"
file = "CLAW.EXE"
size = 9
sha256 = "{claw}"
"""


class BuildsTests(unittest.TestCase):
    def setUp(self):
        import hashlib
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)
        self.root = self.dir / "root"
        (self.root / "discs/a").mkdir(parents=True)
        self.demo, self.claw = b"demo bytes!", b"claw data"
        self.config = self.dir / "siblings.toml"
        self.config.write_text(TOML.format(
            demo=hashlib.sha256(self.demo).hexdigest(),
            claw=hashlib.sha256(self.claw).hexdigest()))
        self.saved = builds.INDEX
        builds.INDEX = self.dir / "cache/index.json"
        self.addCleanup(setattr, builds, "INDEX", self.saved)

    def test_load_reads_entries_and_rejects_bad_ones(self):
        loaded = builds.load(self.config)
        self.assertEqual([(b.key, b.family, b.size) for b in loaded],
                         [("demo", "gruntz", 11), ("claw", "claw", 9)])
        bad = self.dir / "bad.toml"
        bad.write_text(self.config.read_text().replace('"claw"\nlinked',
                                                       '"quake"\nlinked'))
        with self.assertRaises(builds.ConfigError):
            builds.load(bad)
        bad.write_text(self.config.read_text().replace('key = "claw"',
                                                       'key = "demo"'))
        with self.assertRaises(builds.ConfigError):
            builds.load(bad)
        with self.assertRaises(builds.ConfigError):
            builds.load(self.dir / "absent.toml")

    def test_find_by_content_whatever_the_name(self):
        (self.root / "discs/a/renamed.bin").write_bytes(self.demo)
        (self.root / "discs/a/same-size.x").write_bytes(b"other bytes")
        loaded = builds.load(self.config)
        found, problems = builds.find(loaded, [self.root])
        self.assertEqual(found, {"demo": self.root / "discs/a/renamed.bin"})
        self.assertEqual(problems, [])
        self.assertTrue(builds.INDEX.is_file())

    def test_missing_root_is_a_message(self):
        loaded = builds.load(self.config)
        found, problems = builds.find(loaded, [])
        self.assertEqual(found, {})
        self.assertIn("gruntz sibling --set-root DIR", problems[0])
        found, problems = builds.find(loaded, [self.dir / "nowhere"])
        self.assertEqual(found, {})
        self.assertEqual(len(problems), 1)
        self.assertIn("is not a directory", problems[0])

    def test_a_recorded_root_is_the_last_resort(self):
        setting = self.dir / "shared/local.toml"
        with mock.patch.object(local, "path", lambda: setting), \
                mock.patch.dict(os.environ):
            os.environ.pop(builds.ENV, None)
            self.assertEqual(builds.roots(), [])
            setting.parent.mkdir()
            setting.write_text('other = "kept"\n')
            self.assertEqual(builds.set_roots([str(self.root)]), setting)
            self.assertEqual(local.load(), {"other": "kept",
                                            "sibling_roots": [str(self.root.resolve())]})
            self.assertEqual(builds.roots(), [self.root.resolve()])
            os.environ[builds.ENV] = f"/a{os.pathsep}/b"
            self.assertEqual(builds.roots(), [Path("/a"), Path("/b")])
            self.assertEqual(builds.roots(["/c"]), [Path("/c")])
            with self.assertRaises(builds.ConfigError):
                builds.set_roots([str(self.dir / "nowhere")])
            del os.environ[builds.ENV]
            setting.write_text("not toml")
            with self.assertRaises(builds.ConfigError):
                builds.roots()

    def test_index_is_reused_until_rescan_or_a_file_changes(self):
        loaded = builds.load(self.config)
        (self.root / "discs/a/GruntDem.exe").write_bytes(self.demo)
        self.assertEqual(set(builds.find(loaded, [self.root])[0]), {"demo"})
        late = self.root / "CLAW.EXE"
        late.write_bytes(self.claw)                        # added after the walk
        self.assertEqual(set(builds.find(loaded, [self.root])[0]), {"demo"})
        found, _ = builds.find(loaded, [self.root], rescan=True)
        self.assertEqual(set(found), {"demo", "claw"})
        late.unlink()                                      # an indexed file went
        self.assertEqual(set(builds.find(loaded, [self.root])[0]), {"demo"})


if __name__ == "__main__":
    unittest.main()
