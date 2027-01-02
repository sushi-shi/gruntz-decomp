"""What the exact link changes in an object's copy and how its table is made.

Every object is built here. No test reads the retail image, a build output or
the committed table.
"""

from __future__ import annotations

import os
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from gruntz.delink.coffx import Obj
from gruntz.exact import (apply, marks, mentions, places, sections, storage,
                          table, thunks)
from gruntz.exact import variables as var
from gruntz.exact.copy import ObjectCopy
from gruntz.exact.rebuild import Rebuild
from gruntz.exact.sections import Move
from gruntz.exact.table import BSS, EVERY, MENTION, ORDER, THUNK, Mark
from gruntz.exact.variables import Told, Variable
from gruntz.verify import link_segments, thunk_order
from gruntz.verify.bss_order import bucket
from gruntz.verify.test_link_segments import coff, compared

CODE, DATA, BSS_ = 0x60501020, 0xC0301040, 0xC0400080
FOLLOWS = 0x60501020
CALL, WHOLE = 0x14, 6


def code(*relocs, fill=0x90):
    return ".text", bytes([fill]) * 16, CODE, list(relocs)


def sample():
    """Two functions with exception parts between them, a string, and a .bss
    of three variables that the code names."""
    data = coff(
        [code((1, "_second", CALL), (8, "_x", WHOLE), fill=0x11),
         (".text$x", b"\x22" * 8, FOLLOWS, [(0, "_first", WHOLE)]),
         code((4, "_y", WHOLE), fill=0x33),
         (".text$x", b"\x44" * 8, FOLLOWS, []),
         (".data", b"text\0\0\0\0", DATA, []),
         (".bss", b"", BSS_, [])],
        [(".text", 0, 1, 3, 2, 0), ("_first", 0, 1, 2, None, 0),
         (".text$x", 0, 2, 3, 5, 1),
         (".text", 0, 3, 3, 2, 0), ("_second", 0, 3, 2, None, 0),
         (".text$x", 0, 4, 3, 5, 3),
         (".data", 0, 5, 3, 2, 0), ("??_C@_04TEXT@text?$AA@", 0, 5, 2, None, 0),
         (".bss", 0, 6, 3, 0, 0), ("_x", 0, 6, 2, None, 0),
         ("_y", 4, 6, 2, None, 0), ("_buffer_of_bytes", 8, 6, 2, None, 0),
         ("_imported_function", 0, 0, 2, None, 0)])
    return with_bss_length(data, 6, 24)


def with_bss_length(data: bytes, number: int, length: int) -> bytes:
    """An uninitialised section has a length and no contents."""
    copy = ObjectCopy(data)
    copy.lay(number, {}, length)
    struct.pack_into("<I", copy.data, 20 + 40 * (number - 1) + 20, 0)
    return bytes(copy.data)


def relocations(data: bytes) -> dict:
    """{first symbol of a section: {site: referent}}, whatever the order."""
    obj = Obj(data)
    return {(sec["name"], obj.section_payload(sec["index"])):
            obj.relocations(sec["index"]) for sec in obj.section_table}


class Copy(unittest.TestCase):
    def test_a_rename_keeps_relocations_contents_and_places(self):
        data = sample()
        copy = ObjectCopy(data)
        before, order = copy.contents(), [s.name for s in copy.symbols]
        new = "_second$at$abcdefgh"
        self.assertEqual(copy.rename({"_second": new, "_nobody": "_x"}),
                         {"_second"})
        self.assertEqual(copy.contents(), before)
        again = ObjectCopy(bytes(copy.data))
        self.assertEqual([s.name for s in again.symbols],
                         [new if n == "_second" else n for n in order])
        was, now = relocations(data), relocations(bytes(copy.data))
        self.assertEqual({k: {s: new if n == "_second" else n
                              for s, n in v.items()} for k, v in was.items()}, now)

    def test_a_reference_is_renamed_like_a_definition(self):
        copy = ObjectCopy(sample())
        self.assertEqual(copy.rename({"_imported_function": "_other"}),
                         {"_imported_function"})
        self.assertIn("_other", [s.name for s in ObjectCopy(
            bytes(copy.data)).symbols if s.section == 0])

    def test_sections_change_places_and_everything_follows(self):
        data = sample()
        copy = ObjectCopy(data)
        before = copy.contents()
        copy.reorder([3, 4, 6, 1, 2, 5])
        self.assertEqual(copy.contents(), before)
        again = ObjectCopy(bytes(copy.data))
        self.assertEqual([s.first for s in again.sections][0], "_second")
        self.assertEqual([(s.name, s.parent) for s in again.sections],
                         [(".text", 0), (".text$x", 1), (".bss", 0),
                          (".text", 0), (".text$x", 4), (".data", 0)])
        self.assertEqual(relocations(data), relocations(bytes(copy.data)))

    def test_variables_move_by_their_symbols(self):
        data = sample()
        copy = ObjectCopy(data)
        before = copy.contents()
        where = {s.name: s.index for s in copy.symbols}
        copy.lay(6, {where["_x"]: 40, where["_y"]: 0}, 64)
        self.assertEqual(copy.contents(), before)
        again = ObjectCopy(bytes(copy.data))
        bss = again.sections[5]
        self.assertEqual([(s.name, s.value) for s in bss.symbols],
                         [("_y", 0), ("_buffer_of_bytes", 8), ("_x", 40)])
        self.assertEqual(bss.size, 64)
        self.assertEqual(Obj(bytes(copy.data)).section_table[5]["size"], 64)

    def test_only_an_uninitialised_section_can_be_laid(self):
        with self.assertRaises(ValueError):
            ObjectCopy(sample()).lay(5, {}, 8)


class Sections(unittest.TestCase):
    def test_moves_turn_one_order_into_the_other(self):
        present = list("abcdefgh")
        for wanted in ("abcdefgh", "hgfedcba", "cdeabfgh", "bcdefgha", "acegbdfh"):
            found = sections.moves(present, list(wanted))
            line, lost = sections.moved(present, found)
            self.assertEqual("".join(line), wanted)
            self.assertEqual(lost, [])

    def test_a_block_is_one_row(self):
        self.assertEqual(sections.moves(list("abcdefgh"), list("aefgbcdh")),
                         [Move("e", "g", "a")])
        self.assertEqual(sections.moves(list("abc"), list("abc")), [])
        self.assertEqual(sections.moves(list("abcd"), list("dabc")),
                         [Move("d", "-", "-")])

    def test_a_move_that_does_not_fit_the_object_is_given_back(self):
        stale = Move("x", "-", "a")
        line, lost = sections.moved(list("abc"), [stale, Move("a", "-", "c")])
        self.assertEqual((line, lost), (list("bca"), [stale]))

    def test_exception_parts_follow_their_function(self):
        copy = ObjectCopy(sample())
        self.assertEqual(sections.apply(copy, [
            Move(".text:_second", "-", "-")]), [])
        self.assertEqual([(s.name, s.first, s.parent) for s in copy.sections][:4],
                         [(".text", "_second", 0), (".text$x", "", 1),
                          (".text", "_first", 0), (".text$x", "", 3)])

    def test_keys_drop_the_compilers_numbers(self):
        copy = ObjectCopy(coff(
            [code(), code(), code()],
            [(".text", 0, 1, 3, 1, 0), ("_$E12", 0, 1, 3, None, 0),
             (".text", 0, 2, 3, 1, 0), ("_$E11", 0, 2, 3, None, 0),
             (".text", 0, 3, 3, 1, 0), ("_f", 0, 3, 2, None, 0)]))
        self.assertEqual(sections.keys(copy),
                         {1: ".text:_$E", 2: ".text:_$E#2", 3: ".text:_f"})


def slots(names, weights=None, told=None):
    return [thunks.Slot(name, met, (weights or {}).get(name, 1000),
                        (told or {}).get(name, ""))
            for met, name in enumerate(names)]


class Thunks(unittest.TestCase):
    BUCKETS = 1500

    def told(self, line, buckets=BUCKETS):
        chosen = thunks.choose(line, buckets)
        places = thunks.place(line, chosen, buckets)
        return [chosen.get(k) or thunks.stand_in(s.name, places[k])
                for k, s in enumerate(line)]

    def test_a_stand_in_hashes_into_every_bucket_asked_for(self):
        for wanted in (0, 1, 777, 4000, thunks.STEADY - 1, 2 * thunks.STEADY - 1):
            name = thunks.stand_in("?Select@CGrunt@@QAEXH@Z", wanted)
            self.assertEqual(thunk_order.symbol_hash(name) % (2 * thunks.STEADY),
                             wanted)
            self.assertEqual(thunks.real_name(name), "?Select@CGrunt@@QAEXH@Z")
        with self.assertRaises(ValueError):
            thunks.stand_in("_f", 2 * thunks.STEADY)

    def test_a_stand_in_stays_when_the_table_grows(self):
        name = thunks.stand_in("_f", 1900)
        self.assertEqual({thunk_order.bucket(thunk_order.symbol_hash(name), size)
                          for size in (1901, 2048, 2049, 4000, 4097, 8000)}, {1900})

    def test_the_linkers_walk_gives_the_wanted_order(self):
        # the slots are in no relation to the names: a shuffled table
        names = [f"?Method{k * 7919 % 400}@CThing@@QAEXXZ" for k in range(400)]
        met = sorted(names)
        line = [thunks.Slot(n, met.index(n), 1000) for n in names]
        told = self.told(line)
        self.assertEqual(thunks.order_holds(line, told, self.BUCKETS), [])
        self.assertEqual(thunks.needless(line, told, self.BUCKETS), [])
        new = dict(zip(names, told))
        self.assertEqual(thunk_order.table_order([new[n] for n in met],
                                                 self.BUCKETS), told)
        kept = sum(name == ours for name, ours in zip(told, names))
        self.assertGreater(kept, 10)

    def test_names_in_order_stay(self):
        names = [f"_name{k}" for k in range(200)]
        line = [thunks.Slot(n, names.index(n), 1000) for n in
                thunk_order.table_order(names, self.BUCKETS)]
        self.assertEqual(self.told(line), [s.name for s in line])

    def test_the_dearer_name_stays(self):
        first, second = sorted(
            ("_one", "_two"), key=lambda n: thunk_order.bucket(
                thunk_order.symbol_hash(n), self.BUCKETS), reverse=True)
        for dear in (first, second):
            line = slots([first, second], {dear: 10 ** 9})
            told = self.told(line)
            self.assertIn(dear, told)
            self.assertEqual(sum(thunks.MARK in name for name in told), 1)

    def test_a_right_stand_in_is_kept_and_a_needless_one_found(self):
        names = [f"_name{k}" for k in range(60)]
        line = slots(names)
        told = self.told(line)
        again = slots(names, told=dict(zip(names, told)))
        self.assertEqual(self.told(again), told)
        ordered = [thunks.Slot(n, 0, 1000) for n in
                   thunk_order.table_order(names, self.BUCKETS)]
        loose = [thunks.stand_in(ordered[0].name, 0), *(
            s.name for s in ordered[1:])]
        self.assertEqual(thunks.needless(ordered, loose, self.BUCKETS), [0])


def line_of(*specs):
    """Variables `name size align bucket` laid one behind the other."""
    at, out = 0, []
    for name, size, align, bucket in specs:
        at = var.up(at, align)
        out.append(Variable(name, at, size, align, bucket))
        at += size
    return out


class Variables(unittest.TestCase):
    OURS = line_of(("a", 4, 4, 10), ("b", 16, 8, 20), ("c", 4, 4, 30),
                   ("zero", 4, 4, 5), ("last", 4, 4, 1))

    def test_an_object_is_read_as_it_is_written(self):
        copy = ObjectCopy(sample())
        before = bytes(copy.data)
        have = var.read(copy)
        self.assertEqual([(v.name, v.offset, v.size) for v in have],
                         [("x", 0, 4), ("y", 4, 4), ("buffer_of_bytes", 8, 16)])
        self.assertEqual(var.apply(copy, Told({}, {})), set())
        self.assertEqual(bytes(copy.data), before)

    def test_padding_is_not_taken_for_length(self):
        # the code names no byte of `v` behind the eighth: twelve of sixteen
        data = coff([code((0, "_v", WHOLE), (8, "_w", WHOLE)),
                     (".bss", b"", BSS_, [])],
                    [(".text", 0, 1, 3, 2, 0), ("_f", 0, 1, 2, None, 0),
                     (".bss", 0, 2, 3, 0, 0), ("_v", 0, 2, 2, None, 0),
                     ("_w", 16, 2, 2, None, 0)])
        data = bytearray(data)
        struct.pack_into("<I", data, 20 + 2 * 40, 8)     # the field's addend
        copy = ObjectCopy(with_bss_length(bytes(data), 2, 32))
        self.assertEqual([v.size for v in var.read(copy)], [12, 16])

    def test_a_told_bucket_stands_behind_ours_of_that_bucket(self):
        def names(**buckets):
            return "".join(v.name[0] for v in var.arrange(
                self.OURS, Told(buckets, {})))
        self.assertEqual(names(), "abczl")
        self.assertEqual(names(c=10), "acbzl")
        self.assertEqual(names(a=25), "bac" "zl")
        self.assertEqual(names(a=var.TAIL), "bczal")
        self.assertEqual(names(zero=0, c=0), "zcabl")

    def test_a_room_moves_what_follows(self):
        offsets, length = var.lay(self.OURS, Told({}, {"a": 0x40, "last": 0x10}))
        self.assertEqual(offsets, {"a": 0, "b": 0x40, "c": 0x50, "zero": 0x54,
                                   "last": 0x58})
        self.assertEqual(length, 0x68)

    def solved(self, offsets, length, following=None, padded=True):
        """Tell OURS so that it stands at `offsets` of an object at 0x1000."""
        where = {name: 0x1000 + at for name, at in offsets.items()}
        following = following or var.up(0x1000 + var.block(length, padded), 8)
        plan = storage.plan({"u": (self.OURS, where)},
                            [("u", 8, None), ("", 8, following)],
                            {"u"} if padded else set())
        got = var.lay(var.arrange(self.OURS, plan.told["u"]), plan.told["u"])
        return plan, got

    def test_the_fewest_rows_bring_every_variable_into_place(self):
        offsets, length = var.lay(self.OURS, Told({}, {}))
        plan, got = self.solved(offsets, length)
        self.assertEqual((plan.told["u"], plan.trouble), (Told({}, {}), []))
        wanted = {"b": 0, "a": 16, "c": 0x50, "zero": 0x54, "last": 0x58}
        plan, got = self.solved(wanted, 0x100)
        self.assertEqual(got[0], wanted)
        self.assertEqual(len(plan.told["u"].buckets), 1)
        self.assertEqual(plan.told["u"].rooms["a"], 0x40)
        self.assertEqual(var.up(0x1000 + var.block(got[1], True), 8),
                         var.up(0x1000 + var.block(0x100, True), 8))
        spare = next(s for s in plan.unread if s.name == "last")
        self.assertTrue(spare.least <= 0x100 - 0x5C <= spare.most)

    def test_a_free_fifth_is_another_object_and_no_storage(self):
        ours = line_of(("big", 100, 8, 1), ("next", 8, 8, 2))
        where = {"big": 0x1000, "next": 0x1000 + var.up(120, 8)}
        plan = storage.plan({"u": (ours, where)},
                            [("u", 8, None), ("", 8, 0x1000 + 120 + 16)], {"u"})
        self.assertEqual(plan.told["u"].rooms, {})
        self.assertIn("begins another object", plan.trouble[0].what)

    def test_a_length_ours_exceeds_is_trouble(self):
        ours = line_of(("a", 4, 4, 1), ("table", 300, 8, 2))
        plan = storage.plan({"u": (ours, {"a": 0x1000, "table": 0x1008})},
                            [("u", 8, None), ("", 8, 0x1000 + 32)], {"u"})
        self.assertEqual(plan.told["u"], Told({}, {}))
        self.assertIn("bytes long in retail, not 300", plan.trouble[0].what)

    def test_a_headers_variable_gets_one_bucket_for_every_object(self):
        units = {}
        for k in range(4):
            ours = line_of(("east", 12, 8, 50), ("west", 12, 8, 60),
                           (f"own{k}", 4, 4, 65), ("mid", 12, 8, 70))
            order = ["mid", "west", f"own{k}", "east"]
            units[f"u{k}"] = ours, {n: 0x1000 * k + 16 * i
                                    for i, n in enumerate(order)}
        shared = storage.repeated(units)
        self.assertEqual(len(shared), 2)
        for unit, (ours, where) in units.items():
            told, trouble = storage.order(unit, ours, where, shared)
            self.assertEqual((told, trouble), ({}, []))


class OneNameInSeveralObjects(unittest.TestCase):
    """Three files have a static of one name; the table has to say the same on
    every run, and the check has to agree with it."""

    @staticmethod
    def units(*places_):
        """An object for each place of `s_trace` among three names of its own;
        the compiler puts it behind the first."""
        out = {}
        for k, place in enumerate(places_):
            own = [f"low{k}", f"high{k}", f"top{k}"]
            line = line_of((own[0], 4, 4, 20), ("s_trace", 4, 4, 50),
                           (own[1], 4, 4, 80), (own[2], 4, 4, 90))
            order = [*own[:place], "s_trace", *own[place:]]
            out[f"u{k}"] = line, {name: 0x1000 * (k + 1) + 4 * i
                                  for i, name in enumerate(order)}
        return out

    def seen(self, units):
        line = [(unit, 4, None) for unit in units]
        return marks.World({}, [], [], [], 0, [], places.Places(
            storage=[*line, ("", 4, 0x9000)]), units)

    def table_of(self, units) -> list[Mark]:
        """`marks --write` and a read of what it wrote."""
        seen = self.seen(units)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "marks.tsv"
            table.write(marks.rows(seen, [BSS])[0], path)
            told = table.read(path)
        self.assertEqual(marks.findings(seen, told, [BSS]), {})
        for unit, (ours, where) in units.items():
            line = var.arrange(ours, apply.told_variables(told, unit))
            self.assertEqual([v.name for v in line],
                             sorted(where, key=where.__getitem__), unit)
        return [m for m in told if m.told.startswith(var.BUCKET)]

    def test_two_needs_are_a_row_for_each_object(self):
        told = self.table_of(self.units(0, 0, 3))
        self.assertEqual([(m.unit, m.name) for m in told],
                         [("u0", "s_trace"), ("u1", "s_trace"), ("u2", "s_trace")])
        self.assertEqual(len({m.told for m in told}), 2)

    def test_one_need_is_one_row(self):
        told = self.table_of(self.units(0, 0, 0))
        self.assertEqual([(m.unit, m.name) for m in told], [(EVERY, "s_trace")])

    def test_no_need_in_one_of_them_is_no_row_there(self):
        told = self.table_of(self.units(1, 0, 3))
        self.assertEqual([(m.unit, m.name) for m in told],
                         [("u1", "s_trace"), ("u2", "s_trace")])

    SCRIPT = """
from gruntz.exact import storage
from gruntz.exact.variables import Variable
def unit(number, names, buckets, order):
    have = [Variable(n, 4 * i, 4, 4, b) for i, (b, n) in enumerate(sorted(zip(buckets, names)))]
    return have, {n: 0x1000 * number + 4 * i for i, n in enumerate(order)}
units = {}
for k in range(3):
    units[f"a{k}"] = unit(k, "pqrst", (10, 20, 30, 40, 50), "tpsqr")
for k in range(3, 6):
    units[f"b{k}"] = unit(k, "vwxyz", (15, 25, 35, 45, 55), "zvywx")
print(storage.plan(units, [(u, 4, None) for u in units], set()))
"""

    def test_every_run_makes_the_same_table(self):
        """Names that share no object say nothing about each other, and a tie
        between two of them must not go by the order of a set."""
        said = {subprocess.run([sys.executable, "-c", self.SCRIPT], check=True, text=True,
                               capture_output=True, env={
                                   **os.environ, "PYTHONHASHSEED": str(seed),
                                   "PYTHONPATH": str(Path(storage.__file__).parents[2])}
                               ).stdout for seed in range(6)}
        self.assertEqual(len(said), 1)


class InitialisedStatics(unittest.TestCase):
    def test_statics_in_the_order_of_their_definitions_need_no_row(self):
        # zero initialisers: the names fall, the order is the definitions'
        names = ["s_logEnabled", "s_msgBoxEnabled", "s_beepEnabled",
                 "s_traceEnabled"]
        have = [Variable(name, 4 * k, 4, 4, bucket(name))
                for k, name in enumerate(names)]
        units = {unit: (have, {name: 0x1000 * n + 4 * k
                               for k, name in enumerate(names)})
                 for n, unit in enumerate(("one", "two"), 1)}
        self.assertEqual(storage.repeated(units), {})


class Places(unittest.TestCase):
    def test_what_breaks_the_order_of_the_objects_is_not_at_home(self):
        home, away = places.split([(0x10, 0, "a"), (0x20, 2, "stray"),
                                   (0x30, 0, "b"), (0x40, 1, "c"), (0x50, 2, "d")])
        self.assertEqual(home, ["a", "b", "c", "d"])
        self.assertEqual(away, [("stray", 0x20, 0)])


MARKS = [
    Mark(THUNK, "u", 0x1040, "_second", told="$at$abcdefgh", why="a name"),
    Mark(BSS, EVERY, 0x3000, "y", told="bucket 0x000", why="a name"),
    Mark(BSS, "u", 0x3010, "x", told="room 0x40", why="storage"),
    Mark(ORDER, "u", 0x1000, ".text:_second", "-", "-", why="first use"),
]


class Table(unittest.TestCase):
    def test_a_table_reads_back_as_it_was_written(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "marks.tsv"
            self.assertEqual(table.read(path), [])
            self.assertTrue(table.write(MARKS, path))
            self.assertEqual(table.read(path), MARKS)
            self.assertFalse(table.write(MARKS, path))
            with self.assertRaises(ValueError):
                table.write([*MARKS, MARKS[1]], path)
                table.read(path)

    def test_every_kind_changes_its_part_of_a_copy(self):
        data = sample()
        new, used = apply.changed("u", data, MARKS)
        self.assertEqual(used, set(MARKS))
        copy = ObjectCopy(new)
        self.assertEqual(copy.contents(), ObjectCopy(data).contents())
        self.assertEqual(copy.sections[0].first, "_second$at$abcdefgh")
        self.assertEqual([(v.name, v.offset) for v in var.read(copy)],
                         [("y", 0), ("x", 4), ("buffer_of_bytes", 0x48)])
        # another object only has what every object is told
        other, used = apply.changed("v", data, MARKS)
        self.assertEqual(used, set(MARKS[:2]))

    def test_copies_leave_the_objects_alone_and_name_stale_rows(self):
        stale = Mark(THUNK, "u", 0x1050, "_gone", told="$at$00000000")
        with tempfile.TemporaryDirectory() as tmp:
            source, out = Path(tmp) / "base", Path(tmp) / "exact" / "obj"
            source.mkdir()
            (source / "u.obj").write_bytes(sample())
            told, apply.TOLD = apply.TOLD, Path(tmp) / "told.txt"
            try:
                self.assertEqual(apply.copies([*MARKS, stale], source, out),
                                 [stale])
                self.assertTrue(apply.told_last().startswith("4 rows (1 thunk"))
                self.assertEqual((source / "u.obj").read_bytes(), sample())
                self.assertNotEqual((out / "u.obj").read_bytes(), sample())
                self.assertEqual(apply.copies([], source, out), [])
                self.assertEqual((out / "u.obj").read_bytes(), sample())
            finally:
                apply.TOLD = told


def asking(*names) -> bytes:
    """A function that names one undefined symbol after the other."""
    return coff([code(*((4 * k, name, WHOLE) for k, name in enumerate(names)))],
                [(".text", 0, 1, 3, 2, 0), ("_asks", 0, 1, 2, None, 0),
                 *((name, 0, 0, 2, None, 0) for name in names)])


class Mentions(unittest.TestCase):
    def test_a_symbol_that_moves_is_still_the_one_the_code_names(self):
        data = asking("_a", "_b", "_c")
        copy = ObjectCopy(data)
        before = copy.contents()
        copy.mention("_c", None)
        self.assertEqual(mentions.undefined(copy), ["_c", "_a", "_b"])
        copy.mention("_a", "_b")
        self.assertEqual(mentions.undefined(copy), ["_c", "_b", "_a"])
        self.assertEqual(copy.contents(), before)
        self.assertEqual(relocations(bytes(copy.data)), relocations(data))

    def test_the_order_of_a_library_is_the_order_of_its_requests(self):
        copies = {"asks": ObjectCopy(asking("_x", "_a", "_b", "_c", "_d"))}
        requests = [mentions.Request("asks", "l.lib", name, where)
                    for name, where in (("_a", {".text": 30, ".rdata": 5}),
                                        ("_b", {".text": 10}),
                                        ("_c", {".text": 20, ".rdata": 9}),
                                        ("_d", {".text": 40}))]
        found = mentions.wanted(requests, copies)
        self.assertEqual([(m.symbol, m.behind) for m in found],
                         [("_b", "_x"), ("_c", "_b")])
        # another object's request between them: two visits, nothing to say
        requests.insert(1, mentions.Request("else", "l.lib", "_z", {}))
        self.assertEqual(mentions.wanted(requests[:2], copies), [])
        self.assertEqual(mentions.apply(copies["asks"], found), [])
        self.assertEqual(mentions.undefined(copies["asks"]),
                         ["_x", "_b", "_c", "_a", "_d"])
        gone = mentions.Mention("asks", "_gone", "-", 0)
        self.assertEqual(mentions.apply(copies["asks"], [gone]), [gone])

    def test_the_first_of_its_library_stands_behind_what_was_there(self):
        copies = {"asks": ObjectCopy(asking("_x", "_a", "_b"))}
        requests = [mentions.Request("asks", "l.lib", "_a", {".text": 2}),
                    mentions.Request("asks", "l.lib", "_b", {".text": 1})]
        row, = mentions.wanted(requests, copies)
        self.assertIn((row.symbol, row.behind), {("_a", "_b"), ("_b", "_x")})

    def test_a_row_is_applied_to_its_object(self):
        row = Mark(MENTION, "asks", 1, "_b", behind="-")
        new, used = apply.changed("asks", asking("_a", "_b"), [row])
        self.assertEqual(used, {row})
        self.assertEqual(mentions.undefined(ObjectCopy(new)), ["_b", "_a"])


def with_library() -> bytes:
    """`_f` calls `_inner`, an inline function that calls `_far`, and names
    `_x`; `_g` names `_y` and `_x`."""
    return coff(
        [code((1, "_inner", CALL), (8, "_x", WHOLE), fill=1),
         code((2, "_far", CALL), fill=2),
         code((1, "_y", WHOLE), (6, "_x", WHOLE), fill=3)],
        [(".text", 0, 1, 3, 1, 0), ("_f", 0, 1, 2, None, 0),
         ("_x", 0, 0, 2, None, 0),
         (".text", 0, 2, 3, 2, 0), ("_inner", 0, 2, 2, None, 0),
         ("_far", 0, 0, 2, None, 0),
         (".text", 0, 3, 3, 1, 0), ("_g", 0, 3, 2, None, 0),
         ("_y", 0, 0, 2, None, 0)])


class Rebuilding(unittest.TestCase):
    def names(self, obj: Rebuild) -> list[str]:
        return [r.name for r in obj.records if r.name != ".text"]

    def test_an_object_is_written_as_it_was_read(self):
        for data in (sample(), with_library()):
            new = Rebuild(data).data()
            self.assertEqual(relocations(new), relocations(data))
            a, b = ObjectCopy(data), ObjectCopy(new)
            self.assertEqual(
                [(s.name, s.value, s.section) for s in a.symbols],
                [(s.name, s.value, s.section) for s in b.symbols])
            self.assertEqual([(s.size, s.parent, s.selection) for s in a.sections],
                             [(s.size, s.parent, s.selection) for s in b.sections])

    def test_new_contents_bring_their_mentions_and_drop_the_old(self):
        obj = Rebuild(with_library())
        part = obj.parts[0]
        obj.fill(part, b"\xAA" * 32, [(4, obj.external("_new"), WHOLE),
                                      (12, obj.external("_y"), WHOLE)])
        self.assertEqual(obj.prune({"_inner"}), ["_inner"])
        obj.settle()
        # of one function's the last one named comes first; _x is first needed
        # by _g now, and nothing calls _inner or _far any more
        self.assertEqual(self.names(obj), ["_f", "_y", "_new", "_g", "_x"])
        found = ObjectCopy(obj.data())
        self.assertEqual([s.size for s in found.sections], [32, 16])
        self.assertEqual(relocations(obj.data())[".text", b"\xAA" * 32],
                         {4: "_new", 12: "_y"})

    def test_a_function_of_another_object_gets_its_section(self):
        obj, other = Rebuild(with_library()), Rebuild(sample())
        source = other.parts[0]
        obj.lend("_lent", source, obj.parts[2],
                 [(8, obj.external("_x"), WHOLE)])
        found = ObjectCopy(obj.data())
        self.assertEqual([s.first for s in found.sections],
                         ["_f", "_inner", "_lent", "_g"])
        self.assertEqual(found.sections[2].selection, 2)

    def test_the_kept_name_of_a_shared_inline_is_not_pruned(self):
        obj = Rebuild(with_library())
        obj.fill(obj.parts[0], b"\xAA" * 16, [(1, obj.external("_inner"), CALL)])
        self.assertEqual(obj.prune({"_inner"}), [])
        obj = Rebuild(with_library())
        obj.fill(obj.parts[0], b"\xAA" * 16, [])
        self.assertEqual(obj.prune(set()), [])


class Distance(unittest.TestCase):
    def test_the_two_readings_of_a_comparison(self):
        from gruntz.verify import link_distance
        comp = compared()
        rows = {row.segment: row for row in link_distance.measure(comp)}
        self.assertEqual(set(rows), {"headers", *link_segments.SEGMENTS})
        self.assertEqual(rows[".text"].thing["unmatched"], 0)
        self.assertEqual(link_distance.unmatched(comp), 0)
        self.assertGreater(sum(rows[".text"].place.values()), 0)
        last = link_distance.report(comp, "with 3 rows told")
        self.assertIn("with 3 rows told: byte for byte", last[-2])

    def test_the_listing_holds_every_row_of_the_table(self):
        from gruntz.verify import link_distance
        comp = compared()
        for row in link_distance.measure(comp):
            if row.segment != "headers":
                self.assertEqual(
                    sum(t.size for t in link_distance.things(
                        comp, row.segment)), sum(row.thing.values()))
        lines = link_distance.listing(comp, ("order", "size", "other"))
        self.assertEqual(len(lines) - 2, sum(
            t.cause != "unmatched" for seg in link_segments.SEGMENTS
            for t in link_distance.things(comp, seg)))


class Findings(unittest.TestCase):
    FOUND = {"bss": [f"missing: b{n}" for n in range(5)], "order": ["missing: o0"]}

    def test_the_rows_of_one_kind_hide_none_of_another(self):
        lines = marks.listed(self.FOUND, 2)
        self.assertEqual(lines, ["missing: b0", "missing: b1",
                                 "... 3 more of bss (`--kinds bss --limit 0`)", "missing: o0"])
        self.assertEqual(len(marks.listed(self.FOUND, 0)), 6)

    def test_the_count_of_each_kind(self):
        self.assertTrue(marks.counted(self.FOUND).startswith("5 bss, 1 order finding(s)"))
        self.assertIn("none missing", marks.counted({}))


if __name__ == "__main__":
    unittest.main()
