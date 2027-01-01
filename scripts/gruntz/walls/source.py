"""Label the compared candidate with VC5's classic COFF /Z7 line records.

As in HoMM3's sema diff, compile a separate debug object. Only attach its
lines after checking the actual normalized code and ordered relocations.
Nothing from this compilation enters the matching build. A trial
(gruntz.graph.trial) is labelled from its own files the same way.
"""

from __future__ import annotations

from bisect import bisect_right
import re
import struct
import tempfile
from pathlib import Path, PureWindowsPath

from gruntz import manifest, names_in_front
from gruntz.compare.canonicalize import CoffObject, SYMBOL_SIZE, Symbol, canonicalize_coff
from gruntz.core.paths import BUILD, REPO
from gruntz.graph.scan import Scanner
from gruntz.tool import cl
from gruntz.walls.semdiff import Line, table_start


def _function(obj: CoffObject, name: str) -> Symbol:
    hits = [s for s in obj.symbols.values()
            if s.name == name and s.typ == 0x20 and s.storage_class in (2, 3)
            and 0 < s.section <= len(obj.sections)
            and obj.sections[s.section - 1].characteristics & 0x20]
    if len(hits) != 1:
        raise ValueError(f"expected one code definition of {name}, found {len(hits)}")
    return hits[0]


def _signature(obj: CoffObject, name: str) -> tuple:
    """Compare the entire code contribution, including switch data and addends."""
    symbol = _function(obj, name)
    sec = obj.sections[symbol.section - 1]
    code = obj.section_bytes(sec)
    if not sec.raw_offset or not 0 <= symbol.value < len(code) or len(code) != sec.raw_size:
        raise ValueError(f"invalid code extent for {name}")
    refs = tuple((r.site, r.typ, obj.symbols[r.symbol_index].name)
                 for r in obj.relocations if r.section == sec.index)
    return symbol.value, code, refs


def _aux(obj: CoffObject, symbol: Symbol) -> bytes:
    if not symbol.aux_count:
        raise ValueError(f"missing auxiliary record for {symbol.name}")
    start = symbol.offset + SYMBOL_SIZE
    return obj.data[start:start + SYMBOL_SIZE * symbol.aux_count]


def line_records(obj: CoffObject, name: str) -> tuple[str, int, list[tuple[int, int]]]:
    """Return the owning .file, .bf line and explicit (offset, line) records."""
    fn = _function(obj, name)
    sec = obj.sections[fn.section - 1]
    owner = next((s for s in reversed(obj.symbols.values())
                  if s.index < fn.index and s.storage_class == 103 and s.name == ".file"), None)
    if owner is None:
        raise ValueError(f"no .file for {name}")
    filename = _aux(obj, owner).split(b"\0", 1)[0].decode("latin1")
    tag, size = struct.unpack_from("<II", _aux(obj, fn))
    begin = obj.symbols.get(tag)
    if not begin or begin.name != ".bf" or begin.section != fn.section:
        raise ValueError(f"no .bf for {name}")
    first = struct.unpack_from("<H", _aux(obj, begin), 4)[0]
    table, count = struct.unpack_from("<IxxH", obj.data, sec.header_offset + 28)
    if not table or not count or table + count * 6 > obj.symbol_offset:
        raise ValueError(f"missing or truncated /Z7 line table for {name}")
    if not size or fn.value + size > sec.raw_size:
        raise ValueError(f"invalid /Z7 function size for {name}")
    active = False
    rows = []
    for value, delta in struct.iter_unpack("<IH", obj.data[table:table + count * 6]):
        if not delta:  # Zero introduces the symbol index for the following rows.
            active = value == fn.index
        elif active:
            offset = value - fn.value
            if not 0 <= offset < size:
                raise ValueError(f"/Z7 line outside {name} at {offset:#x}")
            # A #line control on VC5 emits 0x7fff for a return to the .bf line.
            rows.append((offset, first + (0 if delta == 0x7fff else delta)))
    if not rows:
        raise ValueError(f"no /Z7 statement records for {name}")
    return filename, first, rows


def _drive_path(folder: Path) -> PureWindowsPath:
    """The folder as cl was given it: below the drive of the checkout, or Z:."""
    from gruntz.tool import ToolError
    from gruntz.tool.wine import winepath
    try:
        return PureWindowsPath(winepath(folder))
    except ToolError:                      # no wine prefix here
        return PureWindowsPath("Z:" + folder.as_posix())


def _owner(filename: str, source: str, work: Path | None = None) -> str:
    """A retained header body may have a different .file than its caller. The
    files of a trial lie below `work` as they do in the tree."""
    path, allowed = PureWindowsPath(filename), [source]
    if path.is_absolute():
        roots = [_drive_path(folder) for folder in (work, REPO) if folder]
        root = next((r for r in roots if path.is_relative_to(r)), None)
        if root is None:
            raise ValueError(f"/Z7 file {filename!r} is not below the checkout")
        path = path.relative_to(root)
    if path != PureWindowsPath(source):
        scanner = Scanner()
        allowed = scanner.headers(source)
        if work is not None:               # its files can include others
            placed = [str(p.relative_to(work)) for p in (work / "include").rglob("*.h")]
            allowed = {*allowed, *placed, *(
                header for rel in (source, *placed)
                for header in scanner.headers(str((work / rel).relative_to(REPO))))}
    matches = [dep for dep in allowed if PureWindowsPath(dep) == path]
    if len(matches) != 1 or not (REPO / matches[0]).resolve().is_relative_to(REPO):
        raise ValueError(f"/Z7 file {filename!r} is not a unique dependency of {source}")
    return matches[0]


def verified_lines(debug: bytes, base: bytes, name: str, source: str,
                   work: Path | None = None) -> dict[int, list[str]]:
    """Use the project's existing identities for volatile labels on both sides.
    `work` holds the files of a trial."""
    filename, begin, records = line_records(CoffObject(debug), name)
    normalized = CoffObject(canonicalize_coff(debug).data)
    if _signature(normalized, name) != _signature(CoffObject(base), name):
        raise ValueError("the /Z7 code or relocations differ from the compared object"
                         " (refresh the pair with gruntz match)")
    owner = _owner(filename, source, work)
    place = next(folder / owner for folder in (work, REPO)
                 if folder and (folder / owner).is_file())
    text = place.read_text(errors="replace").splitlines()
    labels: dict[int, list[str]] = {}
    if not 1 <= begin <= len(text):
        raise ValueError(f"/Z7 opening line {begin} outside {owner}")
    if not any(off == 0 for off, _ in records):
        labels[0] = [f"{owner}:{begin}  [entry] {text[begin - 1].strip()}"]
    for off, line in records:
        if not 1 <= line <= len(text):
            raise ValueError(f"/Z7 line {line} outside {owner}")
        label = f"{owner}:{line}  {text[line - 1].strip()}"
        if label not in labels.setdefault(off, []):
            labels[off].append(label)
    return labels


def load(unit: str, name: str, base: Path, made=None) -> dict[int, list[str]]:
    """The lines of a function in the unit's source, or in the trial `made`."""
    spec = manifest.by_unit()[unit]
    flags = manifest.flag_profiles()[spec["flags"]]
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="source-lines-") as directory:
        obj = Path(directory) / (unit + ".obj")
        if made is not None:
            from gruntz.graph.trial_names import renamed
            from gruntz.walls.inline_trace import trial_flags
            cl.compile(made.source, obj, [*trial_flags(made), "/Z7"])
            return verified_lines(renamed(obj.read_bytes(), made.names), base.read_bytes(),
                                  name, spec["source"], made.work)
        # cl takes the project's image without debug records (C4650) and
        # writes the same code from it.
        from gruntz.graph import pch
        cl.compile(REPO / spec["source"], obj,
                   [*flags, *names_in_front.cl_flags(unit), "/Z7",
                    *pch.ensure(unit, names_in_front=names_in_front.told(unit))])
        return verified_lines(obj.read_bytes(), base.read_bytes(), name, spec["source"])


def first_difference(base: bytes, target: bytes, brel: dict, trel: dict) -> int | None:
    """Offsets still correspond before the first differing byte or reference."""
    common = min(len(base), len(target))
    byte = next((i for i, (a, b) in enumerate(zip(base, target)) if a != b), common)
    ref = min((off for off in brel.keys() | trel.keys() if brel.get(off) != trel.get(off)),
              default=common)
    first = min(byte, ref)
    return None if first == len(base) == len(target) else first


def listing(asm: str, relocs: dict, labels: dict[int, list[str]], first: int | None,
            full: bool, size: int, name: str) -> list[str]:
    """Show the instruction containing the differing operand and its context."""
    rows, insns = [], []
    sites = sorted(relocs)
    for line in asm.splitlines():
        match = re.match(r"^\s*([0-9a-f]+):\t[^\t]+\t(\S.*)", line)
        if match:
            rows.append((int(match[1], 16), line.strip(), " ".join(match[2].split())))
    pos = 0
    for i, (off, _, body) in enumerate(rows):
        stop = rows[i + 1][0] if i + 1 < len(rows) else size
        refs = []
        while pos < len(sites) and sites[pos] < stop:
            refs.append(relocs[sites[pos]][0])
            pos += 1
        insns.append(Line(off, body, refs[0] if refs else None))
        if refs:
            rows[i] = off, rows[i][1] + "  ; " + ", ".join(refs), body
    cut = table_start(insns, name)
    if cut is not None:
        rows = [row for row in rows if row[0] < cut]
        rows.append((cut, f"{cut:x}: [switch data, {size - cut} bytes]", ""))
    if first == size:
        rows.append((size, f"{size:x}: [end of function]", ""))
    focus = max((i for i, (off, _, _) in enumerate(rows)
                 if first is not None and off <= first), default=0)
    start, end = (0, len(rows)) if full else (max(0, focus - 5), min(len(rows), focus + 6))
    result = []
    offsets = sorted(labels)
    previous = None
    for i in range(start, end):
        off, line, body = rows[i]
        index = bisect_right(offsets, off)
        active = offsets[index - 1] if index else None
        if body and active is not None and active != previous:
            result.extend(f"    ; {label}" for label in labels[active])
        previous = active
        marker = ">>" if i == focus and first is not None else "  "
        result.append(f"  {marker} {line}")
    return result
