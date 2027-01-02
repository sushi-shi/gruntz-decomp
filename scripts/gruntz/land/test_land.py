"""Landing lanes in a throw-away repository. The steps that build, link and
gate (gruntz.land.inside.run) are stood in for; what is tested is everything
around them, and the pure parts of them."""
import contextlib
import io
import re
import unittest
from pathlib import Path
from unittest import mock

from gruntz import land
from gruntz.land import inside
from gruntz.land.inside import Stop
from gruntz.worktree.test_worktree import Case, git

LEDGER = "config/match_baseline.tsv"
NAMES = "config/reviews/names.tsv"
NAMES_HEAD = "# names\nkey\tkind\tfingerprint\tverdict\tnote\n"


def ledger(*rows):
    """(unit, function, best, hist) rows in the shape of the score ledger."""
    return "# [functions]\tunit\tfn\tbest\tcur\ttries\tfp\thist\n" + "".join(
        f"{u}\t{f}\t{best}\t{best}\t1\tn1:{best}\t0x1\t{hist}\n" for u, f, best, hist in rows)


class LandCase(Case):
    def setUp(self):
        super().setUp()
        self.write(self.main, {
            LEDGER: ledger(("a", "f", "90.0000", "90.0000"), ("b", "g", "80.0000", "80.0000")),
            NAMES: NAMES_HEAD + "x\tc\tf0\tpending\t\ny\tc\tf0\tpending\t\n",
            "README.md": "old scores\n", "src/A.cpp": "int a;\n", "src/B.cpp": "int b;\n"})
        git(self.main, "add", ".")
        git(self.main, "commit", "-q", "-m", "files")
        self.enterContext(mock.patch.object(land, "REPO", self.main))
        self.enterContext(mock.patch.object(land, "BUILD", self.main / "build"))
        self.enterContext(mock.patch("shutil.which", lambda tool: f"/bin/{tool}"))
        self.runs = []
        self.enterContext(mock.patch.object(land, "in_the_lane", self.in_the_lane))
        self.fail_in = None
        for key, value in (("GIT_AUTHOR_NAME", "t"), ("GIT_AUTHOR_EMAIL", "t@t"),
                           ("GIT_COMMITTER_NAME", "t"), ("GIT_COMMITTER_EMAIL", "t@t")):
            self.enterContext(mock.patch.dict("os.environ", {key: value}))

    def in_the_lane(self, tree, lane, base, trailer, log):
        self.runs.append((lane, base))
        if lane == self.fail_in:
            (tree / NAMES).write_text(NAMES_HEAD + "half written\n")
            self.write(tree, {"docs/todos/cleanup-proposals/two.md": "new\n"})
            raise Stop("link", "1 unresolved external")
        (tree / "README.md").write_text(f"scores after {lane}\n")
        git(tree, "commit", "-qam", f"land: {lane}")
        return {"seconds": {"build": 1.0}}

    def write(self, tree, files):
        for name, text in files.items():
            (tree / name).parent.mkdir(parents=True, exist_ok=True)
            (tree / name).write_text(text)

    def lane(self, name, files):
        tree = self.create(name, f"lane/{name}")
        self.write(tree, files)
        git(tree, "add", ".")
        git(tree, "commit", "-q", "-m", f"{name}: work")
        return tree

    def land(self, *args):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            rc = land.main([*args, "--poll", "0.01"])
        return rc, out.getvalue()

    def head(self, name="main"):
        return git(self.main, "rev-parse", name).strip()


class Landing(LandCase):
    def test_a_lane_moves_the_target_and_its_checkout(self):
        self.lane("one", {"src/A.cpp": "int a2;\n"})
        rc, text = self.land("lane/one")
        self.assertEqual(rc, 0, text)
        self.assertEqual(self.head(), self.head("lane/one"))
        self.assertEqual((self.main / "src/A.cpp").read_text(), "int a2;\n")
        self.assertTrue((self.prefix / "system.reg").is_file())
        log = (self.main / "build/land/latest.log").read_text()
        self.assertIn("is now", log)
        self.assertIn("seconds: build 1", text)

    def test_two_lanes_that_met_in_the_tools_files_are_merged(self):
        self.lane("one", {
            LEDGER: ledger(("a", "f", "95.0000", "95.0000"), ("b", "g", "80.0000", "80.0000")),
            NAMES: NAMES_HEAD + "x\tc\tf0\tkeep\tone\ny\tc\tf0\tpending\t\n"})
        self.lane("two", {
            LEDGER: ledger(("a", "f", "90.0000", "90.0000"), ("b", "g", "85.0000", "85.0000")),
            NAMES: NAMES_HEAD + "x\tc\tf0\tpending\t\ny\tc\tf0\tkeep\ttwo\n"})
        rc, text = self.land("--queue", "lane/one", "lane/two")
        self.assertEqual(rc, 0, text)
        scores = (self.main / LEDGER).read_text()
        self.assertIn("a\tf\t95.0000", scores)
        self.assertIn("b\tg\t85.0000", scores)
        names = (self.main / NAMES).read_text()
        self.assertIn("x\tc\tf0\tkeep\tone", names)
        self.assertIn("y\tc\tf0\tkeep\ttwo", names)
        self.assertEqual((self.main / "README.md").read_text(), "scores after two\n")

    def test_a_source_conflict_is_given_back_untouched(self):
        self.lane("one", {"src/A.cpp": "int one;\n"})
        two = self.lane("two", {"src/A.cpp": "int two;\n"})
        before = self.head("lane/two")
        self.assertEqual(self.land("lane/one")[0], 0)
        rc, text = self.land("lane/two")
        self.assertEqual(rc, 1)
        self.assertRegex(text, r"conflict in src/A.cpp at \w+ two: work")
        self.assertIn("git rebase --continue", text)
        self.assertEqual(self.head("lane/two"), before)
        self.assertEqual(git(two, "status", "--porcelain"), "")
        self.assertEqual(self.runs, [("one", self.runs[0][1])])

    def test_the_queue_stops_at_the_first_problem(self):
        for name in ("one", "two", "three"):
            self.lane(name, {f"src/{name}.cpp": "int x;\n"})
        self.fail_in = "two"
        rc, text = self.land("--queue", "lane/one", "lane/two", "lane/three")
        self.assertEqual(rc, 1)
        self.assertIn("STOP lane/two: link: 1 unresolved external", text)
        self.assertIn("not landed: lane/three", text)
        self.assertEqual([lane for lane, _base in self.runs], ["one", "two"])
        self.assertEqual(self.head(), self.head("lane/one"))
        # the lane is rebased and otherwise as its worker left it
        two = self.root / "two"
        self.assertEqual(git(two, "status", "--porcelain"), "")
        self.assertEqual(git(two, "rev-list", "--count", "main..HEAD").strip(), "1")
        self.fail_in = None
        self.assertEqual(self.land("lane/two")[0], 0)

    def test_check_does_everything_but_the_last_step(self):
        self.lane("one", {"src/A.cpp": "int a2;\n"})
        before = self.head()
        rc, text = self.land("--check", "lane/one")
        self.assertEqual((rc, self.head()), (0, before), text)
        self.assertEqual(len(self.runs), 1)

    def test_a_dry_run_changes_nothing(self):
        tree = self.lane("one", {
            "src/A.cpp": "int one;\n",
            "config/reviews/pending/one.tsv": "names\tx\tnonsense\t\n"})
        git(self.main, "commit", "-q", "--allow-empty", "-m", "elsewhere")
        self.write(self.main, {"src/A.cpp": "int main_;\n"})
        git(self.main, "commit", "-qam", "same line")
        before = self.head(), self.head("lane/one")
        rc, text = self.land("--dry-run", "lane/one")
        self.assertEqual(rc, 0)
        self.assertIn("1 commit(s), 2 behind main", text)
        self.assertIn("CONFLICTS IT WOULD STOP AT: src/A.cpp", text)
        self.assertIn("WOULD STOP: one.tsv:1: 'nonsense' is no verdict of names", text)
        self.assertEqual((self.head(), self.head("lane/one")), before)
        self.assertEqual(git(tree, "status", "--porcelain"), "")
        self.assertEqual(self.runs, [])

    def test_a_target_that_moved_outside_the_lock_stops_the_landing(self):
        self.lane("one", {"src/A.cpp": "int a2;\n"})
        real = self.in_the_lane

        def moved(*args):
            result = real(*args)
            git(self.main, "commit", "-q", "--allow-empty", "-m", "by hand")
            return result
        with mock.patch.object(land, "in_the_lane", moved):
            rc, text = self.land("lane/one")
        self.assertEqual(rc, 1)
        self.assertIn("main moved from", text)
        self.assertEqual(git(self.main, "log", "-1", "--format=%s").strip(), "by hand")


class Refusals(LandCase):
    def refused(self, branch="lane/one"):
        before = self.head()
        rc, text = self.land(branch)
        self.assertEqual((rc, self.head(), self.runs), (1, before, []), text)
        return text

    def test_a_linked_build(self):
        """The accident that deleted the main checkout's build."""
        import shutil
        tree = self.lane("one", {"src/A.cpp": "int a2;\n"})
        shutil.rmtree(tree / "build")
        (tree / "build").symlink_to(self.main / "build")
        self.assertIn("is a link", self.refused())
        git(tree, "add", "-f", "build")
        git(tree, "commit", "-qm", "swept in")
        (tree / "build").unlink()
        git(tree, "reset", "-q", "--hard")
        self.assertIn("is a link or is tracked", self.refused())

    def test_an_unclean_lane_and_an_unclean_target(self):
        tree = self.lane("one", {"src/A.cpp": "int a2;\n"})
        (tree / "stray.txt").write_text("")
        self.assertIn("stray.txt", self.refused())
        (tree / "stray.txt").unlink()
        (self.main / "src/B.cpp").write_text("somebody is working here\n")
        self.assertIn("has uncommitted", self.refused())

    def test_a_lane_that_left_its_list(self):
        tree = self.lane("one", {"src/A.cpp": "int a2;\n", "src/B.cpp": "int b2;\n"})
        (tree / ".lane").mkdir()
        (tree / ".lane/name").write_text("one\n")
        (tree / ".lane/files.txt").write_text("src/A.cpp\n")
        self.assertIn("src/B.cpp: another lane's", self.refused())

    def test_the_target_and_an_unknown_branch(self):
        self.assertIn("is the target itself", self.refused("main"))
        self.assertIn("no branch", self.refused("lane/none"))

    def test_nothing_pushes(self):
        with self.assertRaisesRegex(Stop, "never pushes"):
            land.git(self.main, "push", "origin", "main")
        for module in (land, inside):
            text = Path(module.__file__).read_text()
            self.assertEqual(re.findall(r"""["']push["']""", text),
                             ['"push"', '"push"'] if module is land else [])


class Inside(unittest.TestCase):
    def setUp(self):
        import tempfile
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(mock.patch.object(inside, "REPO", self.root))
        self.enterContext(contextlib.redirect_stdout(io.StringIO()))

    def put(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        return path

    def test_every_table_keeps_one_column_count(self):
        self.put(inside.STATE_DROPS, "rva\tunit\tfunction\n0x1\ta\tf\n")
        self.put("config/match_baseline.tsv",
                 "# x\n# [units]\tu\na\t1\n# [functions]\ta\nb\t1\t2\t3\n")
        self.assertEqual(inside.column_problems(self.root), [])
        self.put(inside.STATE_DROPS, "rva\tunit\tfunction\n0x1\ta\tf\n0x2\ta\n")
        self.assertEqual(inside.column_problems(self.root),
                         [f"{inside.STATE_DROPS}:3: 2 columns, not 3"])

    def test_strange_top_level_paths_and_tracked_outputs(self):
        self.assertEqual(inside.path_problems(["src/A.cpp", "docs/x.md", "AGENTS.md"], []), [])
        found = inside.path_problems(["notes.txt", "src/A.cpp"], ["build"])
        self.assertEqual(found, ["unexpected paths: notes.txt",
                                 "tracked but must never be: build"])

    def test_state_drops_account_for_regressions(self):
        head = "rva\tunit\tfunction\tlost_max\tcur\tcause\n"
        self.put(inside.STATE_DROPS, head + "0x01\ta\tf\t100.0\t99.0\told\n")
        self.put(inside.RECOVERY, "rva\tunit\tfunction\tlost_max\tcur\n0x02\tb\tg\t9.0\t8.0\n")
        drops = self.put("one.state-drops.tsv",
                         head + "0x01\ta\tf\t100.0\t98.0\tnew\n0x03\tc\th\t100.0\t97.0\tnew\n")
        accounted = inside.ledgers("one", drops, self.put("one.proposals.md", "- move it\n"))
        self.assertEqual(accounted, {("a", "f"), ("b", "g"), ("c", "h")})
        self.assertEqual((self.root / inside.STATE_DROPS).read_text(), head
                         + "0x01\ta\tf\t100.0\t98.0\tnew\n0x03\tc\th\t100.0\t97.0\tnew\n")
        self.assertEqual((self.root / inside.PROPOSALS / "one.md").read_text(), "- move it\n")
        fresh = [("a", "f", 98.0, 100.0), ("z", "q", 1.0, 2.0)]
        self.assertEqual(inside.unexplained(fresh, accounted), [fresh[1]])

    def test_a_second_landing_adds_to_the_notes(self):
        self.assertEqual(inside.joined_notes("", "- b\n"), "- b\n")
        self.assertEqual(inside.joined_notes("- a\n", "- b\n"), "- a\n\n- b\n")
        self.assertEqual(inside.joined_notes("- a\n", "- a\n- b\n"), "- a\n- b\n")

    def test_a_malformed_state_drop_stops(self):
        self.put(inside.STATE_DROPS, "rva\tunit\tfunction\tlost_max\tcur\tcause\n")
        for row in ("0x1\ta\tf\n", "sub_1\ta\tf\t1\t1\tc\n"):
            with self.assertRaisesRegex(Stop, "bad row"):
                inside.ledgers("one", self.put("d.tsv", row), self.root / "none")

    def test_edits_in_untouched_files_are_a_misread_cache(self):
        cur = {("a", "f"): 1.0, ("b", "g"): 1.0, ("b", "new"): 1.0}
        base = {("a", "f"): {"fp": "n1:old"}, ("b", "g"): {"fp": "n1:old"}}
        closures = {"a": {"src/A.cpp", "include/A.h"}, "b": {"src/B.cpp"}}
        fp = lambda unit, name: "n1:new"
        self.assertEqual(inside.misread(cur, base, fp, closures, {"include/A.h"}), [("b", "g")])
        self.assertEqual(inside.misread(cur, base, lambda *_: "n1:old", closures, set()), [])


if __name__ == "__main__":
    unittest.main()
