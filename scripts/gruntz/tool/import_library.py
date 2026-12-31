"""gruntz.tool.import_library - an import library from a vendor's own DLL.

    write(dll_exports(Path("MSS32.DLL")), Path("mss32.lib"))

The Miles and Smacker DLLs are pinned; the libraries their makers shipped with
them are not to be had. An import library follows from the DLL: one member per
export, whose hint is the export's index in the DLL's name table.

The members are the COFF objects linkers wrote before Visual C++ 5.0 SP3, one
per import and without a `@comp.id` (both DLLs were linked by LINK 4.20, and
retail's Rich header counts no signed import objects). `link /IMPLIB` of the
pinned toolchain writes the same objects with its own signature, and
`LIB /DEF` cannot spell a stdcall export: it puts an underscore in front of
`_AIL_startup@0` or drops the decoration.
"""

from __future__ import annotations

import re
import struct
from pathlib import Path
from typing import NamedTuple

_DIR32, _DIR32NB = 6, 7
_EXTERNAL, _STATIC, _SECTION = 2, 3, 104
_DATA_4 = 0xC0300040               # initialized, read/write, 4-aligned
_DATA_2 = 0xC0200040               # the same, 2-aligned
_COMDAT = 0x1000
_CODE_2 = 0x60201020               # code, executable, 2-aligned, COMDAT
_ANY, _ASSOCIATIVE = 1, 5          # COMDAT selections

#: an export whose name is already the linker's symbol: stdcall or C++
_DECORATED = re.compile(r"_[A-Za-z_]\w*@\d+|\?.+")


class Exports(NamedTuple):
    dll: str                       # as the DLL's export directory spells it
    names: tuple                   # the export name table; the index is the hint


def dll_exports(path: Path) -> Exports:
    """The named exports of a PE image, in the order of its name table."""
    data = Path(path).read_bytes()
    try:
        header = struct.unpack_from("<I", data, 0x3C)[0]
        if data[:2] != b"MZ" or data[header:header + 4] != b"PE\0\0":
            raise ValueError("not a PE image")
        count, optional = struct.unpack_from("<H12xH", data, header + 6)
        sections = [struct.unpack_from("<IIII", data, header + 24 + optional + 40 * i + 8)
                    for i in range(count)]

        def offset(rva: int) -> int:
            for size, at, raw_size, raw in sections:
                if at <= rva < at + max(size, raw_size):
                    return raw + rva - at
            raise ValueError(f"rva {rva:#x} is in no section")

        def text(rva: int) -> str:
            at = offset(rva)
            return data[at:data.index(b"\0", at)].decode("latin-1")

        directory = struct.unpack_from("<I", data, header + 24 + 96)[0]
        if not directory:
            raise ValueError("no export directory")
        at = offset(directory)
        dll = text(struct.unpack_from("<I", data, at + 12)[0])
        named, _functions, table = struct.unpack_from("<III", data, at + 24)
        rows = struct.unpack_from(f"<{named}I", data, offset(table))
        names = tuple(text(rva) for rva in rows)
    except (struct.error, ValueError) as error:
        raise ValueError(f"{path}: {error}") from None
    if list(names) != sorted(names):
        raise ValueError(f"{path}: the export name table is not sorted")
    return Exports(dll, names)


def symbol(name: str) -> str:
    """The public symbol a program reaches export `name` by. An undecorated
    export is a C function's, whose symbol has the underscore."""
    return name if _DECORATED.fullmatch(name) else "_" + name


def _coff(sections, symbols) -> bytes:
    """A COFF object of (name, flags, data, [(offset, symbol, type)]) sections
    and (name, value, section, type, class, aux record or b"") symbols."""
    strings = bytearray(4)

    def short(name: str) -> bytes:
        raw = name.encode("latin-1")
        if len(raw) <= 8:
            return raw.ljust(8, b"\0")
        strings.extend(raw + b"\0")
        return struct.pack("<II", 0, len(strings) - len(raw) - 1)

    at = 20 + 40 * len(sections)
    headers = bodies = b""
    for name, flags, data, relocations in sections:
        fixes = b"".join(struct.pack("<IIH", *fix) for fix in relocations)
        headers += short(name) + struct.pack(
            "<IIIIIIHHI", 0, 0, len(data), at, at + len(data) if fixes else 0, 0,
            len(relocations), 0, flags)
        bodies += data + fixes
        at += len(data) + len(fixes)
    table = b""
    for name, value, section, kind, storage, aux in symbols:
        table += short(name) + struct.pack("<IhHBB", value, section, kind, storage,
                                           1 if aux else 0) + aux
    struct.pack_into("<I", strings, 0, len(strings))
    return struct.pack("<HHIIIHH", 0x14C, len(sections), 0, at, len(table) // 18, 0, 0) \
        + headers + bodies + table + bytes(strings)


def _aux(length: int, relocations: int, selection: int, number: int = 0) -> bytes:
    return struct.pack("<IHHIHBxxx", length, relocations, 0, 0, number, selection)


def _even(data: bytes) -> bytes:
    return data + b"\0" * (len(data) & 1)


def members(exports: Exports) -> list[tuple[bytes, tuple]]:
    """[(object, its public symbols)]: the import descriptor, the null
    descriptor, the null thunk, then one object per export."""
    base = exports.dll.rsplit(".", 1)[0]
    descriptor = f"__IMPORT_DESCRIPTOR_{base}"
    null_thunk = f"\x7f{base}_NULL_THUNK_DATA"
    null_descriptor = "__NULL_IMPORT_DESCRIPTOR"
    out = [
        (_coff([(".idata$2", _DATA_4, bytes(20),
                 [(12, 2, _DIR32NB), (0, 3, _DIR32NB), (16, 4, _DIR32NB)]),
                (".idata$6", _DATA_2, _even(exports.dll.encode("latin-1") + b"\0"), [])],
               [(descriptor, 0, 1, 0, _EXTERNAL, b""),
                (".idata$2", 0xC0000040, 1, 0, _SECTION, b""),
                (".idata$6", 0, 2, 0, _STATIC, b""),
                (".idata$4", 0xC0000040, 0, 0, _SECTION, b""),
                (".idata$5", 0xC0000040, 0, 0, _SECTION, b""),
                (null_descriptor, 0, 0, 0, _EXTERNAL, b""),
                (null_thunk, 0, 0, 0, _EXTERNAL, b"")]), (descriptor,)),
        (_coff([(".idata$3", _DATA_4, bytes(20), [])],
               [(null_descriptor, 0, 1, 0, _EXTERNAL, b"")]), (null_descriptor,)),
        (_coff([(".idata$5", _DATA_4, bytes(4), []), (".idata$4", _DATA_4, bytes(4), [])],
               [(null_thunk, 0, 1, 0, _EXTERNAL, b"")]), (null_thunk,))]
    for hint, name in enumerate(exports.names):
        entry = _even(struct.pack("<H", hint) + name.encode("latin-1") + b"\0")
        public = symbol(name)
        out.append((_coff(
            [(".text", _CODE_2, b"\xff\x25" + bytes(4), [(2, 5, _DIR32)]),
             (".idata$5", _DATA_4 | _COMDAT, bytes(4), [(0, 8, _DIR32NB)]),
             (".idata$4", _DATA_4 | _COMDAT, bytes(4), [(0, 8, _DIR32NB)]),
             (".idata$6", _DATA_2 | _COMDAT, entry, [])],
            [(".text", 0, 1, 0, _STATIC, _aux(6, 1, _ANY)),
             (public, 0, 1, 0x20, _EXTERNAL, b""),
             (".idata$5", 0, 2, 0, _STATIC, _aux(4, 1, _ANY)),
             ("__imp_" + public, 0, 2, 0, _EXTERNAL, b""),
             (".idata$4", 0, 3, 0, _STATIC, _aux(4, 1, _ASSOCIATIVE, 2)),
             (".idata$6", 0, 4, 0, _STATIC, _aux(len(entry), 0, _ASSOCIATIVE, 2)),
             (descriptor, 0, 0, 0, _EXTERNAL, b"")]), (public, "__imp_" + public)))
    return out


def library(exports: Exports) -> bytes:
    """The archive: both linker members, then the objects, each named for the
    DLL as the linker's import sort needs it."""
    title = exports.dll + "/"
    if len(title) > 16:
        raise ValueError(f"{exports.dll}: the member name needs a long-names member")
    objects = members(exports)
    publics = [(name, index) for index, (_body, names) in enumerate(objects)
               for name in names]
    ordered = sorted(publics, key=lambda entry: entry[0].encode("latin-1"))

    def blob(entries) -> bytes:
        return b"".join(name.encode("latin-1") + b"\0" for name, _index in entries)
    sizes = (4 + 4 * len(publics) + len(blob(publics)),
             8 + 4 * len(objects) + 2 * len(publics) + len(blob(ordered)))
    at = 8 + sum(60 + size + (size & 1) for size in sizes)
    starts = []
    for body, _names in objects:
        starts.append(at)
        at += 60 + len(body) + (len(body) & 1)
    first = struct.pack(f">I{len(publics)}I", len(publics),
                        *(starts[index] for _name, index in publics)) + blob(publics)
    second = struct.pack(f"<I{len(objects)}I", len(objects), *starts) \
        + struct.pack(f"<I{len(ordered)}H", len(ordered),
                      *(index + 1 for _name, index in ordered)) + blob(ordered)
    out = bytearray(b"!<arch>\n")
    for name, body in [("/", first), ("/", second),
                       *((title, body) for body, _names in objects)]:
        out += (f"{name:16}{0:<12}{'':12}{0:<8}{len(body):<10}`\n").encode("latin-1")
        out += body + b"\n" * (len(body) & 1)
    return bytes(out)


def write(exports: Exports, path: Path) -> Path:
    """Write the library, atomically, and only when its bytes change."""
    path, data = Path(path), library(exports)
    if not path.is_file() or path.read_bytes() != data:
        path.parent.mkdir(parents=True, exist_ok=True)
        part = path.with_name(path.name + ".part")
        part.write_bytes(data)
        part.replace(path)
    return path
