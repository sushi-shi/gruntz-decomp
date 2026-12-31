"""gruntz.graph.implib - the import libraries the toolchain does not ship.

    python3 -m gruntz.graph.implib            # write every missing library
    python3 -m gruntz.graph.implib --list     # report coverage, write nothing

Retail imports 16 DLLs. Fourteen have an import library in the toolchain: the
Win32 set in `msvc/lib` and DirectX 6 in `dx/Lib`. The two RAD Game Tools
libraries, `mss32` (Miles Sound System) and `smackw32` (Smacker), do not; only
their headers are vendored.

Both DLLs are pinned (nix/runtime.nix, `$GRUNTZ_RUNTIME`), so their libraries
are written from the DLLs' own export tables by gruntz.tool.import_library:
every export, with the hint its place in the DLL gives it, in the unsigned
object format of the linker that made the DLLs. Retail's import table is the
check, not the source: every name and hint it holds for the DLL must come out
of the library.
"""

from __future__ import annotations

import os
import struct
from pathlib import Path

from gruntz.core.paths import BUILD, dxsdk_dir, msvc_dir
from gruntz.core.pe import Pe, image
from gruntz.tool import ToolError, import_library
from gruntz.tool.wine import find_ci

OUT_DIR = BUILD / "lib"


# --------------------------------------------------------------------------- #
# retail's import table
# --------------------------------------------------------------------------- #
def _off(pe: Pe, rva: int) -> int:
    for s in pe.sections:
        if s["va"] <= rva < s["va"] + max(s["vsize"], s["rsize"]):
            return s["rptr"] + rva - s["va"]
    raise ValueError(f"rva 0x{rva:x} is in no section")


def _cstr(pe: Pe, rva: int) -> str:
    off = _off(pe, rva)
    end = pe.data.index(b"\0", off)
    return pe.data[off:end].decode("latin-1")


def import_table(pe: Pe | None = None) -> dict[str, dict[str, int]]:
    """{dll: {hint/name string: hint}} over the whole import directory.

    ORDINAL-only imports carry no name and are skipped - retail imports every
    RAD entry by name, and an ordinal one could not be expressed as a stub
    export anyway (it would need a hand-written .def).
    """
    pe = pe or image()
    d = pe.data
    opt = struct.unpack_from("<I", d, 0x3C)[0] + 24
    rva = struct.unpack_from("<I", d, opt + 96 + 1 * 8)[0]   # DataDirectory[1]
    out: dict[str, dict[str, int]] = {}
    o = _off(pe, rva)
    while True:
        olt, _ts, _fc, nm, fta = struct.unpack_from("<IIIII", d, o)
        if not (olt or nm or fta):
            break
        names: dict[str, int] = {}
        t = _off(pe, olt or fta)
        while True:
            v = struct.unpack_from("<I", d, t)[0]
            if v == 0:
                break
            if not (v & 0x80000000):
                hn = v & 0x7FFFFFFF
                names[_cstr(pe, hn + 2)] = struct.unpack_from("<H", d, _off(pe, hn))[0]
            t += 4
        out[_cstr(pe, nm)] = names
        o += 20
    return out


# --------------------------------------------------------------------------- #
# what the toolchain already covers
# --------------------------------------------------------------------------- #
def lib_dirs() -> list[Path]:
    """DX6 first, then VC5 - the precedence init_prefix writes into wine's LIB."""
    dirs = []
    for root, sub in ((dxsdk_dir, "Lib"), (msvc_dir, "lib")):
        try:
            dirs.append(root() / sub)
        except RuntimeError:
            continue          # outside `nix develop`: that half is uncovered
    return [d for d in dirs if d.is_dir()]


def toolchain_lib(stem: str) -> Path | None:
    for d in lib_dirs():
        hit = find_ci(d, f"{stem}.lib")
        if hit:
            return hit
    return None


def survey() -> list[tuple[str, dict[str, int], Path | None]]:
    """[(dll, {name: hint}, existing_lib_or_None)] over retail's imports."""
    return [(dll, names, toolchain_lib(Path(dll).stem))
            for dll, names in import_table().items()]


# --------------------------------------------------------------------------- #
# the missing libraries
# --------------------------------------------------------------------------- #
def runtime_dll(dll: str) -> Path:
    """The vendor's own `dll`, pinned by nix/runtime.nix."""
    root = os.environ.get("GRUNTZ_RUNTIME")
    if not root:
        raise ToolError(f"GRUNTZ_RUNTIME is not set, so {dll} cannot be read for "
                        "its import library - run inside `nix develop`")
    hit = find_ci(Path(root), dll)
    if hit is None:
        raise ToolError(f"no {dll} under {root}: nix/runtime.nix does not pin it, "
                        "and the toolchain has no import library for it")
    return hit


def disagreements(exports: import_library.Exports, dll: str,
                  hints: dict[str, int]) -> list[str]:
    """What retail imports from `dll` that the library would not give it."""
    out = [] if exports.dll == dll else [
        f"the DLL calls itself {exports.dll}, retail imports {dll}"]
    index = {name: hint for hint, name in enumerate(exports.names)}
    return out + [f"{name}: retail has hint {hint}, the DLL {index.get(name, 'no such export')}"
                  for name, hint in hints.items() if index.get(name) != hint]


def synthesize(dll: str, hints: dict[str, int], out_dir: Path = OUT_DIR,
               verbose: bool = True) -> Path:
    """Write `<out_dir>/<stem>.lib` for `dll`; returns its path."""
    try:
        exports = import_library.dll_exports(runtime_dll(dll))
    except (OSError, ValueError) as error:
        raise ToolError(f"{dll}: {error}") from error
    wrong = disagreements(exports, dll, hints)
    if wrong:
        raise ToolError(f"{dll} is not the DLL retail was linked for: "
                        + "; ".join(wrong[:4]))
    path = import_library.write(exports, out_dir / f"{Path(dll).stem}.lib")
    if verbose:
        print(f"[implib] {dll}: {len(exports.names)} export(s), {len(hints)} of them "
              f"imported by retail with the same hints -> {path}")
    return path


def on_disk(out_dir: Path = OUT_DIR) -> list[Path]:
    """The libraries already written, for a run that must not write any (a
    dry-run link)."""
    return [out_dir / f"{Path(dll).stem}.lib"
            for dll, _names, existing in survey()
            if not existing and (out_dir / f"{Path(dll).stem}.lib").exists()]


def ensure_all(out_dir: Path = OUT_DIR, verbose: bool = True) -> list[Path]:
    """Write every import library the toolchain lacks; returns their paths."""
    return [synthesize(dll, hints, out_dir, verbose)
            for dll, hints, existing in survey() if not existing]


def main() -> int:
    import argparse
    import sys
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", action="store_true",
                    help="report which imported DLLs have a library; write nothing")
    ap.add_argument("--out-dir", type=Path, default=OUT_DIR)
    a = ap.parse_args()
    try:
        if a.list:
            for dll, names, existing in survey():
                where = existing or "** none in the toolchain: written from the DLL **"
                print(f"{dll:16s} {len(names):4d} import(s)  {where}")
            return 0
        libs = ensure_all(a.out_dir)
    except (ToolError, RuntimeError) as e:
        print(f"[implib] {e}", file=sys.stderr)
        return 1
    except OSError as e:
        print(f"[implib] cannot read the retail image, whose import table says "
              f"which libraries are missing: {e}", file=sys.stderr)
        return 1
    print(f"[implib] {len(libs)} import librar{'y' if len(libs) == 1 else 'ies'} "
          f"in {a.out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
