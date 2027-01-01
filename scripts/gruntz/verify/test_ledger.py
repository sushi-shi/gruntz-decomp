"""The review-list contract: preserve, reopen, add, drop, gate."""

import tempfile
import unittest
from pathlib import Path

from gruntz.verify import census, ledger


def spec(path=Path("/nonexistent/list.tsv"), **changes):
    fields = dict(
        name="probe", path=path, key="key",
        mechanical=("key", "owner", "check", "built", "uses"),
        fingerprinted=("owner", "check", "built"),
        verdicts=("ok", "rename:", "keep"),
        banner=("# probe list",), carried=("built",), hidden_label="definition",
        unit_column="owner", file_columns=("owner",),
        coarse={"owner": lambda value: Path(value).name})
    fields.update(changes)
    return ledger.Spec(**fields)


def current(key="g", owner="src/A/One.cpp", check="ok", built="agrees", uses=3,
            text="int g;", machine=ledger.PENDING):
    return {"key": key, "owner": owner, "check": check, "built": built,
            "uses": uses, ledger.HIDDEN: text, ledger.MACHINE: machine}


class MergeTests(unittest.TestCase):
    def reviewed(self, verdict="ok", note="checked", **changes):
        rows = ledger.merge(spec(), [], [current(**changes)]).rows
        rows[0][ledger.VERDICT], rows[0][ledger.NOTE] = verdict, note
        return rows

    def test_new_item_is_added_with_the_machine_verdict(self):
        merged = ledger.merge(spec(), [], [current(), current(
            key="h", machine="auto:trivial")])
        self.assertEqual(merged.added, ["g", "h"])
        self.assertEqual([row[ledger.VERDICT] for row in merged.rows],
                         ["pending", "auto:trivial"])
        self.assertTrue(all(len(row[ledger.FINGERPRINT]) == 12 for row in merged.rows))

    def test_unchanged_item_keeps_verdict_and_note_and_refreshes_volatile_columns(self):
        merged = ledger.merge(spec(), self.reviewed(), [current(uses=9)])
        self.assertTrue(merged.in_step)
        row = merged.rows[0]
        self.assertEqual((row[ledger.VERDICT], row[ledger.NOTE], row["uses"]),
                         ("ok", "checked", "9"))

    def test_changed_check_reopens_and_keeps_the_old_verdict_in_the_note(self):
        merged = ledger.merge(spec(), self.reviewed(), [current(check="out of order")])
        self.assertEqual(merged.reopened, [("g", "ok", "check")])
        row = merged.rows[0]
        self.assertEqual(row[ledger.VERDICT], "pending")
        self.assertEqual(row[ledger.NOTE],
                         "reopened (was ok; changed: check) checked")

    def test_changed_definition_text_reopens(self):
        merged = ledger.merge(spec(), self.reviewed(), [current(text="long g;")])
        self.assertEqual(merged.reopened, [("g", "ok", "definition")])

    def test_directory_move_does_not_reopen_but_a_new_file_does(self):
        moved = ledger.merge(spec(), self.reviewed(), [current(owner="src/B/One.cpp")])
        self.assertTrue(moved.in_step)
        self.assertEqual(moved.rows[0]["owner"], "src/B/One.cpp")
        other = ledger.merge(spec(), self.reviewed(), [current(owner="src/A/Two.cpp")])
        self.assertEqual(other.reopened, [("g", "ok", "owner")])

    def test_reopened_row_takes_the_machine_verdict_when_there_is_one(self):
        merged = ledger.merge(spec(), self.reviewed(),
                              [current(check="x", machine="auto:trivial")])
        self.assertEqual(merged.rows[0][ledger.VERDICT], "auto:trivial")
        self.assertIn("was ok", merged.rows[0][ledger.NOTE])

    def test_machine_verdict_follows_the_tool_without_reopening(self):
        before = ledger.merge(spec(), [], [current(machine="auto:trivial")]).rows
        merged = ledger.merge(spec(), before, [current()])
        self.assertEqual(merged.reclassified, [("g", "auto:trivial", "pending")])
        self.assertEqual(merged.reopened, [])
        self.assertEqual(merged.rows[0][ledger.VERDICT], "pending")

    def test_reviewer_verdict_outranks_a_machine_verdict(self):
        merged = ledger.merge(spec(), self.reviewed("keep"),
                              [current(machine="auto:trivial")])
        self.assertEqual(merged.rows[0][ledger.VERDICT], "keep")

    def test_vanished_item_is_reported_and_dropped(self):
        merged = ledger.merge(spec(), self.reviewed(), [])
        self.assertEqual([row["key"] for row in merged.vanished], ["g"])
        self.assertEqual(merged.rows, [])

    def test_unmeasured_build_column_carries_the_committed_value(self):
        merged = ledger.merge(spec(), self.reviewed(),
                              [current(built=ledger.UNMEASURED)])
        self.assertTrue(merged.in_step)
        self.assertEqual(merged.rows[0]["built"], "agrees")
        fresh = ledger.merge(spec(), [], [current(built=ledger.UNMEASURED)])
        self.assertEqual(fresh.rows[0]["built"], ledger.UNMEASURED)

    def test_duplicate_key_is_an_error(self):
        with self.assertRaises(ValueError):
            ledger.merge(spec(), [], [current(), current()])

    def test_cells_are_single_line(self):
        merged = ledger.merge(spec(), [], [current(check="a\tb\nc")])
        self.assertEqual(merged.rows[0]["check"], "a b c")


class CheckTests(unittest.TestCase):
    def committed(self, **changes):
        return ledger.merge(spec(), [], [current(**changes)]).rows

    def test_list_in_step_has_no_findings(self):
        self.assertEqual(ledger.check(spec(), self.committed(), [current()]), [])

    def test_missing_and_vanished_rows_are_findings(self):
        findings = ledger.check(spec(), self.committed(), [current(key="h")])
        self.assertEqual(len(findings), 2)
        self.assertIn("h: no row in the list", findings)
        self.assertTrue(any(f.startswith("g: row names nothing") for f in findings))

    def test_changed_fingerprint_under_a_verdict_is_a_finding(self):
        rows = self.committed()
        rows[0][ledger.VERDICT] = "ok"
        findings = ledger.check(spec(), rows, [current(check="moved")])
        self.assertEqual(len(findings), 1)
        self.assertIn("was not reopened", findings[0])

    def test_stale_mechanical_columns_of_a_pending_row_are_a_finding(self):
        findings = ledger.check(spec(), self.committed(), [current(check="moved")])
        self.assertEqual(findings, ["g: mechanical columns are stale"])

    def test_invalid_verdict_is_a_finding(self):
        rows = self.committed()
        rows[0][ledger.VERDICT] = "fine"
        self.assertTrue(any("invalid verdict" in f
                            for f in ledger.check(spec(), rows, [current()])))

    def test_verdict_vocabulary(self):
        s = spec()
        for good in ("pending", "auto:loop", "ok", "keep", "rename:CFoo"):
            self.assertTrue(ledger.valid_verdict(s, good), good)
        for bad in ("", "auto:", "rename", "rename:", "okay", "OK"):
            self.assertFalse(ledger.valid_verdict(s, bad), bad)


class FileTests(unittest.TestCase):
    def test_round_trip_and_todo_selection(self):
        with tempfile.TemporaryDirectory() as temp:
            s = spec(Path(temp) / "list.tsv")
            rows = ledger.merge(s, [], [
                current(), current(key="h", owner="include/A/One.h"),
                current(key="i", owner="src/A/Two.cpp", machine="auto:x")]).rows
            self.assertTrue(ledger.save(s, rows))
            self.assertFalse(ledger.save(s, rows))
            loaded = ledger.load(s)
            self.assertEqual(loaded, rows)
            self.assertEqual(ledger.check(s, loaded, [
                current(), current(key="h", owner="include/A/One.h"),
                current(key="i", owner="src/A/Two.cpp", machine="auto:x")]), [])
            pending = ledger.select(s, loaded)
            self.assertEqual([row["key"] for row in pending], ["g", "h"])
            self.assertEqual([row["key"] for row in ledger.select(
                s, loaded, files=("One.h",))], ["h"])
            self.assertEqual([row["key"] for row in ledger.select(
                s, loaded, unit="src/A/One.cpp")], ["g"])
            self.assertEqual(ledger.select(s, loaded, files=("Two.cpp",)), [])

    def test_a_row_belongs_to_one_file_lane(self):
        s = spec(file_columns=("owner", "check"))
        rows = ledger.merge(s, [], [
            current(key="defined", owner="src/A/One.cpp", check="include/A/One.h"),
            current(key="declared", owner="", check="include/A/One.h")]).rows
        self.assertEqual([row["key"] for row in ledger.select(
            s, rows, files=("One.h",))], ["declared"])
        self.assertEqual([row["key"] for row in ledger.select(
            s, rows, files=("One.cpp",))], ["defined"])

    def test_several_files_are_one_question(self):
        import argparse
        parser = argparse.ArgumentParser()
        ledger.add_arguments(parser, "things")
        args = parser.parse_args(["--todo", "--file", "One.h", "Two.cpp", "--file", "x/Four.h"])
        self.assertEqual(args.file, ["One.h", "Two.cpp", "x/Four.h"])
        rows = ledger.merge(spec(), [], [
            current(key=name, owner=f"src/A/{name}") for name in
            ("One.h", "Two.cpp", "Three.h")]).rows
        self.assertEqual([row["key"] for row in ledger.select(
            spec(), rows, files=tuple(args.file))], ["One.h", "Two.cpp"])

    def test_unit_lane_is_the_source_and_its_same_stem_headers(self):
        self.assertEqual(
            ledger.unit_files("src/G/Grunt.cpp", [
                "include/G/Grunt.h", "include/G/GruntInline.h", "src/G/Grunt.cpp",
                "include/G/grunt.inl", "include/G/Grunt.h"]),
            ("src/G/Grunt.cpp", "include/G/Grunt.h", "include/G/grunt.inl"))

    def test_wrong_schema_is_refused(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "list.tsv"
            path.write_text("key\tverdict\n")
            with self.assertRaises(ValueError):
                ledger.load(spec(path))

    def test_a_list_older_than_a_column_is_read_and_filled(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "list.tsv"
            old = spec(path)
            rows = ledger.merge(old, [], [current()]).rows
            rows[0][ledger.VERDICT] = "ok"
            ledger.save(old, rows)
            new = spec(path, mechanical=(*old.mechanical, "test"))
            loaded = ledger.load(new)
            self.assertEqual(loaded[0]["test"], "")
            merged = ledger.merge(new, loaded, [{**current(), "test": "fits"}])
            self.assertTrue(merged.in_step)
            self.assertEqual((merged.rows[0]["test"], merged.rows[0][ledger.VERDICT]),
                             ("fits", "ok"))
            # a column a verdict rests on is not optional
            strict = spec(path, mechanical=(*old.mechanical, "test"),
                          fingerprinted=(*old.fingerprinted, "test"))
            with self.assertRaises(ValueError):
                ledger.load(strict)

    def test_missing_list_is_empty(self):
        self.assertEqual(ledger.load(spec()), [])


class DatabaseTests(unittest.TestCase):
    def entry(self, root, source):
        return {"directory": str(root), "file": source,
                "arguments": ["clang-cl", "/c", source, "/I", f"{root}/include"]}

    def write(self, path, entries):
        import json
        path.write_text(json.dumps(entries))
        return path

    def test_own_database_is_used_as_written(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "src").mkdir()
            (root / "src/A.cpp").write_text("")
            cdb = self.write(root / "cdb.json", [self.entry(root, "src/A.cpp"),
                                                 self.entry(root, "vendor/z.c")])
            entries, notes, fatal = census.project_entries(
                cdb, repo=root, sources=["src/A.cpp"])
            self.assertEqual((len(entries), notes, fatal), (1, [], ""))

    def test_own_database_missing_a_unit_is_fatal(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "src").mkdir()
            for name in ("A.cpp", "B.cpp"):
                (root / "src" / name).write_text("")
            cdb = self.write(root / "cdb.json", [self.entry(root, "src/A.cpp")])
            _entries, _notes, fatal = census.project_entries(
                cdb, repo=root, sources=["src/A.cpp", "src/B.cpp"])
            self.assertIn("src/B.cpp: no compile database entry", fatal)

    def test_foreign_database_lends_its_flags_and_reports_each_difference(self):
        with tempfile.TemporaryDirectory() as temp:
            other, root = Path(temp) / "main", Path(temp) / "worktree"
            (root / "src").mkdir(parents=True)
            for name in ("A.cpp", "Old.cpp"):
                (root / "src" / name).write_text("")
            cdb = self.write(Path(temp) / "cdb.json", [
                self.entry(other, "src/A.cpp"), self.entry(other, "src/New.cpp")])
            entries, notes, fatal = census.project_entries(
                cdb, repo=root, sources=["src/A.cpp", "src/Old.cpp"])
            self.assertEqual(fatal, "")
            self.assertEqual([entry["file"] for entry in entries],
                             ["src/A.cpp", "src/Old.cpp"])
            for entry in entries:
                self.assertEqual(entry["directory"], str(root))
                self.assertIn(f"{root}/include", entry["arguments"])
                self.assertIn(entry["file"], entry["arguments"])
                self.assertNotIn(str(other), " ".join(entry["arguments"]))
            text = " ".join(notes)
            self.assertIn("src/Old.cpp", text)
            self.assertIn("src/New.cpp", text)

    def test_missing_database_is_fatal(self):
        _entries, _notes, fatal = census.project_entries(
            Path("/nonexistent/cdb.json"), repo=Path("/nonexistent"), sources=[])
        self.assertIn("no compile database", fatal)


if __name__ == "__main__":
    unittest.main()
