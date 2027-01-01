"""gruntz.sibling.codes - the instructions of one program, function by function.

A retail function has a stated size. In another build only the function starts
are known, and some of those are missing, so an extent is read from the code:
it runs to the next known start, on past a start that one of its conditional
branches jumps over, and stops early at a natural end.
"""

from __future__ import annotations

from gruntz.sibling import shape
from gruntz.sibling.image import Program
from gruntz.sibling.mask import strip_padding
from gruntz.sibling.shape import Insn

_FILL = (b"\x90", b"\xcc")
_RETURN = ("ret", "jmp")


def natural_end(insns: list[Insn], lo: int, hi: int) -> int:
    """Where the function starting at `lo` ends when [lo, hi) may hold the
    next function too: after a return or jump that nothing earlier reaches
    past, followed by fill - up to a 16-aligned address, or 16 bytes of it -
    with code behind it. Returns `hi` when no such point exists."""
    reach = lo
    for i, insn in enumerate(insns):
        if insn.target is not None and lo <= insn.target < hi:
            reach = max(reach, insn.target)
        if shape.mnemonic(insn.token) not in _RETURN or insn.end <= reach:
            continue
        j = i + 1
        while j < len(insns) and insns[j].token in _FILL:
            j += 1
        if i + 1 < j < len(insns) and (
                insns[j].at % 16 == 0 or insns[j].at - insn.end >= 16):
            return insns[j].at
    return hi


def overruns(insns: list[Insn], hi: int, slack: int = 0x4000) -> bool:
    """True when a conditional branch goes a little past `hi`: the extent
    was cut short, since only calls and tail jumps leave a function."""
    return any(insn.target is not None and hi <= insn.target < hi + slack
               and insn.token[:1] == b"\x0f" for insn in insns)


class Codes:
    """The decoded functions of one program, each decoded once."""

    def __init__(self, prog: Program, sizes: dict[int, int], known: list[int]):
        """`sizes` states exact extents, `known` adds function starts to the
        ones the program shows."""
        self.prog, self.sizes, self.known = prog, sizes, known
        self._cache: dict[int, tuple[list[Insn], int]] = {}

    def read(self, rva: int, size: int, limit: int | None = None) -> list[Insn]:
        prog = self.prog
        return shape.decode(prog.body(rva, size), prog.image_base + rva,
                            prog.absolute_range, limit)

    def code(self, rva: int) -> tuple[list[Insn], int]:
        """(instructions without trailing fill or tables, size)."""
        got = self._cache.get(rva)
        if got is None:
            got = self._cache[rva] = self._decoded(rva)
        return got

    def insns(self, rva: int) -> list[Insn]:
        return self.code(rva)[0]

    def _decoded(self, rva: int) -> tuple[list[Insn], int]:
        prog = self.prog
        lo = prog.image_base + rva
        size = self.sizes.get(rva)
        if size is not None:
            return _without_fill(self.read(rva, size)), size
        end = prog.next_start(rva, self.known)
        for _ in range(4):
            size = len(strip_padding(prog.body(rva, end - rva)))
            insns = self.read(rva, size)
            if not overruns(insns, lo + size):
                break
            end = prog.next_start(end, self.known)
        natural = natural_end(insns, lo, lo + size)
        if natural < lo + size:
            size = len(strip_padding(prog.body(rva, natural - lo)))
            insns = self.read(rva, size)
        return _without_fill(insns), size


def _fills(insn: Insn) -> bool:
    """NOP, INT3, and the moves of nothing (`mov edi,edi`, `lea ecx,[ecx+0]`)
    that align a jump table behind the code."""
    return insn.token in (*_FILL, b"\x8b\xff") or (
        insn.token[:1] == b"\x8d" and insn.token[1] < 0x80
        and insn.numbers[0][1] == 0)


def _without_fill(insns: list[Insn]) -> list[Insn]:
    end = len(insns)
    while end and _fills(insns[end - 1]):
        end -= 1
    if end and shape.mnemonic(insns[end - 1].token) in _RETURN:
        return insns[:end]
    return insns
