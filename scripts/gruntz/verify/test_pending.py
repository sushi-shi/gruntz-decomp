"""A lane's verdict file: its vocabulary, its errors, and what it changes."""
import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.verify import ledger, pending


def spec(name, path, verdicts):
    return ledger.Spec(name=name, path=path, key="key", mechanical=("key", "file"),
                       fingerprinted=("file",), verdicts=verdicts,
                       banner=(f"# {name}",))


class Pending(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.known = {
            "globals": spec("globals", self.root / "globals.tsv",
                            ("ok", "rename", "move", "relink", "retype", "not-a-global")),
            "names": spec("names", self.root / "names.tsv",
                          ("proven", "keep", "rename:", "todo")),
            "constants": spec("constants", self.root / "constants.tsv",
                              ("named", "arithmetic", "sdk:", "enum:", "count/size", "keep")),
        }
        for one in self.known.values():
            ledger.save(one, [dict(key=k, file="A.h", fingerprint="f0", verdict="pending",
                                   note="") for k in ("a", "b")])

    def parse(self, *lines):
        path = self.root / "lane.tsv"
        path.write_text("\n".join(("list\tkey\tverdict\tnote", *lines)) + "\n")
        return pending.parse(path, self.known)

    def test_a_verdict_replaces_the_last_two_columns_of_its_row(self):
        found, errors = self.parse("names\ta\trename:CFoo\tRTTI says so",
                                   "constants\tb\tsdk:MAX_PATH")
        self.assertEqual(errors, [])
        applied, missing = pending.apply(found, self.known)
        self.assertEqual((dict(applied), missing), ({"names": 1, "constants": 1}, []))
        rows = {r["key"]: r for r in ledger.load(self.known["names"])}
        self.assertEqual((rows["a"]["verdict"], rows["a"]["note"], rows["a"]["fingerprint"]),
                         ("rename:CFoo", "RTTI says so", "f0"))
        self.assertEqual(rows["b"]["verdict"], "pending")
        self.assertEqual([r["verdict"] for r in ledger.load(self.known["globals"])],
                         ["pending", "pending"])

    def test_spellings_of_another_list_are_translated(self):
        found, errors = self.parse(
            "globals\ta\trename:g_x\twhy", "globals\tb\tkeep\t", "names\ta\tmove\tto B.h",
            "names\tb\tok\t", "constants\ta\tbool\tflag", "constants\tb\tsdk:BOOL\t")
        self.assertEqual(errors, [])
        self.assertEqual([(v.verdict, v.note) for v in found], [
            ("rename", "to g_x; why"), ("ok", "keep"), ("todo", "move: to B.h"),
            ("keep", ""), ("keep", "boolean, b32 true/false; flag"),
            ("keep", "boolean, b32 true/false")])

    def test_what_nobody_decided_is_an_error_with_its_line(self):
        found, errors = self.parse(
            "globals\ta\tlooks fine\t", "names\ta\tpending\t", "names\ta\tauto:rtti\t",
            "names\ta\trename:\t", "enums\ta\tok\t", "names a keep")
        self.assertEqual(found, [])
        self.assertEqual([e.split(": ")[0] for e in errors],
                         [f"lane.tsv:{n}" for n in range(2, 8)])

    def test_a_verdict_under_the_key_a_local_had_before(self):
        """The list has the new key already; the changes file knows the old one."""
        constants = ledger.Spec(**{**vars(self.known["constants"]), "holds_locals": True})
        self.known["constants"] = constants
        merged = ledger.Merge([dict(key=k, verdict="pending", note="") for k in ("a", "b")],
                              carried=[("old a", "a", "pending"), ("old b", "gone", "keep")])
        with mock.patch.object(ledger, "CHANGES", self.root):
            merged.rows.append(dict(key="gone", verdict="keep", note=""))
            ledger.write_changes(constants, merged, ledger.changes_file(constants))
            found, _ = self.parse("constants\told a\tkeep\ta step", "constants\told b\tkeep\t",
                                  "names\told a\tkeep\t")
            path = self.root / "lane.tsv"
            out = io.StringIO()
            with mock.patch.object(pending, "specs", lambda: self.known), \
                    contextlib.redirect_stdout(out):
                self.assertEqual(pending.main(["--check", str(path)]), 0)
            self.assertNotIn("constants has no row 'old a'", out.getvalue())
            self.assertIn("constants has no row 'old b'", out.getvalue())
            applied, missing = pending.apply(found, self.known)
        self.assertEqual(dict(applied), {"constants": 1})
        self.assertEqual([(v.name, v.key) for v in missing],
                         [("names", "old a"), ("constants", "old b")])
        rows = {r["key"]: r for r in ledger.load(constants)}
        self.assertEqual((rows["a"]["verdict"], rows["a"]["note"]),
                         ("keep", "renamed from old a. a step"))

    def test_verdicts_follow_two_locals_that_exchanged_names(self):
        constants = ledger.Spec(**{**vars(self.known["constants"]), "holds_locals": True})
        self.known["constants"] = constants
        found, _ = self.parse("constants\ta\tkeep\tone", "constants\tb\tnamed\ttwo")
        merged = ledger.Merge(
            [dict(key="a", file="A.h", verdict="named", note="renamed from b. two"),
             dict(key="b", file="A.h", verdict="keep", note="renamed from a. one")],
            carried=[("b", "a", "named"), ("a", "b", "keep")])
        with mock.patch.object(ledger, "CHANGES", self.root):
            ledger.write_changes(constants, merged, ledger.changes_file(constants))
            pending.apply(found, self.known)       # the list is not regenerated yet
            first = {r["key"]: r["verdict"] for r in ledger.load(constants)}
            ledger.save(constants, [dict(r, fingerprint="f") for r in merged.rows])
            pending.apply(found, self.known)
            second = {r["key"]: r["verdict"] for r in ledger.load(constants)}
        self.assertEqual(first, {"a": "keep", "b": "named"})
        self.assertEqual(second, {"a": "named", "b": "keep"})

    def test_a_key_that_is_gone_is_reported_not_applied(self):
        found, _ = self.parse("names\tgone\tkeep\told name")
        applied, missing = pending.apply(found, self.known)
        self.assertEqual((sum(applied.values()), [v.key for v in missing]), (0, ["gone"]))


if __name__ == "__main__":
    unittest.main()
