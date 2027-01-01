"""References through the linker's five-byte jumps belong to the function."""

import unittest
from types import SimpleNamespace
from unittest import mock

from gruntz.sema import xref

BODY, STUB, SECOND, CALLER, TABLE = 0x5000, 0x1005, 0x100A, 0x6000, 0x9000


class Image:
    def __init__(self, calls, stored=()):
        self.call_index = calls
        self.stored = list(stored)

    def is_text(self, rva):
        return rva < TABLE

    def jmp_target(self, site):
        return next((target for target, sites in self.call_index.items()
                     if (site, 0xE9) in sites), None)

    def refs_to_range(self, lo, hi):
        return [(site, target) for site, target in self.stored if lo <= target < hi]

    def section_name(self, _rva):
        return ".rdata"


class Index:
    ROWS = [SimpleNamespace(rva=BODY, size=0x100, kind="code", unit="u", name="Body"),
            SimpleNamespace(rva=CALLER, size=0x100, kind="code", unit="v", name="Caller")]

    def owner(self, rva):
        return next((r for r in self.ROWS if r.rva <= rva < r.rva + r.size), None)

    def preceding_func(self, _rva):
        return None

    def data_owner(self, _rva):
        return None

    def display(self, row, _rva):
        return row.name


class Jumps(unittest.TestCase):
    def ask(self, calls, stored=()):
        image, index = Image(calls, stored), Index()
        for name, value in (("retail", image), ("index", index)):
            self.enterContext(mock.patch.object(xref, name, lambda value=value: value))

    def test_a_call_through_the_jump_is_a_call(self):
        self.ask({BODY: [(STUB, 0xE9), (BODY + 0x20, 0xE8)],
                  STUB: [(CALLER + 4, 0xE8), (CALLER + 9, 0xE8)]})
        self.assertEqual(xref.jumps(BODY), [STUB])
        self.assertEqual(xref.callers(BODY), ["  call in Body [u]",
                                              "  call in Caller [v]   (x2)   via jump"])
        self.assertEqual(xref.callers(BODY, raw=True)[-1],
                         "  call @0x006009  in Caller+0x9 [v]   via jump")

    def test_two_jumps_are_told_apart(self):
        self.ask({BODY: [(STUB, 0xE9)], STUB: [(SECOND, 0xE9), (CALLER, 0xE8)],
                  SECOND: [(CALLER + 5, 0xE8)]})
        self.assertEqual(xref.callers(BODY), [
            "  call in Caller [v]   via jump @0x001005",
            "  call in Caller [v]   via jump @0x00100a"])

    def test_a_jump_inside_a_function_is_a_caller_not_a_thunk(self):
        self.ask({BODY: [(CALLER + 0x50, 0xE9)]})
        self.assertEqual(xref.callers(BODY), ["  jmp  in Caller [v]"])

    def test_a_vtable_slot_that_holds_the_jump(self):
        self.ask({BODY: [(STUB, 0xE9)]}, [(TABLE, STUB)])
        self.assertIn("through its jump @0x001005", xref.callers(BODY)[0])
        text = "\n".join(xref.references(BODY, 0x100))
        self.assertIn("1 relocated reference(s) via jump @0x001005", text)
        self.assertIn("@0x009000", text)

    def test_nothing_at_all(self):
        self.ask({})
        self.assertEqual(xref.callers(BODY), ["  (no direct call/jmp rel32 site in .text)"])
        self.assertEqual(xref.references(BODY, 0x100), [])


if __name__ == "__main__":
    unittest.main()
