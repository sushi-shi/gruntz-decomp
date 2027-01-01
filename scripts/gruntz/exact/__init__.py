"""gruntz exact - the link that is told what no source says yet.

    gruntz exact marks [--write] [--kinds K] [--source]
                                the table config/exact/link-marks.tsv: check
                                it, make it again, or list what it cannot say
    gruntz link --exact [KINDS] link copies of the objects with the table
                                applied, to build/exe/GRUNTZ.exact.EXE
    gruntz link --matched       the same with retail's version of every function
                                that does not match yet: what else differs?
    gruntz verify link-tier --segments --exact
                                how far that image is from retail

`gruntz link` is the stock linker with nothing but our objects, and stays the
measure of the source. The exact link asks another question: with the order of
the jump table, of the uninitialised variables and of the sections told, what
still differs? Structure that is recovered goes into the source and shortens
the table; what only fits the bytes goes into the table, never into the
source. docs/tooling/exact-link.md.
"""

from __future__ import annotations

import sys


def main(argv: list[str] | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv[:1] == ["marks"]:
        from gruntz.exact.marks import main as marks
        return marks(argv[1:])
    print(__doc__.split("\n\n", 2)[1], file=sys.stderr)
    return 0 if argv[:1] in (["-h"], ["--help"]) else 2
