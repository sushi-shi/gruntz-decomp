"""gruntz.graph.link - PHASE 2: base objs -> candidate GRUNTZ.EXE + .map.

    python3 -m gruntz.graph.link [--out E] [--objs-dir D] [--res R] [--flat]
                                 [--exact [--kinds K]]

Graph phase 2, opt-in (`ninja candidate` / `gruntz link`): the genuine VC5
link.exe (5.10.7303 - the linker that built retail) run under wine over our
base objects. The deliverable is the `.map`: every function's link-assigned
RVA and its source object, which cross-referenced with the retail RVAs is what
recovers the original build order (intra-TU order = source-definition order,
cross-TU = object link order).

**There is no `/FORCE`, and it must never come back.** It was scaffolding for
the partial-reconstruction era; the tree links with ZERO unresolved externals
and ZERO duplicate symbols, so the link is an ORACLE. `/FORCE` would re-swallow
exactly the defects this phase exists to catch - an unresolved extern (a
fabricated name, a body homed nowhere) and an LNK2005/LNK4006 duplicate (a
symbol the CRT/MFC owns that we also define, or one global defined in two TUs).
It also blocks `/INCREMENTAL` (LNK4075), and retail IS an incremental link. A
link failure here is a FINDING: read the LNK codes and fix the source.

THE LINK LINE IS RETAIL'S. The game's own objects stand on the command line in
the order of `config/retail/link_order.tsv`; the engine is archived with
LIB.EXE and pulled, as retail pulled it. Every library is named explicitly, in
the search order `config/link_archives.tsv` records, because link.exe visits
libraries round-robin in line order and loads members in the order of its
undefined-symbol queue (gruntz.graph.archives has the rules and a replay of
them). That order decides where each library object lands in every section,
which objects get incremental thunks and padding (command-line ones only),
the import descriptor order and the import order inside each DLL. No /ENTRY is
passed: named, the entry point heads the queue and LIBCMT's startup object
arrives first; left to /SUBSYSTEM it is queued after the command-line objects,
where retail has it. The objects' own `-defaultlib:` directives name nothing
that is not already on the line except uuid, libcpmt and MFC's wininet, which
are searched last and load nothing. The import libraries of mss32 and smackw32
are written from the pinned DLLs by gruntz.graph.implib.

THE LINKER SORTS WITH ITS HOST'S QSORT. link.exe imports `qsort` from
MSVCRT.DLL and uses it with comparators that leave ties - the import
contributions of one DLL compare equal, so the order of every IAT, ILT and
hint/name run is whatever that qsort makes of the arrival order. Retail's
tables are what the CRT of the time makes of it (middle-element pivot,
selection sort below nine elements); wine's msvcrt sorts ties differently.
The candidate is therefore linked by a copy of link.exe whose `qsort` import
is bound to `qsort50.dll`, which the stock linker builds from the toolchain's
own LIBCMT.LIB member. `--host-qsort` links with the unmodified linker.

THE LINKER'S CLOCK STANDS AT RETAIL'S LINK SECOND, read from the TimeDateStamp
of retail's header. libfaketime freezes it for link.exe alone, so the image is
a function of its inputs and two links of one tree are byte-identical.
`--host-clock` stamps the present time.

`--exact` IS ANOTHER LINK, never the candidate: the same linker on the same
line reads COPIES of the objects to which config/exact/link-marks.tsv is
applied, and writes build/exe/GRUNTZ.exact.EXE (gruntz.exact,
docs/tooling/exact-link.md).

EVERY LINK IS A FRESH LINK. `/INCREMENTAL:YES` stays on because retail is an
incremental link (the E9 thunk band at the top of .text, the padded IAT, the
separate .idata) and reproducing that layout is the point - but a FIRST
incremental link produces those artifacts just as well as a patched one. What
must not survive is the PATCHING behaviour: with a live `.ilk`, link.exe edits
the previous image instead of building one, and an incremental pass does not
re-bind the `.res` - so a rebuild once emitted a binary with no `.rsrc` at all
(and every MFC dialog is created from a DIALOG resource). A link whose output
depends on what happened to be left on disk is not reproducible, so the prior
image and its incremental database are dropped first.
"""

from __future__ import annotations

import collections
import re
import struct
import sys
from pathlib import Path

from gruntz.core.paths import BUILD, REPO
from gruntz.tool import ToolError
from gruntz.tool.wine import era_tool, frozen_clock, run, winepath

#: The DLL the candidate's linker takes `qsort` from, and where it is kept.
QSORT_DLL = "qsort50.dll"
LINKER_DIR = BUILD / "tool/link510"

def unresolved(output: str) -> set[str]:
    """The DECORATED unresolved-external names in a link log.

    LNK2001 prints a C symbol bare (`_malloc`) but a C++ one as demangled prose
    FOLLOWED by the real name in parentheses. A `(\\S+)` grab therefore collapses
    every C++ blocker into the few distinct first words of that prose, which
    silently hid the entire C++ backlog from the punch list. Take the trailing
    parenthesised name when there is one.
    """
    out = set()
    for ln in output.splitlines():
        m = re.search(r"unresolved external symbol (.*)$", ln)
        if not m:
            continue
        rest = m.group(1).strip()
        paren = re.search(r"\(([^()]+)\)\s*$", rest)
        out.add(paren.group(1) if paren else rest.split()[0])
    return out


def classify(sym: str) -> str:
    """Which link blocker `sym` is - the three buckets that need three fixes."""
    if sym.startswith("__imp_"):
        return "import (no import lib on the line)"
    if sym.startswith("?"):
        return "C++ (undefined method/variable - reconstruction backlog)"
    return "C (undefined free function/variable)"


def has_rsrc(exe: Path) -> bool:
    """True when the PE carries a .rsrc section - read straight out of the
    section table, so the check costs nothing and cannot be skipped."""
    try:
        data = exe.read_bytes()
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        n = struct.unpack_from("<H", data, pe + 6)[0]
        first = pe + 24 + struct.unpack_from("<H", data, pe + 20)[0]
        return any(data[first + i * 40:first + i * 40 + 8].rstrip(b"\0") == b".rsrc"
                   for i in range(n))
    except (OSError, struct.error, IndexError):
        return False


def collect_objs(objs_dir: Path, *, order: Path | None = None,
                 explicit: list[str] = ()) -> list[Path]:
    """The objects to link.

    `order` (one stem or path per line) wins and fixes the command-line order
    too - that is how a hypothesised order is tested; then explicit paths;
    then every manifest-owned `*.obj` in the directory. The manifest filter
    matters: deleting a [[unit]] does not delete its stale object, and a bare
    glob then links the orphan, which surfaces as a phantom LNK2005 against
    the TU that legitimately owns the symbol now - and with no /FORCE that
    FAILS the link and looks like a real identity defect.
    """
    if order is not None:
        objs = []
        for ln in Path(order).read_text().splitlines():
            s = ln.strip()
            if not s or s.startswith("#"):
                continue
            p = Path(s) if Path(s).suffix else objs_dir / f"{s}.obj"
            if not p.exists():
                raise ToolError(f"order entry not found: {s} ({p})")
            objs.append(p)
        return objs
    if explicit:
        return [Path(o) for o in explicit]
    if not objs_dir.is_dir():
        raise ToolError(f"--objs-dir not found: {objs_dir}")
    from gruntz.manifest import units as manifest_units
    owned = {u["unit"] for u in manifest_units()}
    objs, orphans = [], []
    for p in sorted(objs_dir.glob("*.obj")):
        (objs if p.stem in owned else orphans).append(p)
    if orphans:
        print(f"[link] skipping {len(orphans)} orphaned obj(s) with no [[unit]]: "
              + ", ".join(p.name for p in orphans[:6])
              + (" ..." if len(orphans) > 6 else ""))
    return objs


def build_archives(line, out: Path, *, dry_run=False) -> dict[str, Path]:
    """LIB.EXE each archive of the link line; {library name: file}.

    Members go in by retail band start. Their order inside the archive decides
    nothing but which member the directory names for a symbol several of them
    define.
    """
    out_dir = out.with_suffix(".archives")
    out_dir.mkdir(exist_ok=True)
    lib_exe = None if dry_run else era_tool("lib.exe")
    if not dry_run:
        for stale in out_dir.glob("*.lib"):
            stale.unlink()
    made = {}
    for library, members in line.libraries:
        if library.kind != "archive":
            continue
        lib = out_dir / library.name
        rsp = lib.with_suffix(".rsp")
        rsp.write_text(f'/OUT:"{winepath(lib)}"\n'
                       + "\n".join(f'"{winepath(o)}"' for o in members) + "\n")
        made[library.name] = lib
        if dry_run:
            continue
        run(["wine", str(lib_exe), "/NOLOGO", f"@{winepath(rsp)}"],
            cwd=out_dir, success=lib)
        if not lib.exists():
            raise ToolError(f"LIB.EXE failed to build {library.name}")
    if made:
        print(f"[link] {sum(len(m) for _, m in line.libraries)} obj(s) archived "
              f"into {len(made)} librar{'y' if len(made) == 1 else 'ies'} under "
              f"{out_dir.name}/; {len(line.cmdline)} obj(s) on the command line")
    return made


def report_pulls(line, made: dict[str, Path], report: Path, *,
                 explicit_entry: bool, built: bool, era_sort: bool) -> None:
    """Replay the library search and say where it leaves retail's order.
    The archives are read back from disk when this run `built` them; the
    import tables are predicted when the linker sorts as its era did."""
    from gruntz.graph import archives
    state = archives.predict(line, built=made if built else {},
                             explicit_entry=explicit_entry)
    lines, wrong = archives.compare(state, archives.read_order(), set(made))
    report.write_text("\n".join(lines) + "\n")
    if not made:
        verdict = "no archives on this line"
    elif wrong:
        verdict = (f"{len(wrong)} archived unit(s) leave retail's pull order: "
                   + "; ".join(wrong[:4]) + (" ..." if len(wrong) > 4 else ""))
    else:
        verdict = "the archived units are pulled in retail's order"
    print(f"[link] predicted library search: {len(state.pulls)} load(s), {verdict} "
          f"-> {report.name}")
    if era_sort:
        print("[link] " + archives.retail_imports(state))


def _pe(image: bytes) -> tuple[int, int, int]:
    """(optional header, first section header, section count) of a PE image."""
    pe = struct.unpack_from("<I", image, 0x3C)[0]
    if image[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a PE image")
    count = struct.unpack_from("<H", image, pe + 6)[0]
    opt = pe + 24
    return opt, opt + struct.unpack_from("<H", image, pe + 20)[0], count


def _file_offset(image: bytes, rva: int) -> int:
    _opt, first, count = _pe(image)
    for i in range(count):
        vsize, va, rsize, rptr = struct.unpack_from("<IIII", image, first + i * 40 + 8)
        if va <= rva < va + max(vsize, rsize):
            return rptr + rva - va
    raise ValueError(f"rva 0x{rva:x} is in no section")


def import_slot(image: bytes, dll: str, func: str) -> int:
    """RVA of the IAT slot a PE image fills with `dll`!`func`."""
    opt, _first, _count = _pe(image)
    at = _file_offset(image, struct.unpack_from("<I", image, opt + 104)[0])
    while True:
        lookup, _stamp, _chain, name, thunks = struct.unpack_from("<5I", image, at)
        if not name:
            raise ValueError(f"the image does not import {dll}")
        start = _file_offset(image, name)
        if image[start:image.index(b"\0", start)].decode("latin-1").lower() == dll.lower():
            break
        at += 20
    k = 0
    while True:
        entry = struct.unpack_from("<I", image, _file_offset(image, lookup or thunks) + 4 * k)[0]
        if not entry:
            raise ValueError(f"the image does not import {func} from {dll}")
        if not entry & 0x80000000:
            start = _file_offset(image, entry) + 2
            if image[start:image.index(b"\0", start)] == func.encode():
                return thunks + 4 * k
        k += 1


def image_imports(image: bytes) -> list[tuple[str, list[str]]]:
    """[(dll, [import name or #ordinal, ...])] of a PE image: descriptors in
    order, each DLL's imports in IAT order."""
    opt, _first, _count = _pe(image)
    at = _file_offset(image, struct.unpack_from("<I", image, opt + 104)[0])
    out = []
    while True:
        lookup, _stamp, _chain, name, thunks = struct.unpack_from("<5I", image, at)
        if not name:
            return out
        start = _file_offset(image, name)
        names, k = [], 0
        table = _file_offset(image, lookup or thunks)
        while True:
            entry = struct.unpack_from("<I", image, table + 4 * k)[0]
            if not entry:
                break
            if entry & 0x80000000:
                names.append(f"#{entry & 0xFFFF}")
            else:
                text = _file_offset(image, entry) + 2
                names.append(image[text:image.index(b"\0", text)].decode("latin-1"))
            k += 1
        out.append((image[start:image.index(b"\0", start)].decode("latin-1"), names))
        at += 20


def bind_import(image: bytes, slot: int, dll: str, func: str) -> bytes:
    """`image` with one more import descriptor, which makes the loader store
    `dll`!`func` in the IAT slot at RVA `slot`.

    The descriptor goes last, so it overwrites what the slot's original DLL
    put there. The import directory moves into a new section together with
    the descriptor's one-entry lookup table and its two names; the original
    tables are not touched.
    """
    opt, first, count = _pe(image)
    headers = struct.unpack_from("<I", image, opt + 60)[0]
    section_align, file_align = struct.unpack_from("<II", image, opt + 32)
    if first + (count + 1) * 40 > headers:
        raise ValueError("no room for another section header")
    if len(image) % file_align:
        raise ValueError("the image does not end on a file alignment boundary")
    rva, size = struct.unpack_from("<II", image, opt + 104)
    at = _file_offset(image, rva)
    descriptors = bytearray()
    while image[at:at + 20] != b"\0" * 20:
        descriptors += image[at:at + 20]
        at += 20
    base = struct.unpack_from("<I", image, opt + 56)[0]        # SizeOfImage
    lookup = len(descriptors) + 40
    dll_name = lookup + 8
    hint_name = dll_name + len(dll) + 1
    hint_name += hint_name & 1
    body = (bytes(descriptors)
            + struct.pack("<5I", base + lookup, 0, 0, base + dll_name, slot)
            + b"\0" * 20
            + struct.pack("<II", base + hint_name, 0)
            + dll.encode() + b"\0")
    body += b"\0" * (hint_name - len(body)) + b"\0\0" + func.encode() + b"\0"
    raw = -(-len(body) // file_align) * file_align
    out = bytearray(image) + body + b"\0" * (raw - len(body))
    struct.pack_into("<8sIIIIIIHHI", out, first + count * 40, b".bind",
                     len(body), base, raw, len(image), 0, 0, 0, 0, 0x40000040)
    pe = struct.unpack_from("<I", out, 0x3C)[0]
    struct.pack_into("<H", out, pe + 6, count + 1)
    struct.pack_into("<I", out, opt + 56,
                     base + -(-len(body) // section_align) * section_align)
    struct.pack_into("<II", out, opt + 104, base, len(descriptors) + 40)
    return bytes(out)


def era_qsort_linker(work: Path = LINKER_DIR) -> Path:
    """link.exe with `qsort` bound to the CRT of its time; see the module
    docstring. Built once per toolchain; a ToolError when it cannot be."""
    import shutil
    import tempfile
    from gruntz.tool import link as link_tool
    stock = era_tool("link.exe")
    linker, dll, stamp = work / "link.exe", work / QSORT_DLL, work / "stock.txt"
    if linker.exists() and dll.exists() and stamp.exists() \
            and stamp.read_text() == str(stock):
        return linker
    with tempfile.TemporaryDirectory() as tmp:
        fresh = Path(tmp) / QSORT_DLL
        link_tool.link(["/NOLOGO", "/DLL", "/NOENTRY", "/NODEFAULTLIB",
                        "/MACHINE:IX86", f"/OUT:{winepath(fresh)}", "/EXPORT:qsort",
                        "/INCLUDE:_qsort", "libcmt.lib"], cwd=Path(tmp), expect=[fresh])
        if not fresh.exists():
            raise ToolError(f"{QSORT_DLL} was not built")
        image = stock.read_bytes()
        try:
            bound = bind_import(image, import_slot(image, "msvcrt.dll", "qsort"),
                                QSORT_DLL, "qsort")
        except (ValueError, struct.error, IndexError) as exc:
            raise ToolError(f"cannot bind {stock.name}'s qsort: {exc}") from exc
        work.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(fresh, dll)
    linker.write_bytes(bound)
    stamp.write_text(str(stock))
    return linker


def place_preludes(line, objects: list[tuple[Path, str]]) -> None:
    """Put each (object, unit it stands behind) on the command line."""
    for obj, after in objects:
        stems = [p.stem for p in line.cmdline]
        line.cmdline.insert(stems.index(after) + 1, obj)


def prelude_objects(units, *, build: bool = True) -> list[tuple[Path, str]]:
    """[(object, unit it stands behind)] of the sources that make a project's
    precompiled header. Such a source is a file of its project like any other,
    so its object is on the line, although it holds no code and no data; the
    `object_after` of its [pch.*] row in config/units.toml says where. A line
    without that unit is not the project's and gets none. `build=False` names
    the objects without compiling them."""
    import fcntl
    import os
    from gruntz.graph.pch import create_flags, table
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import flag_profiles, load
    from gruntz.tool import cl

    manifest, out = load(), []
    for project, row in table(manifest).items():
        after = row.get("object_after")
        if after not in units:
            continue
        source = REPO / row["source"]
        obj = BUILD / "pch" / f"{project}.{source.stem}.obj"
        out.append((obj, after))
        if not build:
            continue
        profile = next(unit["flags"] for unit in manifest["unit"]
                       if unit.get("pch") == project)
        inputs = [source, *(REPO / h for h in Scanner().headers(row["source"]))]
        obj.parent.mkdir(parents=True, exist_ok=True)
        with open(BUILD / "pch" / ".lock", "w") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            if obj.is_file() and obj.stat().st_mtime >= max(
                    p.stat().st_mtime for p in inputs if p.exists()):
                continue
            staged = obj.with_name(f".{obj.stem}.{os.getpid()}")
            try:
                cl.compile(source, staged.with_suffix(".obj"),
                           [*flag_profiles()[profile],
                            *create_flags(row["header"], staged.with_suffix(".pch"))])
                staged.with_suffix(".obj").replace(obj)
            finally:
                staged.with_suffix(".obj").unlink(missing_ok=True)
                staged.with_suffix(".pch").unlink(missing_ok=True)
    return out


def link_second(image: bytes) -> int:
    """The TimeDateStamp of a PE image: when its linker ran, in UTC seconds."""
    pe = struct.unpack_from("<I", image, 0x3C)[0]
    if image[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a PE image")
    return struct.unpack_from("<I", image, pe + 8)[0]


def retail_clock() -> dict[str, str]:
    """`frozen_clock` at the second retail was linked."""
    from gruntz.core.paths import retail_exe
    try:
        return frozen_clock(link_second(retail_exe().read_bytes()))
    except (OSError, RuntimeError, ValueError, struct.error) as exc:
        raise ToolError(f"retail's link time cannot be read: {exc}") from exc


def candidate(out: Path, objs_dir: Path, *, mapfile: Path | None = None,
              res: Path | None = None, order: Path | None = None,
              explicit: list[str] = (), extra_libs: list[str] = (),
              flat: bool = False, plan: Path | None = None,
              host_qsort: bool = False, host_clock: bool = False,
              incremental: bool = True, base: str = "0x400000", keep_all: bool = True,
              extra_flags: list[str] = (), dry_run: bool = False) -> dict:
    """Link the candidate image; returns {objs, libs, unresolved, duplicates}.

    `flat` keeps every object on the command line (library units after the
    command-line ones, in arrival order); an explicit `order` or object list
    is linked as given, without archives. `dry_run` assembles the response
    file and stops before link.exe - the way to inspect the object order and
    the library line without a linker.
    """
    from gruntz.graph import archives, implib
    from gruntz.tool import link as link_tool

    out = Path(out).resolve()
    mapf = Path(mapfile).resolve() if mapfile else out.with_suffix(".map")
    out.parent.mkdir(parents=True, exist_ok=True)

    objs = collect_objs(Path(objs_dir), order=order, explicit=explicit)
    if not objs:
        raise ToolError("no objects to link")
    libraries = archives.read_plan(plan) if plan else archives.read_plan()
    if order is not None or explicit:
        line = archives.LinkLine(objs, [(library, []) for library in libraries
                                        if library.kind == "toolchain"], [])
    else:
        line = archives.link_line(objs, plan=libraries, flat=flat)
        place_preludes(line, prelude_objects(
            {p.stem for p in line.cmdline}, build=not dry_run))
    for note in line.notes:
        print(f"[link] {note}")
    made = build_archives(line, out, dry_run=dry_run)

    rsp_lines = [
        f"/OUT:{winepath(out)}", f"/MAP:{winepath(mapf)}",
        "/NOLOGO", "/SUBSYSTEM:WINDOWS", f"/BASE:{base}",
        "/INCREMENTAL:YES" if incremental else "/INCREMENTAL:NO",
        # Retail HAS a .reloc (it is why the image is delinkable at all), so it
        # was linked /FIXED:NO. Purely additive: .text/.rdata/.data come out
        # byte-identical either way.
        "/FIXED:NO",
    ]
    if keep_all:
        # Keep EVERY function so the map is complete.
        rsp_lines += ["/OPT:NOREF", "/OPT:NOICF"]
    rsp_lines += list(extra_flags)

    synth = {p.name.lower(): p for p in (implib.on_disk() if dry_run
                                         else implib.ensure_all())}
    libs = list(extra_libs)
    for library, _members in line.libraries:
        libs.append(made.get(library.name)
                    or synth.get(library.name.lower(), library.name))
    rsp_lines += [f'"{winepath(x)}"' if isinstance(x, Path) or Path(x).exists() else x
                  for x in libs]
    rsp_lines += [f'"{winepath(o)}"' for o in line.cmdline]
    if res is not None:
        rsp_lines.append(f'"{winepath(Path(res).resolve())}"')
    objs = line.cmdline
    report_pulls(line, made, out.with_suffix(".pulls.tsv"), built=not dry_run,
                 era_sort=not host_qsort,
                 explicit_entry=any(f.upper().startswith(("/ENTRY", "-ENTRY"))
                                    for f in extra_flags))

    # VC5 link has a short argv limit under wine, hence the response file.
    rsp = out.parent / f"{out.stem}.objs.rsp"
    rsp.write_text("\n".join(rsp_lines) + "\n")
    if dry_run:
        print(f"[link] dry run: {len(objs)} obj(s) + {len(libs)} lib(s) -> {rsp}")
        return {"objs": len(objs), "libs": len(libs), "rsp": rsp,
                "unresolved": [], "duplicates": 0}
    for stale in (out, mapf, out.with_suffix(".ilk")):
        stale.unlink(missing_ok=True)

    linker = None
    if not host_qsort:
        try:
            linker = era_qsort_linker()
        except (ToolError, OSError) as e:
            print(f"[link] linking with the host's qsort, so tied sorts (the "
                  f"import tables) are not retail's: {e}")
    clock = None
    if not host_clock:
        try:
            clock = retail_clock()
        except ToolError as e:
            print(f"[link] linking with the host's clock, so the time stamp is "
                  f"not retail's: {e}")
    logf = out.parent / f"{out.stem}.link.log"
    try:
        output = link_tool.link([f"@{winepath(rsp)}"], cwd=out.parent,
                                expect=[out, mapf], exe=linker, env=clock)
    except ToolError as e:
        logf.write_text(str(e))
        raise
    logf.write_text(output)

    if res is not None and not has_rsrc(out):
        raise ToolError(
            f"{out.name} has no .rsrc although --res {res} was on the link "
            "line. Every MFC dialog is created from a DIALOG resource, so this "
            "binary has no working settings/multiplayer/save screens.")
    if res is None:
        # The image is knowingly incomplete and nothing else says so: the
        # configure-time explanation lives in a generated manifest nobody
        # reads, and the .map - which is what phase 2 is for - is unaffected.
        print(f"[link] no .res on the link line, so {out.name} has NO .rsrc: "
              "every MFC dialog is created from a DIALOG resource, so the "
              "image is a link-ORDER artifact (the .map), not a runnable game.")

    # No /FORCE: an unresolved extern or a duplicate FAILS the link above, so
    # reaching here means both are zero. They are still reported (and asserted)
    # because a silent regression to non-zero would mean the link stopped being
    # an oracle.
    dups = sum(1 for ln in output.splitlines() if "LNK4006" in ln)
    unres = sorted(unresolved(output))
    (out.parent / f"{out.stem}.unresolved.txt").write_text("\n".join(unres) + "\n")
    print(f"[link] {len(objs)} obj(s) + {len(libs)} explicit lib(s) -> {out} "
          f"({out.stat().st_size:,} B) + {mapf.name}")
    print(f"[link] {len(unres)} unresolved external(s), {dups} dup-symbol "
          "warning(s)  (no /FORCE - a real link)")
    for bucket, n in sorted(collections.Counter(
            classify(s) for s in unres).items(), key=lambda kv: -kv[1]):
        print(f"[link]   {n:5d}  {bucket}")
    if unres or dups:
        raise ToolError(f"link is no longer clean: {len(unres)} unresolved, "
                        f"{dups} duplicate(s). Fix the source - never re-add "
                        "/FORCE (see the module docstring).")
    return {"objs": len(objs), "libs": len(libs), "unresolved": unres,
            "duplicates": dups, "exe": out, "map": mapf}


def exact(objs_dir: Path, kinds: str = "", table: Path | None = None,
          **line) -> dict:
    """Link copies of the objects with the told table applied; `line` is what
    `candidate` takes besides. One such link runs at a time: the copies have
    one place."""
    import fcntl
    from gruntz.exact import apply, table as marks_table
    wanted = [kind for kind in kinds.split(",") if kind] or marks_table.KINDS
    if set(wanted) - set(marks_table.KINDS):
        raise ToolError(f"--kinds takes {', '.join(marks_table.KINDS)}")
    try:
        marks = [mark for mark in marks_table.read(table or marks_table.TABLE)
                 if mark.kind in wanted]
    except ValueError as error:
        raise ToolError(str(error)) from error
    apply.COPIES.parent.mkdir(parents=True, exist_ok=True)
    with open(apply.COPIES.parent / ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        return _exact(marks, Path(objs_dir), line)


def _exact(marks, objs_dir: Path, line: dict) -> dict:
    from gruntz.exact import apply, table as marks_table
    stale = apply.copies(marks, objs_dir)
    print(f"[link] exact: {marks_table.counted(marks)} row(s) told in copies "
          f"of the objects under {apply.COPIES.relative_to(REPO)}")
    for mark in stale[:10]:
        print(f"[link] exact: stale, no object has it: {mark.kind} {mark.unit} "
              f"{mark.name}")
    if stale:
        print(f"[link] exact: {len(stale)} stale row(s); `gruntz exact marks "
              "--write` makes the table again")
    return candidate(apply.EXE, apply.COPIES, **line)


def matched(**line) -> dict:
    """Link the exact link's objects with retail's version of every function
    that does not match yet: what differs then is in no function."""
    from gruntz.exact import matched as bodies
    world = bodies.prepare()
    print(f"[link] matched: {world.taken} function(s) with retail's bytes, "
          f"{world.lent} inline function(s) kept where retail keeps them, in "
          f"copies under {bodies.OBJECTS.relative_to(REPO)}")
    for what in world.trouble:
        print(f"[link] matched: {what}")
    return candidate(bodies.EXE, bodies.OBJECTS, **line)


def main() -> int:
    import argparse
    from gruntz import graph
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=REPO / graph.CANDIDATE_EXE)
    ap.add_argument("--map", dest="mapfile", type=Path,
                    help="map path (default: <out> with a .map suffix)")
    ap.add_argument("--objs-dir", type=Path, default=REPO / graph.BASE_DIR)
    ap.add_argument("--obj", action="append", default=[],
                    help="explicit object (repeatable)")
    ap.add_argument("--order", type=Path,
                    help="file listing object stems/paths; linked in that order "
                         "on the command line, without archives")
    ap.add_argument("--res", type=Path, help=".RES for the candidate's resources")
    ap.add_argument("--lib", action="append", default=[],
                    help="extra import/static lib (repeatable)")
    ap.add_argument("--flat", action="store_true",
                    help="keep the library units on the command line too, after "
                         "the game's objects, instead of archiving them")
    ap.add_argument("--plan", type=Path,
                    help="library plan (default config/link_archives.tsv)")
    ap.add_argument("--engine-lib", action="store_true",
                    help="accepted for old command lines: archiving the pulled "
                         "units is the default now")
    ap.add_argument("--host-qsort", action="store_true",
                    help="link with the unmodified link.exe, whose sorts then "
                         "break ties as wine's msvcrt does")
    ap.add_argument("--host-clock", action="store_true",
                    help="stamp the image with the present time instead of "
                         "retail's link second")
    ap.add_argument("--no-incremental", action="store_true",
                    help="/INCREMENTAL:NO - the flat layout. Default is YES "
                         "because retail is an incremental link; use this only "
                         "to isolate that variable")
    ap.add_argument("--base", default="0x400000", help="image base (/BASE)")
    ap.add_argument("--opt-ref", dest="keep_all", action="store_false",
                    help="let the linker strip/fold unreferenced COMDATs")
    ap.add_argument("--exact", action="store_true",
                    help="link copies of the objects to which "
                         "config/exact/link-marks.tsv is applied, to "
                         "build/exe/GRUNTZ.exact.EXE")
    ap.add_argument("--matched", action="store_true",
                    help="link the objects of the last --exact link with "
                         "retail's version of every function that does not "
                         "match yet, to build/exe/GRUNTZ.matched.EXE")
    ap.add_argument("--kinds", default="", metavar="K[,K]",
                    help="with --exact: only these kinds of rows "
                         "(thunk, bss, order, mention)")
    ap.add_argument("--marks", type=Path, metavar="TABLE",
                    help="with --exact: another table")
    ap.add_argument("--dry-run", action="store_true",
                    help="assemble the response file and stop before link.exe")
    ap.add_argument("flags", nargs=argparse.REMAINDER,
                    help="extra link flags after `--`")
    a = ap.parse_args()
    extra = a.flags[1:] if a.flags and a.flags[0] == "--" else a.flags
    if a.exact and (a.order or a.obj or a.flat):
        ap.error("--exact links retail's line: not with --order, --obj or --flat")
    if (a.kinds or a.marks) and not a.exact:
        ap.error("--kinds and --marks belong to --exact")
    if a.matched and (a.exact or a.order or a.obj or a.flat):
        ap.error("--matched follows an --exact link and takes no objects")
    try:
        if a.matched:
            matched(res=a.res, extra_libs=a.lib, plan=a.plan,
                    host_qsort=a.host_qsort, host_clock=a.host_clock,
                    incremental=not a.no_incremental, base=a.base,
                    keep_all=a.keep_all, extra_flags=extra, dry_run=a.dry_run)
            return 0
        if a.exact:
            exact(a.objs_dir, a.kinds, a.marks, res=a.res, extra_libs=a.lib,
                  plan=a.plan, host_qsort=a.host_qsort, host_clock=a.host_clock,
                  incremental=not a.no_incremental, base=a.base,
                  keep_all=a.keep_all, extra_flags=extra, dry_run=a.dry_run)
            return 0
        candidate(a.out, a.objs_dir, mapfile=a.mapfile, res=a.res, order=a.order,
                  explicit=a.obj, extra_libs=a.lib, flat=a.flat, plan=a.plan,
                  host_qsort=a.host_qsort, host_clock=a.host_clock,
                  incremental=not a.no_incremental, base=a.base,
                  keep_all=a.keep_all, extra_flags=extra, dry_run=a.dry_run)
    except (ToolError, OSError) as e:
        print(f"[link] {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
