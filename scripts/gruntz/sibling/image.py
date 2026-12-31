"""gruntz.sibling.image - one linked program, reduced to what comparison needs.

The code section, the address ranges the masks test against, and a census of
function starts read from the image itself (no symbols exist for a sibling
build). Programs are data: they are read, never executed.
"""

from __future__ import annotations

import hashlib
import re
import struct
import time
from bisect import bisect_right
from pathlib import Path

from gruntz.core.pe import Pe
from gruntz.sibling.mask import absolute_sites

_CALL = re.compile(rb"(?s)(?=([\xe8\xe9])(....))")
_FILL = (0x90, 0xCC)


class ImageError(Exception):
    """The file is not a usable PE32 program."""


class Program:
    def __init__(self, path: Path | str):
        self.path = Path(path)
        try:
            pe = Pe(self.path)
        except (OSError, ValueError, struct.error) as e:
            raise ImageError(f"{self.path}: {e}") from e
        data = pe.data
        header = struct.unpack_from("<I", data, 0x3C)[0]
        self.sha256 = hashlib.sha256(data).hexdigest()
        self.timestamp = struct.unpack_from("<I", data, header + 8)[0]
        self.image_base = pe.image_base
        self.image_size = struct.unpack_from("<I", data, header + 80)[0]
        code = next((s for s in pe.sections
                     if s["name"].startswith((".text", "CODE"))), None)
        if code is None:
            raise ImageError(f"{self.path}: no code section")
        self.text_rva = code["va"]
        self.text = data[code["rptr"]:code["rptr"] + code["rsize"]]
        self._pe = pe
        self._code_name = code["name"]
        self._starts: list[int] | None = None
        self._thunks = None

    @property
    def linked(self) -> str:
        return time.strftime("%Y-%m-%d", time.gmtime(self.timestamp))

    @property
    def code_range(self) -> tuple[int, int]:
        """[lo, hi) of the code section, as RVAs."""
        return self.text_rva, self.text_rva + len(self.text)

    @property
    def absolute_range(self) -> tuple[int, int]:
        """[lo, hi) of the values that are addresses inside the image."""
        return self.image_base + 0x1000, self.image_base + self.image_size

    def body(self, rva: int, size: int) -> bytes:
        off = rva - self.text_rva
        if off < 0 or off + size > len(self.text):
            return b""
        return self.text[off:off + size]

    # -- incremental-link thunks -------------------------------------------

    @property
    def thunk_end(self) -> int:
        """RVA past the table of `jmp rel32` thunks an incremental link puts
        at the head of the code section (the section start when absent).
        Slots are five bytes; an unused one is filled with INT3."""
        if self._thunks is None:
            off = used = 0
            while off + 5 <= len(self.text):
                if self.text[off] == 0xE9:
                    used += 1
                elif self.text[off:off + 5] != b"\xcc" * 5:
                    break
                off += 5
            self._thunks = self.text_rva + (off if used >= 2 else 0)
        return self._thunks

    def through_thunk(self, rva: int) -> int:
        """The function a call to `rva` reaches (one thunk hop at most)."""
        off = rva - self.text_rva
        if self.text_rva <= rva < self.thunk_end and off % 5 == 0 \
                and self.text[off] == 0xE9:
            return rva + 5 + struct.unpack_from("<i", self.text, off + 1)[0]
        return rva

    # -- function starts ----------------------------------------------------

    def starts(self) -> list[int]:
        """Sorted RVAs where a function starts, as far as the image shows:
        16-aligned targets of a direct call, of a thunk, of a pointer stored
        in a data section, and - only where fill precedes the target - of a
        jump or of an address written in the code; also every 16-aligned
        address that follows fill which itself follows a return, a jump or a
        jump table. A function that nothing references and that no fill
        precedes is missing, so an extent taken from this list can run into
        the next body."""
        if self._starts is None:
            self._starts = sorted(_scan_starts(self))
        return self._starts

    def next_start(self, rva: int, extra: list[int] = ()) -> int:
        """The first known start after `rva` (the section end when none)."""
        best = self.code_range[1]
        for known in (self.starts(), extra):
            i = bisect_right(known, rva)
            if i < len(known):
                best = min(best, known[i])
        return best


def _ends_a_function(text: bytes, off: int, absolute: tuple[int, int],
                     fill: bool = True) -> bool:
    """True when the bytes before `off` can close the previous function:
    fill (when `fill`), a return, an unconditional jump, or the tail of a
    jump table."""
    if off == 0:
        return True
    if text[off - 1] == 0xC3 or (fill and text[off - 1] in _FILL):
        return True
    if off >= 3 and text[off - 3] == 0xC2:
        return True
    if off >= 5 and text[off - 5] == 0xE9:
        return True
    if off >= 2 and (text[off - 2] == 0xEB or (
            text[off - 2] == 0xFF and 0xE0 <= text[off - 1] <= 0xE7)):
        return True
    if (off >= 6 and text[off - 6:off - 4] == b"\xff\x25") or (
            off >= 7 and text[off - 7:off - 5] == b"\xff\x24"):
        return True
    if off >= 4:
        value = struct.unpack_from("<I", text, off - 4)[0]
        if absolute[0] <= value < absolute[1]:
            return True
    return False


def _scan_starts(prog: Program) -> set[int]:
    text, base = prog.text, prog.text_rva
    n = len(text)
    out: set[int] = set()
    lo = prog.image_base + base

    def table(off: int) -> bool:
        """A jump table starts here: its first entry is a code address."""
        return off + 4 <= n and \
            lo <= struct.unpack_from("<I", text, off)[0] < lo + n

    def admit(off: int, after_call: bool):
        """`after_call`: the previous function may also end in a call (to
        a function that does not return)."""
        if 0 <= off < n and (base + off) % 16 == 0 and not table(off) \
                and text[off] not in _FILL and (
                _ends_a_function(text, off, prog.absolute_range)
                or (after_call and off >= 5 and text[off - 5] == 0xE8)):
            out.add(base + off)

    def admit_after_fill(off: int):
        if 0 < off < n and (base + off) % 16 == 0 and text[off - 1] in _FILL \
                and text[off] not in _FILL and not table(off):
            out.add(base + off)

    for m in _CALL.finditer(text):
        k = m.start(2)
        target = k + 4 + struct.unpack_from("<i", text, k)[0]
        if target == k + 4:
            continue
        if m.group(1) == b"\xe8":
            admit(target, True)
        else:
            admit_after_fill(target)
    for off in range(0, prog.thunk_end - base, 5):
        if text[off] == 0xE9:
            admit(off + 5 + struct.unpack_from("<i", text, off + 1)[0], True)
    for off in range(16 - base % 16, n, 16):
        if text[off] in _FILL or text[off - 1] not in _FILL or table(off):
            continue
        end = off - 1
        while end > 0 and text[end - 1] in _FILL:
            end -= 1
        if _ends_a_function(text, end, prog.absolute_range, fill=False):
            out.add(base + off)
    for site in absolute_sites(text, lo, lo + n):
        admit_after_fill(struct.unpack_from("<I", text, site)[0] - lo)
    for sec in prog._pe.sections:
        if sec["name"] in (prog._code_name, ".rsrc", ".reloc"):
            continue
        raw = prog._pe.data[sec["rptr"]:sec["rptr"] + sec["rsize"]]
        for (value,) in struct.iter_unpack("<I", raw[:len(raw) & ~3]):
            if lo <= value < lo + n:
                admit(value - lo, False)
    return out
