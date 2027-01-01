"""Which function of a trial is which of retail's: the label first, the name second."""

import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from gruntz.compare.canonicalize import CoffObject
from gruntz.compare.test_function_sizes import obj
from gruntz.graph import trial, trial_names

WAS, NOW = "?Set@CFoo@@QAEXH@Z", "?Set@CFoo@@QAEXJ@Z"
OTHER = "?Get@CFoo@@QAEHXZ"


def names_of(data: bytes) -> list[str]:
    return [symbol.name for symbol in CoffObject(data).symbols.values()]


class Pairs(unittest.TestCase):
    KNOWN = {0x10: (WAS,), 0x20: (OTHER, "?Alias@CFoo@@QAEHXZ")}

    def test_a_label_whose_name_changed_is_a_pair(self):
        self.assertEqual(trial_names.pairs({0x10: {NOW}, 0x20: {OTHER}}, self.KNOWN), {NOW: WAS})

    def test_an_alias_is_no_change(self):
        self.assertEqual(trial_names.pairs({0x20: {"?Alias@CFoo@@QAEHXZ"}}, self.KNOWN), {})

    def test_two_new_names_or_an_unknown_address_say_nothing(self):
        self.assertEqual(trial_names.pairs({0x10: {NOW, "?X@@YAXXZ"}, 0x30: {"?Y@@YAXXZ"}},
                                           self.KNOWN), {})

    def test_labels_that_changed_places_pair_by_the_label(self):
        found = trial_names.pairs({0x10: {OTHER}, 0x20: {WAS}}, self.KNOWN)
        self.assertEqual(found, {OTHER: WAS, WAS: OTHER})
        named = trial_names.translator(found)
        self.assertEqual([named(WAS), named(OTHER)], [OTHER, WAS])


class Renamed(unittest.TestCase):
    def object(self, *names):
        return obj(b"\xc3", relocs=(), extra=tuple((name, 0, 1, 0x20, 2, b"") for name in names))

    def test_the_object_takes_the_names_of_the_build(self):
        data = self.object(NOW, OTHER, f"?s_count@?1?{NOW}@4HA", f"__ehhandler${NOW}")
        found = names_of(trial_names.renamed(data, {NOW: WAS}))
        self.assertEqual(found[-4:], [WAS, OTHER, f"?s_count@?1?{WAS}@4HA",
                                      f"__ehhandler${WAS}"])

    def test_who_still_has_the_name_of_the_build_loses_it(self):
        found = names_of(trial_names.renamed(self.object(NOW, WAS), {NOW: WAS}))
        self.assertEqual(found[-2:], [WAS, WAS + trial_names.TAKEN])

    def test_without_a_pair_the_object_is_the_same(self):
        data = self.object(NOW)
        self.assertIs(trial_names.renamed(data, {}), data)


class Labels(unittest.TestCase):
    def test_a_source_without_labels_is_not_read(self):
        with tempfile.TemporaryDirectory() as directory, \
                mock.patch("gruntz.tool.clang.emit_ir") as clang:
            source = Path(directory) / "a.c"
            source.write_text("// RVA(0x10, 1)\nint f(void) { return 0; }\n")
            self.assertEqual(trial_names.labels(source, "vendor/a.c"), {})
        clang.assert_not_called()

    def test_labels_come_from_clang_and_from_the_compgen_macro(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "a.cpp"
            source.write_text("RVA(0x10, 1) void f();\nRVA_COMPGEN(0x20, 0x8, ??_GCFoo@@UAEPAXI@Z)\n")
            flags = mock.Mock(get=lambda _path: ["/DX"])
            with mock.patch("gruntz.tool.clang.compdb", return_value=flags), \
                    mock.patch("gruntz.tool.clang.emit_ir", return_value="ir") as clang, \
                    mock.patch("gruntz.retail_labels.source.ir_claims",
                               return_value=([(0x10, NOW, 1)], [(0x30, "?g_x@@3HA")])):
                found = trial_names.labels(source, "src/a.cpp", first=[Path("/t")],
                                           last=[Path("/s")])
            self.assertEqual(clang.call_args[0][1], ["/I/t", "/DX", "/I/s"])
            self.assertEqual(found, {0x10: {NOW}, 0x20: {"??_GCFoo@@UAEPAXI@Z"},
                                     0x30: {"?g_x@@3HA"}})
            with mock.patch("gruntz.tool.clang.compdb", return_value=flags), \
                    mock.patch("gruntz.tool.clang.emit_ir", return_value=None), \
                    self.assertRaises(trial_names.Unreadable):
                trial_names.labels(source, "src/a.cpp")


class Foreign(unittest.TestCase):
    def found(self, files, named):
        model = SimpleNamespace(functions=[SimpleNamespace(unit="owner", name=WAS, rva=0x10),
                                           SimpleNamespace(unit="u", name=OTHER, rva=0x20)])
        units = {"owner": {"source": "src/Owner.cpp"}, "u": {"source": "src/U.cpp"}}
        scanner = mock.Mock()
        scanner.return_value.headers.return_value = ["include/Foo.h"]
        with tempfile.TemporaryDirectory() as directory, \
                mock.patch.object(trial_names, "_model", lambda: model), \
                mock.patch("gruntz.manifest.by_unit", lambda: units), \
                mock.patch("gruntz.graph.scan.Scanner", scanner), \
                mock.patch.object(trial_names, "labels", **named) as read:
            header = Path(directory) / "h"
            header.write_text("")
            out = trial_names.foreign("u", {NOW, "?New@CFoo@@QAEXXZ"},
                                      {place: header for place in files},
                                      {0x10: (WAS,)}, Path(directory) / "work")
        return out, read

    def test_a_callee_of_another_unit_is_paired_by_the_label_there(self):
        out, read = self.found(["include/Foo.h"], {"return_value": {0x10: {NOW}}})
        self.assertEqual(out, {NOW: WAS})
        self.assertEqual(read.call_args[0][1], "src/Owner.cpp")

    def test_a_unit_that_no_file_of_the_trial_reaches_is_not_read(self):
        out, read = self.found(["include/Bar.h"], {"return_value": {0x10: {NOW}}})
        self.assertEqual(out, {})
        read.assert_not_called()

    def test_a_source_that_does_not_fit_the_header_leaves_the_names(self):
        import contextlib
        import io
        with contextlib.redirect_stderr(io.StringIO()) as said:
            out, _read = self.found(["include/Foo.h"],
                                    {"side_effect": trial_names.Unreadable("x")})
        self.assertEqual(out, {})
        self.assertIn("src/Owner.cpp", said.getvalue())


class Notes(unittest.TestCase):
    def made(self, **names):
        return trial.Built("u", Path("w"), "A.cpp", Path("A.cpp"), [], Path("o"), names=names)

    def test_the_output_says_who_was_paired_by_the_label(self):
        made = self.made()._replace(names={NOW: WAS, "?N@@YAXXZ": OTHER})
        self.assertEqual(len(made.relabelled()), 2)
        self.assertEqual(made.relabelled(WAS),
                         [f"paired by its RVA label: {WAS} is {NOW} in the trial"])

    def test_a_trial_without_an_answer_makes_the_exit_1(self):
        import contextlib
        import io

        @contextlib.contextmanager
        def tried(_unit, one):
            yield self.made()._replace(given=one.given)

        def use(made):
            if "trial.py" not in made.given:
                raise ValueError("does not define it")
            print("the answer")
        out, err = io.StringIO(), io.StringIO()
        files = [trial.variant(__file__), trial.variant(trial.__file__)]
        with mock.patch.object(trial, "tried", tried), contextlib.redirect_stdout(out), \
                contextlib.redirect_stderr(err):
            self.assertEqual(trial.show("u", files, "diff", use), 1)
        self.assertIn(f"== {trial.__file__}\nthe answer", out.getvalue())
        self.assertIn("does not define it", err.getvalue())


if __name__ == "__main__":
    unittest.main()
