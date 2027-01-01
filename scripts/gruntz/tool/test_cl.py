"""The compiler's surroundings: a booted prefix and a clock that stands still."""

import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from gruntz.tool import cl, wine


class Compile(unittest.TestCase):
    def test_the_clock_stands_still_in_a_session_started_before(self):
        with tempfile.TemporaryDirectory() as folder:
            source, out = Path(folder, "u.cpp"), Path(folder, "u.obj")
            source.write_text("int u;\n")
            steps = []

            def run(argv, **_options):
                steps.append(argv)
                out.write_bytes(b"object")
                return "", 0

            with patch.object(cl, "boot", lambda: steps.append("boot")), \
                    patch.object(cl, "run", run), \
                    patch.object(cl, "era_tool", Path), \
                    patch.object(cl, "winepath", str), \
                    patch.object(cl, "frozen_clock", lambda second: {"AT": second}):
                cl.compile(source, out, ["/c"])
        self.assertEqual(steps[0], "boot")
        self.assertEqual(steps[1][:5], ["env", f"AT={cl.CLOCK}", "wine", "cmd", "/c"])
        self.assertTrue(steps[1][5].startswith(f"set TMP={cl.TEMP}&&cl.exe "))

    def test_a_word_the_shell_would_change_is_refused(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder, "u.cpp")
            source.write_text("int u;\n")
            with patch.object(cl, "era_tool", Path), patch.object(cl, "winepath", str), \
                    self.assertRaisesRegex(cl.ToolError, "cmd.exe"):
                cl.compile(source, Path(folder, "u.obj"), ["/DNAME=a b"])


class Boot(unittest.TestCase):
    def starts(self, servers, stamp=None):
        """How many programs `boot` runs while the prefix's server is the
        next of `servers` each time it is asked for."""
        with tempfile.TemporaryDirectory() as folder:
            place = Path(folder, ".booted")
            if stamp:
                place.write_text(stamp)
            with patch.dict(os.environ, {"WINEPREFIX": folder}), \
                    patch.object(wine, "ensure_wineserver"), \
                    patch.object(wine, "require", str), \
                    patch.object(wine, "server_pid", iter(servers).__next__), \
                    patch.object(wine.subprocess, "run") as run:
                wine.boot()
            return run.call_count, place.read_text()

    def test_a_server_is_booted_once(self):
        self.assertEqual(self.starts([7, 7]), (1, "7"))
        self.assertEqual(self.starts([7], "7"), (0, "7"))

    def test_another_server_is_booted_again(self):
        self.assertEqual(self.starts([8, 8], "7"), (1, "8"))

    def test_no_server_means_booting(self):
        self.assertEqual(self.starts([None, 9], "7"), (1, "9"))

    def test_no_server_runs_in_a_prefix_nobody_uses(self):
        with tempfile.TemporaryDirectory() as folder, \
                patch.dict(os.environ, {"WINEPREFIX": folder}):
            self.assertIsNone(wine.server_pid())


if __name__ == "__main__":
    unittest.main()
