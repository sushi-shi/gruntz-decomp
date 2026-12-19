"""Synthetic COFF sections and MAP records for the emission diagnostic."""

from types import SimpleNamespace as Record
import unittest

from gruntz.walls import emission


def binding(name, rva, unit="panel"):
    return Record(name=name, rva=rva, unit=unit, channel="src")


def obj(*symbols):
    return Record(section_chars=[0x20, 0x40, 0x20], symbols=symbols)


class EmissionTests(unittest.TestCase):
    def test_section_order_then_offset(self):
        image = obj(("a", 9, 1, 2), ("c", 1, 1, 2), ("b", 0, 3, 2),
                    ("a", 0, 0, 2), ("c", 0, 2, 2), ("b", 0, 1, 105))
        rows = [binding("a", 1), binding("b", 2), binding("c", 3)]
        result = emission.compare(rows, lambda _: image)
        self.assertEqual(result["object_inversions"], [(3, 1)])
        self.assertNotIn("map_inversions", result)
        self.assertTrue(all("section" in r for r in result["bodies"]))

    def test_missing_and_ambiguous_are_not_guesses(self):
        rows = [binding("a", 1), binding("b", 2), binding("", 3)]
        image = obj(("a", 0, 1, 2), ("a", 0, 3, 2), ("b", 0, 2, 3))
        result = emission.compare(rows, lambda _: image)
        self.assertEqual([r["object_error"] for r in result["bodies"]],
                         ["ambiguous", "missing"])

    def test_first_emitter_can_differ_from_model(self):
        rows = [binding("a", 1), binding("b", 2)]
        image = obj(("a", 0, 1, 2), ("b", 0, 3, 2))
        linked = emission.public_code([
            " 0001:00000000 00001000H .text CODE",
            " 0001:00000010 b 00401010 f i band02:Frames.obj",
            " 0001:00000050 a 00401050 f   panel.obj",
            " 0002:00000000 a 00402000     data.obj"])
        result = emission.compare(rows, lambda _: image, linked)
        self.assertEqual(result["different_owner"], [2])
        self.assertEqual(result["bodies"][1]["link_unit"], "frames")
        self.assertEqual(result["object_inversions"], [])
        self.assertEqual(result["map_inversions"], [(2, 1)])

    def test_local_code_and_unresolved_publics(self):
        rows = [binding(n, i) for i, n in enumerate(("a", "b", "c"))]
        image = obj(("a", 0, 1, 3), ("b", 1, 1, 2), ("c", 2, 1, 2))
        linked = {"a": {("foreign", 1)}, "b": {("panel", 2), ("other", 3)}}
        result = emission.compare(rows, lambda _: image, linked)
        a, b, c = result["bodies"]
        self.assertTrue(a["local"])
        self.assertEqual(b["map_error"], "ambiguous")
        self.assertEqual(c["map_error"], "missing")
        self.assertFalse(result["different_owner"])
        self.assertFalse(result["map_inversions"])

    def test_anonymous_namespace_keeps_source_identity(self):
        name = r"?find@?%Z:\my files\src\Tools\Check.cpp1234567890@@YAHPBD@Z"
        rows = [binding(emission.mask(name), 1)]
        image = obj((name, 0, 1, 2))
        second = name.replace("1234567890", "2345678901")
        linked = emission.public_code([f" 0001:00000000 {second} 00401000 f panel.obj"])
        result = emission.compare(rows, lambda _: image, linked)
        self.assertNotEqual(name, rows[0].name)
        self.assertEqual(result["bodies"][0]["va"], 0x401000)

    def test_invalid_map(self):
        with self.assertRaises(ValueError):
            emission.public_code([" 0002:00000000 g_data 00402000 data.obj"])
