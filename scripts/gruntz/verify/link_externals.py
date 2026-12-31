"""gruntz.verify.link_externals - the external symbols of our link, by kind.

    gruntz verify thunk-order --externals [--tsv PATH]

link 5.10 enters every external name of every loaded object in one table. The
size of that table shows in the order of the jump table, so retail says how
many external names it had, to within a few dozen, although not which. This
counts ours, says what defines them, and lists the first suspects of a
surplus: data and functions that no object but their own mentions, which the
original can have declared `static`.
"""

from __future__ import annotations

import re
from collections import Counter, defaultdict
from pathlib import Path
from typing import NamedTuple

_GENERATED = (("??_C@", "string literal"), ("??_7", "vtable"), ("??_R", "RTTI record"),
              ("??_G", "deleting destructor"), ("??_E", "deleting destructor"),
              ("??_B", "guard of a function static"), ("__real@", "FP constant"))
_FILE_SCOPE = re.compile(r"^\?[A-Za-z_]\w*@@3")


class External(NamedTuple):
    name: str
    kind: str
    units: tuple          # our units that define it
    linked: str           # cmdline | archived
    others: int           # objects that mention it without defining it


def classify(name: str, code: bool) -> str:
    for front, kind in _GENERATED:
        if name.startswith(front):
            return kind
    if code:
        return "function"
    return "global" if _FILE_SCOPE.match(name) or not name.startswith("?") \
        else "class or function static"


def collect(names, modules, ours: dict[str, str], code: dict[str, set]
            ) -> tuple[list[External], Counter]:
    """(our externals, count of the others by where they come from).

    `names`: every external of the link; `modules`: (label, unit or '',
    symbols) of each loaded object; `ours`: unit -> cmdline | archived;
    `code`: unit -> its external functions."""
    defined, mentioned = defaultdict(list), defaultdict(set)
    for label, unit, symbols in modules:
        for role, name in symbols:
            if role == "D":
                defined[name].append(unit)
            else:
                mentioned[name].add(label)
    out, rest = [], Counter()
    for name in names:
        units = tuple(dict.fromkeys(u for u in defined.get(name, ()) if u))
        if not units:
            rest["defined by the toolchain's libraries" if defined.get(name)
                 else "weak or defined by the linker"] += 1
            continue
        first = units[0]
        out.append(External(
            name, classify(name, any(name in code.get(u, ()) for u in units)),
            units, ours.get(first, ""), len(mentioned.get(name, ()))))
    return out, rest


def survey() -> tuple[list[External], Counter]:
    """The externals of the present objects, by the replayed link."""
    from gruntz import graph
    from gruntz.core.paths import REPO
    from gruntz.graph import archives, link
    from gruntz.verify import thunk_order

    objs = link.collect_objs(REPO / graph.BASE_DIR)
    line = archives.link_line(objs)
    state = archives.predict(line)
    ours = {p.stem: "cmdline" for p in line.cmdline}
    own = {}
    for library, members in line.libraries:
        for path in members:
            ours[path.stem] = "archived"
            own[f"{library.name}({path.stem}.obj)"] = path.stem
    modules = [(p.stem, p.stem, archives.read_object(p).symbols) for p in line.cmdline]
    modules += [(m.label, own.get(m.label, ""), m.symbols) for m in state.pulled]
    return collect(state.externals, modules, ours,
                   thunk_order._external_functions(ours))


def alone(rows: list[External], kind: str, linked: str = "") -> list[External]:
    """Those of one kind that a single object defines and no other mentions."""
    return [row for row in rows if row.kind == kind and not row.others
            and len(row.units) == 1 and linked in ("", row.linked)]


def report(rows: list[External], rest: Counter, retail: tuple[int, int]) -> list[str]:
    total = len(rows) + sum(rest.values())
    low, high = retail
    lines = [f"external symbols: ours {total:,}, retail {low:,} to {high:,} "
             f"({total - high:+,} to {total - low:+,})"]
    lines += [f"  {count:6,}  {label}" for label, count in rest.most_common()]
    kinds = Counter((row.kind, row.linked) for row in rows)
    lines += [f"  {count:6,}  {kind}, {linked} objects"
              for (kind, linked), count in kinds.most_common()]
    suspects = alone(rows, "global")
    lines.append(f"globals no other object mentions: {len(suspects)}. A function of a "
                 "command-line object has its jump in retail, so its linkage is "
                 "settled; a global's is not")
    units = Counter(row.units[0] for row in suspects)
    lines.append("  " + ", ".join(f"{unit} {count}" for unit, count in
                                  units.most_common()))
    lines.append(f"functions of archived objects no other object mentions: "
                 f"{len(alone(rows, 'function', 'archived'))}")
    return lines


def write_tsv(path: Path, rows: list[External]) -> int:
    from gruntz.core.tsv import write
    write(path, ["# gruntz verify thunk-order --externals: one row per external "
                 "symbol our objects define."],
          ["name", "kind", "units", "linked", "mentioned_by_others"],
          [[row.name, row.kind, ",".join(row.units), row.linked, row.others]
           for row in rows])
    return len(rows)
