"""Creating, describing and removing worktrees in a throw-away repository.
No Wine and no build: the prefix is a small stand-in."""
import contextlib
import io
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz import worktree
from gruntz.worktree import WorktreeError


def git(folder, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args],
                          cwd=folder, check=True, capture_output=True, text=True).stdout


class Case(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.main = self.root / "main"
        git(self.root, "init", "-q", "-b", "main", "main")
        (self.main / ".gitignore").write_text("/build/\n/build\n/.lane/\n")
        (self.main / "file").write_text("x\n")
        git(self.main, "add", ".")
        git(self.main, "commit", "-q", "-m", "first")
        prefix = self.main / "build/wineprefix"
        for rel, size in (("drive_c/windows/system32/kernel32.dll", 9000),
                          ("drive_c/windows/win.ini", 10), ("system.reg", 9000),
                          ("drive_c/users/me/AppData/Local/Temp/a0001.tmp", 9000)):
            (prefix / rel).parent.mkdir(parents=True, exist_ok=True)
            (prefix / rel).write_bytes(bytes(size))
        (prefix / "dosdevices").mkdir()
        (prefix / "dosdevices/c:").symlink_to("../drive_c")
        (prefix / "dosdevices/z:").symlink_to("/")
        (prefix / "dosdevices/g:").symlink_to("../../..")
        self.prefix = prefix
        self.enterContext(mock.patch.object(worktree, "REPO", self.main))
        self.enterContext(contextlib.redirect_stdout(io.StringIO()))

    def create(self, name="lane", branch="lane/x"):
        return worktree.create(self.root / name, branch, "main", build=False)


class New(Case):
    def test_the_tree_has_a_build_and_a_prefix_of_its_own(self):
        tree = self.create()
        own = tree / "build/wineprefix"
        self.assertTrue(worktree.own_prefix(tree))
        self.assertFalse((tree / "build").is_symlink())
        self.assertEqual(os.path.realpath(own / "dosdevices/g:"), str(tree))
        self.assertEqual(os.path.realpath(own / "dosdevices/c:"), str(own / "drive_c"))
        self.assertEqual(git(tree, "branch", "--show-current").strip(), "lane/x")
        self.assertEqual(git(tree, "status", "--porcelain"), "")

    def test_windows_files_are_shared_and_the_registry_is_not(self):
        own = self.create() / "build/wineprefix"
        dll = "drive_c/windows/system32/kernel32.dll"
        self.assertTrue((own / dll).samefile(self.prefix / dll))
        (own / "system.reg").write_text("changed here")
        self.assertEqual((self.prefix / "system.reg").read_bytes(), bytes(9000))
        temp = own / "drive_c/users/me/AppData/Local/Temp"
        self.assertEqual(list(temp.iterdir()), [])

    def test_the_retail_image_is_staged_from_the_shells_pin(self):
        pinned = self.root / "GRUNTZ.EXE"
        pinned.write_bytes(b"MZ")
        with mock.patch.dict(os.environ, {"GRUNTZ_EXE": str(pinned)}):
            tree = self.create()
        self.assertEqual((tree / "build/exe/GRUNTZ.EXE").read_bytes(), b"MZ")

    def test_an_existing_path_and_a_full_disk_are_refused(self):
        self.create()
        with self.assertRaisesRegex(WorktreeError, "exists already"):
            self.create(branch="lane/y")
        with mock.patch.object(worktree, "ROOM", 10 ** 18), \
                self.assertRaisesRegex(WorktreeError, "free on"):
            self.create("other", "lane/z")

    def test_adopt_replaces_a_linked_prefix(self):
        git(self.main, "worktree", "add", "-q", "-b", "hand", "../hand")
        tree = self.root / "hand"
        (tree / "build").mkdir()
        (tree / "build/wineprefix").symlink_to(self.prefix)
        self.assertFalse(worktree.own_prefix(tree))
        worktree.adopt(tree)
        self.assertTrue(worktree.own_prefix(tree))
        self.assertTrue((self.prefix / "system.reg").is_file())

    def test_adopt_refuses_a_linked_build(self):
        git(self.main, "worktree", "add", "-q", "-b", "hand", "../hand")
        (self.root / "hand/build").symlink_to(self.main / "build")
        with self.assertRaisesRegex(WorktreeError, "is a link"):
            worktree.adopt(self.root / "hand")


class Remove(Case):
    def test_a_dirty_tree_stays(self):
        tree = self.create()
        (tree / "new.txt").write_text("unsaved")
        with self.assertRaisesRegex(WorktreeError, "new.txt"):
            worktree.remove(tree)
        self.assertTrue(tree.is_dir())

    def test_the_main_checkout_and_strangers_stay(self):
        with self.assertRaisesRegex(WorktreeError, "main checkout"):
            worktree.remove(self.main)
        with self.assertRaisesRegex(WorktreeError, "not a worktree"):
            worktree.remove(self.root)

    def test_removing_follows_no_link(self):
        """A worktree whose build, or whose prefix, is the main checkout's."""
        for name, place in (("a", "build"), ("b", "build/wineprefix")):
            git(self.main, "worktree", "add", "-q", "-b", name, f"../{name}")
            link = self.root / name / place
            link.parent.mkdir(exist_ok=True)
            link.symlink_to(self.main / place)
            worktree.remove(self.root / name)
            self.assertFalse((self.root / name).exists())
            self.assertTrue((self.prefix / "drive_c/windows/win.ini").is_file())

    def test_the_command_history_is_kept_and_the_branch_goes_with_the_tree(self):
        tree = self.create()
        (tree / "build/gruntz_usage.jsonl").write_text('{"command": "gruntz build"}\n')
        worktree.remove(tree, delete_branch=True)
        self.assertTrue((self.main / ".git/gruntz/usage/lane.jsonl").is_file())
        self.assertEqual(git(self.main, "branch", "--list", "lane/x"), "")


class Clean(Case):
    def test_trial_images_go_and_the_builds_own_stay(self):
        tree = self.create()
        files = {"told/4711/c1xx.dll": False, "pch/gruntz.cpp-rtti.4711.pch": False,
                 "try/a.12/base/a.obj": False, "pch/gruntz.cpp-rtti.pch": True,
                 "objdiff/base/a.obj": True}
        for name in files:
            (tree / "build" / name).parent.mkdir(parents=True, exist_ok=True)
            (tree / "build" / name).write_bytes(bytes(8192))
        self.assertEqual(worktree.clean(tree), 3 * 8192)
        self.assertEqual({name: (tree / "build" / name).exists() for name in files}, files)


class Describe(Case):
    def test_state_and_warnings(self):
        tree = self.create()
        (tree / "file").write_text("edited\n")
        git(tree, "commit", "-qam", "more")
        (tree / "file").write_text("edited again\n")
        entry = next(e for e in worktree.worktrees(self.main) if e["path"] == tree)
        row = worktree.describe(entry, "main")
        self.assertEqual((row["ahead"], row["behind"], row["changed"], row["notes"]),
                         (1, 0, 1, []))
        git(self.main, "worktree", "add", "-q", "-b", "hand", "../hand")
        (self.root / "hand/build").symlink_to(self.main / "build")
        entry = next(e for e in worktree.worktrees(self.main) if e["branch"] == "hand")
        self.assertIn("build IS A LINK", worktree.describe(entry, "main")["notes"][0])


if __name__ == "__main__":
    unittest.main()
