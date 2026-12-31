"""gruntz.sibling.listing - normalised disassembly and the difference class.

Two versions of one function are decoded with the repo's objdump wrapper and
reduced to lines that do not depend on where the linker put things: a branch
inside the function loses its offset, a call or jump leaving it loses its
target, and an address inside the image becomes `<abs>`. Jump tables stored
after the code are cut off, since they decode as noise.

Classes:
  same-mix   the two listings use the same multiset of mnemonics, so the
             likely difference is register choice, operand values or order;
  changed    the mnemonic multisets differ.
"""

from __future__ import annotations

import re
from collections import Counter
from difflib import SequenceMatcher
from typing import Callable, NamedTuple

from gruntz.tool import objdump

SAME_MIX, CHANGED = "same-mix", "changed"

_BRANCH = re.compile(r"^(call|jmp|loop\w*|j[a-z]+)\s+0x([0-9a-f]+)$")
_HEX = re.compile(r"0x([0-9a-f]+)")
_PREFIXES = {"rep", "repz", "repnz", "repe", "repne", "lock"}
_FILL = {"nop", "int3"}


class Insn(NamedTuple):
    addr: int
    raw: bytes
    text: str

    @property
    def end(self) -> int:
        return self.addr + len(self.raw)

    @property
    def mnemonic(self) -> str:
        words = self.text.split()
        if not words:
            return ""
        if words[0] in _PREFIXES and len(words) > 1:
            return f"{words[0]} {words[1]}"
        return words[0]

    def branch_target(self) -> int | None:
        m = _BRANCH.match(self.text)
        return int(m.group(2), 16) if m else None


class Line(NamedTuple):
    offset: int      # from the function start
    mnemonic: str
    key: str         # the position-independent form, compared
    shown: str       # the form printed


def parse(listing: str) -> list[Insn]:
    """objdump's rows; a wrapped instruction's byte rows are joined."""
    out: list[Insn] = []
    for row in listing.splitlines():
        parts = row.split("\t")
        if len(parts) < 2 or not parts[0].rstrip().endswith(":"):
            continue
        try:
            addr = int(parts[0].strip()[:-1], 16)
            raw = bytes.fromhex(parts[1].replace(" ", ""))
        except ValueError:
            continue
        text = " ".join(parts[2].split()) if len(parts) > 2 else ""
        if not text and out:
            out[-1] = out[-1]._replace(raw=out[-1].raw + raw)
            continue
        out.append(Insn(addr, raw, text))
    return out


def decode(blob: bytes, address: int) -> list[Insn]:
    """`blob` decoded as code loaded at `address`."""
    return parse(objdump.disassemble(blob, address)) if blob else []


def _inner_references(insn: Insn, lo: int, hi: int) -> list[int]:
    """Addresses inside (lo, hi) an operand names other than as a branch
    target: the function's own jump and index tables."""
    if insn.branch_target() is not None:
        return []
    return [v for v in (int(h, 16) for h in _HEX.findall(insn.text))
            if lo < v < hi and v > insn.addr]


def code_part(insns: list[Insn], lo: int, hi: int) -> list[Insn]:
    """The instructions before the first table the function stores after its
    code (everything, when it stores none)."""
    cut = hi
    for insn in insns:
        if insn.addr >= cut:
            break
        cut = min([cut, *_inner_references(insn, lo, hi)])
    return [i for i in insns if i.addr < cut]


def natural_end(insns: list[Insn], lo: int, hi: int) -> int:
    """Where the function starting at `lo` ends when [lo, hi) may hold the
    next function too: after a return or jump that nothing earlier reaches
    past, followed by fill - up to a 16-aligned address, or 16 bytes of it -
    with code behind it. Returns `hi` when no such point exists."""
    reach = lo
    for i, insn in enumerate(insns):
        target = insn.branch_target()
        if target is not None and lo <= target < hi:
            reach = max(reach, target)
        for ref in _inner_references(insn, lo, hi):
            reach = max(reach, ref + 4)
        if insn.mnemonic not in ("ret", "retn", "jmp") or insn.end <= reach:
            continue
        j = i + 1
        while j < len(insns) and insns[j].mnemonic in _FILL:
            j += 1
        if i + 1 < j < len(insns) and (
                insns[j].addr % 16 == 0 or insns[j].addr - insn.end >= 16):
            return insns[j].addr
    return hi


def overruns(insns: list[Insn], hi: int, slack: int = 0x4000) -> bool:
    """True when a conditional branch goes a little past `hi`: the extent
    was cut short, since only calls and tail jumps leave a function."""
    for insn in insns:
        target = insn.branch_target()
        if target is not None and hi <= target < hi + slack \
                and insn.mnemonic not in ("call", "jmp"):
            return True
    return False


def normalise(insns: list[Insn], lo: int, hi: int,
              absolute: tuple[int, int],
              callee: Callable[[int], str] | None = None) -> list[Line]:
    """Position-independent lines for the instructions of [lo, hi).
    `callee` names the target of a branch that leaves the function."""
    def address(m: re.Match) -> str:
        return "<abs>" if absolute[0] <= int(m.group(1), 16) < absolute[1] \
            else m.group(0)

    out = []
    for insn in insns:
        mnemonic = insn.mnemonic
        target = insn.branch_target()
        if target is None:
            key = shown = _HEX.sub(address, insn.text)
        elif lo <= target < hi:
            key, shown = f"{mnemonic} <L>", f"{mnemonic} +0x{target - lo:x}"
        else:
            key = f"{mnemonic} <fn>"
            shown = f"{mnemonic} <{callee(target) if callee else 'fn'}>"
        out.append(Line(insn.addr - lo, mnemonic, key, shown))
    return out


class Verdict(NamedTuple):
    cls: str
    left: int        # instruction counts
    right: int
    differ: int      # instructions with no equal partner, of the longer side
    ratio: float     # difflib similarity of the two key sequences


def compare(a: list[Line], b: list[Line]) -> Verdict:
    sm = SequenceMatcher(None, [l.key for l in a], [l.key for l in b],
                         autojunk=False)
    same = sum(block.size for block in sm.get_matching_blocks())
    mix = Counter(l.mnemonic for l in a) == Counter(l.mnemonic for l in b)
    total = len(a) + len(b)
    return Verdict(SAME_MIX if mix else CHANGED, len(a), len(b),
                   max(len(a), len(b)) - same,
                   2.0 * same / total if total else 1.0)


def side_by_side(a: list[Line], b: list[Line], width: int = 46) -> list[str]:
    """Rows `left  mark  right`. Marks: blank equal, `~` equal apart from a
    branch offset or callee, `|` different, `<` / `>` on one side only."""
    def cell(line: Line | None) -> str:
        return f"+{line.offset:04x}  {line.shown}" if line else ""

    def row(left: Line | None, mark: str, right: Line | None) -> str:
        return f"{cell(left):<{width}.{width}} {mark} {cell(right)}".rstrip()

    sm = SequenceMatcher(None, [l.key for l in a], [l.key for l in b],
                         autojunk=False)
    rows = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            for left, right in zip(a[i1:i2], b[j1:j2]):
                rows.append(row(left, " " if left.shown == right.shown else "~",
                                right))
            continue
        paired = min(i2 - i1, j2 - j1)
        for k in range(paired):
            rows.append(row(a[i1 + k], "|", b[j1 + k]))
        for left in a[i1 + paired:i2]:
            rows.append(row(left, "<", None))
        for right in b[j1 + paired:j2]:
            rows.append(row(None, ">", right))
    return rows
