"""gruntz.exact.apply - the copies of the objects the exact link reads.

    build/objdiff/base/<unit>.obj + config/exact/link-marks.tsv
        --> build/exact/obj/<unit>.obj

Every base object has its copy, a changed one or a second name of the same
file. The base objects are never written. A copy is refused when anything but
the tables of the object changed (`copy.ObjectCopy.contents`).
"""

from __future__ import annotations

import os
import shutil
from collections import defaultdict
from pathlib import Path

from gruntz.core import msvc_names
from gruntz.core.paths import BUILD
from gruntz.exact import mentions, sections, variables
from gruntz.exact.copy import ObjectCopy
from gruntz.exact.table import (BSS, EVERY, MENTION, ORDER, THUNK, Mark,
                               counted)
from gruntz.tool import ToolError

COPIES = BUILD / "exact" / "obj"
EXE = BUILD / "exe" / "GRUNTZ.exact.EXE"
#: how many rows of each kind the copies were told, for the reports
TOLD = BUILD / "exact" / "told.txt"


def told_variables(marks: list[Mark], unit: str) -> variables.Told:
    """What the rows say of one object's variables; a row of the object goes
    before one of every object."""
    told = variables.Told({}, {})
    for of in (EVERY, unit):
        for mark in marks:
            if mark.kind != BSS or mark.unit != of:
                continue
            what, number = mark.told.split()
            row = told.buckets if what == variables.BUCKET else told.rooms
            row.pop(mark.name, None)            # its place is the later row's
            row[mark.name] = int(number, 16)
    return told


def changed(unit: str, data: bytes, marks: list[Mark]) -> tuple[bytes, set[Mark]]:
    """A unit's object with the rows applied, and the rows that changed or
    found something in it."""
    copy = ObjectCopy(data)
    before = copy.contents()
    used: set[Mark] = set()

    moves = [mark for mark in marks if mark.kind == ORDER and mark.unit == unit]
    if moves:
        lost = sections.apply(copy, [sections.Move(m.name, m.last, m.behind)
                                     for m in moves])
        used |= {m for m in moves
                 if sections.Move(m.name, m.last, m.behind) not in lost}
    told = told_variables(marks, unit)
    if told.buckets or told.rooms:
        have = {v.name for v in variables.read(copy)}
        if have & {*told.buckets, *told.rooms}:
            variables.apply(copy, told)
        used |= {m for m in marks if m.kind == BSS and m.unit in (EVERY, unit)
                 and m.name in have}
    asked = {mentions.Mention(unit, m.name, m.behind, m.rva): m
             for m in marks if m.kind == MENTION and m.unit == unit}
    if asked:
        lost = mentions.apply(copy, list(asked))
        used |= {m for row, m in asked.items() if row not in lost}
    names = {mark.name: mark for mark in marks if mark.kind == THUNK}
    here = {symbol.name: names[name] for symbol in copy.symbols
            if (name := msvc_names.anonymous_namespaces(symbol.name)) in names}
    found = copy.rename({name: mark.name + mark.told
                         for name, mark in here.items()})
    used |= {here[name] for name in found}
    if copy.contents() != before:
        raise ToolError(f"the copy of {unit}.obj has other contents")
    return bytes(copy.data), used


def copies(marks: list[Mark], source: Path, out: Path = COPIES) -> list[Mark]:
    """Write the copies of every object in `source`; the rows that no object
    has anything for."""
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    used: set[Mark] = set()
    by_unit: dict[str, list[Mark]] = defaultdict(list)
    everywhere = [m for m in marks if m.kind == THUNK or m.unit == EVERY]
    for mark in marks:
        if mark.kind != THUNK and mark.unit != EVERY:
            by_unit[mark.unit].append(mark)
    for path in sorted(source.glob("*.obj")):
        data = path.read_bytes()
        new, hits = changed(path.stem, data, [*everywhere, *by_unit[path.stem]])
        used |= hits
        target = out / path.name
        if new != data:
            target.write_bytes(new)
            continue
        try:
            os.link(path, target)
        except OSError:
            shutil.copyfile(path, target)
    TOLD.write_text(f"{len(used):,} rows ({counted(used)})\n")
    return [mark for mark in marks if mark not in used]


def told_last() -> str:
    """`2,534 rows (2,094 thunk, ...)`, as the last exact link was told."""
    return TOLD.read_text().strip() if TOLD.is_file() else ""
