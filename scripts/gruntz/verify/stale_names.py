"""gruntz.verify.stale_names - the decorated names of the two hand-kept tables
of compiler-generated data, against what the tree's objects call them.

    config/retail/data_vtables.tsv   ??_7Class@@6B@
    config/retail/data_compgen.tsv   COMMONs and per-unit copies of header statics

No source line carries these names, so no rename reaches them: a class that is
renamed leaves its rows behind, the retail objects keep the old name, and every
function that refers to the datum reads as mismatched. Part of
`gruntz verify unique-names`:

  * a vtable is one that some object has, and its classes are ones that the
    objects name;
  * a COMMON is one that some object emits;
  * a copy is a symbol of its owner's object, and the class it is declared with
    is one that the objects name.

`$S<address>` and `_$S<n>$S`, the guard bytes, have no name that could go stale.
"""

from __future__ import annotations

import re
from typing import NamedTuple

from gruntz.core import msvc_names

VTABLES, COMPGEN = "config/retail/data_vtables.tsv", "config/retail/data_compgen.tsv"

#: So many rows of one cause are named.
SHOWN = 3
#: A name without any identifier in it: a guard byte.
_GUARD = re.compile(r"^_?(?:\$S\d*)+$")
#: What can stand in front of a class name inside one `@`-ended piece of a
#: decorated name: a class, struct, union or enum code, or an operator's.
_IN_FRONT = re.compile(r"[VUT]|W4|\?\?_?[0-9A-Z]|\?\$|\?")
_IDENTIFIER = re.compile(r"[A-Za-z_]\w*")
#: The words of a demangled name that name nothing.
_WORDS = frozenset((
    "class", "struct", "union", "enum", "const", "volatile", "for", "vftable", "static",
    "public", "private", "protected", "virtual", "void", "bool", "char", "short", "int",
    "long", "float", "double", "signed", "unsigned", "__int64", "wchar_t", "__cdecl",
    "__thiscall", "__stdcall", "__fastcall"))


class Objects(NamedTuple):
    """The symbols of the tree's objects, without cl's counters."""
    units: dict                   # {unit: its symbols}
    commons: set
    every: set

    def names(self) -> set[str]:
        """Every class, member and function name that a symbol spells."""
        out = set()
        for symbol in self.every:
            if "?" not in symbol:
                continue
            for piece in symbol.split("@"):
                out.add(piece)
                out.update(piece[m.end():] for m in _IN_FRONT.finditer(piece))
        return out


def objects() -> Objects:
    from gruntz import graph
    from gruntz.core.coff import Coff
    from gruntz.core.paths import REPO
    from gruntz.delink import coffx
    units, commons = {}, set()
    for stem, obj in coffx.objects(REPO / graph.BASE_DIR):
        units[stem] = {msvc_names.mask(obj.sym_name(index))
                       for index, _value, _section in obj.iter_symbols()}
        commons |= {msvc_names.mask(name)
                    for name in Coff(REPO / graph.BASE_DIR / f"{stem}.obj").commons()}
    return Objects(units, commons, set().union(*units.values()) if units else set())


def classes(name: str, spelled: str) -> list[str]:
    """The classes in a demangled vtable or variable name: everything but the
    variable itself."""
    own = name[1:].split("@", 1)[0] if not name.startswith("??") else ""
    return [word for word in dict.fromkeys(_IDENTIFIER.findall(spelled))
            if word not in _WORDS and word != own]


def stale(vtables: list, compgen: list, found: Objects, spelled: dict[str, str]) -> list[str]:
    """The rows (gruntz.retail_labels.Claim) whose name the objects do not
    have, one line for all rows of a table with the same cause: a renamed
    class can leave a thousand."""
    known, rows = found.names(), {}
    of_class = {symbol.partition("@@6B")[0] for symbol in found.every
                if symbol.startswith("??_7")}

    def say(table: str, claim, why: str) -> None:
        rows.setdefault((table, why), []).append(f"0x{claim.rva:06x} {claim.name}")

    def unknown(claim) -> str:
        if claim.name not in spelled:
            return "it does not demangle"
        gone = [name for name in classes(claim.name, spelled[claim.name]) if name not in known]
        return f"no object of the tree names {', '.join(gone)}" if gone else ""
    for claim in vtables:
        if claim.name not in found.every:
            why = unknown(claim)
            if not why and claim.name.partition("@@6B")[0] not in of_class:
                why = "no object of the tree has a vtable of this class"
            if why:
                say(VTABLES, claim, why)
    for claim in compgen:
        if _GUARD.match(claim.name):
            continue
        if claim.meta.get("class") == "common":
            if msvc_names.mask(claim.name) not in found.commons:
                say(COMPGEN, claim, "no object of the tree emits this COMMON")
            continue
        here, key = found.units.get(claim.unit), msvc_names.static_key(claim.name)
        if here is None:
            say(COMPGEN, claim, f"its owner {claim.unit} has no object")
        elif (key or msvc_names.mask(claim.name)) not in here:
            say(COMPGEN, claim, f"{claim.unit}.obj has no such symbol")
        elif key and claim.name.startswith("?") and (why := unknown(claim)):
            say(COMPGEN, claim, why)
    return [f"stale name: {table}: {why}: {', '.join(names[:SHOWN])}"
            + (f" and {len(names) - SHOWN} more rows" if len(names) > SHOWN else "")
            + "; write the name of today, or drop the row"
            for (table, why), names in rows.items()]


def findings() -> list[str]:
    from gruntz.retail_labels import providers
    from gruntz.walls.patterns import undname
    found = objects()
    if not found.units:
        return ["stale-names: no objects to read the names from - run `gruntz build`"]
    vtables, compgen = providers.data_vtables(), providers.data_compgen()
    return stale(vtables, compgen, found, undname({c.name for c in [*vtables, *compgen]}))
