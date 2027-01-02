"""What a command starts stays within its limits and ends with it.

A shell that starts another one stands for CL.EXE and c2.exe: nothing here
compiles or needs Wine."""

import argparse
import contextlib
import io
import os
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import patch

from gruntz.tool import limits, wine

SCRIPTS = Path(__file__).resolve().parents[2]
#: $1 gets the number of the inner process, which writes a line to $2 every $3
#: seconds, or without $3 as fast as it can.
DRIVER = """sh -c 'echo $$ > "$1.new"; mv "$1.new" "$1"
[ "$3" ] || exec yes >> "$2"
while :; do echo line >> "$2"; sleep "$3"; done' inner "$1" "$2" "$3"; exit 0"""


def driver(number: Path, log: Path | str = os.devnull, pause: str = "0.1") -> list[str]:
    return ["sh", "-c", DRIVER, "driver", str(number), str(log), pause]


def until(found, seconds: float = 10):
    """What `found` gives as soon as that is true."""
    last = time.monotonic() + seconds
    while not (answer := found()) and time.monotonic() < last:
        time.sleep(0.02)
    return answer


def gone(number: Path) -> bool:
    try:
        os.kill(int(number.read_text()), 0)
    except ProcessLookupError:
        return True
    return False


class Bounded(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.number, self.log = self.folder / "number", self.folder / "unit.trace"
        for change in (patch.object(wine, "ensure_wineserver"),
                       patch.object(wine, "MORE_BYTES", 1 << 20),
                       patch.dict(os.environ, {limits.TRACE_ENV: "1"})):
            change.start()
            self.addCleanup(change.stop)

    def test_a_trace_over_its_limit_ends_the_compile_and_is_removed(self):
        with self.assertRaisesRegex(wine.Stopped, r"unit\.trace reached the limit of 1 MB.*"
                                                  r"--trace-limit"), \
                limits.trace(self.log) as log:
            wine.run(driver(self.number, self.log, ""), timeout=30, log=log)
        self.assertTrue(gone(self.number))
        self.assertFalse(self.log.exists())
        self.assertEqual(wine._running, {})

    def test_a_trace_over_its_limit_is_refused_when_the_compile_went_on(self):
        script = 'head -c 2000000 /dev/zero > "$1"; : > "$2"'
        made = self.folder / "unit.obj"
        with self.assertRaisesRegex(wine.Stopped, "the limit of 1 MB"), \
                limits.trace(self.log) as log:
            wine.run(["sh", "-c", script, "quick", str(self.log), str(made)],
                     success=made, log=log)
        self.assertTrue(made.exists())
        self.assertFalse(self.log.exists())

    def test_the_time_limit_ends_all_processes_and_says_so(self):
        with self.assertRaisesRegex(wine.Stopped, r"after 0\.5 s, the time limit.*--time-limit"):
            wine.run(driver(self.number), timeout=0.5)
        self.assertTrue(gone(self.number))

    def test_a_program_that_only_does_not_end_has_made_its_object(self):
        made = self.folder / "unit.obj"
        made.write_bytes(b"object")
        self.assertEqual(wine.run(driver(self.number), timeout=0.5, success=made), ("", 0))
        self.assertTrue(gone(self.number))

    def test_an_object_does_not_excuse_a_trace_that_does_not_end(self):
        made = self.folder / "unit.obj"
        made.write_bytes(b"opened")
        with self.assertRaisesRegex(wine.Stopped, "the time limit"), \
                limits.trace(self.log) as log:
            wine.run(driver(self.number, self.log), timeout=0.5, success=made, log=log)
        self.assertTrue(gone(self.number))
        self.assertFalse(self.log.exists())

    def test_a_trace_within_its_limits_is_kept(self):
        with limits.trace(self.log) as log:
            said, rc = wine.run(["sh", "-c", 'echo end > "$1"; echo said', "small",
                                 str(self.log)], log=log)
        self.assertEqual((said, rc, self.log.read_text()), ("said\n", 0, "end\n"))

    def test_the_kernel_bounds_a_compile_that_nobody_watches(self):
        with patch.object(wine, "MORE_BYTES", 0):
            line = wine._bounded(["sh", "-c", 'yes > "$1"', "orphan", str(self.log)],
                                 wine.Log(self.log, 1 << 16), 5)
        subprocess.run(line, timeout=30, stderr=subprocess.DEVNULL)
        self.assertEqual(self.log.stat().st_size, 1 << 16)


#: Runs the driver with a trace, in this process or in two workers.
COMMAND = """
import sys
from pathlib import Path
from gruntz.tool import limits, wine
sys.path.insert(0, {tests!r})
from test_limits import driver
wine.ensure_wineserver = lambda: None

def one(name):
    with limits.trace(Path({folder!r}, name + ".trace")) as log:
        wine.run(driver(Path({folder!r}, name), log.path), timeout=60, log=log)

if not {whole}:                          # a script that only traces
    one("0")
with limits.ended_by_signals():
    if {workers}:
        with limits.pool({workers}) as pool:
            list(pool.map(one, ["0", "1", "2", "3"]))
    else:
        one("0")
"""


class Ended(unittest.TestCase):
    @contextlib.contextmanager
    def command(self, workers: int, whole: bool):
        """(the command, the numbers of what it has started) once every one of
        its compiles writes."""
        with tempfile.TemporaryDirectory() as folder:
            self.folder = Path(folder)
            numbers = [self.folder / str(at) for at in range(workers or 1)]
            script = COMMAND.format(tests=str(Path(__file__).parent), folder=folder,
                                    workers=workers, whole=whole)
            process = subprocess.Popen([sys.executable, "-c", script], start_new_session=True,
                                       env={**os.environ, "PYTHONPATH": str(SCRIPTS)},
                                       stderr=subprocess.DEVNULL)
            try:
                self.assertTrue(until(lambda: all(
                    number.is_file() and number.with_suffix(".trace").is_file()
                    for number in numbers), 30), "the compiles did not start")
                yield process, numbers
            finally:
                process.kill()
                process.wait()
                for number in numbers:
                    if number.is_file() and not gone(number):
                        os.kill(int(number.read_text()), signal.SIGKILL)

    def ends(self, workers: int, signums: list[int], whole: bool = True):
        with self.command(workers, whole) as (process, numbers):
            for signum in signums:
                process.send_signal(signum)
            process.wait(20)
            self.assertTrue(until(lambda: all(map(gone, numbers))))
            self.assertEqual(until(lambda: not list(self.folder.glob("*.trace"))), True)
            # Nothing that was still to do began.
            self.assertEqual(sorted(self.folder.glob("[0-9]")), numbers)

    def test_by_each_signal(self):
        for signum in limits.ENDING:
            for whole in (True, False):
                with self.subTest(signal=signum, whole=whole):
                    self.ends(0, [signum], whole)

    def test_by_a_second_signal_while_the_first_cleans_up(self):
        # timeout(1) sends one to its child and one to the group.
        self.ends(0, [signal.SIGTERM, signal.SIGTERM])

    def test_with_its_workers(self):
        self.ends(2, [signal.SIGTERM])

    def test_with_its_workers_when_it_is_killed(self):
        self.ends(2, [signal.SIGKILL])


class Signals(unittest.TestCase):
    def test_one_that_comes_while_a_program_starts_waits_until_it_can_be_ended(self):
        heard = []
        with patch.object(wine, "_starting", True), patch.object(wine, "_asked", None):
            wine.when_started(lambda: heard.append("now"))
            self.assertEqual(heard, [])
            wine._started()
            self.assertEqual(heard, ["now"])

    def test_what_the_caller_ignores_stays_ignored(self):
        before = signal.signal(signal.SIGHUP, signal.SIG_IGN)
        try:
            with limits.ended_by_signals():
                self.assertEqual(signal.getsignal(signal.SIGHUP), signal.SIG_IGN)
                self.assertNotEqual(signal.getsignal(signal.SIGTERM), signal.SIG_DFL)
        finally:
            signal.signal(signal.SIGHUP, before)
        self.assertEqual(signal.getsignal(signal.SIGTERM), signal.SIG_DFL)


class Options(unittest.TestCase):
    def parsed(self, *argv: str) -> dict:
        parser = argparse.ArgumentParser()
        limits.options(parser)
        with patch.dict(os.environ), contextlib.redirect_stderr(io.StringIO()):
            args = parser.parse_args(argv)
            self.assertEqual(vars(args), {})
            return {name: os.environ.get(name) for name in (limits.TRACE_ENV, limits.TIME_ENV)}

    def test_they_raise_the_limits_of_this_process_and_its_workers(self):
        self.assertEqual(self.parsed("--trace-limit", "1024", "--time-limit", "900"),
                         {limits.TRACE_ENV: "1024", limits.TIME_ENV: "900"})
        with patch.dict(os.environ, {limits.TRACE_ENV: "1024"}), \
                tempfile.TemporaryDirectory() as folder, \
                limits.trace(Path(folder, "x.trace")) as log:
            self.assertEqual(log.most, 1 << 30)

    def test_a_limit_is_above_nothing(self):
        with self.assertRaises(SystemExit):
            self.parsed("--time-limit", "0")


if __name__ == "__main__":
    unittest.main()
