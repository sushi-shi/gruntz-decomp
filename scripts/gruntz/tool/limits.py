"""gruntz.tool.limits - bounds for the compilers that a command starts, and their end.

    with limits.trace(path) as log:          # the trace of one compile
        cl.compile(source, out, flags, log=log)
    with limits.ended_by_signals():          # around a whole command
        with limits.pool(jobs) as pool: ...  # its worker processes

A traced compiler writes as long as it runs, so a trace has a limit on its size
beside the one on the time of every compile. `options` gives a command the
switches that raise them; they stand in the environment, where the worker
processes find them.

A compile runs in a process group of its own, which no signal to the command
reaches. So the command has to end it, and to live long enough for that:
`ended_by_signals` makes an exception of a signal, and `pool` ends its workers.
"""

from __future__ import annotations

import argparse
import contextlib
import ctypes
import multiprocessing
import os
import signal
import threading
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from gruntz.tool import wine

#: Megabytes of one trace, and where another number stands. The largest of
#: a whole unit, with `--colors`, has 7.
TRACE, TRACE_ENV = 256, "GRUNTZ_TRACE_LIMIT"
#: Seconds of one compile. On a machine with ten compiles to a processor, 48
#: traced copies of the largest function take 10, and every function of the
#: largest unit with 64 counts of names takes 100.
TIME, COUNTS_TIME, TIME_ENV = 300, 1200, "GRUNTZ_WINE_TIMEOUT"
ENDING = (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)


class _Raise(argparse.Action):
    """Puts a limit where `trace`, `wine.run` and the workers read it."""

    def __call__(self, parser, namespace, value, option=None):
        if not value > 0:
            parser.error(f"{option} takes a number above 0")
        os.environ[self.const] = f"{value:g}"


def options(parser: argparse.ArgumentParser, *, traces: bool = True,
            seconds: int = TIME) -> None:
    """`--time-limit`, of so many seconds without it, and, for a command that
    traces, `--trace-limit`."""
    os.environ.setdefault(TIME_ENV, str(seconds))
    if traces:
        parser.add_argument("--trace-limit", type=float, action=_Raise, metavar="MB",
                            const=TRACE_ENV, dest=argparse.SUPPRESS,
                            help=f"stop a compile whose trace is larger (default {TRACE})")
    parser.add_argument("--time-limit", type=float, action=_Raise, metavar="SECONDS",
                        const=TIME_ENV, dest=argparse.SUPPRESS,
                        help=f"stop a compile that runs longer (default {seconds})")


@contextlib.contextmanager
def trace(path: Path):
    """The `wine.Log` of a new trace at `path`. A block that fails leaves none,
    nor does one that a signal ends."""
    path.unlink(missing_ok=True)
    try:
        with ended_by_signals():           # a script may have nothing around it
            yield wine.Log(path, int(float(os.environ.get(TRACE_ENV, TRACE)) * 2**20))
    except BaseException:
        path.unlink(missing_ok=True)
        raise


def _interrupt() -> None:
    for signum in ENDING:                 # a second one would stop the cleaning up
        signal.signal(signum, signal.SIG_IGN)
    raise KeyboardInterrupt


@contextlib.contextmanager
def ended_by_signals():
    """SIGTERM and SIGHUP end the block as Ctrl-C does, with an exception that
    passes every `finally`. One that is ignored or handled already stays so."""
    if threading.current_thread() is not threading.main_thread():
        yield
        return
    before = {signum: was for signum in ENDING if (was := signal.getsignal(signum))
              in (signal.SIG_DFL, signal.default_int_handler)}
    for signum in before:
        signal.signal(signum, lambda *_: wine.when_started(_interrupt))
    try:
        yield
    finally:
        for signum, was in before.items():
            signal.signal(signum, was)


def _leave() -> None:
    for signum in ENDING:
        signal.signal(signum, signal.SIG_IGN)
    wine.end_started()
    os._exit(1)


def _worker(parent: int) -> None:
    """A worker ends with its compile when it is told to, and when its parent
    dies. Ctrl-C reaches it too, but the parent decides."""
    signal.signal(signal.SIGINT, signal.SIG_IGN)
    for signum in (signal.SIGTERM, signal.SIGHUP):
        signal.signal(signum, lambda *_: wine.when_started(_leave))
    pr_set_pdeathsig = 1
    ctypes.CDLL(None).prctl(pr_set_pdeathsig, int(signal.SIGTERM))
    if os.getppid() != parent:
        os._exit(1)


@contextlib.contextmanager
def pool(jobs: int):
    """A ProcessPoolExecutor. A block that fails ends its workers at once, with
    what they are compiling."""
    others = set(multiprocessing.active_children())
    made = ProcessPoolExecutor(jobs, initializer=_worker, initargs=(os.getpid(),))
    try:
        yield made
    except BaseException:
        for worker in set(multiprocessing.active_children()) - others:
            worker.terminate()
        raise
    finally:
        made.shutdown(cancel_futures=True)
