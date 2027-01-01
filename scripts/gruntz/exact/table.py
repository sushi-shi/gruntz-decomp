"""gruntz.exact.table - config/exact/link-marks.tsv, one row a thing told. Pure.

    kind   unit    rva       name                 last  behind       told          why
    thunk  grunt   0x052a10  ?Select@CGrunt@@...  -     -            $at$QdI3711M  the original name
    bss    *       0x229338  s_gruntDirSouth      -     -            bucket 0x037  the original name
    bss    multi   0x2473e0  g_netChatPacket      -     -            room 0x1400   the unused storage ...
    order  dialogs 0x014c20  .text:?BeginModal..  -     .text:?Dump  -             where the compiler ...
    mention dialogs 0x11cd0a __imp__EnableWi..    -     __imp__Fin.. -             the function that ...

Each kind reads the columns its own way (docs/tooling/exact-link.md):

  thunk  `name`, an external function of a command-line object, has `told`
         behind its name in every object copy;
  bss    `name`, an uninitialised variable as the compiler hashes it, stands
         where a name of the told `bucket` would, or has the told `room`, the
         bytes from its start to the next variable's; the unit `*` is every
         object that has the variable;
  order  the sections of one name from `name` through `last` (`-`: only the
         one) stand directly behind the section `behind` (`-`: in front of
         all); each section goes by `section name:first symbol`;
  mention the undefined symbol `name` of the object stands directly behind the
         undefined symbol `behind` (`-`: in front of all).
"""

from __future__ import annotations

from collections import Counter
from pathlib import Path
from typing import NamedTuple

from gruntz.core import tsv
from gruntz.core.paths import CONFIG

TABLE = CONFIG / "exact" / "link-marks.tsv"
THUNK, BSS, ORDER, MENTION = "thunk", "bss", "order", "mention"
KINDS = (THUNK, BSS, ORDER, MENTION)
EVERY = "*"                     # the unit of a header's variable
NONE = "-"
COLUMNS = ["kind", "unit", "rva", "name", "last", "behind", "told", "why"]
BANNER = [
    "# GENERATED: `gruntz exact marks --write` makes it again.",
    "# What `gruntz link --exact` is told, in copies of the objects, because no",
    "# source of ours says it yet. docs/tooling/exact-link.md reads the columns.",
    "# why: what would make the row unnecessary.",
]


class Mark(NamedTuple):
    kind: str
    unit: str
    rva: int                    # where retail has the thing
    name: str
    last: str = NONE
    behind: str = NONE
    told: str = NONE
    why: str = ""

    @property
    def key(self) -> tuple:
        """What the row is about; two rows never say the same thing twice."""
        what = self.told.split()[0] if self.kind == BSS else ""
        return self.kind, self.unit, self.name, what


def read(path: Path = TABLE) -> list[Mark]:
    if not Path(path).is_file():
        return []
    _banner, header, rows = tsv.read(path)
    if header != COLUMNS:
        raise ValueError(f"{path}: the columns are {' '.join(COLUMNS)}")
    marks = [Mark(**{**row, "rva": int(row["rva"], 16)}) for row in rows]
    for mark in marks:
        if mark.kind not in KINDS:
            raise ValueError(f"{path}: no kind {mark.kind!r}")
    twice = [key for key, count in Counter(m.key for m in marks).items()
             if count > 1]
    if twice:
        raise ValueError(f"{path}: told twice: {' '.join(twice[0])}")
    return marks


def write(marks: list[Mark], path: Path = TABLE) -> bool:
    """The table, a kind at a time. Rows of one kind keep their order: for
    `order`, `mention` and for variables of one bucket it is part of what they
    say."""
    rows = [{**mark._asdict(), "rva": f"0x{mark.rva:06x}"}
            for kind in KINDS for mark in marks if mark.kind == kind]
    return tsv.write(path, BANNER, COLUMNS, rows)


def count(marks: list[Mark]) -> dict[str, int]:
    found = Counter(mark.kind for mark in marks)
    return {kind: found[kind] for kind in KINDS}


def counted(marks: list[Mark]) -> str:
    """`2,094 thunk, 31 bss, 120 order`"""
    return ", ".join(f"{number:,} {kind}" for kind, number in count(marks).items())
