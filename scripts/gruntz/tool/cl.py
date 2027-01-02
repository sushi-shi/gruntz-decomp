"""gruntz.tool.cl - the era compiler.

    gruntz tool cl --out <obj> --src <src> -- /nologo /c /O2 /MT

In-process (same function):
    from gruntz.tool import cl
    cl.compile(src, obj, ["/nologo", "/c", "/O2", "/MT"])

ninja rule lines invoke `python3 -m gruntz.tool.cl` directly - the exact
interpreter+module with no wrapper dispatch; the umbrella `gruntz tool cl`
forwards to the same main().

System headers/libs come from the wine registry INCLUDE/LIB (init_prefix);
repo-local include/ and vendor/<sdk>/ dirs are passed as /I so
`#include <Module/Foo.h>` and the vendored SDK headers resolve. Wine spews
unrelated noise and can return a non-cl exit code, so the success signal is
the produced .obj, never the return code alone.

AN OBJECT IS A FUNCTION OF THE SOURCE. cl writes the second of the compile
into the name of an unnamed namespace, so its clock stands at CLOCK; and it
orders vtables and type records by addresses that the length of every path
moves (docs/vc5/comdat-order.md), so the checkout is always drive G:
(gruntz.worktree) and the temporary files always go to TEMP.
"""

from __future__ import annotations

import re
from pathlib import Path

from gruntz.core.paths import INCLUDE, VENDOR
from gruntz.tool import ToolError
from gruntz.tool.wine import Log, boot, era_tool, frozen_clock, run, winepath

#: Where cl's clock stands: the second in the PE header of retail's
#: GRUNTZ.EXE, 1998-12-05 00:26:55 UTC.
CLOCK = 912817615
#: Where cl writes the files it hands from pass to pass. Wine's default has
#: the name of the user in it.
TEMP = r"C:\windows\temp"


def repo_include_flags() -> list[str]:
    dirs = []
    if INCLUDE.is_dir():
        dirs.append(INCLUDE)
    if VENDOR.is_dir():
        dirs += sorted(d for d in VENDOR.iterdir() if d.is_dir())
    return [f"/I{winepath(d)}" for d in dirs]


def command(src: Path | str, out: Path | str, flags: list[str], *,
            extra_includes: list[Path] = ()) -> list[str]:
    """What runs cl on one TU: with the clock and the TMP of CLOCK and TEMP."""
    src, out = Path(src).resolve(), Path(out).resolve()
    line = [winepath(era_tool("cl.exe")), *repo_include_flags(),
            *[f"/I{winepath(d)}" for d in extra_includes],
            *flags, f"/Fo{winepath(out)}", winepath(src)]
    for word in line:
        if re.search(r'[\s&|<>^"%]', word):
            raise ToolError(f"cl cannot be told {word!r}: its line goes "
                            "through cmd.exe, which would read it differently")
    return clocked(["cmd", "/c", f"set TMP={TEMP}&&" + " ".join(line)])


def clocked(argv: list[str]) -> list[str]:
    """A Windows program under wine with its clock at CLOCK."""
    return ["env", *(f"{k}={v}" for k, v in frozen_clock(CLOCK).items()), "wine", *argv]


def compile(src: Path | str, out: Path | str, flags: list[str], *,
            extra_includes: list[Path] = (), timeout: float | None = None,
            log: Log | None = None) -> str:
    """Compile one TU; return cl's output. Raises ToolError without an .obj.
    `log` is what a traced compiler writes (gruntz.tool.limits)."""
    src, out = Path(src).resolve(), Path(out).resolve()
    if not src.exists():
        raise ToolError(f"source missing: {src}")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)

    # Wine gives a program the TMP of the registry, whatever ours is, so a
    # shell sets it. A prefix's own setting may be anything.
    argv = command(src, out, flags, extra_includes=extra_includes)
    boot()
    output, rc = run(argv, cwd=out.parent, timeout=timeout, success=out, log=log)
    if not out.exists():
        tail = "\n".join(output.strip().splitlines()[-12:]) or "(cl said nothing)"
        if not re.search(r"\b(error|fatal)\b", output, re.I):
            # cl naming no diagnostic at all means the object did not survive
            # rather than fail to compile - the output tree moved, filled up,
            # or another writer removed it.
            tail += (f"\n(cl reported no error; {out} simply is not there - "
                     "check the output tree, not the source)")
        raise ToolError(f"cl produced no object for {src.name} (rc={rc}):\n{tail}")
    return output


def main() -> int:
    import argparse
    import sys
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", required=True)
    ap.add_argument("--src", required=True)
    ap.add_argument("flags", nargs=argparse.REMAINDER)
    a = ap.parse_args()
    flags = a.flags[1:] if a.flags and a.flags[0] == "--" else a.flags
    try:
        compile(a.src, a.out, flags)
    except (ToolError, OSError) as e:
        print(f"[cl] {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
