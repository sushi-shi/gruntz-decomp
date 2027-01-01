"""gruntz.graph.trial_names - which function of a trial is which of retail's.

    RVA(address, size) in the trial's source --clang--> {address: name there}
    the Model                                          {address: name of the build}
        both --> {name in the trial: name of the build}, where they differ

Retail's objects carry the names of the last build's labels. A trial that
changes a signature or renames a method gives the same function another
decorated name, so by name alone it would pair with nothing and score 0. The
label says which function it is: the label decides first, the name second.

`renamed` then writes the build's names into a copy of the trial's object, so
everything behind it (the normalizer, objdiff, the walls tools) pairs the
function as it always does, its callers in the same object included. Names that
contain a renamed one (a local static, an EH handler) follow it.

A new header also renames functions that another unit defines and this one only
calls. Their label is in the other unit's source, which is read with the
trial's files too (`foreign`).
"""

from __future__ import annotations

import os
import re
import shutil
import sys
from functools import lru_cache
from pathlib import Path

from gruntz.core import msvc_names
from gruntz.core.paths import REPO


class Unreadable(Exception):
    """clang gave no answer for a source that cl compiles."""


def labels(source: Path, place: str, *, first: list[Path] = (), last: list[Path] = ()
           ) -> dict[int, set[str]]:
    """{address: the names that the labels of a source give it}.

    `place` is the path in the tree that `source` stands for; its flags are
    that file's. Headers are looked for in `first` before every other folder
    and in `last` after them."""
    from gruntz.retail_labels import source as extract
    from gruntz.tool import clang
    text = extract.blank_comments(source.read_text(errors="replace"))
    found: dict[int, set[str]] = {}
    if not extract.LABELED_TU_RE.search(text):
        return found                       # a vendored source: names only
    flags = clang.compdb().get(os.path.realpath(REPO / place))
    ir = flags and clang.emit_ir(str(source), [*(f"/I{folder}" for folder in first), *flags,
                                               *(f"/I{folder}" for folder in last)])
    if not ir:
        raise Unreadable(f"clang does not read {source.name}")
    functions, data = extract.ir_claims(ir)
    for rva, name, *_size in [*functions, *data]:
        found.setdefault(rva, set()).add(name)
    for match in extract.RVA_COMPGEN_RE.finditer(text):
        found.setdefault(int(match[1], 16), set()).add(match[3])
    return found


@lru_cache(maxsize=1)
def _model():
    from gruntz.model import resolve
    return resolve()


def bound() -> dict[int, tuple[str, ...]]:
    """{address: its name in the build, and the names that lost against it}."""
    return {b.rva: (b.name, *(alias.name for alias in b.aliases))
            for b in [*_model().functions, *_model().data] if b.name}


def pairs(labelled: dict[int, set[str]], known: dict[int, tuple[str, ...]]
          ) -> dict[str, str]:
    """{name in the trial: name of the build} of every labelled address whose
    name changed. An address with two new names says nothing."""
    out = {}
    for rva, names in labelled.items():
        if rva in known and len(names) == 1 and not names & set(known[rva]):
            out[next(iter(names))] = known[rva][0]
    return out


def _symbols(path: Path) -> set[str]:
    from gruntz.compare.canonicalize import CoffObject
    if not path.is_file():
        return set()
    return {msvc_names.mask(s.name) for s in CoffObject(path.read_bytes()).symbols.values()}


def _method(name: str) -> str:
    """`?Set@CFoo` of `?Set@CFoo@@QAEXH@Z`: the name without its signature."""
    return name.split("@@", 1)[0] if name.startswith("?") else ""


def foreign(unit: str, new: set[str], files: dict, known: dict, work: Path) -> dict[str, str]:
    """`pairs` for functions of other units that the trial's object refers to.
    `new` are the names that the tree's object does not have; another unit is
    read when it has the same method under another signature and a file of the
    trial reaches it. The trial's headers are put into `work`."""
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import by_unit
    methods = {_method(name) for name in new} - {""}
    owners = {b.unit for b in _model().functions
              if b.unit != unit and b.name not in new and _method(b.name) in methods} \
        if methods else set()
    units, scanner, out = by_unit(), Scanner(), {}
    for owner in sorted(owners & units.keys()):
        place = units[owner]["source"]
        if place not in files and not files.keys() & set(scanner.headers(place)):
            continue
        for header in (h for h in files if h.startswith("include/")):
            (work / header).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(files[header], work / header)
        source = files.get(place, REPO / place)
        try:
            named = labels(source, place, first=[work / "include"],
                           last=[source.parent, (REPO / place).parent])
        except Unreadable:
            print(f"clang does not read {place} with the trial's headers: what {owner} "
                  f"defines is paired by name alone", file=sys.stderr)
            continue
        out.update((name, old) for name, old in pairs(named, known).items() if name in new)
    return out


def names(made, files: dict) -> dict[str, str]:
    """{name in the trial: name of the build}, where the two differ, for one
    compiled trial (gruntz.graph.trial.Built). `files` are all files of the
    trial."""
    from gruntz import graph
    from gruntz.manifest import by_unit
    place = by_unit()[made.unit]["source"]
    known = bound()
    found = pairs(labels(made.source, place, first=[made.work / "include"],
                         last=made.beside), known)
    if files:
        new = _symbols(made.object) - _symbols(REPO / graph.BASE_DIR / f"{made.unit}.obj")
        found.update(foreign(made.unit, new - found.keys(), files, known, made.work / "other"))
    return found


def translator(names: dict[str, str]):
    """A function from any symbol of the trial to the build's name of it."""
    inside = sorted((name for name in names if name.startswith("?")), key=len, reverse=True)
    part = re.compile("|".join(map(re.escape, inside))) if inside else None

    def translate(name: str) -> str:
        whole = names.get(msvc_names.mask(name))
        if whole is None and part:
            return part.sub(lambda m: names[m[0]], name)
        return whole or name
    return translate


#: Stands behind a name of the build that the trial's labels gave to another
#: function: the symbol that still has it is not the build's.
TAKEN = "$not-the-labelled-one"


def renamed(data: bytes, names: dict[str, str]) -> bytes:
    """The object with the build's names in place of the trial's."""
    from gruntz.compare.canonicalize import CoffObject, rewrite_names
    if not names:
        return data
    coff, translate, taken = CoffObject(data), translator(names), set(names.values())
    changed = {}
    for index, symbol in coff.symbols.items():
        name = translate(symbol.name)
        if name == symbol.name and msvc_names.mask(name) in taken:
            name += TAKEN
        if name != symbol.name:
            changed[index] = name
    return rewrite_names(coff, changed)
