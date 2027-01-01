"""gruntz.names_in_front.compiler - a back end that is told counts, per function.

    c2.exe                                build/told/<digest>/c2.exe
    | the driver takes the next function  | its name is looked up in `.told`   |
    | its own names are read              | their first key F; told N: + N - F |
    | an operand is hashed by its name's  | ... by the key, and what is added  |
    |   key                               |                                    |

The front end of Visual C++ 5.0 gives every declared name the next value of one
counter, its key; the back end goes on counting for the names it makes itself.
It puts the operands of a commutative operation in the order of a hash, and the
hash of a name is made of its key (docs/vc5/names-in-front.md). So the code of a
function follows from two counts that other code decides:

    names   the counter where the front end meets the function's definition:
            the key of its first parameter or local
    made    the counter where the back end begins the function: the first key
            for the parameters and locals of the bodies expanded in it

The told copy reads the keys of a function as if the counts were the told ones,
while it compiles this one function and nowhere but in the hash. With `names`
that is what declarations in front of the function's definition would do.

Six places of c2.exe are patched, each with a jump into a section that the
copy has more (`.told`). For a function that is not in the table they compute
what the instructions they replace compute. Nothing else differs: no name is
declared and the keys themselves stay, and with them the `$S` names.

`cl /B2<path>` makes the driver run that copy instead of its own c2.exe, so
the rest of the toolchain stays the pinned one in the nix store.

Only this one file is known. Another c2.exe is refused by its hash rather than
patched at an offset that means something else there.
"""

from __future__ import annotations

import hashlib
import os
import struct
from pathlib import Path
from typing import NamedTuple

BACK_END = "c2.exe"
#: c2.exe imports it, and a program finds its libraries beside itself.
LIBRARY = "mspdb50.dll"
#: c2.exe of Visual C++ 5.0 Service Pack 3 (the pinned toolchain's).
SHA256 = "e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae"
#: Told copies: build/told/<digest>/c2.exe.
TOLD = "told"
#: Keys from here on are a function's own temporaries, which the front end
#: counts down from 0x3fffff for each function. Nothing in front moves them.
TEMPORARY = 0x3F0000


class Count(NamedTuple):
    """What one function is told; 0 leaves a count as it is. `headers` is no
    count but what the keys of the names declared in front of the function are
    read higher by: a search asks with it whether the function looks at them."""
    names: int = 0
    made: int = 0
    headers: int = 0


IMAGE_BASE = 0x400000
#: Addresses in c2.exe: the record of the function in work, the back end's own
#: counter, the front end's last count, the stream of names, printf.
ADDRESSES = {"function": 0x495F1C, "counter": 0x491050, "declared": 0x497DF8,
             "stream": 0x490B84, "printf": 0x48D098}
#: {the code that goes there: (place, the bytes there, where c2.exe goes on)}.
HOOKS = {
    # mov ecx, [function] of the driver's loop, in front of the function's reader
    "begin": (0x4533C4, "8b0d1c5f4900", 0x4533CA),
    # mov ecx, [stream] of the reader, behind the function's own names
    "own": (0x428175, "8b0d840b4900", 0x42817B),
    # mov eax, [r+0x28]; mov esi, eax: the key of a name, to be hashed
    "hash1": (0x40548E, "8b42288bf0", 0x405493),
    "hash2": (0x4054B8, "8b40288bf0", 0x4054BD),
    # mov ebx, [r+0x28]; jmp: the key of a name, to choose one of 64 lists
    "list1": (0x41802D, "8b5828eb98", 0x417FCA),
    "list2": (0x418035, "8b5a28eb90", 0x417FCA),
}
#: The `.told` section. `name:` is a label, `=name` its address, `>name` a
#: jump's distance in one byte and `>>name` in four; the rest is code. EBP is
#: the function's name. The reader of `own` reads the function in work and, in
#: the middle of that, the bodies to expand in it: EDI is the record of what it
#: has read, and the names hang in 1,024 lists of the scope at [ESI+0x10], each
#: with its key at +0x28.
CODE = """
told_names: 00000000   told_made: 00000000      # of the function in work
first:      00000000                            # the key of its first own name
add_names:  00000000   add_made:  00000000      # what is added to a key
add_front:  00000000
begin:    60  8b0d =function  8b6918            # pushad; ecx = function; ebp = its name
          bb =table                             # ebx = table
next:     8b3b  85ff  74 >found                 # edi = [ebx]; the last row: all zero
          8bf5                                  # esi = ebp
same:     8a06  3a07  75 >other                 # the same byte?
          46  47  84c0  75 >same                # up to the end of both names
          eb >found
other:    83c310  eb >next
found:    8b4304  a3 =told_names                # ebx = the function's row
          8b430c  a3 =add_front
          8b5308  8915 =told_made
          85d2  74 >made_done                   # made: what is missing to the told count
          2b15 =counter
made_done: 8915 =add_made
          c705 =add_names 00000000
          61  8b0d =function  e9 >>begin_on
own:      60  3b3d =function  75 >own_end       # pushad; not for a body it expands
          8b5e10  ba 00003f00  33c9             # edx = the lowest key of ...
list:     8b448b04                              # ... the 1,024 lists
name:     85c0  74 >list_done
          395028  73 >higher
          8b5028
higher:   8b00  eb >name
list_done: 41  81f9 00040000  72 >list
          8915 =first
          33c0                                  # names: what is missing to the told count
          8b0d =told_names  85c9  74 >own_done
          81fa 00003f00  74 >own_done           # a function without a name of its own
          8bc1  2bc2
own_done: a3 =add_names
          LOG
own_end:  61  8b0d =stream  e9 >>own_on
key:      3d 00003f00  73 >key_done             # eax = a key: a temporary's stays
          3b05 =declared  73 >key_made
          3b05 =first  72 >key_front
          0305 =add_names  c3
key_front: 0305 =add_front  c3                  # zero but in a search
key_made: 0305 =add_made
key_done: c3
hash1:    8b4228  e8 >>key  8bf0  e9 >>hash1_on
hash2:    8b4028  e8 >>key  8bf0  e9 >>hash2_on
list1:    8b5828  eb >listed
list2:    8b5a28
listed:   50  8bc3  e8 >>key  8bd8  58  e9 >>list1_on
"""
#: With `log` the copy prints each function's name and its two counts as they
#: are: printf(format, first, counter, name).
LOG = "ff7718  ff35 =counter  52  68 =format  ff15 =printf  83c410"
FORMAT = b"%d %d %s\n\0"


def assembled(code: str, base: int, known: dict[str, int]) -> tuple[bytes, dict[str, int]]:
    """`CODE` for the address `base`, and {label: address}."""
    words = [word for line in code.splitlines() for word in line.split("#")[0].split()]
    sizes = {"=": 4, ">>": 4, ">": 1}

    def kind(word: str) -> str:
        return next((mark for mark in ("=", ">>", ">") if word.startswith(mark)), "")

    labels, at = dict(known), base
    for word in words:
        if word.endswith(":"):
            labels[word[:-1]] = at
        else:
            at += sizes[kind(word)] if kind(word) else len(word) // 2
    out = bytearray()
    for word in words:
        if word.endswith(":"):
            continue
        mark = kind(word)
        if not mark:
            out += bytes.fromhex(word)
            continue
        to, size = labels[word[len(mark):]], sizes[mark]
        value = to if mark == "=" else to - (base + len(out) + size)
        out += value.to_bytes(size, "little", signed=mark != "=")
    return bytes(out), labels


def _section(base: int, counts: dict[str, Count], log: bool) -> tuple[bytes, dict[str, int]]:
    """The `.told` section for the address `base`, and where its labels are."""
    known = {**ADDRESSES, **{f"{name}_on": on for name, (_at, _old, on) in HOOKS.items()}}
    code = CODE.replace("LOG", LOG if log else "")
    size = len(assembled(code, base, {**known, "table": 0, "format": 0})[0])
    known["table"] = base + size
    text = known["table"] + 16 * (len(counts) + 1)
    rows, strings = bytearray(), bytearray()
    for name, count in sorted(counts.items()):
        rows += struct.pack("<IIIi", text + len(strings), *count)
        strings += name.encode("latin-1") + b"\0"
    known["format"] = text + len(strings)
    body, labels = assembled(code, base, known)
    return body + rows + bytes(16) + strings + (FORMAT if log else b""), labels


def patch() -> bytes:
    """The code of an empty table: what two searches must have alike."""
    return _section(IMAGE_BASE, {}, False)[0]


def back_end(stock: bytes, counts: dict[str, Count], log: bool = False) -> bytes:
    """The bytes of a c2.exe that is told `counts`, {decorated name: Count}."""
    if hashlib.sha256(stock).hexdigest() != SHA256:
        raise ValueError("this c2.exe is not the one of Visual C++ 5.0 SP3 "
                         "that gruntz.names_in_front.compiler knows")
    for name, count in counts.items():
        if not all(0 <= number < TEMPORARY for number in count[:2]):
            raise ValueError(f"{name}: {tuple(count)} are no counts of names")
    data = bytearray(stock)
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    sections, optional = struct.unpack_from("<H12xH", data, pe + 6)
    align, file_align = struct.unpack_from("<II", data, pe + 24 + 32)
    table = pe + 24 + optional
    headers = [struct.unpack_from("<8sIIII", data, table + 40 * i) for i in range(sections)]
    if table + 40 * (sections + 1) > struct.unpack_from("<I", data, pe + 24 + 60)[0]:
        raise ValueError("c2.exe has no room for the header of another section")

    rva = struct.unpack_from("<I", data, pe + 24 + 56)[0]                  # SizeOfImage
    body, labels = _section(IMAGE_BASE + rva, counts, log)
    for name, (place_, old, _on) in HOOKS.items():
        before = bytes.fromhex(old)
        at = next(pointer + place_ - IMAGE_BASE - start
                  for _name, _size, start, raw, pointer in headers
                  if start <= place_ - IMAGE_BASE < start + raw)
        if data[at:at + len(before)] != before:
            raise ValueError(f"c2.exe does not hold the expected code at {place_:#x}")
        jump = b"\xe9" + struct.pack("<i", labels[name] - (place_ + 5))
        data[at:at + len(before)] = jump.ljust(len(before), b"\x90")
    data += bytes(-len(data) % file_align)
    raw = body + bytes(-len(body) % file_align)
    struct.pack_into("<8sIIIIIIHHI", data, table + 40 * sections, b".told", len(body), rva,
                     len(raw), len(data), 0, 0, 0, 0, 0xE0000060)           # code and data, rwx
    struct.pack_into("<H", data, pe + 6, sections + 1)
    struct.pack_into("<I", data, pe + 24 + 56, rva + len(raw) + -len(raw) % align)
    return bytes(data + raw)


def place(path: Path, wanted: bytes) -> None:
    """Write `wanted` unless it is there. Safe against two compiles at once:
    the file appears by one atomic rename."""
    try:
        if path.read_bytes() == wanted:
            return
    except OSError:
        pass
    path.parent.mkdir(parents=True, exist_ok=True)
    fresh = path.with_name(f".{path.name}.{os.getpid()}")
    try:
        fresh.write_bytes(wanted)
        fresh.replace(path)
    except OSError:
        fresh.unlink(missing_ok=True)
        raise


def told(stock: Path, library: Path, folder: Path, counts: dict[str, Count]) -> Path:
    """`folder`/<digest>/c2.exe for these counts, made if it is missing or not
    what `back_end` gives today, with the library it needs beside it."""
    wanted = back_end(Path(stock).read_bytes(), counts)
    copy = Path(folder) / hashlib.sha256(wanted).hexdigest()[:16] / BACK_END
    place(copy.with_name(LIBRARY), Path(library).read_bytes())
    place(copy, wanted)
    return copy


def flag(counts: dict[str, Count]) -> list[str]:
    """The cl flags that tell the compiler these counts: none without any, so a
    unit without a row is compiled exactly as before."""
    if not counts:
        return []
    from gruntz.core.paths import BUILD
    from gruntz.tool import ToolError
    from gruntz.tool.wine import era_tool, winepath
    try:
        copy = told(era_tool(BACK_END), era_tool(LIBRARY), BUILD / TOLD, counts)
    except ValueError as e:
        raise ToolError(str(e)) from e
    return [f"/B2{winepath(copy)}"]
