"""The cut, the file list, and the pre-commit hook that holds a lane to it."""
import contextlib
import io
import os
import shutil
import subprocess
import unittest
from unittest import mock

from gruntz import lane
from gruntz.core.paths import REPO
from gruntz.worktree.test_worktree import Case, git

TEXTS = {
    "src/Gruntz/Play.cpp": "#include <Gruntz/Play.h>\n#include <Gruntz/PlayHelp.h>\n",
    "src/Gruntz/Grunt.cpp": "#include <Gruntz/Grunt.h>\n#include <Gruntz/Shared.h>\n",
    "src/Gruntz/StdAfx.cpp": "#include <Gruntz/StdAfx.h>\n",
    "include/Gruntz/Play.h": "#include <Gruntz/PlayOnly.h>\n#include <Gruntz/Shared.h>\n",
    "include/Gruntz/PlayOnly.h": "#include <Gruntz/Deep.h>\n",
    "include/Gruntz/Deep.h": "", "include/Gruntz/PlayHelp.h": "",
    "include/Gruntz/Shared.h": "", "include/Gruntz/Grunt.h": "",
    "include/Gruntz/StdAfx.h": "", "include/rva.h": "",
}


class Cut(unittest.TestCase):
    def test_a_family_is_the_headers_nobody_else_includes(self):
        self.assertEqual(lane.family(["src/Gruntz/Play.cpp"], TEXTS, set()), [
            "include/Gruntz/Deep.h", "include/Gruntz/Play.h", "include/Gruntz/PlayHelp.h",
            "include/Gruntz/PlayOnly.h", "src/Gruntz/Play.cpp"])

    def test_another_lanes_header_stays_there(self):
        found = lane.family(["src/Gruntz/Play.cpp"], TEXTS, {"include/Gruntz/PlayOnly.h"})
        self.assertNotIn("include/Gruntz/PlayOnly.h", found)
        self.assertNotIn("include/Gruntz/Deep.h", found)


class Files(unittest.TestCase):
    def test_strays_are_what_is_neither_listed_nor_pending(self):
        found = lane.strays(
            ["src/A.cpp", "README.md", "config/reviews/pending/mine.tsv",
             "config/reviews/pending/mine.state-drops.tsv",
             "config/reviews/pending/other.tsv", "config/match_baseline.tsv"],
            {"src/A.cpp"}, "mine")
        self.assertEqual(found, ["README.md", "config/match_baseline.tsv",
                                 "config/reviews/pending/other.tsv"])


class Hook(Case):
    """The real .githooks/pre-commit in a throw-away lane."""

    def setUp(self):
        super().setUp()
        shutil.copytree(REPO / ".githooks", self.main / ".githooks")
        (self.main / "src").mkdir()
        for name in ("A", "B"):
            (self.main / f"src/{name}.cpp").write_text("int a;\n")
        (self.main / "README.md").write_text("scores\n")
        git(self.main, "add", ".")
        git(self.main, "commit", "-q", "-m", "files")
        git(self.main, "config", "core.hooksPath", ".githooks")
        self.enterContext(mock.patch.object(lane, "REPO", self.main))
        self.tree = lane.new("mine", ["src/A.cpp"], cut=False, ref="main",
                             path=self.root / "mine", build=False)

    def try_commit(self, tree=None):
        return subprocess.run(
            ["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "x"],
            cwd=tree or self.tree, capture_output=True, text=True,
            env={**os.environ, "PATH": self.path_without_python()})

    def commit(self, *add):
        git(self.tree, "add", "-f", *add)
        done = self.try_commit()
        if done.returncode:
            git(self.tree, "reset", "-q")
        return done.returncode, done.stderr

    def path_without_python(self):
        """The hook has to hold in a shell outside `nix develop` too."""
        folder = self.root / "bin"
        if not folder.exists():
            folder.mkdir()
            for tool in ("sh", "git", "grep", "cat", "cut", "sed"):
                (folder / tool).symlink_to(shutil.which(tool))
        return str(folder)

    def test_the_lanes_own_files_pass(self):
        (self.tree / "src/A.cpp").write_text("int b;\n")
        pending = self.tree / "config/reviews/pending"
        pending.mkdir(parents=True)
        (pending / "mine.proposals.md").write_text("- none\n")
        self.assertEqual(self.commit("src/A.cpp", "config")[0], 0)
        self.assertEqual(lane.outside(self.tree, "main"), [])

    def test_every_other_file_is_refused_by_name(self):
        for path in ("src/B.cpp", "README.md"):
            (self.tree / path).write_text("changed\n")
            rc, text = self.commit(path)
            self.assertEqual(rc, 1)
            self.assertIn(path, text)
            self.assertIn("gruntz land", text)
            git(self.tree, "checkout", "--", path)
        (self.tree / "stray.txt").write_text("")
        self.assertEqual(self.commit("stray.txt")[0], 1)
        git(self.tree, "rm", "-q", "--cached", "src/B.cpp")      # a deletion too
        self.assertEqual(self.try_commit().returncode, 1)

    def test_an_allowed_file_passes(self):
        lane.allow(self.tree, ["src/B.cpp"], "one include")
        (self.tree / "src/B.cpp").write_text("int c;\n")
        self.assertEqual(self.commit("src/B.cpp")[0], 0)

    def test_a_tracked_build_is_refused_everywhere(self):
        shutil.rmtree(self.tree / "build")
        (self.tree / "build").symlink_to(self.main / "build")
        (self.main / "build/x.obj").write_text("")
        for tree, path in ((self.tree, "build"), (self.main, "build/x.obj")):
            git(tree, "add", "-f", path)
            done = self.try_commit(tree)
            self.assertEqual(done.returncode, 1)
            self.assertIn("never tracked", done.stderr)

    def test_two_lanes_cannot_hold_one_file(self):
        with self.assertRaisesRegex(lane.LaneError, r"src/A.cpp \(mine\)"):
            lane.new("other", ["src/A.cpp"], cut=False, ref="main",
                     path=self.root / "other", build=False)
        other = lane.new("other", ["src/B.cpp"], cut=False, ref="main",
                         path=self.root / "other", build=False)
        with self.assertRaisesRegex(lane.LaneError, "^REFUSED: lane mine owns src/A.cpp"):
            lane.allow(other, ["src/A.cpp"], "convenience")
        self.assertEqual(set(lane.lanes()), {"mine", "other"})
        self.assertNotIn("src/A.cpp", lane.files_of(other))

    def test_an_unknown_file_and_a_bad_name_are_refused(self):
        with self.assertRaisesRegex(lane.LaneError, "not in main: src/C.cpp"):
            lane.new("third", ["src/C.cpp"], cut=False, ref="main", path=None, build=False)
        with self.assertRaisesRegex(lane.LaneError, "lane name"):
            lane.new("Third Lane", ["src/B.cpp"], cut=False, ref="main", path=None, build=False)

    def rebase_with_a_conflict(self, *extra):
        """A rebase stopped by a conflict, where `extra` is staged beside the
        answer; what git said."""
        for tree, text in ((self.main, "int ours;\n"), (self.tree, "int lane;\n")):
            (tree / "src/A.cpp").write_text(text)
            git(tree, "commit", "-q", "--no-verify", "-am", f"edit: {text.strip()}")
        env = {**os.environ, "PATH": self.path_without_python(), "GIT_EDITOR": ":",
               **{f"GIT_{who}_{what}": "t@t" for who in ("AUTHOR", "COMMITTER")
                  for what in ("NAME", "EMAIL")}}
        subprocess.run(["git", "rebase", "main"], cwd=self.tree, env=env, capture_output=True)
        (self.tree / "src/A.cpp").write_text("int both;\n")
        for path in extra:
            (self.tree / path).write_text("changed\n")
        git(self.tree, "add", "src/A.cpp", *extra)
        done = subprocess.run(["git", "rebase", "--continue"], cwd=self.tree, env=env,
                              capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        return done.stderr

    def test_a_rebase_that_brings_a_foreign_file_in_warns(self):
        text = self.rebase_with_a_conflict("src/B.cpp", "README.md")
        self.assertRegex(text, r'post-rewrite: WARNING: \w+ "edit: int lane;" holds files '
                               "lane mine does not own:")
        self.assertRegex(text, r"(?m)^    src/B\.cpp$")
        self.assertRegex(text, r"(?m)^    README\.md$")
        self.assertEqual(lane.outside(self.tree, "main"), ["README.md", "src/B.cpp"])

    def test_a_clean_rebase_says_nothing(self):
        self.assertNotIn("post-rewrite", self.rebase_with_a_conflict())

    def check(self, tree, staged=False):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            return lane.check(tree, "main", staged), out.getvalue()

    def test_check_goes_through_the_commits(self):
        (self.tree / "src/A.cpp").write_text("int b;\n")
        git(self.tree, "commit", "-q", "-am", "own")
        self.assertEqual(self.check(self.tree), (
            0, "[lane] mine: 1 commit(s) since main, every file is in its list\n"))
        for text in ("int d;\n", "int a;\n"):
            (self.tree / "src/B.cpp").write_text(text)
            (self.tree / "stray.txt").write_text(text)
            git(self.tree, "add", "-A", "src", "stray.txt")
            git(self.tree, "commit", "-q", "--no-verify", "-m", f"sneak {text[4]}")
        rc, said = self.check(self.tree)
        self.assertEqual(rc, 1)
        self.assertRegex(said, r"commit \w+ sneak d\n")
        self.assertRegex(said, r"commit \w+ sneak a\n")
        self.assertIn("src/B.cpp: taken back by a later commit", said)
        self.assertIn("stray.txt: another lane's", said)
        self.assertIn("3 commit(s) since main, 1 file(s) outside its list", said)

    def test_a_worktree_without_a_list_has_nothing_to_check(self):
        for staged in (False, True):
            self.assertEqual(self.check(self.main, staged),
                             (0, "[lane] no file list: nothing to check\n"))

    def test_status_names_the_stray_commit(self):
        (self.tree / "src/B.cpp").write_text("int d;\n")
        git(self.tree, "commit", "-q", "--no-verify", "-am", "sneaked in")
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            lane.status("main")
        self.assertIn("1 file(s) outside the lane: src/B.cpp", out.getvalue())


if __name__ == "__main__":
    unittest.main()
