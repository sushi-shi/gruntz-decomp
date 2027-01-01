"""Synthetic objects, archives and library plans for the candidate link."""

from contextlib import redirect_stdout
import io
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from gruntz.graph import archives, link
from gruntz.graph.archives import Archive, Library, Module, Pull, Row
from gruntz.tool import ToolError


def coff(symbols, directives="", machine=0x14C, sections=()):
    """A COFF object with a `.drectve` section, any further `sections`
    (name, bytes), and the given symbols: (name, role) with role D, U, C
    (common), A (weak alias), W (weak, library search) or N (weak, no library
    search)."""
    parts = [(b".drectve", directives.encode())] + [(n.encode(), d) for n, d in sections]
    at = 20 + 40 * len(parts)
    section, body = b"", b""
    for name, data in parts:
        section += name.ljust(8, b"\0") + struct.pack(
            "<IIIIIIHHI", 0, 0, len(data), at + len(body), 0, 0, 0, 0, 0x00000A00)
        body += data
    records, strings = b"", b""
    count = 0
    for name, role in symbols:
        raw = name.encode()
        if len(raw) <= 8:
            head = raw.ljust(8, b"\0")
        else:
            head = struct.pack("<II", 0, 4 + len(strings))
            strings += raw + b"\0"
        if role in ("A", "W", "N"):
            records += head + struct.pack("<IhHBB", 0, 0, 0, 105, 1)
            records += struct.pack("<II", 0, {"N": 1, "W": 2, "A": 3}[role]) + b"\0" * 10
            count += 2
        else:
            value, sect = {"D": (0, 1), "U": (0, 0), "C": (8, 0)}[role]
            records += head + struct.pack("<IhHBB", value, sect, 0, 2, 0)
            count += 1
    symptr = at + len(body)
    header = struct.pack("<HHIIIHH", machine, len(parts), 0, symptr, count, 0, 0)
    return header + section + body + records + struct.pack("<I", 4 + len(strings)) + strings


def archive(members, directory):
    """A COFF archive: `members` are (name, bytes), `directory` maps a symbol
    to a member index. Both linker members are written."""
    def member(name, data):
        head = (name.ljust(16) + "0".ljust(12) + "".ljust(6) + "".ljust(6)
                + "0".ljust(8) + str(len(data)).ljust(10) + "`\n").encode()
        return head + data + (b"\n" if len(data) & 1 else b"")
    names = sorted(directory)
    strings = b"".join(n.encode() + b"\0" for n in names)
    first_size = 4 + 4 * len(names) + len(strings)
    second_size = 4 + 4 * len(members) + 4 + 2 * len(names) + len(strings)
    at = 8 + 60 + first_size + (first_size & 1) + 60 + second_size + (second_size & 1)
    offsets = []
    for name, data in members:
        offsets.append(at)
        at += 60 + len(data) + (len(data) & 1)
    first = (struct.pack(">I", len(names))
             + b"".join(struct.pack(">I", offsets[directory[n]]) for n in names) + strings)
    second = (struct.pack("<I", len(members))
              + b"".join(struct.pack("<I", o) for o in offsets)
              + struct.pack("<I", len(names))
              + b"".join(struct.pack("<H", directory[n] + 1) for n in names) + strings)
    return (b"!<arch>\n" + member("/", first) + member("/", second)
            + b"".join(member(name + "/", data) for name, data in members))


def module(label, *symbols, includes=(), defaultlibs=()):
    return Module(label, tuple(symbols), tuple(includes), tuple(defaultlibs))


def use(name):
    return "U", name


def define(name):
    return "D", name


def libraries(**named):
    """A library lookup over modelled archives: name=[modules]."""
    built = {f"{name}.lib": Archive.of_modules(f"{name}.lib", mods)
             for name, mods in named.items()}
    return built.get


def members(pulls):
    return [archives.unit_of(p.member) for p in pulls]


class Tables(unittest.TestCase):
    def test_order_rows_are_validated_and_sorted_by_sequence(self):
        with tempfile.TemporaryDirectory() as tmp:
            table = Path(tmp) / "order"
            table.write_text("# order\n2\tb\t0x30\t0x40\tlib\n0\ta\t0x10\t0x20\tcmdline\n"
                             "\tghost\t0\t0\tcomdat-owner\n")
            self.assertEqual(archives.read_order(table),
                             [Row(0, "a", 0x10, "cmdline"), Row(2, "b", 0x30, "lib")])
            for bad in ("1\tb", "x\tb\t0\t0\tcmdline", "1\tx\t0\t0\tunknown",
                        "0\tb\t0\t0\tcmdline", "1\ta\t0\t0\tcmdline",
                        "1\tb\tzz\t0\tlib"):
                table.write_text("0\ta\t0\t0\tcmdline\n" + bad)
                with self.subTest(row=bad), self.assertRaisesRegex(ToolError, "order:2"):
                    archives.read_order(table)

    def test_plan_rows_are_validated(self):
        with tempfile.TemporaryDirectory() as tmp:
            table = Path(tmp) / "plan"
            table.write_text("# plan\nkernel32.lib\ttoolchain\t\tposition\tstubs\n"
                             "One.lib\tarchive\t0x10-0x20, 0x40-0x50\torder\n")
            self.assertEqual(archives.read_plan(table), [
                Library("kernel32.lib", "toolchain", (), "position", "stubs"),
                Library("One.lib", "archive", ((0x10, 0x20), (0x40, 0x50)), "order")])
            for bad in ("x.lib\tother", "x.lib\tarchive", "x.lib\ttoolchain\t0x1-0x2",
                        "x.lib\tarchive\t0x20-0x10", "x.lib\tarchive\t10-20",
                        "ONE.LIB\tarchive\t0x60-0x70", "x.lib\tarchive\t0x18-0x28"):
                table.write_text("One.lib\tarchive\t0x10-0x20\n" + bad + "\n")
                with self.subTest(row=bad), self.assertRaises(ToolError):
                    archives.read_plan(table)

    def test_library_rows_join_the_archive_that_holds_their_start(self):
        plan = [Library("sys.lib", "toolchain"),
                Library("One.lib", "archive", ((0x100, 0x200), (0x400, 0x500))),
                Library("Two.lib", "archive", ((0x200, 0x300),))]
        rows = [Row(0, "game", 0x10, "cmdline"), Row(1, "late", 0x410, "lib"),
                Row(2, "first", 0x100, "lib"), Row(3, "other", 0x2f0, "lib"),
                Row(4, "stray", 0x300, "lib"), Row(5, "main", 0x20, "cmdline")]
        placed = archives.assign(rows, plan)
        self.assertEqual(placed.cmdline, ["game", "main"])
        self.assertEqual(placed.members, {"One.lib": ["first", "late"],
                                          "Two.lib": ["other"]})
        self.assertEqual(placed.unplaced, ["stray"])


class Readers(unittest.TestCase):
    def test_object_symbols_roles_and_directives(self):
        data = coff([("_local", "D"), ("?a_long_decorated_name@@YAXXZ", "U"),
                     ("_common", "C"), ("_alias", "A"), ("??_Eweak", "W"),
                     ("_quiet", "N")],
                    '-defaultlib:LIBCMT /include:__force -defaultlib:"my lib.lib" ')
        got = archives.read_module(data, "unit")
        self.assertEqual(got.symbols, (
            ("D", "_local"), ("U", "?a_long_decorated_name@@YAXXZ"), ("D", "_common"),
            ("A", "_alias"), ("W", "??_Eweak"), ("N", "_quiet")))
        self.assertEqual(got.includes, ("__force",))
        self.assertEqual(got.defaultlibs, ("LIBCMT", "my lib.lib"))

    def test_alias_objects_without_a_machine_are_read_and_others_refused(self):
        alias = coff([("__chdir", "U"), ("_chdir", "A")], machine=0)
        self.assertEqual(archives.read_module(alias, "chdir").symbols,
                         (("U", "__chdir"), ("A", "_chdir")))
        for bad in (b"short", coff([], machine=0x8664),
                    struct.pack("<HHIIIHH", 0, 0xFFFF, 0, 0, 0, 0, 0)):
            with self.subTest(len=len(bad)), self.assertRaises(ValueError):
                archives.read_module(bad, "x")

    def test_import_library_members_say_what_they_import(self):
        by_name = coff([("__imp__Beep@8", "D")], sections=[
            (".idata$5", bytes(4)), (".idata$6", b"\x2a\0Beep\0\0")])
        by_ordinal = coff([("__imp__Old@0", "D")], sections=[
            (".idata$5", struct.pack("<I", 0x80000011))])
        null_thunk = coff([("\x7fK_NULL_THUNK_DATA", "D")], sections=[(".idata$5", bytes(4))])
        descriptor = coff([("__IMPORT_DESCRIPTOR_K", "D")], sections=[
            (".idata$2", bytes(20)), (".idata$6", b"K.dll\0")])
        self.assertEqual([archives.read_module(data, "m").imports for data in
                          (by_name, by_ordinal, null_thunk, descriptor, coff([]))],
                         ["Beep", "#17", "", None, None])

    def test_archive_directory_and_members(self):
        one = coff([("_a", "D"), ("_b", "U")])
        two = coff([("_b", "D"), ("_a", "D")])
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "Pair.lib"
            path.write_bytes(archive([("build\\one.obj", one), ("two.obj", two)],
                                     {"_a": 0, "_b": 1}))
            got = Archive.read(path)
            self.assertEqual(got.name, "Pair.lib")
            self.assertEqual(sorted(got.directory), ["_a", "_b"])
            self.assertEqual(got.member(got.directory["_a"]).label, "Pair.lib(one.obj)")
            self.assertEqual(got.member(got.directory["_b"]).symbols,
                             (("D", "_b"), ("D", "_a")))
            path.write_bytes(b"not an archive")
            with self.assertRaises(ToolError):
                Archive.read(path)

    def test_a_modelled_archive_lists_a_symbol_for_its_first_definer(self):
        got = Archive.of_modules("M.lib", [module("one", define("shared"), define("a")),
                                           module("two", define("shared"), ("A", "old"))])
        self.assertEqual(got.directory, {"shared": 0, "a": 0, "old": 1})
        self.assertEqual(got.member(1).label, "M.lib(two.obj)")


class Searching(unittest.TestCase):
    def run_search(self, cmdline, names, find, **kwargs):
        return archives.search(cmdline, names, find, entry="start", **kwargs)

    def test_a_visit_follows_the_queue_and_meets_new_requests_in_the_same_walk(self):
        find = libraries(one=[module("a", define("a"), use("c")),
                              module("b", define("b"), define("start")),
                              module("c", define("c"))])
        state = self.run_search([module("caller", use("b"), use("a"))], ["one.lib"], find)
        self.assertEqual(state.pulls, [
            Pull("one.lib", "one.lib(b.obj)", "b", "caller"),
            Pull("one.lib", "one.lib(a.obj)", "a", "caller"),
            Pull("one.lib", "one.lib(c.obj)", "c", "one.lib(a.obj)")])
        self.assertEqual(state.unresolved(), [])

    def test_an_older_request_in_a_later_library_arrives_after_the_whole_visit(self):
        find = libraries(one=[module("late", define("late"), use("deep")),
                              module("deep", define("deep"))],
                         two=[module("early", define("early"), define("start"))])
        state = self.run_search([module("caller", use("early"), use("late"))],
                                ["one.lib", "two.lib"], find)
        self.assertEqual(members(state.pulls), ["late", "deep", "early"])

    def test_libraries_are_revisited_until_a_round_loads_nothing(self):
        find = libraries(one=[module("back", define("back"))],
                         two=[module("fwd", define("fwd"), use("back"), define("start"))])
        state = self.run_search([module("caller", use("fwd"))], ["one.lib", "two.lib"], find)
        self.assertEqual([(p.library, archives.unit_of(p.member)) for p in state.pulls],
                         [("two.lib", "fwd"), ("one.lib", "back")])

    def test_the_entry_point_is_queued_after_the_objects_unless_named(self):
        find = libraries(crt=[module("startup", define("start")),
                              module("helper", define("helper"))])
        caller = [module("caller", use("helper"))]
        self.assertEqual(members(self.run_search(caller, ["crt.lib"], find).pulls),
                         ["helper", "startup"])
        self.assertEqual(members(self.run_search(caller, ["crt.lib"], find,
                                                 explicit_entry=True).pulls),
                         ["startup", "helper"])

    def test_an_include_directive_is_queued_before_the_objects_own_symbols(self):
        find = libraries(one=[module("forced", define("forced")),
                              module("used", define("used"), define("start"))])
        state = self.run_search([module("caller", use("used"), includes=["forced"])],
                                ["one.lib"], find)
        self.assertEqual(members(state.pulls), ["forced", "used"])

    def test_a_default_library_is_searched_from_where_it_was_first_named(self):
        find = libraries(named=[module("n", define("n"), define("start"))],
                         extra=[module("x", define("x"))],
                         late=[module("l", define("l"))])
        state = self.run_search(
            [module("caller", use("l"), use("x"), use("n"),
                    defaultlibs=["EXTRA", "named.lib", "late", "missing"])],
            ["named.lib"], find)
        self.assertEqual([lib.name for lib in state.libraries],
                         ["named.lib", "extra.lib", "late.lib"])
        self.assertEqual(members(state.pulls), ["n", "x", "l"])

    def test_an_alias_member_resolves_the_old_name_and_queues_the_new_one(self):
        find = libraries(crt=[module("chdir", define("__chdir")),
                              module("startup", define("start"))],
                         oldnames=[module("alias", use("__chdir"), ("A", "_chdir"))])
        state = self.run_search([module("caller", use("_chdir"))],
                                ["crt.lib", "oldnames.lib"], find)
        self.assertEqual([(p.library, p.symbol) for p in state.pulls], [
            ("crt.lib", "start"), ("oldnames.lib", "_chdir"), ("crt.lib", "__chdir")])
        self.assertEqual(state.unresolved(), [])

    def test_weak_symbols_are_searched_but_never_unresolved(self):
        find = libraries(one=[module("strong", define("??_Ething"), define("start"))])
        state = self.run_search([module("caller", ("W", "??_Ething"), ("W", "??_Eother"),
                                        ("N", "silent"), use("missing"))],
                                ["one.lib"], find)
        self.assertEqual(members(state.pulls), ["strong"])
        self.assertEqual(state.unresolved(), ["missing"])

    def test_a_common_or_a_command_line_definition_satisfies_a_request(self):
        find = libraries(one=[module("never", define("shared")),
                              module("startup", define("start"))])
        state = self.run_search([module("a", use("shared")), module("b", define("shared"))],
                                ["one.lib"], find)
        self.assertEqual(members(state.pulls), ["startup"])


class ImportTables(unittest.TestCase):
    def test_the_era_qsort_sorts_and_moves_equal_elements_as_the_crt_did(self):
        def by_key(a, b):
            return (a[0] > b[0]) - (a[0] < b[0])
        shuffled = [(k * 7 % 23, k) for k in range(23)]
        self.assertEqual(archives.era_qsort(list(shuffled), by_key), sorted(shuffled))
        tied = [(0, k) for k in range(8)]
        self.assertEqual([k for _, k in archives.era_qsort(tied, by_key)],
                         [1, 2, 3, 4, 5, 6, 7, 0])
        tied = [(0, k) for k in range(9)]
        self.assertEqual([k for _, k in archives.era_qsort(tied, by_key)],
                         [4, 1, 2, 3, 0, 5, 6, 7, 8])
        two = [("b", 0), ("a", 0), ("b", 1), ("a", 1), ("b", 2), ("a", 2),
               ("b", 3), ("a", 3), ("b", 4), ("a", 4)]
        self.assertEqual(archives.era_qsort(two, by_key),
                         [("a", 2), ("a", 0), ("a", 1), ("a", 3), ("a", 4),
                          ("b", 3), ("b", 0), ("b", 4), ("b", 2), ("b", 1)])
        self.assertEqual(archives.era_qsort([], by_key), [])

    def test_import_tables_follow_the_arrival_order_through_the_sort(self):
        def thunk(name, imports):
            return Module(name, (define(name),), imports=imports)
        find = {
            "b.lib": Archive("b.lib", {"b1": 0, "b2": 1, "bnull": 2, "start": 3}, [
                thunk("b1", "One"), thunk("b2", "#2"), thunk("bnull", ""),
                module("startup", define("start"))].__getitem__),
            "a.lib": Archive("a.lib", {"a1": 0}, [thunk("a1", "Solo")].__getitem__),
        }.get
        for lib in ("a.lib", "b.lib"):
            find(lib)._load = (lambda load, lib: lambda key: Module(
                f"{lib}({'A' if lib[0] == 'a' else 'B'}.dll)", load(key).symbols,
                imports=load(key).imports))(find(lib)._load, lib)
        state = archives.search(
            [module("game", use("b2"), use("a1"), use("bnull"), use("b1"))],
            ["b.lib", "a.lib"], find, entry="start")
        self.assertEqual([archives.unit_of(p.member) for p in state.pulls[:3]],
                         ["B", "B", "B"])
        self.assertEqual([m.imports for m in state.pulled], ["#2", "", "One", None, "Solo"])
        self.assertEqual(archives.import_tables(state),
                         [("A.dll", ["Solo"]), ("B.dll", ["One", "#2"])])
        self.assertEqual(archives.same_slots(
            archives.import_tables(state),
            [("b.DLL", ["One", "Two"]), ("a.dll", ["Solo"]), ("c.dll", ["x"])]), (2, 4))

    def test_a_renamed_reference_changes_only_what_the_object_asks_for(self):
        got = archives.renamed(
            module("u", define("__chdir"), use("__chdir"), use("_memmove"), use("kept")),
            {"__chdir": "_chdir", "_memmove": ""})
        self.assertEqual(got.symbols, (define("__chdir"), use("_chdir"), use("kept")))


class Lines(unittest.TestCase):
    PLAN = [Library("sys.lib", "toolchain"),
            Library("One.lib", "archive", ((0x100, 0x200),)),
            Library("Empty.lib", "archive", ((0x200, 0x300),))]
    ROWS = [Row(0, "game", 0x10, "cmdline"), Row(1, "main", 0x20, "cmdline"),
            Row(2, "second", 0x180, "lib"), Row(3, "first", 0x100, "lib"),
            Row(4, "stray", 0x900, "lib"), Row(5, "gone", 0x30, "cmdline")]

    def objs(self, *stems):
        return [Path(f"{s}.obj") for s in stems]

    def test_command_line_order_archives_and_notes(self):
        line = archives.link_line(
            self.objs("first", "game", "main", "new", "second", "stray"),
            plan=self.PLAN, rows=self.ROWS)
        self.assertEqual(line.cmdline, self.objs("game", "main", "stray", "new"))
        self.assertEqual([(lib.name, got) for lib, got in line.libraries],
                         [("sys.lib", []), ("One.lib", self.objs("first", "second"))])
        self.assertEqual(len(line.notes), 3)
        self.assertIn("stray", line.notes[0])
        self.assertIn("new", line.notes[1])
        self.assertIn("gone", line.notes[2])

    def test_a_flat_line_keeps_library_units_after_the_game_in_arrival_order(self):
        line = archives.link_line(self.objs("first", "game", "main", "second", "stray"),
                                  plan=self.PLAN, rows=self.ROWS, flat=True)
        self.assertEqual(line.cmdline,
                         self.objs("game", "main", "second", "first", "stray"))
        self.assertEqual([lib.name for lib, _ in line.libraries], ["sys.lib"])

    def test_predict_reads_objects_built_archives_and_library_directories(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "game.obj").write_bytes(coff([("_one", "U"), ("_sys", "U")]))
            (root / "first.obj").write_bytes(coff([("_one", "D"), ("_two", "U")]))
            (root / "second.obj").write_bytes(coff([("_two", "D")]))
            libdir = root / "lib"
            libdir.mkdir()
            (libdir / "SYS.LIB").write_bytes(archive(
                [("sys.obj", coff([("_sys", "D"), (archives.ENTRY_SYMBOL, "D")]))],
                {"_sys": 0, archives.ENTRY_SYMBOL: 0}))
            line = archives.LinkLine(
                [root / "game.obj"],
                [(self.PLAN[0], []),
                 (self.PLAN[1], [root / "first.obj", root / "second.obj"])], [])
            modelled = archives.predict(line, dirs=[libdir])
            built = root / "One.lib"
            built.write_bytes(archive(
                [("first.obj", (root / "first.obj").read_bytes()),
                 ("second.obj", (root / "second.obj").read_bytes())],
                {"_one": 0, "_two": 1}))
            read = archives.predict(line, built={"One.lib": built}, dirs=[libdir])
            for state in (modelled, read):
                self.assertEqual([(p.library, archives.unit_of(p.member)) for p in state.pulls],
                                 [("sys.lib", "sys"), ("One.lib", "first"),
                                  ("One.lib", "second")])
            (root / "game.obj").write_bytes(b"short")
            with self.assertRaisesRegex(ToolError, "game.obj"):
                archives.predict(line, dirs=[libdir])

    def test_compare_names_the_units_that_leave_retails_order(self):
        rows = [Row(0, "game", 0, "cmdline"), Row(1, "a", 0, "lib"),
                Row(2, "b", 0, "lib"), Row(3, "c", 0, "lib"), Row(4, "d", 0, "lib")]

        def state(order):
            return type("State", (), {"pulls": [
                Pull("sys.lib", "sys.lib(x.obj)", "_x", "game")] + [
                Pull("One.lib", f"One.lib({u}.obj)", f"_{u}", "game") for u in order]})()
        lines, wrong = archives.compare(state("abc"), rows, {"One.lib"})
        self.assertEqual(wrong, ["d (not pulled)"])
        self.assertEqual(lines[2].split("\t"),
                         ["1", "One.lib", "One.lib(a.obj)", "_a", "game", "1", ""])
        self.assertEqual(lines[-1].split("\t")[-1], "not pulled")
        _, wrong = archives.compare(state("acbd"), rows, {"One.lib"})
        self.assertEqual(wrong, ["c (retail pulls it after b)",
                                 "b (retail pulls it after a)",
                                 "d (retail pulls it after c)"])
        _, wrong = archives.compare(state("abcde"), rows, {"One.lib"})
        self.assertEqual(wrong, [])


def image(imports):
    """A minimal PE image importing `imports` = [(dll, [function, ...])]."""
    rva, raw = 0x1000, 0x200
    blob = bytearray()
    directory = bytearray((len(imports) + 1) * 20)
    blob += directory
    slots = {}
    for index, (dll, functions) in enumerate(imports):
        names = []
        for function in functions:
            names.append(rva + len(blob))
            blob += b"\0\0" + function.encode() + b"\0"
            blob += b"\0" * (len(blob) & 1)
        dll_at = rva + len(blob)
        blob += dll.encode() + b"\0"
        blob += b"\0" * (-len(blob) % 4)
        lookup = rva + len(blob)
        blob += b"".join(struct.pack("<I", n) for n in names) + b"\0" * 4
        thunks = rva + len(blob)
        for k, function in enumerate(functions):
            slots[dll, function] = thunks + 4 * k
        blob += b"".join(struct.pack("<I", n) for n in names) + b"\0" * 4
        struct.pack_into("<5I", blob, index * 20, lookup, 0, 0, dll_at, thunks)
    blob += b"\0" * (-len(blob) % 0x200)
    optional = bytearray(224)
    struct.pack_into("<II", optional, 32, 0x1000, 0x200)
    struct.pack_into("<II", optional, 56, 0x2000, 0x200)
    struct.pack_into("<II", optional, 104, rva, (len(imports) + 1) * 20)
    header = (b"MZ".ljust(0x3C, b"\0") + struct.pack("<I", 0x40) + b"PE\0\0"
              + struct.pack("<HHIIIHH", 0x14C, 1, 0, 0, 0, 224, 0x102) + bytes(optional)
              + struct.pack("<8sIIIIIIHHI", b".rdata", len(blob), rva, len(blob), raw,
                            0, 0, 0, 0, 0x40000040))
    return header.ljust(raw, b"\0") + bytes(blob), slots


class Binding(unittest.TestCase):
    def test_a_bound_slot_gets_a_last_descriptor_of_its_own(self):
        pe, slots = image([("KERNEL32.dll", ["ExitProcess"]),
                           ("MSVCRT.dll", ["malloc", "qsort", "free"])])
        slot = link.import_slot(pe, "msvcrt.dll", "qsort")
        self.assertEqual(slot, slots["MSVCRT.dll", "qsort"])
        bound = link.bind_import(pe, slot, "qsort50.dll", "qsort")
        self.assertEqual(bound[:0x3C], pe[:0x3C])
        opt, first, count = link._pe(bound)
        self.assertEqual(count, 2)
        name, vsize, va, rsize, rptr = struct.unpack_from("<8sIIII", bound, first + 40)
        self.assertEqual((name.rstrip(b"\0"), va, rptr), (b".bind", 0x2000, len(pe)))
        self.assertEqual(len(bound), len(pe) + rsize)
        self.assertEqual(struct.unpack_from("<I", bound, opt + 56)[0], 0x3000)
        at, size = struct.unpack_from("<II", bound, opt + 104)
        self.assertEqual((at, size), (0x2000, 4 * 20))
        table = bound[rptr:rptr + size]
        self.assertEqual(table[:40], pe[0x200:0x200 + 40])
        lookup, _, _, dll, thunks = struct.unpack_from("<5I", table, 40)
        self.assertEqual(thunks, slot)
        self.assertEqual(table[60:], b"\0" * 20)

        def text(rva):
            start = link._file_offset(bound, rva)
            return bound[start:bound.index(b"\0", start)]
        self.assertEqual(text(dll), b"qsort50.dll")
        entry, end = struct.unpack_from("<II", bound, link._file_offset(bound, lookup))
        self.assertEqual((text(entry + 2), end), (b"qsort", 0))
        for dll_name in ("KERNEL32.dll", "MSVCRT.dll", "qsort50.dll"):
            self.assertEqual(link.import_slot(bound, dll_name,
                                              "ExitProcess" if dll_name[0] == "K" else "qsort"),
                             slots["KERNEL32.dll", "ExitProcess"] if dll_name[0] == "K"
                             else slot)

    def test_image_imports_lists_each_dll_in_table_order(self):
        pe, _slots = image([("KERNEL32.dll", ["ExitProcess"]),
                            ("MSVCRT.dll", ["malloc", "qsort", "free"])])
        self.assertEqual(link.image_imports(pe), [
            ("KERNEL32.dll", ["ExitProcess"]), ("MSVCRT.dll", ["malloc", "qsort", "free"])])

    def test_missing_imports_and_full_headers_are_refused(self):
        pe, slots = image([("MSVCRT.dll", ["qsort"])])
        for dll, function in (("other.dll", "qsort"), ("msvcrt.dll", "bsearch")):
            with self.subTest(dll=dll, function=function), self.assertRaises(ValueError):
                link.import_slot(pe, dll, function)
        with self.assertRaises(ValueError):
            link.import_slot(b"MZ".ljust(0x40, b"\0") + b"XX\0\0", "msvcrt.dll", "qsort")
        opt, _first, _count = link._pe(pe)
        cramped = bytearray(pe)
        struct.pack_into("<I", cramped, opt + 60, 0x180)
        with self.assertRaisesRegex(ValueError, "section header"):
            link.bind_import(bytes(cramped), slots["MSVCRT.dll", "qsort"], "q.dll", "qsort")
        with self.assertRaisesRegex(ValueError, "alignment"):
            link.bind_import(pe + b"\0", slots["MSVCRT.dll", "qsort"], "q.dll", "qsort")


class EraLinker(unittest.TestCase):
    def test_it_is_built_once_and_refused_without_its_dll(self):
        pe, slots = image([("MSVCRT.dll", ["malloc", "qsort"])])
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            stock = root / "stock" / "link.exe"
            stock.parent.mkdir()
            stock.write_bytes(pe)
            work = root / "work"

            def build(args, *, cwd, expect, **kwargs):
                expect[0].write_bytes(b"dll")
                return ""
            with patch.object(link, "era_tool", return_value=stock), \
                    patch.object(link, "winepath", side_effect=str):
                with patch("gruntz.tool.link.link", return_value=""), \
                        self.assertRaisesRegex(ToolError, "not built"):
                    link.era_qsort_linker(work)
                self.assertFalse(work.exists())
                with patch("gruntz.tool.link.link", side_effect=build) as built:
                    linker = link.era_qsort_linker(work)
                    self.assertEqual(link.era_qsort_linker(work), linker)
                self.assertEqual(built.call_count, 1)
            self.assertEqual((work / link.QSORT_DLL).read_bytes(), b"dll")
            self.assertEqual(link.import_slot(linker.read_bytes(), link.QSORT_DLL, "qsort"),
                             slots["MSVCRT.dll", "qsort"])


class Prelude(unittest.TestCase):
    MANIFEST = {"pch": {"game": {"header": "G/StdAfx.h", "source": "src/G/StdAfx.cpp",
                                 "object_after": "middle"},
                        "engine": {"header": "E/StdAfx.h", "source": "src/E/StdAfx.cpp"}}}

    def test_the_headers_own_object_stands_behind_its_neighbour(self):
        line = archives.LinkLine([Path("first.obj"), Path("middle.obj"),
                                  Path("last.obj")], [], [])
        with patch("gruntz.manifest.load", return_value=self.MANIFEST):
            objects = link.prelude_objects({p.stem for p in line.cmdline}, build=False)
            self.assertEqual(link.prelude_objects({"other"}, build=False), [])
        self.assertEqual([(p.name, after) for p, after in objects],
                         [("game.StdAfx.obj", "middle")])
        link.place_preludes(line, objects)
        self.assertEqual([p.name for p in line.cmdline],
                         ["first.obj", "middle.obj", "game.StdAfx.obj", "last.obj"])


class Clock(unittest.TestCase):
    def test_the_link_second_is_the_images_stamp(self):
        pe, _slots = image([("MSVCRT.dll", ["qsort"])])
        stamped = bytearray(pe)
        struct.pack_into("<I", stamped, struct.unpack_from("<I", pe, 0x3C)[0] + 8,
                         0x36687DCF)
        self.assertEqual(link.link_second(bytes(stamped)), 0x36687DCF)
        with self.assertRaises(ValueError):
            link.link_second(b"MZ" + bytes(100))

    def test_the_wall_clock_alone_stands_still_in_utc(self):
        with tempfile.TemporaryDirectory() as tmp:
            library = Path(tmp) / "libfaketime.so.1"
            with patch.dict("os.environ", {"GRUNTZ_FAKETIME_LIB": str(library)}):
                with self.assertRaisesRegex(ToolError, "nix develop"):
                    link.frozen_clock(0)
                library.write_bytes(b"")
                env = link.frozen_clock(0x36687DCF)
        self.assertEqual(env["FAKETIME"], "1998-12-05 00:26:55")
        self.assertEqual((env["LD_PRELOAD"], env["TZ"]), (str(library), "UTC"))
        self.assertEqual(env["FAKETIME_DONT_FAKE_MONOTONIC"], "1")
        self.assertEqual(env["NO_FAKE_STAT"], "1")

    def test_the_clock_reaches_the_linkers_process_only(self):
        from gruntz.tool import link as link_tool
        with patch.object(link_tool, "ensure_link_deps"), \
                patch.object(link_tool, "run", return_value=("", 0)) as run, \
                patch.dict("os.environ", clear=False) as environ:
            link_tool.link(["/X"], exe=Path("/l.exe"), env={"FAKETIME": "1998-12-05 00:26:55"})
            self.assertEqual(run.call_args.args[0], [
                "env", "FAKETIME=1998-12-05 00:26:55", "wine", "/l.exe", "/X"])
            self.assertNotIn("FAKETIME", environ)
            link_tool.link(["/X"], exe=Path("/l.exe"))
            self.assertEqual(run.call_args.args[0], ["wine", "/l.exe", "/X"])


class Candidate(unittest.TestCase):
    PLAN = ("first.lib\ttoolchain\t\tposition\n"
            "Engine.lib\tarchive\t0x100-0x200\torder\n"
            "last.lib\ttoolchain\t\tposition\n")

    def dry_run(self, root, **kwargs):
        plan = root / "plan.tsv"
        plan.write_text(self.PLAN)
        rows = [Row(0, "game", 0x10, "cmdline"), Row(1, "engine", 0x100, "lib")]
        for stem, symbols in (("game", [("_engine", "U")]), ("engine", [("_engine", "D")])):
            (root / f"{stem}.obj").write_bytes(coff(symbols))
        objs = [root / "engine.obj", root / "game.obj"]
        with patch.object(link, "winepath", side_effect=str), \
                patch.object(link, "collect_objs", return_value=objs), \
                patch.object(link, "era_tool") as era, \
                patch.object(link, "era_qsort_linker") as era_linker, \
                patch.object(archives, "read_order", return_value=rows), \
                patch.object(archives, "library_dirs", return_value=[]), \
                patch("gruntz.graph.implib.on_disk", return_value=[]), \
                redirect_stdout(io.StringIO()) as said:
            info = link.candidate(root / "test.exe", root, plan=plan, dry_run=True,
                                  **kwargs)
        era.assert_not_called()
        era_linker.assert_not_called()
        return info["rsp"].read_text().splitlines(), said.getvalue()

    def test_dry_run_writes_the_plans_line_and_keeps_an_old_archive(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            old = root / "test.archives" / "Engine.lib"
            old.parent.mkdir()
            old.write_bytes(b"old")
            lines, said = self.dry_run(root)
            self.assertEqual(old.read_bytes(), b"old")
            self.assertNotIn("/ENTRY", " ".join(lines).upper())
            at = [lines.index(x) for x in ("first.lib", f'"{old}"', "last.lib",
                                           f'"{root / "game.obj"}"')]
            self.assertEqual(at, sorted(at))
            self.assertNotIn(f'"{root / "engine.obj"}"', lines)
            self.assertEqual((old.parent / "Engine.rsp").read_text().splitlines()[1:],
                             [f'"{root / "engine.obj"}"'])
            self.assertIn("pulled in retail's order", said)
            self.assertIn("Engine.lib(engine.obj)\t_engine\tgame\t1\t",
                          (root / "test.pulls.tsv").read_text())

    def test_a_flat_or_explicit_line_has_no_archive(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            lines, said = self.dry_run(root, flat=True)
            self.assertEqual(lines[-2:], [f'"{root / "game.obj"}"',
                                          f'"{root / "engine.obj"}"'])
            self.assertFalse(any("Engine.lib" in line for line in lines))
            self.assertIn("no archives on this line", said)
            lines, _ = self.dry_run(root, explicit=["engine.obj", "game.obj"])
            self.assertEqual(lines[-2:], [f'"{root / "engine.obj"}"',
                                          f'"{root / "game.obj"}"'])

    def test_direct_link_includes_the_built_resource_unless_overridden(self):
        import sys
        from gruntz import graph
        from gruntz.graph import verbs
        with patch.object(verbs, "configure_if_needed"), patch.object(verbs, "ninja", return_value=0), \
                patch.object(verbs, "manifest_targets", return_value={graph.RESOURCE_RES}), \
                patch.object(link, "main", return_value=0), patch.object(sys, "argv", []):
            verbs.link_main(["--flat", "--", "/verbose:lib"])
            self.assertEqual(sys.argv[1:], ["--res", graph.RESOURCE_RES,
                                            "--flat", "--", "/verbose:lib"])
            for args in (["--res", "test.res"], ["--res=test.res"]):
                verbs.link_main(args)
                self.assertEqual(sys.argv[1:], args)


if __name__ == "__main__":
    unittest.main()
