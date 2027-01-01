"""gruntz.graph.archives - the library side of the retail link line.

    python3 -m gruntz.graph.archives [--plan F] [--link-order F] [--objs-dir D]
                                     [--flat] [--tsv F]

Retail linked the game's own objects on the command line and pulled the
engine from .LIB archives. `config/link_archives.tsv` records the libraries
of that link line in search order and, for each archive of our objects, the
part of retail `.text` its members occupy. This module reads the plan,
assigns the library rows of `config/retail/link_order.tsv` to archives by
their band start (so a renamed or split unit keeps its archive), and replays
link 5.10's library search, which predicts the order in which every object
arrives without running a linker. Run as a module it prints that prediction
against retail's arrival order.

The search, as link 5.10.7303 performs it (the replay reproduces the real
linker's /VERBOSE log load for load):

* Undefined externals form one queue, in the order they first became
  undefined. A `/include:` directive queues its symbol ahead of the object's
  own symbols. The entry point is queued after the command-line objects,
  or first when /ENTRY names it.
* Libraries are visited round-robin: those of the command line in order,
  then each `/defaultlib:` at the position its first directive was met.
  The search ends when a full round loads nothing.
* One visit walks the queue from its head and loads the member defining
  each symbol the library's directory lists. What a loaded member leaves
  undefined joins the tail and is met later in the same walk.

Inside one visit arrivals are therefore in queue order. An arrival that is
older in the queue than the one before it started another visit, which in
one round means another library: that is the evidence the plan's archive
boundaries rest on.

The arrival order also decides the import tables. link.exe qsorts the
`.idata` contributions by the name of the member they came from, so the
contributions of one DLL compare equal and their order is what the sort makes
of the arrival order: `import_tables` applies the qsort of the linker's CRT
to a replay and gives each DLL's imports in IAT order.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from pathlib import Path
import re
import struct

from gruntz.core.paths import REPO, RETAIL
from gruntz.tool import ToolError

PLAN = REPO / "config/link_archives.tsv"
LINK_ORDER = RETAIL / "link_order.tsv"

#: The entry point link.exe assumes for /SUBSYSTEM:WINDOWS.
ENTRY_SYMBOL = "_WinMainCRTStartup"

_EXTERNAL, _WEAK = 2, 105
_WEAK_NOLIBRARY, _WEAK_ALIAS = 1, 3


# --------------------------------------------------------------------------- #
# the measured order and the plan
# --------------------------------------------------------------------------- #
@dataclass(frozen=True)
class Row:
    seq: int
    unit: str
    start: int
    kind: str       # "cmdline" | "lib"


@dataclass(frozen=True)
class Library:
    name: str                               # file name on the link line
    kind: str                               # "toolchain" | "archive"
    spans: tuple[tuple[int, int], ...] = ()
    basis: str = ""
    note: str = ""

    def holds(self, rva: int) -> bool:
        return any(lo <= rva < hi for lo, hi in self.spans)


def read_order(path: Path = LINK_ORDER) -> list[Row]:
    """The banded rows of link_order.tsv in arrival order."""
    rows, seqs, units = [], set(), set()
    for lineno, line in enumerate(Path(path).read_text().splitlines(), 1):
        if line.startswith("#") or not line.strip():
            continue
        fields = line.split("\t")
        if len(fields) < 5:
            raise ToolError(f"{path}:{lineno}: incomplete link order row")
        seq, unit, start, _end, kind = fields[:5]
        if kind == "comdat-owner":
            continue
        try:
            row = Row(int(seq), unit, int(start, 16), kind)
        except ValueError:
            raise ToolError(f"{path}:{lineno}: invalid link order row") from None
        if not unit or kind not in ("cmdline", "lib"):
            raise ToolError(f"{path}:{lineno}: invalid link order row")
        if row.seq in seqs or unit in units:
            raise ToolError(f"{path}:{lineno}: duplicate sequence or unit for {unit}")
        seqs.add(row.seq)
        units.add(unit)
        rows.append(row)
    return sorted(rows, key=lambda r: r.seq)


def read_plan(path: Path = PLAN) -> list[Library]:
    """The link line's libraries in search order."""
    plan, names = [], set()
    for lineno, line in enumerate(Path(path).read_text().splitlines(), 1):
        if line.startswith("#") or not line.strip():
            continue
        fields = line.split("\t") + [""] * 4
        name, kind, spans, basis, note = (f.strip() for f in fields[:5])
        where = f"{path}:{lineno}"
        if not name or kind not in ("toolchain", "archive"):
            raise ToolError(f"{where}: a row is `library<TAB>toolchain|archive"
                            "<TAB>spans<TAB>basis<TAB>note`")
        if name.lower() in names:
            raise ToolError(f"{where}: {name} is listed twice")
        names.add(name.lower())
        parsed = []
        for span in filter(None, (s.strip() for s in spans.split(","))):
            m = re.fullmatch(r"(0x[0-9a-fA-F]+)-(0x[0-9a-fA-F]+)", span)
            if not m or int(m[1], 16) >= int(m[2], 16):
                raise ToolError(f"{where}: bad span {span!r}")
            parsed.append((int(m[1], 16), int(m[2], 16)))
        if (kind == "archive") != bool(parsed):
            raise ToolError(f"{where}: an archive needs spans, a toolchain "
                            "library has none")
        plan.append(Library(name, kind, tuple(parsed), basis, note))
    taken = sorted((lo, hi, lib.name) for lib in plan for lo, hi in lib.spans)
    for (_, hi, a), (lo, _, b) in zip(taken, taken[1:]):
        if lo < hi:
            raise ToolError(f"{path}: the spans of {a} and {b} overlap")
    return plan


@dataclass
class Assignment:
    cmdline: list[str]                      # units on the command line, in order
    members: dict[str, list[str]]           # archive name -> units by band start
    unplaced: list[str] = field(default_factory=list)   # lib rows no span holds


def assign(rows: list[Row], plan: list[Library]) -> Assignment:
    """Place every row: command-line rows in sequence, library rows in the
    archive whose span holds their band start."""
    archives = [lib for lib in plan if lib.kind == "archive"]
    out = Assignment([], {lib.name: [] for lib in archives})
    for row in rows:
        if row.kind == "cmdline":
            out.cmdline.append(row.unit)
            continue
        home = next((lib for lib in archives if lib.holds(row.start)), None)
        if home is None:
            out.unplaced.append(row.unit)
        else:
            out.members[home.name].append(row.unit)
    start = {row.unit: row.start for row in rows}
    for units in out.members.values():
        units.sort(key=start.__getitem__)
    return out


# --------------------------------------------------------------------------- #
# objects and archives, as far as the search reads them
# --------------------------------------------------------------------------- #
@dataclass(frozen=True)
class Module:
    """One loadable object: its external symbols in table order.

    A symbol is (role, name) with role `D` defined here (a section, an
    absolute value or a COMMON), `U` undefined, `W` weak with a library
    search, `A` a weak alias, `N` weak without a library search.
    """
    label: str
    symbols: tuple[tuple[str, str], ...]
    includes: tuple[str, ...] = ()
    defaultlibs: tuple[str, ...] = ()
    #: an import-library member's `.idata$5` contribution: the import's name,
    #: `#ordinal`, or `` for the DLL's null thunk; None for any other object
    imports: str | None = None


def _text(blob: bytes, offset: int) -> str:
    end = blob.find(b"\0", offset)
    return blob[offset:end if end >= 0 else None].decode("latin-1")


def read_module(data: bytes, label: str) -> Module:
    """Parse an i386 COFF object, or one of OLDNAMES' machine-less alias
    objects. Raises ValueError for anything else."""
    if len(data) < 20:
        raise ValueError(f"{label}: too short for a COFF object")
    machine, nsec, _t, symptr, nsym, optsz, _f = struct.unpack_from("<HHIIIHH", data, 0)
    if machine not in (0x14C, 0) or nsec == 0xFFFF:
        raise ValueError(f"{label}: not an i386 COFF object")
    strtab = symptr + nsym * 18
    directives = ""
    thunk = hint_name = None
    for i in range(nsec):
        base = 20 + optsz + i * 40
        size, ptr = struct.unpack_from("<II", data, base + 16)
        if data[base:base + 8] == b".drectve":
            directives += data[ptr:ptr + size].decode("latin-1") + " "
        elif data[base:base + 8] == b".idata$5" and size >= 4:
            thunk = struct.unpack_from("<I", data, ptr)[0]
        elif data[base:base + 8] == b".idata$6":
            hint_name = _text(data, ptr + 2)
    imports = None
    if thunk is not None:
        imports = f"#{thunk & 0xFFFF}" if thunk & 0x80000000 else hint_name or ""
    symbols = []
    i = 0
    while i < nsym:
        at = symptr + i * 18
        raw = data[at:at + 8]
        name = (_text(data, strtab + struct.unpack_from("<I", raw, 4)[0])
                if raw[:4] == b"\0\0\0\0" else raw.rstrip(b"\0").decode("latin-1"))
        value, section, _type, storage, naux = struct.unpack_from("<IhHBB", data, at + 8)
        if storage == _EXTERNAL:
            symbols.append(("D" if section or value else "U", name))
        elif storage == _WEAK:
            search = struct.unpack_from("<I", data, at + 22)[0] if naux else 0
            symbols.append(({_WEAK_NOLIBRARY: "N", _WEAK_ALIAS: "A"}.get(search, "W"),
                            name))
        i += 1 + naux
    quoted = r"(\"[^\"]+\"|\S+)"
    return Module(
        label, tuple(symbols),
        tuple(m.strip('"') for m in re.findall(r"[-/]include:" + quoted, directives, re.I)),
        tuple(m.strip('"') for m in re.findall(r"[-/]defaultlib:" + quoted, directives, re.I)),
        imports)


class Archive:
    """A library as the search sees it: a symbol directory and its members."""

    def __init__(self, name: str, directory: dict[str, object], load):
        self.name = name
        self.directory = directory      # symbol -> member key
        self._load = load
        self._cache: dict[object, Module] = {}

    def member(self, key) -> Module:
        if key not in self._cache:
            self._cache[key] = self._load(key)
        return self._cache[key]

    @classmethod
    def of_modules(cls, name: str, modules: list[Module]) -> "Archive":
        """What LIB.EXE builds from `modules`: a symbol several members
        define is listed for the first of them."""
        directory: dict[str, object] = {}
        for index, module in enumerate(modules):
            for role, symbol in module.symbols:
                if role in ("D", "A"):
                    directory.setdefault(symbol, index)

        def load(index) -> Module:
            module = modules[index]
            return Module(f"{name}({module.label}.obj)", module.symbols,
                          module.includes, module.defaultlibs, module.imports)
        return cls(name, directory, load)

    @classmethod
    def read(cls, path: Path, name: str | None = None) -> "Archive":
        """Parse a COFF archive: its second linker member, else its first."""
        blob = Path(path).read_bytes()
        name = name or Path(path).name
        if blob[:8] != b"!<arch>\n":
            raise ToolError(f"{path} is not a COFF archive")
        linker, longnames, bodies, at = [], b"", {}, 8
        while at + 60 <= len(blob):
            head = blob[at:at + 60]
            member = head[:16].decode("latin-1").rstrip()
            try:
                size = int(head[48:58])
            except ValueError:
                raise ToolError(f"{path}: corrupt member header at {at}") from None
            if member == "/":
                linker.append(blob[at + 60:at + 60 + size])
            elif member == "//":
                longnames = blob[at + 60:at + 60 + size]
            else:
                if member.startswith("/") and member[1:].isdigit():
                    member = _text(longnames, int(member[1:]))
                bodies[at] = (member.rstrip("/"), at + 60, size)
            at += 60 + size + (size & 1)
        directory: dict[str, object] = {}
        if len(linker) >= 2:
            table = linker[1]
            count = struct.unpack_from("<I", table, 0)[0]
            offsets = struct.unpack_from(f"<{count}I", table, 4)
            at = 4 + 4 * count
            nsym = struct.unpack_from("<I", table, at)[0]
            indices = struct.unpack_from(f"<{nsym}H", table, at + 4)
            at += 4 + 2 * nsym
            for index in indices:
                symbol = _text(table, at)
                at += len(symbol) + 1
                directory.setdefault(symbol, offsets[index - 1])
        elif linker:
            table = linker[0]
            nsym = struct.unpack_from(">I", table, 0)[0]
            offsets = struct.unpack_from(f">{nsym}I", table, 4)
            at = 4 + 4 * nsym
            for offset in offsets:
                symbol = _text(table, at)
                at += len(symbol) + 1
                directory.setdefault(symbol, offset)

        def load(offset) -> Module:
            member, start, size = bodies[offset]
            short = re.split(r"[\\/]", member)[-1]
            return read_module(blob[start:start + size], f"{name}({short})")
        return cls(name, directory, load)


# --------------------------------------------------------------------------- #
# the search
# --------------------------------------------------------------------------- #
@dataclass(frozen=True)
class Pull:
    library: str        # the library searched
    member: str         # label of the member loaded
    symbol: str         # the queued symbol it satisfied
    requester: str      # label of the object that queued the symbol


class Search:
    """Pass 1 of link 5.10: the undefined queue and the library rounds."""

    def __init__(self, find_library):
        self._find = find_library       # lower-case file name -> Archive | None
        self.libraries: list[Archive] = []
        self._named: set[str] = set()
        self.defined: set[str] = set()
        self.queue: dict[str, str] = {}     # symbol -> requester, oldest first
        self._searched: set[str] = set()    # weak symbols a library may still define
        self._loaded: set[tuple[str, object]] = set()
        self.pulls: list[Pull] = []
        self.pulled: list[Module] = []      # the member behind each pull
        #: every external name in the order link.exe entered it in its symbol
        #: table (an ordered set); gruntz.verify.thunk_order reads the rest
        self.externals: dict[str, None] = {}

    def add_library(self, name: str) -> None:
        key = name.lower()
        if not key.endswith(".lib"):
            key += ".lib"
        if key in self._named:
            return
        self._named.add(key)
        library = self._find(key)
        if library is not None:
            self.libraries.append(library)

    def want(self, symbol: str, requester: str) -> None:
        if symbol not in self.defined and symbol not in self.queue:
            self.queue[symbol] = requester

    def load(self, module: Module) -> None:
        # link.exe reads the symbol table twice: what the object defines is
        # entered first, then what it refers to (weak externals among it).
        self.externals.update(dict.fromkeys(module.includes))
        for defined in (True, False):
            self.externals.update((symbol, None) for role, symbol in module.symbols
                                  if (role == "D") == defined)
        for symbol in module.includes:
            self.want(symbol, module.label)
        for name in module.defaultlibs:
            self.add_library(name)
        for role, symbol in module.symbols:
            if role in ("D", "A"):
                self.defined.add(symbol)
                self.queue.pop(symbol, None)
                self._searched.discard(symbol)
            elif role == "U":
                self.want(symbol, module.label)
            elif role == "W" and symbol not in self.defined \
                    and symbol not in self.queue:
                self.queue[symbol] = module.label
                self._searched.add(symbol)

    def visit(self, library: Archive) -> int:
        """One walk of the queue against `library`; the number of loads."""
        pending = list(self.queue)
        loads = at = 0
        while at < len(pending):
            symbol = pending[at]
            at += 1
            key = library.directory.get(symbol)
            if key is None or symbol not in self.queue \
                    or (library.name, key) in self._loaded:
                continue
            self._loaded.add((library.name, key))
            module = library.member(key)
            requester = self.queue[symbol]
            known = set(self.queue)
            self.load(module)
            self.pulls.append(Pull(library.name, module.label, symbol, requester))
            self.pulled.append(module)
            loads += 1
            pending += [s for s in self.queue if s not in known]
        return loads

    def run(self) -> list[Pull]:
        at = idle = 0
        while self.libraries and idle < len(self.libraries):
            library = self.libraries[at % len(self.libraries)]
            at += 1
            idle = 0 if self.visit(library) else idle + 1
        return self.pulls

    def unresolved(self) -> list[str]:
        return [s for s in self.queue if s not in self._searched]


def search(cmdline: list[Module], libraries: list[str], find_library, *,
           entry: str = ENTRY_SYMBOL, explicit_entry: bool = False) -> Search:
    """Replay a whole link line."""
    state = Search(find_library)
    for name in libraries:
        state.add_library(name)
    if explicit_entry:
        state.externals[entry] = None
        state.want(entry, "/ENTRY")
    for module in cmdline:
        state.load(module)
    state.externals.setdefault(entry)
    state.want(entry, "(entry point)")
    state.run()
    return state


# --------------------------------------------------------------------------- #
# the import tables
# --------------------------------------------------------------------------- #
def era_qsort(items: list, compare) -> list:
    """`items` sorted in place as the CRT of link 5.10's time sorts: the
    middle element is the pivot, and a run of eight or fewer is selection
    sorted by moving its largest element last. What it does with equal
    elements is what this function exists for."""
    def short(lo: int, hi: int) -> None:
        while hi > lo:
            largest = lo
            for at in range(lo + 1, hi + 1):
                if compare(items[at], items[largest]) > 0:
                    largest = at
            items[largest], items[hi] = items[hi], items[largest]
            hi -= 1

    todo = [(0, len(items) - 1)] if len(items) > 1 else []
    while todo:
        lo, hi = todo.pop()
        while True:
            if hi - lo + 1 <= 8:
                short(lo, hi)
                break
            mid = lo + (hi - lo + 1) // 2
            items[mid], items[lo] = items[lo], items[mid]
            up, down = lo, hi + 1
            while True:
                up += 1
                while up <= hi and compare(items[up], items[lo]) <= 0:
                    up += 1
                down -= 1
                while down > lo and compare(items[down], items[lo]) >= 0:
                    down -= 1
                if down < up:
                    break
                items[up], items[down] = items[down], items[up]
            items[lo], items[down] = items[down], items[lo]
            # the smaller part next, the larger one kept for later
            if down - 1 - lo >= hi - up:
                if lo + 1 < down:
                    todo.append((lo, down - 1))
                if up >= hi:
                    break
                lo = up
            else:
                if up < hi:
                    todo.append((up, hi))
                if lo + 1 >= down:
                    break
                hi = down - 1
    return items


def import_tables(state: Search) -> list[tuple[str, list[str]]]:
    """[(import-library member name, [import or #ordinal, ...])] as link
    5.10 lays the IAT out after the replayed search `state`: DLLs by member
    name, each DLL's imports in the order the sort leaves them."""
    arrivals = []
    for pull, module in zip(state.pulls, state.pulled):
        if module.imports is not None:
            arrivals.append((re.search(r"\(([^()]*)\)$", pull.member)[1], module.imports))
    era_qsort(arrivals, lambda a, b: (a[0] > b[0]) - (a[0] < b[0]))
    tables: dict[str, list[str]] = {}
    for dll, name in arrivals:
        tables.setdefault(dll, [])
        if name:
            tables[dll].append(name)
    return list(tables.items())


def same_slots(tables, reference) -> tuple[int, int]:
    """(slots of `reference` that hold the same import in `tables`, slots of
    `reference`); both are [(dll, [import, ...])], DLL names compared
    without case."""
    ours = {dll.lower(): names for dll, names in tables}
    same = total = 0
    for dll, names in reference:
        got = ours.get(dll.lower(), [])
        total += len(names)
        same += sum(1 for a, b in zip(names, got) if a == b)
    return same, total


# --------------------------------------------------------------------------- #
# a plan against the objects on disk
# --------------------------------------------------------------------------- #
@dataclass
class LinkLine:
    cmdline: list[Path]                         # objects on the command line
    libraries: list[tuple[Library, list[Path]]]     # plan order; members of archives
    notes: list[str]


def link_line(objs: list[Path], *, plan: list[Library] | None = None,
              rows: list[Row] | None = None, flat: bool = False) -> LinkLine:
    """Order `objs` as retail's link line had them.

    Command-line units come first, in sequence. A library unit goes into its
    archive, or with `flat` after the command-line units in arrival order.
    An object without a link_order.tsv row is linked last on the command line
    and named in the notes, as is a library row no archive span holds.
    """
    plan = read_plan() if plan is None else plan
    rows = read_order() if rows is None else rows
    placed = assign(rows, plan)
    by_stem = {p.stem: p for p in objs}
    notes = []
    cmdline = [by_stem[u] for u in placed.cmdline if u in by_stem]
    archived: dict[str, list[Path]] = {}
    if flat:
        cmdline += [by_stem[row.unit] for row in rows
                    if row.kind == "lib" and row.unit in by_stem]
    else:
        for name, units in placed.members.items():
            archived[name] = [by_stem[u] for u in units if u in by_stem]
        stray = [by_stem[u] for u in placed.unplaced if u in by_stem]
        if stray:
            notes.append("library rows outside every archive span, linked on "
                         "the command line: " + ", ".join(p.stem for p in stray))
            cmdline += stray
    known = {row.unit for row in rows}
    unknown = [p for p in objs if p.stem not in known]
    if unknown:
        notes.append("objects without a link_order.tsv row, linked last on the "
                     "command line: " + ", ".join(p.stem for p in unknown))
        cmdline += unknown
    gone = sorted(known - by_stem.keys())
    if gone:
        notes.append("link_order.tsv rows without an object: " + ", ".join(gone))
    libraries = []
    for library in plan:
        if library.kind == "archive":
            members = archived.get(library.name, [])
            if members:
                libraries.append((library, members))
        else:
            libraries.append((library, []))
    return LinkLine(cmdline, libraries, notes)


def read_object(path: Path) -> Module:
    try:
        return read_module(Path(path).read_bytes(), Path(path).stem)
    except (OSError, ValueError, struct.error, IndexError) as exc:
        raise ToolError(f"cannot read the symbols of {path}: {exc}") from exc


def library_dirs() -> list[Path]:
    """Where a library named on the link line is looked up, in order: the
    vendor import libraries, then the linker's own LIB path."""
    from gruntz.core.paths import BUILD
    from gruntz.graph import implib
    return [BUILD / "lib", *implib.lib_dirs()]


def renamed(module: Module, names: dict[str, str]) -> Module:
    """`module` with its references to `names`' keys renamed, or dropped
    where the new name is empty."""
    symbols = tuple((role, names.get(symbol, symbol) if role == "U" else symbol)
                    for role, symbol in module.symbols)
    return Module(module.label, tuple(x for x in symbols if x[1]), module.includes,
                  module.defaultlibs, module.imports)


def predict(line: LinkLine, *, built: dict[str, Path] | None = None,
            dirs: list[Path] | None = None, explicit_entry: bool = False,
            renames: dict[str, dict[str, str]] | None = None) -> Search:
    """Replay `line`. `built` maps an archive name to its file on disk; an
    archive not built yet is modelled from its members, as every archive is
    when `renames` ({unit: {referenced symbol: new name}}) asks what the
    search would do if an object referenced something else."""
    built = {} if renames else built or {}
    renames = renames or {}

    def _module(path: Path) -> Module:
        module = read_object(path)
        return renamed(module, renames[module.label]) \
            if module.label in renames else module
    dirs = library_dirs() if dirs is None else dirs
    own = {library.name.lower(): (library, members)
           for library, members in line.libraries if library.kind == "archive"}
    cache: dict[str, Archive | None] = {}

    def find(key: str) -> Archive | None:
        if key in cache:
            return cache[key]
        found = None
        if key in own:
            library, members = own[key]
            path = built.get(library.name)
            found = (Archive.read(path, library.name) if path else
                     Archive.of_modules(library.name, [_module(p) for p in members]))
        else:
            for d in dirs:
                if d.is_dir():
                    hit = next((p for p in d.iterdir() if p.name.lower() == key), None)
                    if hit:
                        found = Archive.read(hit, key)
                        break
        cache[key] = found
        return found

    return search([_module(p) for p in line.cmdline],
                  [library.name for library, _ in line.libraries], find,
                  explicit_entry=explicit_entry)


def unit_of(member: str) -> str:
    """`DDrawMgr.lib(ddsurface.obj)` -> `ddsurface`."""
    m = re.search(r"\(([^()]*)\)$", member)
    return Path(m[1]).stem if m else member


def compare(state: Search, rows: list[Row], archives: set[str]) -> tuple[list[str], list[str]]:
    """The report rows of a replay, and its disagreements with retail.

    Retail's arrival order of the library units is link_order.tsv's sequence.
    A unit disagrees when the unit pulled before it is not its retail
    predecessor among the units that were pulled at all.
    """
    seq = {row.unit: row.seq for row in rows if row.kind == "lib"}
    pulled = [unit_of(p.member) for p in state.pulls if p.library in archives]
    expected = sorted((u for u in pulled if u in seq), key=seq.__getitem__)
    before = dict(zip(expected[1:], expected))
    lines = ["order\tlibrary\tmember\tsymbol\trequester\tretail_seq\tfinding"]
    wrong, previous = [], None
    for index, pull in enumerate(state.pulls):
        finding, retail = "", ""
        if pull.library in archives:
            unit = unit_of(pull.member)
            if unit in seq:
                retail = str(seq[unit])
                if before.get(unit) != previous:
                    finding = (f"retail pulls it after {before[unit]}" if unit in before
                               else "retail pulls it first")
                    wrong.append(f"{unit} ({finding})")
                previous = unit
            else:
                finding = "no link_order.tsv row"
        lines.append(f"{index}\t{pull.library}\t{pull.member}\t{pull.symbol}\t"
                     f"{pull.requester}\t{retail}\t{finding}")
    missing = sorted(set(seq) - set(pulled), key=seq.__getitem__)
    for unit in missing:
        lines.append(f"\t\t{unit}\t\t\t{seq[unit]}\tnot pulled")
    return lines, wrong + [f"{u} (not pulled)" for u in missing]


def retail_imports(state: Search) -> str:
    """One line: how many IAT slots of retail the replay's import tables fill
    with retail's import."""
    from gruntz.core.paths import retail_exe
    from gruntz.graph.link import image_imports
    try:
        reference = image_imports(Path(retail_exe()).read_bytes())
    except (OSError, RuntimeError, ValueError, struct.error) as exc:
        return f"import tables not compared: {exc}"
    same, total = same_slots(import_tables(state), reference)
    return (f"predicted import tables: {same} of retail's {total} IAT slots hold "
            "retail's import")


def main(argv=None) -> int:
    import argparse
    import sys
    from gruntz import graph
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--plan", type=Path, default=PLAN)
    ap.add_argument("--link-order", type=Path, default=LINK_ORDER,
                    help="arrival order to replay against (default "
                         "config/retail/link_order.tsv)")
    ap.add_argument("--objs-dir", type=Path, default=REPO / graph.BASE_DIR)
    ap.add_argument("--flat", action="store_true",
                    help="every object on the command line, no archives")
    ap.add_argument("--tsv", type=Path, help="write the predicted pulls here")
    ap.add_argument("--rename", action="append", default=[], metavar="UNIT:OLD:NEW",
                    help="replay as if UNIT referenced NEW where it references "
                         "OLD (an empty NEW drops the reference); repeatable")
    a = ap.parse_args(argv)
    renames: dict[str, dict[str, str]] = {}
    for spec in a.rename:
        unit, _, rest = spec.partition(":")
        old, _, new = rest.partition(":")
        if not unit or not old:
            ap.error(f"--rename wants UNIT:OLD:NEW, got {spec!r}")
        renames.setdefault(unit, {})[old] = new
    try:
        rows = read_order(a.link_order)
        plan = read_plan(a.plan)
        known = {row.unit for row in rows}
        objs = [p for p in sorted(a.objs_dir.glob("*.obj")) if p.stem in known]
        line = link_line(objs, plan=plan, rows=rows, flat=a.flat)
        state = predict(line, renames=renames)
    except (ToolError, OSError) as exc:
        print(f"[archives] {exc}", file=sys.stderr)
        return 1
    names = {library.name for library, members in line.libraries if members}
    lines, wrong = compare(state, rows, names)
    for note in line.notes:
        print(f"[archives] {note}")
    units = sum(len(members) for _, members in line.libraries)
    print(f"[archives] {len(line.cmdline)} command-line object(s), {units} unit(s) "
          f"in {len(names)} archive(s), {len(state.pulls)} predicted load(s)")
    if wrong:
        print(f"[archives] {len(wrong)} unit(s) leave retail's pull order:")
        for item in wrong:
            print(f"[archives]   {item}")
    else:
        print("[archives] the archived units arrive in retail's order")
    left = state.unresolved()
    if left:
        print(f"[archives] {len(left)} symbol(s) no library defines: "
              + ", ".join(left[:8]) + (" ..." if len(left) > 8 else ""))
    print("[archives] " + retail_imports(state))
    if a.tsv:
        a.tsv.write_text("\n".join(lines) + "\n")
        print(f"[archives] predicted pulls -> {a.tsv}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
