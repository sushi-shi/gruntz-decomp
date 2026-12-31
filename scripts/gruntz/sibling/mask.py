"""gruntz.sibling.mask - position-independent byte patterns.

A function's bytes differ between two links of the same source only in the
fields the linker fills: rel32 call/jump displacements and absolute addresses.
A Pattern is the body with those fields wildcarded; `find_all` searches
another image's code for it.

Two ways to decide which fields are link-filled:

  image_mask   the body comes from a linked image, so the fields are GUESSED:
               every rel32 after E8/E9/0F 8x that leaves the function but
               lands in the code section, and every dword whose value is an
               address inside the image. The scan runs at every byte offset,
               not at instruction boundaries.
  reloc_mask   the body comes from a COFF object, so the relocation table
               says exactly which four-byte fields are filled.
"""

from __future__ import annotations

import re
import struct
from typing import Iterator, NamedTuple

#: Fewer fixed bytes than this cannot identify a function; such a body is
#: reported as too short and never searched.
MIN_COMPARE = 24

_REL32 = re.compile(rb"(?s)(?=(?:[\xe8\xe9]|\x0f[\x80-\x8f])(....))")


class Pattern(NamedTuple):
    size: int                                # body length, wildcards included
    segments: tuple[tuple[int, bytes], ...]  # (offset, fixed bytes), ascending
    fixed: int                               # count of fixed bytes
    anchor: int                              # index of the longest segment

    @property
    def comparable(self) -> bool:
        return self.fixed >= MIN_COMPARE


def absolute_sites(body: bytes, lo: int, hi: int) -> Iterator[int]:
    """Offsets of the dwords whose value lies in [lo, hi)."""
    n = len(body)
    if hi <= lo or n < 4:
        return
    top = lo >> 24
    if top == (hi - 1) >> 24:
        # One regex pass over the two high bytes, then the exact test.
        third = bytes(range((lo >> 16) & 0xFF, (((hi - 1) >> 16) & 0xFF) + 1))
        rx = re.compile(b"(?s)(?=..[" + re.escape(third) + b"]"
                        + re.escape(bytes([top])) + b")")
        for m in rx.finditer(body):
            if lo <= struct.unpack_from("<I", body, m.start())[0] < hi:
                yield m.start()
        return
    for i in range(n - 3):
        if lo <= struct.unpack_from("<I", body, i)[0] < hi:
            yield i


def image_mask(body: bytes, start: int, code: tuple[int, int],
               absolute: tuple[int, int]) -> bytearray:
    """The wildcard map (1 = link-filled) of a body carved out of an image.

    `start` is the body's address and `code` the code section's [lo, hi), all
    in one address space; `absolute` is the [lo, hi) of values that count as
    an address stored in the image.
    """
    n = len(body)
    mask = bytearray(n)
    for m in _REL32.finditer(body):
        k = m.start(1)
        target = start + k + 4 + struct.unpack_from("<i", body, k)[0]
        if code[0] <= target < code[1] and not start <= target < start + n:
            mask[k:k + 4] = b"\1\1\1\1"
    for i in absolute_sites(body, *absolute):
        mask[i:i + 4] = b"\1\1\1\1"
    return mask


def reloc_mask(size: int, sites) -> bytearray:
    """The wildcard map of an object body: four bytes at each relocation
    site (offsets relative to the body; partial overlaps are clipped)."""
    mask = bytearray(size)
    for site in sites:
        for i in range(max(site, 0), min(site + 4, size)):
            mask[i] = 1
    return mask


def make_pattern(body: bytes, mask: bytearray) -> Pattern:
    segments = []
    fixed = i = 0
    n = len(body)
    while i < n:
        j = i
        if mask[i]:
            while j < n and mask[j]:
                j += 1
        else:
            while j < n and not mask[j]:
                j += 1
            segments.append((i, bytes(body[i:j])))
            fixed += j - i
        i = j
    anchor = max(range(len(segments)), key=lambda s: len(segments[s][1]),
                 default=0)
    return Pattern(n, tuple(segments), fixed, anchor)


def matches_at(text: bytes, pos: int, pat: Pattern) -> bool:
    if pos < 0 or pos + pat.size > len(text):
        return False
    return all(text.startswith(lit, pos + off) for off, lit in pat.segments)


def find_all(text: bytes, pat: Pattern, limit: int | None = None) -> list[int]:
    """Every offset of `text` where the pattern matches, ascending."""
    out: list[int] = []
    if not pat.segments:
        return out
    off, lit = pat.segments[pat.anchor]
    last = len(text) - pat.size
    pos = text.find(lit, off)
    while pos >= 0:
        begin = pos - off
        if begin > last:
            break
        if all(text.startswith(l, begin + o) for o, l in pat.segments):
            out.append(begin)
            if limit is not None and len(out) >= limit:
                break
        pos = text.find(lit, pos + 1)
    return out


def strip_padding(body: bytes) -> bytes:
    """Drop the linker/compiler fill (NOP, INT3) after a body."""
    return body.rstrip(b"\x90\xcc")
