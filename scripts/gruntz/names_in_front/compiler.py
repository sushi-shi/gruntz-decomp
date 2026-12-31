"""gruntz.names_in_front.compiler - a copy of the front end that counts on.

    c1xx.dll                                   build/told/<N>/c1xx.dll
    | .datafe  the next name gets 16 |         | .datafe  the next name gets 16 + N |

The C++ front end of Visual C++ 5.0 gives every declared name the next value
of one counter, the dword at RVA 0xccb58 of c1xx.dll (docs/vc5/names-in-front.md).
The image holds 16 there: the first name the compiler declares for itself gets
16, the first name of an empty source gets 163. The copy holds 16 + N, so every
name of the unit is numbered N higher, exactly as with N `typedef`s in front of
the first include. Nothing else differs: no name is declared, no memory is
taken, no line moves.

`cl /Bx<path>` makes the driver load that copy instead of its own c1xx.dll, so
the rest of the toolchain stays the pinned one in the nix store.

Only this one file is known. Another c1xx.dll is refused by its hash rather
than patched at an offset that means something else there.
"""

from __future__ import annotations

import hashlib
import os
import struct
from pathlib import Path

FIRST_PASS = "c1xx.dll"
#: c1xx.dll of Visual C++ 5.0 Service Pack 3 (the pinned toolchain's).
SHA256 = "e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9"
#: File offset of the counter (section .datafe, RVA 0xccb58) and what the
#: image holds there before the front end has declared anything.
NEXT, FIRST = 0xBA158, 16
#: Told copies, one per count: build/told/<N>/c1xx.dll.
TOLD = "told"


def first_pass(stock: bytes, more: int) -> bytes:
    """The bytes of a c1xx.dll whose counter starts `more` later."""
    if more < 0:
        raise ValueError(f"names in front cannot be negative: {more}")
    if hashlib.sha256(stock).hexdigest() != SHA256:
        raise ValueError("this c1xx.dll is not the one of Visual C++ 5.0 SP3 "
                         "that gruntz.names_in_front.compiler knows")
    if struct.unpack_from("<I", stock, NEXT)[0] != FIRST:
        raise ValueError("c1xx.dll does not hold the counter's first value "
                         "where it is expected")
    data = bytearray(stock)
    struct.pack_into("<I", data, NEXT, FIRST + more)
    return bytes(data)


def told(stock: Path, folder: Path, more: int) -> Path:
    """`folder`/<more>/c1xx.dll, made if it is missing or not what
    `first_pass` gives today. Safe against two compiles wanting it at once:
    the file appears by one atomic rename."""
    wanted = first_pass(Path(stock).read_bytes(), more)
    place = Path(folder) / str(more) / FIRST_PASS
    try:
        if place.read_bytes() == wanted:
            return place
    except OSError:
        pass
    place.parent.mkdir(parents=True, exist_ok=True)
    fresh = place.with_name(f".{FIRST_PASS}.{os.getpid()}")
    try:
        fresh.write_bytes(wanted)
        fresh.replace(place)
    except OSError:
        fresh.unlink(missing_ok=True)
        raise
    return place


def flag(more: int) -> list[str]:
    """The cl flags that tell the compiler `more` names in front: none for 0,
    so a unit without a row is compiled exactly as before."""
    if not more:
        return []
    from gruntz.core.paths import BUILD
    from gruntz.tool import ToolError
    from gruntz.tool.wine import era_tool, winepath
    try:
        copy = told(era_tool(FIRST_PASS), BUILD / TOLD, more)
    except ValueError as e:
        raise ToolError(str(e)) from e
    return [f"/Bx{winepath(copy)}"]
