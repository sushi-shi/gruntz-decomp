"""gruntz.graph.inputs - what an object, an image and a fragment are made from.

Each result of a compiler gets one digest of everything that decides it:

    image     a project's precompiled header: the closure of its source and
              the flags
    object    the closure of the unit's source, the flags, the counts its
              functions are told, the image's digest, and how cl is told the
              checkout's own path
    fragment  the closure, the compilation-database flags and the tools of
              the label extraction

with, in every one, the pinned toolchain and the text of the modules that run
it. Contents are digested, never time stamps, and a path inside the checkout
counts as its path inside the checkout, so two worktrees that hold the same
sources compute the same digest. gruntz.core.store finds results by it, and
`stale` asks it whether what lies in build/ is what this tree would make.

The closure is the include scan of gruntz.graph.scan plus all of vendor/,
which sources include through /I and the scan does not resolve. It reads more
than the compiler does (it ignores #if), so a digest can move without reason
but never stay when a file that matters moved.

An object holds the spelling of its source's path, and cl 5.0 orders some of
its symbols by heap addresses that move with the length of that path. So the
spelling is part of the digest. In a worktree with its own Wine prefix the
checkout is drive G: (gruntz.worktree) and the spelling is the same everywhere.
"""

from __future__ import annotations

import functools
import hashlib
import os
from pathlib import Path

from gruntz import graph
from gruntz.core import store
from gruntz.core.paths import REPO
from gruntz.graph.scan import Scanner

#: Modules whose text decides an object.
CL_TOOLS = ("graph/cc.py", "graph/pch.py", "tool/cl.py", "tool/wine.py",
            "names_in_front/compiler.py")
#: Modules whose text decides a claim fragment.
LABEL_TOOLS = ("retail_labels/source.py", "retail_labels/fragments.py",
               "tool/clang.py", "graph/compdb.py", "core/coff.py", "core/pe.py",
               "core/tsv.py", "core/msvc_names.py")
#: One file per output with the digest it was made under.
RECEIPTS = "build/gen/receipts"
SCRIPTS = Path(__file__).resolve().parents[1]


class Inputs:
    """Digests over one reading of the tree. Files are read once, so an
    instance is for one moment: a long-running caller makes a new one."""

    def __init__(self, repo: Path = REPO):
        self.repo = Path(repo)
        self._scanner = Scanner()
        self._files: dict[str, str] = {}
        self._vendor: str | None = None

    def file(self, rel: str) -> str:
        if rel not in self._files:
            try:
                data = (self.repo / rel).read_bytes()
                self._files[rel] = hashlib.sha256(data).hexdigest()
            except OSError:
                self._files[rel] = "-"
        return self._files[rel]

    def vendor(self) -> str:
        if self._vendor is None:
            files = sorted(str(p.relative_to(self.repo))
                           for p in (self.repo / "vendor").rglob("*") if p.is_file())
            self._vendor = store.key([(f, self.file(f)) for f in files])
        return self._vendor

    def closure(self, source: str) -> str:
        """A source, every project header it reaches, and vendor/."""
        files = [source, *self._scanner.headers(source)]
        return store.key([(f, self.file(f)) for f in files], self.vendor())


def relative(path: Path | str, repo: Path = REPO) -> str | None:
    """`path` inside the checkout, or None."""
    path = Path(path)
    if not path.is_absolute():
        return os.path.normpath(path)
    try:
        return str(path.relative_to(repo))
    except ValueError:
        try:
            return str(path.resolve().relative_to(Path(repo).resolve()))
        except ValueError:
            return None


@functools.cache
def tools(names: tuple[str, ...]) -> str:
    return store.key([(name, (SCRIPTS / name).read_bytes()) for name in names
                      if (SCRIPTS / name).is_file()])


@functools.cache
def toolchain() -> tuple:
    """The pinned compiler: its store paths, and the size and time of its
    programs for a toolchain that was unpacked by hand."""
    from gruntz.core.paths import msvc_dir
    out: list = [os.environ.get("MSVC_DIR"), os.environ.get("DXSDK_DIR")]
    try:
        programs = sorted((msvc_dir() / "bin").iterdir())
    except (RuntimeError, OSError):
        return tuple(out)
    for path in programs:
        stat = path.stat()
        out.append((path.name, stat.st_size, int(stat.st_mtime)))
    return tuple(out)


def image_key(source: str, header: str, flags: list[str],
              inputs: Inputs | None = None) -> str:
    """The digest of a project's precompiled header."""
    from gruntz.tool.wine import winepath
    inputs = inputs or Inputs()
    return store.key("image", tools(CL_TOOLS), toolchain(), winepath(REPO),
                     header, flags, inputs.closure(source))


def object_key(source: Path | str, flags: list[str], *, told: dict | None = None,
               pch: tuple[str, str] | None = None,
               inputs: Inputs | None = None) -> str | None:
    """The digest of a unit's object, or None for a source outside the tree.

    `pch` is (header, digest of the image), or (graph.pch.AUTO, "") for /YX.
    """
    from gruntz.tool.wine import winepath
    rel = relative(source, REPO)
    if rel is None or rel.startswith(("..", "build/")):
        return None
    inputs = inputs or Inputs()
    return store.key("object", tools(CL_TOOLS), toolchain(), winepath(REPO),
                     winepath(REPO / rel), flags, sorted((told or {}).items()), pch,
                     inputs.closure(rel))


def fragment_key(unit: str, source: str, flags: list[str] | None,
                 obj: bytes | None, inputs: Inputs | None = None) -> str:
    """The digest of a unit's claim fragment. `obj` is the unit's object when
    the extraction reads it (the DATA_COMPGEN pins), else None."""
    inputs = inputs or Inputs()
    home = str(REPO)
    return store.key("fragment", tools(LABEL_TOOLS), toolchain(),
                     [os.environ.get(n) for n in ("GRUNTZ_CLANG", "LIBCLANG_PATH",
                                                  "GRUNTZ_EXE")],
                     unit, source,
                     None if flags is None else [f.replace(home, "@") for f in flags],
                     None if obj is None else hashlib.sha256(obj).hexdigest(),
                     inputs.closure(source))


# --------------------------------------------------------------------------- #
# receipts
# --------------------------------------------------------------------------- #
def receipt(output: Path | str) -> Path:
    """Where the digest of one output under build/ is written down."""
    output = Path(output)
    return REPO / RECEIPTS / output.parent.name / output.name


def sign(output: Path, key: str | None) -> None:
    """Note what `output` was made from, and its own content with it."""
    place = receipt(output)
    if key is None:
        place.unlink(missing_ok=True)
        return
    place.parent.mkdir(parents=True, exist_ok=True)
    text = f"{key} {hashlib.sha256(output.read_bytes()).hexdigest()}\n"
    fresh = place.with_name(f".{place.name}.{os.getpid()}")
    fresh.write_text(text)
    fresh.replace(place)


def signed(output: Path, key: str) -> bool:
    """Whether `output` is the file that was made from `key`."""
    try:
        was, _, content = receipt(output).read_text().strip().partition(" ")
        return was == key and content == hashlib.sha256(output.read_bytes()).hexdigest()
    except OSError:
        return False


def expected(repo: Path = REPO) -> dict[Path, str]:
    """{object or fragment: the digest this tree gives it}, for every unit."""
    from gruntz import manifest
    from gruntz.graph import pch
    from gruntz.names_in_front import TABLE_REL
    from gruntz.names_in_front import table as names_in_front
    from gruntz.retail_labels.source import reads_object
    from gruntz.tool import clang

    inputs = Inputs(repo)
    data = manifest.load()
    profiles, projects = data["flags"], pch.table(data)
    told = names_in_front.counts(names_in_front.read(repo / TABLE_REL))
    db = clang.compdb()
    out = {}
    for unit in data["unit"]:
        name, source, flags = unit["unit"], unit["source"], profiles[unit["flags"]]
        project, used = unit.get("pch"), None
        if project == pch.AUTO:
            used = (pch.AUTO, "")
        elif project is not None:
            row = projects[project]
            used = (row["header"], image_key(row["source"], row["header"], flags,
                                             inputs))
        obj = repo / graph.BASE_DIR / f"{name}.obj"
        out[obj] = object_key(source, flags, told=told.get(name), pch=used,
                              inputs=inputs)
        body = None
        if reads_object(repo / source) and obj.is_file():
            body = obj.read_bytes()
        out[repo / graph.CLAIMS_DIR / f"{name}.tsv"] = fragment_key(
            name, source, db.get(os.path.realpath(repo / source)), body, inputs)
    return out


def stale(repo: Path = REPO) -> list[Path]:
    """The objects and fragments in build/ that this tree did not make."""
    return sorted(path for path, key in expected(repo).items()
                  if not signed(path, key))
