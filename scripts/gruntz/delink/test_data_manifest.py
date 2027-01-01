from __future__ import annotations

from collections import Counter
from pathlib import Path
import struct
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock

from gruntz.delink import data_manifest as manifest


FLOAT = struct.pack("<f", -2.0)
DOUBLE = struct.pack("<d", 0.5)
FUNCTION_RVA = 0x1000
FLOAT_RVA = 0x2000
DOUBLE_RVA = FLOAT_RVA + 4


def binding(name, rva, size, channel="src", unit="example"):
    return SimpleNamespace(name=name, rva=rva, size=size, channel=channel,
                           unit=unit)


class PoolObject:
    def __init__(self, code=None, padding=b"\0" * 4, double=True):
        self.code = code if code is not None else b"\xd9\x05" + b"\0" * 4 \
            + b"\xdd\x05" + b"\0" * 4 + b"\xc3"
        self.payload = FLOAT + padding + (DOUBLE if double else b"")
        self.members = [(0, "$T1", 3)]
        if double:
            self.members.append((4 + len(padding), "$T2", 3))
        self.section_table = [
            {"index": 1, "name": ".rdata", "size": len(self.payload),
             "characteristics": 0x40000000, "alignment": 8,
             "comdat": 0, "assoc": 0},
            {"index": 2, "name": ".text", "size": len(self.code),
             "characteristics": manifest.MEM_EXECUTE, "alignment": 16,
             "comdat": 0, "assoc": 0},
        ]
        self.relocations = {2: ("$T1", manifest.COFF_DIR32)}
        if double:
            self.relocations[8] = ("$T2", manifest.COFF_DIR32)

    def section_members(self, index):
        return self.members if index == 1 else [(0, "_example", 2)]

    def defined_symbols(self, index):
        return [(0, "_example")] if index == 2 else []

    def section_payload(self, index):
        return self.payload if index == 1 else self.code

    def typed_relocations(self, index):
        return self.relocations if index == 2 else {}


class PoolImage:
    image_base = 0x400000

    def __init__(self, code=None, payload=FLOAT + DOUBLE, sites=(2, 8)):
        code = code if code is not None else b"\xd9\x05" \
            + struct.pack("<I", self.image_base + FLOAT_RVA) \
            + b"\xdd\x05" \
            + struct.pack("<I", self.image_base + DOUBLE_RVA) + b"\xc3"
        self.data = bytearray(0x3000)
        self.data[FUNCTION_RVA:FUNCTION_RVA + len(code)] = code
        self.data[FLOAT_RVA:FLOAT_RVA + len(payload)] = payload
        self.reloc_sites = [FUNCTION_RVA + site for site in sites]
        self.pe = self

    def off(self, rva):
        return rva if 0 <= rva < len(self.data) else None

    def read(self, rva, size):
        return bytes(self.data[rva:rva + size])

    def classify_storage(self, rva):
        return "rdata" if FLOAT_RVA <= rva < 0x3000 else "other-section"


class PoolExtentTests(unittest.TestCase):
    def pool_rows(self, objects=None, image=None, pins=(), functions=True, size=None):
        objects = objects if objects is not None else [("example", PoolObject())]
        model = SimpleNamespace(
            functions=[binding("_example", FUNCTION_RVA,
                               size or len(objects[0][1].code))] if functions else [],
            data=list(pins))
        with mock.patch.object(manifest.coffx, "objects", return_value=objects), \
                mock.patch.object(manifest, "retail", return_value=image or PoolImage()):
            return manifest.fp_pool_rows(model)

    def test_automatic_width_excludes_padding_beside_double(self):
        rows, withheld = self.pool_rows()
        self.assertEqual(withheld, [])
        self.assertEqual([(r["rva"], r["size"]) for r in rows],
                         [(FLOAT_RVA, 4), (DOUBLE_RVA, 8)])

    def test_a_candidate_longer_than_retail_keeps_its_last_constants(self):
        retail = len(PoolObject().code)
        code = b"\x90" * 8 + PoolObject().code
        longer = PoolObject(code)
        longer.relocations = {10: ("$T1", manifest.COFF_DIR32),
                              16: ("$T2", manifest.COFF_DIR32)}
        rows, withheld = self.pool_rows([("example", longer)], size=retail)
        self.assertEqual(withheld, [])
        self.assertEqual([(r["rva"], r["size"]) for r in rows],
                         [(FLOAT_RVA, 4), (DOUBLE_RVA, 8)])

    def test_the_function_behind_ends_a_candidate(self):
        two = PoolObject(PoolObject().code + b"\xd9\x05" + bytes(4) + b"\xc3")
        two.relocations[len(PoolObject().code) + 2] = ("$T1", manifest.COFF_DIR32)
        with mock.patch.object(two, "section_members", lambda index: two.members if index == 1
                               else [(0, "_example", 2), (len(PoolObject().code), "_next", 3)]):
            rows, _withheld = self.pool_rows([("example", two)], size=len(PoolObject().code))
        self.assertEqual([r["rva"] for r in rows], [FLOAT_RVA, DOUBLE_RVA])

    def test_header_static_anchor_requires_the_emitting_object_and_field(self):
        # Load a float and read cell + 4 before returning.
        code = b"\xd9\x05" + bytes(4) + b"\x8b\x0d" + struct.pack("<I", 4) + b"\xc3"
        obj = PoolObject(code, padding=b"", double=False)
        obj.relocations[8] = ("_s_cell$S733", manifest.COFF_DIR32)
        copies = [binding("_s_cell$S18", 0x2100, 12, "data_compgen", "other"),
                  binding("?s_cell_002200@@3UCell@@A", 0x2200, 12, "data_compgen")]
        for dst, valid in ((0x2204, True), (0x2200, False), (0x2104, False)):
            with self.subTest(dst=dst):
                raw = bytearray(code)
                struct.pack_into("<I", raw, 2, PoolImage.image_base + FLOAT_RVA)
                struct.pack_into("<I", raw, 8, PoolImage.image_base + dst)
                rows, _ = self.pool_rows([("example", obj)], PoolImage(raw), copies)
                self.assertEqual([r["rva"] for r in rows], [FLOAT_RVA] if valid else [])
        copies.append(binding("_s_cell$S88", 0x2100, 12, "data_compgen"))
        struct.pack_into("<I", raw, 8, PoolImage.image_base + 0x2204)
        rows, _ = self.pool_rows([("example", obj)], PoolImage(raw), copies)
        self.assertEqual(rows, [])

    def test_absolute_exception_list_does_not_shift_fp_pairing(self):
        obj = PoolObject(b"\x64\xa1" + bytes(4) + b"\xd9\x05" + bytes(4) + b"\xc3",
                         double=False)
        obj.relocations = {2: ("__except_list", manifest.COFF_DIR32),
                           8: ("$T1", manifest.COFF_DIR32)}
        raw = bytearray(obj.code)
        struct.pack_into("<I", raw, 8, PoolImage.image_base + FLOAT_RVA)
        img = PoolImage(raw, sites=(8,))
        rows, _ = self.pool_rows([("example", obj)], img)
        self.assertEqual([(r["rva"], r["size"]) for r in rows], [(FLOAT_RVA, 4)])
        obj.relocations[2] = ("_unknown", manifest.COFF_DIR32)
        rows, _ = self.pool_rows([("example", obj)], img)
        self.assertEqual(rows, [])

    def test_function_pointer_anchor_can_use_an_ilt_slot(self):
        # The literal's neighbouring address goes through two E9 entries.
        from gruntz.delink import pdb_synth

        code = b"\xd9\x05" + bytes(4) + b"\x68" + bytes(4) + b"\xc3"
        obj = PoolObject(code, double=False)
        obj.relocations[7] = ("_callee", manifest.COFF_DIR32)
        raw = bytearray(code)
        struct.pack_into("<I", raw, 2, PoolImage.image_base + FLOAT_RVA)
        struct.pack_into("<I", raw, 7, PoolImage.image_base + 0x1040)
        img = PoolImage(raw, sites=(2, 7))
        img.section = lambda _: {"va": 0x1000, "rptr": 0x1000, "rsize": 0x200}
        struct.pack_into("<Bi", img.data, 0x1040, 0xe9, 0x1060 - 0x1045)
        struct.pack_into("<Bi", img.data, 0x1060, 0xe9, 0x1100 - 0x1065)
        model = SimpleNamespace(data=[], functions=[
            binding("_example", FUNCTION_RVA, len(code)),
            binding("_callee", 0x1100, 12),
            binding("_other", 0x1120, 12),
            binding("", 0x1040, 5, "thunk"),
            binding("", 0x1060, 5, "thunk"),
        ])
        for fn in model.functions:
            fn.kind = ""
        with mock.patch.object(manifest.coffx, "objects",
                               return_value=[("example", obj)]), \
                mock.patch.object(manifest, "retail", return_value=img), \
                mock.patch.object(pdb_synth, "retail", return_value=img):
            self.assertEqual(pdb_synth.ilt_thunk_names(model, pdb_synth.unit_names(model)),
                             {0x1040: "_callee", 0x1060: "_callee"})
            rows, _ = manifest.fp_pool_rows(model)
            self.assertEqual([r["rva"] for r in rows], [FLOAT_RVA])
            obj.code = code[:7] + struct.pack("<I", 1) + code[11:]
            self.assertEqual(manifest.fp_pool_rows(model)[0], [])
            obj.code = code
            obj.relocations[7] = ("_other", manifest.COFF_DIR32)
            self.assertEqual(manifest.fp_pool_rows(model)[0], [])

    def test_stranded_pin_claims_literal_size(self):
        pin = binding(f"$T{FLOAT_RVA}", FLOAT_RVA, 4, "src_data_compgen")
        rows, _withheld = self.pool_rows(pins=[pin], functions=False)
        self.assertEqual([(r["rva"], r["size"]) for r in rows], [(FLOAT_RVA, 4)])
        self.assertEqual(rows[0]["provenance"], "src-DATA_COMPGEN-fp-pool")

    def test_stranded_pin_cannot_claim_prefix_of_different_scalar_type(self):
        pin = binding(f"$T{FLOAT_RVA}", FLOAT_RVA, 4, "src_data_compgen")
        candidate = PoolObject(code=b"\xdd\x05" + b"\0" * 4 + b"\xc3",
                               double=False)
        rows, withheld = self.pool_rows(objects=[("example", candidate)],
                                        pins=[pin], functions=False)
        self.assertEqual(rows, [])
        self.assertTrue(any("width evidence disagrees" in reason
                            for _rva, _name, reason in withheld))

    def test_folded_copies_can_have_different_alignment_padding(self):
        code = b"\xd9\x05" + b"\0" * 4 + b"\xc3"
        padded = PoolObject(code=code, double=False)
        compact = PoolObject(code=code, padding=b"", double=False)
        image = PoolImage(code=b"\xd9\x05"
                          + struct.pack("<I", 0x400000 + FLOAT_RVA) + b"\xc3",
                          sites=(2,))
        rows, withheld = self.pool_rows(objects=[("example", padded),
                                                ("copy", compact)], image=image)
        self.assertEqual(withheld, [])
        self.assertEqual([(r["object"], r["size"]) for r in rows
                          if r["rva"] == FLOAT_RVA],
                         [("example.c", 4), ("copy.c", 4)])

    def test_pin_and_operand_width_contradiction_is_withheld(self):
        pin = binding(f"$T{FLOAT_RVA}", FLOAT_RVA, 8, "src_data_compgen")
        rows, withheld = self.pool_rows(pins=[pin])
        self.assertEqual([r["rva"] for r in rows], [DOUBLE_RVA])
        self.assertTrue(any("width evidence disagrees" in reason
                            for _rva, _name, reason in withheld))

    def test_candidate_and_retail_width_contradiction_is_withheld(self):
        image = PoolImage()
        image.data[FUNCTION_RVA] = 0xDD
        rows, withheld = self.pool_rows(image=image)
        self.assertEqual([r["rva"] for r in rows], [DOUBLE_RVA])
        self.assertTrue(any("width evidence disagrees" in reason
                            for _rva, _name, reason in withheld))

    def test_literal_payload_is_still_verified(self):
        rows, withheld = self.pool_rows(image=PoolImage(payload=b"\0" * 4 + DOUBLE))
        self.assertEqual([r["rva"] for r in rows], [DOUBLE_RVA])
        self.assertTrue(any("bytes contradict" in reason
                            for _rva, _name, reason in withheld))

    def test_opaque_reference_retains_byte_proved_boundary_extent(self):
        candidate = PoolObject(code=b"\xa1" + b"\0" * 4 + b"\xc3",
                               double=False)
        candidate.relocations = {1: ("$T1", manifest.COFF_DIR32)}
        image = PoolImage(code=b"\xa1" + struct.pack("<I", 0x400000 + FLOAT_RVA)
                          + b"\xc3", payload=FLOAT + b"\0" * 4, sites=(1,))
        rows, withheld = self.pool_rows(objects=[("example", candidate)], image=image)
        self.assertEqual(withheld, [])
        self.assertEqual(rows[0]["size"], 8)

    def test_integer_copy_addends_refer_to_one_double(self):
        candidate = PoolObject(code=b"\xa1" + b"\0" * 4 + b"\xa1"
                               + struct.pack("<I", 4) + b"\xc3", double=False)
        candidate.payload = DOUBLE
        candidate.relocations = {1: ("$T1", 6), 6: ("$T1", 6)}
        image = PoolImage(code=b"\xa1" + struct.pack("<I", 0x400000 + FLOAT_RVA)
                          + b"\xa1" + struct.pack("<I", 0x400000 + FLOAT_RVA + 4)
                          + b"\xc3", payload=DOUBLE, sites=(1, 6))
        rows, withheld = self.pool_rows(objects=[("example", candidate)], image=image)
        self.assertEqual(withheld, [])
        self.assertEqual([(r["rva"], r["size"]) for r in rows], [(FLOAT_RVA, 8)])

    def test_section_layout_preserves_zero_padding(self):
        rows, _ = self.pool_rows()
        with tempfile.TemporaryDirectory() as directory:
            (Path(directory) / "example.obj").touch()
            with mock.patch.object(manifest.coffx, "Obj", return_value=PoolObject()):
                sections, placed = manifest.ordinary_sections(rows, Path(directory))
        self.assertEqual(len(placed), 2)
        self.assertEqual(sections[0]["size"], 16)
        self.assertIsNone(sections[0]["rva"])
        self.assertEqual([r["section_offset"] for r in placed], [0, 8])
        self.assertEqual([r["size"] for r in placed], [4, 8])

    def test_nonzero_uncovered_bytes_do_not_become_section_padding(self):
        rows, _ = self.pool_rows()
        with tempfile.TemporaryDirectory() as directory:
            (Path(directory) / "example.obj").touch()
            with mock.patch.object(manifest.coffx, "Obj",
                                   return_value=PoolObject(padding=b"X" * 4)):
                self.assertEqual(manifest.ordinary_sections(rows, Path(directory)),
                                 ([], []))

    def test_pin_and_automatic_row_collapse_without_overlap(self):
        rows, _ = self.pool_rows()
        pin = dict(rows[0], provenance="src_data_compgen")
        del pin["member"]
        with mock.patch.object(manifest, "_candidate_member_storage", return_value={}), \
                mock.patch.object(manifest, "claim_rows", return_value=([pin], [], Counter())), \
                mock.patch.object(manifest, "string_rows", return_value=([], [])), \
                mock.patch.object(manifest, "vtable_rows", return_value=([], [])), \
                mock.patch.object(manifest, "rtti_rows", return_value=([], [])), \
                mock.patch.object(manifest, "ehfuncinfo_rows", return_value=([], [])), \
                mock.patch.object(manifest, "fp_pool_rows", return_value=(rows, [])):
            enrolled, withheld, overlaps, _ = manifest.candidates(SimpleNamespace())
        self.assertEqual((withheld, overlaps), ([], []))
        self.assertEqual(len(enrolled), 2)
        self.assertEqual(enrolled[0]["member"], "$T1")


class LiteralStorageTests(unittest.TestCase):
    def rows(self, sections, addresses):
        objects = []
        for stem, section in sections.items():
            obj = SimpleNamespace(
                section_table=[{"name": section}],
                iter_symbols=lambda: [(0, 0, 1)],
                sym_name=lambda _i: "??_C@literal",
                cstring=lambda _s, _v: b"(",
            )
            objects.append((stem, obj))
        img = SimpleNamespace(cstring=lambda _rva: b"(",
                              classify_storage=lambda r: addresses[r & ~1])
        with mock.patch.object(manifest.coffx, "objects", return_value=objects), \
                mock.patch.object(manifest, "retail", return_value=img), \
                mock.patch.object(manifest, "_reloc_data_rvas",
                                  return_value=sorted(addresses)):
            return manifest.string_rows()

    def test_readonly_prefix_does_not_hide_writable_literal(self):
        rows, withheld = self.rows({"a": ".data", "b": ".data"},
                                   {100: "rdata", 200: "data-initialized"})
        self.assertEqual([(r["object"], r["rva"], r["size"]) for r in rows],
                         [("a.c", 200, 2), ("b.c", 200, 2)])
        self.assertEqual([r[0] for r in withheld], [100])

    def test_same_section_duplicates_are_ambiguous(self):
        rows, withheld = self.rows({"a": ".rdata"}, {100: "rdata", 200: "rdata"})
        self.assertEqual(rows, [])
        self.assertEqual([r[0] for r in withheld], [100, 200])

    def test_only_incompatible_retail_address(self):
        rows, _ = self.rows({"a": ".data"}, {100: "rdata"})
        self.assertEqual(rows, [])

    def test_folded_owners_must_agree_on_storage(self):
        rows, _ = self.rows({"a": ".rdata", "b": ".data"},
                            {100: "rdata", 200: "data-initialized"})
        self.assertEqual(rows, [])


class LiteralCallerTests(unittest.TestCase):
    def resolve(self, actual, *, kind=manifest.COFF_DIR32, addend=0,
                owner="example", extra=None):
        sym = "??_C@literal"
        # Two uses in distinct functions, both following an SEH load.
        code = b"\x64\xa1" + bytes(4) + b"\x68" + struct.pack("<I", addend)
        obj = PoolObject(code * 2)
        obj.section_table[0]["name"] = ".data"
        obj.iter_symbols = lambda: [(0, 0, 1)]
        obj.sym_name = lambda _i: sym
        obj.cstring = lambda _sec, _off: b"("
        obj.defined_symbols = lambda _sec: [(0, "_left"), (len(code), "_right")]
        obj.relocations = {}
        for start in (0, len(code)):
            obj.relocations[start + 2] = ("__except_list", manifest.COFF_DIR32)
            obj.relocations[start + 7] = (sym, kind)
            if extra:
                obj.relocations[start + extra] = ("_data", manifest.COFF_DIR32)
        functions = [binding(name, FUNCTION_RVA + off, len(code), unit=owner)
                     for off, name in obj.defined_symbols(2)]
        model = SimpleNamespace(functions=functions)
        img = SimpleNamespace(
            image_base=0x400000,
            cstring=lambda _rva: b"(",
            classify_storage=lambda _rva: "data-initialized",
            relocs_in=lambda lo, hi: sorted(FUNCTION_RVA + s for s in actual
                                           if lo <= FUNCTION_RVA + s < hi),
            u32=lambda rva: 0x400000 + actual[rva - FUNCTION_RVA],
        )
        with mock.patch.object(manifest.coffx, "objects",
                               return_value=[("example", obj)]), \
                mock.patch.object(manifest, "retail", return_value=img), \
                mock.patch.object(manifest, "_reloc_data_rvas", return_value=[100, 200]):
            rows, _ = manifest.string_rows(model=model)
        return [r["rva"] for r in rows]

    def test_sites_agree_across_functions_and_absolute_seh_is_not_a_slot(self):
        self.assertEqual(self.resolve({7: 200, 18: 200}), [200])

    def test_conflicting_callers_or_an_unrelated_address_withhold(self):
        self.assertEqual(self.resolve({7: 100, 18: 200}), [])
        self.assertEqual(self.resolve({7: 300, 18: 200}), [])

    def test_requires_matching_site_kind_count_and_offset(self):
        self.assertEqual(self.resolve({7: 200}, kind=0x14), [])
        self.assertEqual(self.resolve({7: 200}, addend=1), [])
        self.assertEqual(self.resolve({2: 100, 7: 200}), [])
        self.assertEqual(self.resolve({6: 200}), [])
        self.assertEqual(self.resolve({7: 200}, owner="other"), [])

    def test_shared_offset_with_different_ordinal_is_not_evidence(self):
        self.assertEqual(self.resolve({7: 100, 10: 200}, extra=1), [])


class ReadWidthTests(unittest.TestCase):
    def test_only_decoded_fp_reads_supply_width(self):
        instructions = [b"\xd9\x05", b"\xd8\x1d", b"\xdd\x05", b"\xdc\x35",
                        b"\xdb\x05", b"\xdf\x2d", b"\xd9\x1d", b"\xdd\x1d"]
        code = b"".join(op + b"\0" * 4 for op in instructions)
        self.assertEqual(manifest._fp_read_widths([code]),
                         [{2: 4, 8: 4, 14: 8, 20: 8}])

    def test_embedded_opcode_bytes_and_truncated_tail_do_not_shift_next_blob(self):
        # D9 05 inside a push-immediate is not an instruction.
        opaque = b"\x68\xd9\x05\0\0\xc3\xd9"
        read = b"\xd9\x05" + b"\0" * 4
        self.assertEqual(manifest._fp_read_widths([opaque, read]), [{}, {2: 4}])


if __name__ == "__main__":
    unittest.main()
