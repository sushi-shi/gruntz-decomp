"""The .bss name-order rule and the unit judgement built on it."""

import contextlib
import io
import tempfile
import unittest
from pathlib import Path

from gruntz.core import tsv
from gruntz.verify import bss_order as bss
from gruntz.verify.bss_order import Decl, ObjectSymbol, Retail


def external(name: str) -> str:
    """cl's spelling of a file-scope `int name;`."""
    return f"?{name}@@3HA"


def ascending(count: int, prefix: str = "name") -> list[str]:
    """`count` identifiers in distinct, ascending buckets."""
    by_bucket = {}
    for index in range(4000):
        name = f"{prefix}{index}"
        by_bucket.setdefault(bss.bucket(name), name)
    picked = [by_bucket[b] for b in sorted(by_bucket)][:count]
    assert len(picked) == count
    return picked


def colliding() -> tuple[str, str]:
    """Two identifiers that share a bucket."""
    seen = {}
    for index in range(4000):
        name = f"tie{index}"
        other = seen.setdefault(bss.bucket(name), name)
        if other != name:
            return other, name
    raise AssertionError("no collision in 4000 names")


def spelled(name: str) -> str:
    return name if name.startswith(("?", "_")) else external(name)


def walked(names) -> list[str]:
    """`names` in the order the walk gives an object that defines them."""
    return sorted(names,
                  key=lambda n: bss.bucket(bss.hashed_name(spelled(n)).name))


def unit(names, retail, decls=None, storages=None, **options):
    """Judge a unit whose object holds `names` in that order; `retail` maps a
    name to its rva (a missing name has no claim)."""
    storages = storages or {}
    symbols = [ObjectSymbol(spelled(n), storages.get(n, "bss"), (1, 4 * i))
               for i, n in enumerate(names)]
    claims = {bss._claim_key(s.symbol): {Retail(retail[n], True, "bss")}
              for n, s in zip(names, symbols) if n in retail}
    return bss.analyse("probe", "src/Probe.cpp", symbols, claims,
                       decls or {}, **options)


def by_name(result):
    return {bss.identifier(g.hashed): g for g in result.globals}


class Hash(unittest.TestCase):
    def test_recurrence(self):
        self.assertEqual(bss.name_hash(""), 0)
        self.assertEqual(bss.name_hash("a"), 0x61)
        # 0x61*4 + (0x61 >> 4) + 0x62
        self.assertEqual(bss.name_hash("ab"), 0x1EC)

    def test_wraps_at_32_bits_and_folds_to_16(self):
        self.assertEqual(bss.name_hash("g_previewImage"), 0x95DCC091)
        self.assertEqual(bss.check16("g_previewImage"), 0x95DC ^ 0xC091)
        self.assertEqual(bss.bucket("g_previewImage"), 0x14D)
        self.assertEqual(bss.name_hash("s_gruntDirNorthWest"), 0x133B6B54)
        self.assertEqual(bss.bucket("s_gruntDirNorthWest"), 0x06F)

    def test_bucket_is_the_low_ten_bits(self):
        for name in ("g_slotState", "NetLobby", "x"):
            self.assertEqual(bss.bucket(name), bss.check16(name) & 0x3FF)
        self.assertEqual(bss.check16("g_slotState"), 0x63C9)
        self.assertEqual(bss.bucket("g_slotState"), 0x3C9)

    def test_decorated_names_hash_every_byte(self):
        guard = "?$S195@?1??LoadScrollSpeedOptions@CPlay@@QAEHXZ@4EA"
        self.assertEqual(bss.check16(guard), 0x223E)


class Walk(unittest.TestCase):
    def test_buckets_ascend_whatever_the_declaration_order(self):
        names = ascending(6)
        shuffled = [names[i] for i in (3, 0, 5, 1, 4, 2)]
        self.assertEqual(bss.walk_order(shuffled), names)
        self.assertEqual(bss.walk_order(reversed(names)), names)

    def test_a_shared_bucket_is_last_in_first_out(self):
        first, second = colliding()
        self.assertEqual(bss.walk_order([first, second]), [second, first])
        self.assertEqual(bss.walk_order([second, first]), [first, second])

    def test_the_first_declaration_pins_the_slot(self):
        first, second = colliding()
        # `extern first;` ... `second;` ... the definition of `first`
        self.assertEqual(bss.walk_order([first, second, first]),
                         [second, first])

    def test_a_collision_does_not_disturb_other_buckets(self):
        first, second = colliding()
        pool = ascending(400)
        low = next(n for n in pool if bss.bucket(n) < bss.bucket(first))
        high = next(n for n in pool if bss.bucket(n) > bss.bucket(first))
        self.assertEqual(bss.walk_order([high, first, low, second]),
                         [low, second, first, high])


class RealObjects(unittest.TestCase):
    """Orders cl 5.0 SP3 gave this repository's own objects."""

    def test_header_statics_interleave_with_file_globals(self):
        # SaveGame.cpp: nine statics from one header, declared in this order,
        # then three uninitialised globals of the .cpp.
        declared = ["s_gruntDirNorth", "s_gruntDirNorthEast", "s_gruntDirEast",
                    "s_gruntDirSouthEast", "s_gruntDirSouth",
                    "s_gruntDirSouthWest", "s_gruntDirWest",
                    "s_gruntDirNorthWest", "s_gruntDirCenter",
                    "g_previewMgr", "g_slotState", "g_previewImage"]
        self.assertEqual(bss.walk_order(declared), [
            "s_gruntDirNorthWest", "s_gruntDirEast", "s_gruntDirCenter",
            "s_gruntDirNorth", "g_previewImage", "s_gruntDirNorthEast",
            "s_gruntDirWest", "s_gruntDirSouthWest", "s_gruntDirSouthEast",
            "g_previewMgr", "g_slotState", "s_gruntDirSouth"])

    def test_a_later_declaration_precedes_in_a_shared_bucket(self):
        # NetCmdSlot.cpp: the header static is declared first, the .cpp's
        # global after it; both hash to bucket 0x14b.
        self.assertEqual(bss.bucket("s_gruntDirNorth"), 0x14B)
        self.assertEqual(bss.bucket("g_sequenceScratch"), 0x14B)
        self.assertEqual(
            bss.walk_order(["s_gruntDirNorth", "g_sequenceScratch"]),
            ["g_sequenceScratch", "s_gruntDirNorth"])

    def test_local_statics_and_guards_walk_under_decorated_names(self):
        # Play.cpp's object, in .bss order.
        symbols = [
            "_?s_musicVariant@?4??GetMusicVariant@CPlay@@QAEHXZ@4HA$S668",
            "_?s_scrollSpeedRange@?1??LoadScrollSpeedOptions@CPlay@@QAEHXZ"
            "@4HA$S542",
            "_?$S195@?1??LoadScrollSpeedOptions@CPlay@@QAEHXZ@4EA$S543",
            "_?s_minScrollSpeed@?1??LoadScrollSpeedOptions@CPlay@@QAEHXZ"
            "@4HA$S540",
            "_?$S196@?4??GetMusicVariant@CPlay@@QAEHXZ@4EA$S669",
        ]
        hashed = [bss.hashed_name(s).name for s in symbols]
        self.assertEqual([bss.bucket(h) for h in hashed],
                         [0x13F, 0x1F8, 0x23E, 0x29D, 0x39C])
        self.assertEqual(bss.walk_order(reversed(hashed)), hashed)

    def test_template_statics_walk_under_decorated_names(self):
        single = ("?s_freeList@?$CPtrListPool@VCGruntzSingleCommand@@@@2"
                  "VCPtrList@@A")
        multi = ("?s_freeList@?$CPtrListPool@VCGruntzMultiCommand@@@@2"
                 "VCPtrList@@A")
        self.assertEqual(bss.hashed_name(single), (single, "class", False))
        self.assertEqual((bss.bucket(multi), bss.bucket(single)),
                         (0x2F1, 0x321))


class RetailOrder(unittest.TestCase):
    """An order retail GRUNTZ.EXE itself holds, for names from a library."""

    def test_class_statics_lie_in_walk_order(self):
        # ascending retail addresses, all in one object's .bss block
        retail = ["?ceh@zBitSet@@0VzErrHandler@@A",
                  "?ef@zMinErr@@0P6AXPBDH@ZA",
                  "?_inval@zErrHandling@@1PADA",
                  "?_overflow@zErrHandling@@1PADA",
                  "?_range@zErrHandling@@1PADA",
                  "?_nullparg@zErrHandling@@1PADA",
                  "?_exists@zErrHandling@@1PADA",
                  "?_badarg@zErrHandling@@1PADA",
                  "?_nosuch@zErrHandling@@1PADA",
                  "?_nomem@zErrHandling@@1PADA"]
        self.assertEqual([bss.bucket(n) for n in retail],
                         [0x07B, 0x081, 0x0A2, 0x0FE, 0x243, 0x2A6, 0x2C6,
                          0x33D, 0x36E, 0x3CE])
        self.assertEqual(bss.walk_order(sorted(retail)), retail)
        self.assertTrue(all(bss.hashed_name(n) == (n, "class", False)
                            for n in retail))


class HashedName(unittest.TestCase):
    def test_file_scope_hashes_the_plain_identifier(self):
        self.assertEqual(bss.hashed_name("?g_savedScrollSpeed@@3HA"),
                         ("g_savedScrollSpeed", "file", False))
        self.assertEqual(bss.hashed_name("?g_bltFx@@3U_DDBLTFX@@A").name,
                         "g_bltFx")
        self.assertEqual(bss.hashed_name("_s_gruntDirNorth$S41886"),
                         ("s_gruntDirNorth", "file", False))
        # a claim keeps the bare `$S`
        self.assertEqual(bss.hashed_name("_s_gruntDirNorth$S").name,
                         "s_gruntDirNorth")

    def test_class_and_local_statics_hash_the_decorated_name(self):
        self.assertEqual(bss.hashed_name("?s_m@CFoo@@2HA"),
                         ("?s_m@CFoo@@2HA", "class", False))
        self.assertEqual(bss.hashed_name("?x@?1??fn@@YAHH@Z@4HA"),
                         ("?x@?1??fn@@YAHH@Z@4HA", "local", False))
        # no leading `_`, no `$S<id>`: c2 adds both after the walk
        self.assertEqual(
            bss.hashed_name("_?zed@?1??b@@YAXXZ@4HA$S171"),
            ("?zed@?1??b@@YAXXZ@4HA", "local", False))
        self.assertEqual(
            bss.hashed_name("_?s_buf@?BD@??Build@CBootyState@@QAEHXZ"
                            "@4VCString@@A$S56779").scope, "local")

    def test_scopes_the_rule_does_not_cover(self):
        self.assertEqual(
            bss.hashed_name("?g_curDlg@NetLobby@@3PAUHWND__@@A").scope,
            "namespace")
        self.assertEqual(
            bss.hashed_name("?g_x@?A0x6c2b5d26f4a3ec60@@3HA").scope, "other")

    def test_compiler_ordinals_are_not_source_names(self):
        self.assertEqual(bss.hashed_name("_$S58$S31234"), ("$S58", "file", True))
        guard = bss.hashed_name("_?$S200@?BD@??Build@CBootyState@@QAEHXZ"
                                "@4EA$S669")
        self.assertEqual((guard.scope, guard.numbered), ("local", True))
        self.assertFalse(bss.hashed_name("?s_table@CPool@@2HA").numbered)

    def test_respell_keeps_the_decoration(self):
        self.assertEqual(bss.respell("g_old", "g_new"), "g_new")
        self.assertEqual(bss.respell("?s_m@CFoo@@2HA", "s_count"),
                         "?s_count@CFoo@@2HA")
        self.assertEqual(bss.respell("?s_m@CFoo@@2HA", "?s_n@CBar@@2HA"),
                         "?s_n@CBar@@2HA")
        self.assertEqual(bss.identifier("?s_m@CFoo@@2HA"), "s_m")


class Declarations(unittest.TestCase):
    def test_initializers(self):
        decls = bss.declarations(
            "DATA(0x00000010)\nint g_plain;\n"
            "DATA(0x00000020)\nint g_zero = 0;\n"
            "DATA(0x00000030)\nchar g_text[0x100] = {0};\n"
            'DATA(0x00000040)\nCWinApp g_app("a = b; c");\n'
            "DATA(0x00000050)\nint g_table[N == 4 ? 4 : 8];\n"
            "void f() {\n    DATA(0x00000060)\n    static int s_n = 0;\n}\n")
        self.assertEqual(
            {rva: d.initialized for rva, d in decls.items()},
            {0x10: False, 0x20: True, 0x30: True, 0x40: False, 0x50: False,
             0x60: True})
        self.assertEqual(decls[0x40].text, 'CWinApp g_app("a = b; c")')
        self.assertLess(decls[0x20].position, decls[0x30].position)

    def test_a_pin_quoted_in_a_comment_is_not_a_definition(self):
        decls = bss.declarations("// DATA(0x00000010) int g_gone = 0;\n"
                                 "DATA(0x00000020)\nint g_kept;\n")
        self.assertEqual(sorted(decls), [0x20])


class Judgement(unittest.TestCase):
    def test_retail_in_walk_order_fits(self):
        names = ascending(5)
        result = unit(names, {n: 0x1000 + 4 * i for i, n in enumerate(names)})
        self.assertEqual(result.status, "fits")
        self.assertEqual([g.retail_rank for g in result.judged], [1, 2, 3, 4, 5])
        self.assertEqual([g.predicted_rank for g in result.judged],
                         [1, 2, 3, 4, 5])

    def test_a_wrong_name_is_marked_out_of_place(self):
        names = ascending(5)
        retail = {n: 0x1000 + 4 * i for i, n in enumerate(names)}
        retail[names[0]] = 0x2000                 # retail emits it LAST
        result = unit(names, retail)
        self.assertEqual(result.status, "fails")
        self.assertEqual([bss.identifier(g.hashed) for g in result.misplaced],
                         [names[0]])
        moved = by_name(result)[names[0]]
        self.assertEqual((moved.retail_rank, moved.predicted_rank), (5, 1))

    def test_zero_initialised_definitions_follow_the_walk(self):
        low, mid, high = ascending(3)
        decls = {0x1000: Decl(10, True, f"int {high} = 0"),
                 0x1004: Decl(20, True, f"int {low} = 0")}
        # our object: the walked global, then the two in definition order
        names = [mid, high, low]
        fits = unit(names, {mid: 0x0FF0, high: 0x1000, low: 0x1004}, decls)
        self.assertEqual(fits.status, "fits")
        self.assertEqual([g.emit for g in fits.globals], ["walk", "init", "init"])
        # retail walking the initialised pair by bucket would be a failure
        early = unit(names, {mid: 0x1008, high: 0x1000, low: 0x1004}, decls)
        self.assertEqual(early.status, "fails")

    def test_a_dynamic_initializer_stays_in_the_walk(self):
        low, high = ascending(2)
        decls = {0x1000: Decl(10, True, f"CString {low}[2] = {{\"a\", \"b\"}}"),
                 0x1004: Decl(20, False, f"int {high}")}
        retail = {low: 0x1000, high: 0x1004}
        result = unit([low, high], retail, decls, dynamic={low})
        self.assertEqual([g.emit for g in result.globals], ["walk", "walk"])
        self.assertEqual(result.status, "fits")

    def test_a_guarded_local_static_stays_in_the_walk(self):
        static = "_?s_n@?1??f@@YAHXZ@4HA$S10"
        guard = "_?$S7@?1??f@@YAHXZ@4EA$S11"
        other = ascending(1)[0]
        retail = {static: 0x1000, other: 0x1004}
        decls = {0x1000: Decl(10, True, "static int s_n = g()")}
        result = unit(walked([static, other, guard]), retail, decls)
        emitted = {g.symbol: g.emit for g in result.globals}
        self.assertEqual(emitted[static], "walk")
        self.assertEqual(result.reason, "")
        # without the guard the same `= ...` is a constant initializer
        plain = unit(walked([other]) + [static], retail, decls)
        self.assertEqual({g.symbol: g.emit for g in plain.globals}[static],
                         "init")

    def test_a_tie_is_not_judged_by_name(self):
        first, second = colliding()
        names = [second, first]                   # our object: LIFO
        same = unit(names, {second: 0x1000, first: 0x1004})
        swapped = unit(names, {second: 0x1004, first: 0x1000})
        for result in (same, swapped):
            self.assertEqual(result.status, "fits")
            self.assertEqual(len(result.ties), 1)
            self.assertIn("ties with", result.judged[0].note)
        self.assertTrue(same.ties[0][2])
        self.assertFalse(swapped.ties[0][2])

    def test_what_cannot_be_judged_is_never_a_pass(self):
        low, high = ascending(2)
        names = [low, high, "inline_static", "merged", "_$S58$S900",
                 "?g_x@NetLobby@@3HA", "unclaimed"]
        retail = {low: 0x1000, high: 0x1004, "inline_static": 0x1008,
                  "merged": 0x100C, "_$S58$S900": 0x1010,
                  "?g_x@NetLobby@@3HA": 0x1014}
        result = unit(walked(names), retail,
                      storages={"inline_static": "comdat", "merged": "common"})
        self.assertEqual(result.reason, "")
        reasons = {bss.identifier(g.hashed): g.reason for g in result.globals}
        self.assertEqual(reasons[low], "")
        self.assertIn("COMDAT", reasons["inline_static"])
        self.assertIn("COMMON", reasons["merged"])
        self.assertIn("compiler-numbered", reasons["$S58"])
        self.assertIn("namespace scope", reasons["g_x"])
        self.assertIn("no retail address", reasons["unclaimed"])
        self.assertEqual(len(result.judged), 2)
        for g in result.globals:
            if g.reason:
                self.assertIsNone(g.fits)

    def test_ambiguous_and_initialised_retail_addresses(self):
        low, mid, high = ascending(3)
        symbols = [ObjectSymbol(external(n), "bss", (1, 4 * i))
                   for i, n in enumerate((low, mid, high))]
        claims = {
            external(low): {Retail(0x1000, True, "bss"),
                            Retail(0x2000, True, "bss")},
            external(mid): {Retail(0x1004, False, "data")},
            external(high): {Retail(0x1008, True, "data")},
        }
        result = bss.analyse("probe", "src/Probe.cpp", symbols, claims, {})
        reasons = {g.hashed: g.reason for g in result.globals}
        self.assertIn("several retail addresses", reasons[low])
        self.assertIn("non-zero bytes", reasons[mid])
        # zero bytes on disk are still uninitialised storage
        self.assertEqual(reasons[high], "")
        self.assertEqual(result.status, "too-few")
        self.assertIsNone(result.judged[0].fits)

    def test_a_unit_the_model_cannot_reproduce_is_not_judged(self):
        low, high = ascending(2)
        # cl put the higher bucket first: something here is not walked
        result = unit([high, low], {high: 0x1000, low: 0x1004})
        self.assertEqual(result.status, "not-judged")
        self.assertIn("does not reproduce", result.reason)
        self.assertEqual(result.judged, [])
        self.assertTrue(all(g.fits is None for g in result.globals))

    def test_a_c_unit_is_not_judged(self):
        names = ascending(2)
        result = unit(names, {n: 0x1000 + 4 * i for i, n in enumerate(names)},
                      c_unit=True)
        self.assertEqual(result.status, "not-judged")
        self.assertIn("C translation unit", result.reason)


class RetailBlocks(unittest.TestCase):
    def collect(self, name, names, retail):
        symbols = [ObjectSymbol(external(n), "bss", (1, 4 * i))
                   for i, n in enumerate(names)]
        claims = {external(n): {Retail(retail[n], True, "bss")} for n in names}
        return bss.collect(name, f"src/{name}.cpp", symbols, claims, {})

    def test_a_global_beyond_another_units_block_is_set_aside(self):
        a = ascending(4, "left")
        b = ascending(3, "right")
        first = self.collect("first", a, {a[0]: 0x1000, a[1]: 0x1004,
                                          a[2]: 0x1008, a[3]: 0x9000})
        second = self.collect("second", b, {b[0]: 0x2000, b[1]: 0x2004,
                                            b[2]: 0x2008})
        bss.separate([first, second])
        for result in (first, second):
            bss.judge(result)
        self.assertEqual(len(first.judged), 3)
        self.assertIn("apart from its unit's retail block",
                      first.globals[3].reason)
        self.assertEqual((first.status, second.status), ("fits", "fits"))

    def test_a_stray_inside_a_block_does_not_split_it(self):
        a = ascending(4, "left")
        b = ascending(3, "right")
        first = self.collect("first", a, {n: 0x1000 + 4 * i
                                          for i, n in enumerate(a)})
        second = self.collect("second", b, {b[0]: 0x1002, b[1]: 0x5000,
                                            b[2]: 0x5004})
        bss.separate([first, second])
        self.assertEqual(len(first.judged), 4)
        # the stray is the one apart from ITS unit's block
        self.assertEqual([g.rva for g in second.judged], [0x5000, 0x5004])
        self.assertEqual(first.foreign, [])

    def test_a_wide_block_with_nothing_between_stays_whole(self):
        a = ascending(4, "left")
        b = ascending(2, "right")
        first = self.collect("first", a, {n: 0x1000 + 0x100 * i
                                          for i, n in enumerate(a)})
        second = self.collect("second", b, {b[0]: 0x5000, b[1]: 0x5004})
        bss.separate([first, second])
        self.assertEqual(len(first.judged), 4)

    def test_a_block_as_wide_as_our_own_is_one_contribution(self):
        a = ascending(4, "left")
        b = ascending(2, "right")
        first = self.collect("first", a, {n: 0x1000 + 4 * i
                                          for i, n in enumerate(a)})
        # another unit's whole block inside: its globals are the misplaced ones
        second = self.collect("second", b, {b[0]: 0x1001, b[1]: 0x1002})
        bss.separate([first, second])
        self.assertEqual(len(first.judged), 4)
        self.assertEqual(len(first.foreign), 2)


class Candidates(unittest.TestCase):
    def setUp(self):
        self.names = ascending(40)
        low, wrong, high = self.names[5], self.names[30], self.names[20]
        # retail: low, <wrong>, high - the middle name hashes too high
        self.result = unit([low, high, wrong],
                           {low: 0x1000, wrong: 0x1004, high: 0x1008})
        self.target = by_name(self.result)[wrong]
        self.low, self.high = low, high

    def test_the_window_comes_from_the_in_place_neighbours(self):
        self.assertEqual(self.result.status, "fails")
        win = bss.window(self.result, self.target)
        self.assertEqual((win.low, win.high),
                         (bss.bucket(self.low), bss.bucket(self.high)))

    def test_verdicts(self):
        win = bss.window(self.result, self.target)
        self.assertEqual(bss.verdict(win, self.names[10]), "fits")
        self.assertEqual(bss.verdict(win, self.names[30]), "no")
        self.assertEqual(bss.verdict(win, self.names[2]), "no")
        self.assertEqual(bss.verdict(win, self.low), "ties")

    def test_renaming_rejudges_the_unit(self):
        changed = bss.rename([self.result],
                             {bss.identifier(self.target.hashed): self.names[10]})
        self.assertEqual(changed, [self.target])
        self.assertEqual(bss.judge(self.result).status, "fits")

    def test_nothing_walked_fits_after_the_initialised_tail(self):
        low, high = ascending(2)
        decls = {0x1000: Decl(10, True, f"int {high} = 0")}
        result = unit([low, high], {high: 0x1000, low: 0x1004}, decls)
        win = bss.window(result, by_name(result)[low])
        self.assertIsNone(win.low)
        self.assertEqual(bss.verdict(win, low), "no")


class Report(unittest.TestCase):
    def test_tsv_has_one_row_per_global(self):
        names = ascending(3)
        retail = {n: 0x1000 + 4 * i for i, n in enumerate(names[:2])}
        result = unit(names, retail)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bss.tsv"
            self.assertEqual(bss.write_tsv(path, [result]), 3)
            _banner, header, rows = tsv.read(path)
        self.assertEqual(header[:7], ["unit", "name", "hashed_name", "rva",
                                      "retail_rank", "predicted_rank", "fits"])
        self.assertEqual([r["fits"] for r in rows],
                         ["yes", "yes", "not-judged"])
        self.assertEqual(rows[0]["hashed_name"], names[0])
        self.assertEqual(rows[0]["name"], external(names[0]))
        self.assertIn("no retail address", rows[2]["note"])

    def test_a_failing_unit_marks_the_misplaced_rows(self):
        names = ascending(3)
        retail = {names[0]: 0x1008, names[1]: 0x1000, names[2]: 0x1004}
        text = "\n".join(bss._unit_block(unit(names, retail)))
        self.assertIn("3 judged, 1 out of place", text)
        self.assertEqual(sum(line.startswith("   * ")
                             for line in text.splitlines()), 1)

    def test_malformed_candidates_are_rejected(self):
        with contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaises(SystemExit):
                bss._parse_candidates(["g_name"])
        self.assertEqual(bss._parse_candidates(["a=b,c", "d=e"]),
                         {"a": ["b", "c"], "d": ["e"]})


if __name__ == "__main__":
    unittest.main()
