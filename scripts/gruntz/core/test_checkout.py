"""Which checkout a command belongs to, whatever the shell exported."""
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.core import checkout


def git(folder, *args):
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args],
                   cwd=folder, check=True, capture_output=True)


class CommonDir(unittest.TestCase):
    def test_a_linked_worktree_answers_as_the_main_checkout(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        git(root, "init", "-q", "main")
        git(root / "main", "commit", "-q", "--allow-empty", "-m", "x")
        git(root / "main", "worktree", "add", "-q", "../lane")
        self.assertEqual(checkout.common_dir(root / "main"), root / "main/.git")
        self.assertEqual(checkout.common_dir(root / "lane"), root / "main/.git")
        self.assertEqual(checkout.shared_dir(root / "lane"), root / "main/.git/gruntz")
        with self.assertRaises(RuntimeError):
            checkout.common_dir(root)


class Reenter(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.root / "scripts/gruntz").mkdir(parents=True)
        (self.root / "scripts/gruntz/cli.py").write_text("")
        (self.root / "src/deep").mkdir(parents=True)
        self.addCleanup(os.chdir, os.getcwd())

    def test_the_directory_wins_over_the_shells_variables(self):
        os.chdir(self.root / "src/deep")
        running = Path(checkout.__file__).resolve().parents[3]
        env = {"GRUNTZ_DIR": str(running), "PYTHONPATH": f"{running}/scripts:/else",
               "WINEPREFIX": f"{running}/build/wineprefix"}
        with mock.patch.dict(os.environ, env), mock.patch("os.execve") as execve:
            os.environ.pop("GRUNTZ_REENTERED", None)
            checkout.reenter(["build", "-v"])
        program, argv, new = execve.call_args.args
        self.assertEqual((program, argv),
                         (sys.executable, [sys.executable, "-m", "gruntz", "build", "-v"]))
        self.assertEqual(new["GRUNTZ_DIR"], str(self.root))
        self.assertEqual(new["PYTHONPATH"], f"{self.root}/scripts:/else")
        self.assertEqual(new["WINEPREFIX"], f"{self.root}/build/wineprefix")

    def test_it_restarts_once(self):
        os.chdir(self.root)
        with mock.patch.dict(os.environ, {"GRUNTZ_REENTERED": str(self.root)}), \
                mock.patch("os.execve") as execve:
            checkout.reenter(["build"])
        execve.assert_not_called()

    def test_a_deliberate_prefix_is_kept(self):
        os.chdir(self.root)
        with mock.patch.dict(os.environ, {"WINEPREFIX": "/games/prefix3"}), \
                mock.patch("os.execve") as execve:
            os.environ.pop("GRUNTZ_REENTERED", None)
            checkout.reenter([])
        self.assertEqual(execve.call_args.args[2]["WINEPREFIX"], "/games/prefix3")


if __name__ == "__main__":
    unittest.main()
