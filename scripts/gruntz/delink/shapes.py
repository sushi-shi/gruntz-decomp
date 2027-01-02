"""gruntz.delink.shapes - what the base objects give the delink, as a digest each.

    build/objdiff/base/<unit>.obj --> build/gen/base_shapes.tsv: unit, digest

The data manifest (gruntz.delink.data_manifest) takes the strings, constants,
vtables and type records of the base objects. A floating-point constant it finds
in retail by pairing the references of a function that reads it with retail's,
one by one, which only works while ours has as many of them. So the delink has to
run again when one of these changes, though no label did: a constant that could
not be paired while a function had one call too many would otherwise stay
withheld when the call is right again.

The digest of an object covers its sections without code, and of each function
that reads a constant of the pool all its references, in order. Other edits of
code leave it as it is. Not covered is a string literal that retail has at
several places, which a caller of the same length decides.
"""

from __future__ import annotations

import hashlib
import struct
from pathlib import Path

from gruntz.core.paths import BUILD, REPO
from gruntz.exact.copy import LABEL, RELOCATION, ObjectCopy
from gruntz.names_in_front.objects import CODE, PRIVATE, masked

#: `IMAGE_REL_I386_DIR32`, the references that the PE lists in `.reloc`.
DIR32 = 6
#: Sections that say nothing about data: the debugger's, the linker's options,
#: and the exception tables, which the delink takes from retail.
SILENT = (".debug", ".drectve", ".xdata")
BASE_DIR = BUILD / "objdiff/base"
OUTPUT = BUILD / "gen/base_shapes.tsv"
#: The shapes that the last delink was made with.
TAKEN = BUILD / "objdiff/.target.shapes"


def digest(data: bytes) -> str:
    """The digest of one object."""
    obj = ObjectCopy(data)
    symbols = {symbol.index: symbol for symbol in obj.symbols}
    sections = {section.number: section for section in obj.sections}
    out = hashlib.sha256()

    def say(*words) -> None:
        out.update(repr(words).encode() + b"\n")

    def pooled(symbol) -> bool:
        """Whether it is a constant of the pool, a private name in a data section."""
        section = sections.get(symbol.section)
        return bool(section and not section.flags & CODE and PRIVATE.match(symbol.name))

    def named(symbol) -> tuple:
        return (sections[symbol.section].name, symbol.value) if pooled(symbol) \
            else (masked(symbol.name),)
    for section in obj.sections:
        at = obj._header(section.number)
        size, start, table = struct.unpack_from("<III", obj.data, at + 16)
        count, = struct.unpack_from("<H", obj.data, at + 32)
        found = [struct.unpack_from("<IIH", obj.data, table + RELOCATION * k)
                 for k in range(count)]
        if section.name.startswith(SILENT):
            continue
        if not section.flags & CODE:
            body = hashlib.sha256(obj.data[start:start + size]).hexdigest() if start else ""
            say(section.name, section.flags, size, body,
                [(masked(s.name), s.value, s.storage) for s in section.symbols
                 if s.storage != LABEL],
                [(site, kind, named(symbols[index])) for site, index, kind in found])
        elif any(pooled(symbols[index]) for _site, index, _kind in found):
            say(section.first, [
                (named(symbols[index]), obj.data[start + site - 2:start + site + 4]
                 if pooled(symbols[index]) else b"")
                for site, index, kind in sorted(found) if kind == DIR32])
    return out.hexdigest()[:16]


def shapes(units, base_dir: Path = BASE_DIR) -> dict[str, str]:
    found = {}
    for unit in units:
        path = Path(base_dir) / f"{unit}.obj"
        if path.is_file():
            found[unit] = digest(path.read_bytes())
    return found


def every(base_dir: Path = BASE_DIR) -> dict[str, str]:
    return shapes(sorted(path.stem for path in Path(base_dir).glob("*.obj")), base_dir)


def text(rows: dict[str, str]) -> str:
    return "unit\tshape\n" + "".join(f"{unit}\t{value}\n" for unit, value in sorted(rows.items()))


def read(path: Path) -> dict[str, str]:
    """{unit: digest} of a written file; nothing when there is none."""
    try:
        lines = path.read_text().splitlines()[1:]
    except OSError:
        return {}
    return dict(line.split("\t") for line in lines if line)


def taken(units) -> bool:
    """Whether the last delink saw these objects as they are now."""
    held, now = read(TAKEN), shapes(units)
    return all(held.get(unit) == value for unit, value in now.items())


def main(argv=None) -> int:
    wanted = text(every())
    if not OUTPUT.is_file() or OUTPUT.read_text() != wanted:
        OUTPUT.parent.mkdir(parents=True, exist_ok=True)
        OUTPUT.write_text(wanted)
    print(f"[delink] {len(wanted.splitlines()) - 1} base object(s) -> {OUTPUT.relative_to(REPO)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
