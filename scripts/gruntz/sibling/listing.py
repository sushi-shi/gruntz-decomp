"""gruntz.sibling.listing - the normalised disassembly a person reads.

objdump's text for one function, reduced to what does not depend on where the
linker put things: a branch inside the function shows its offset, a call or
jump leaving it the function it reaches, and an address inside the image is
`<abs>`. Which lines are partners, and what differs between them, is decided
by `gruntz.sibling.shape`.
"""

from __future__ import annotations

import re
from typing import Callable, NamedTuple, Sequence

from gruntz.sibling import shape
from gruntz.tool import objdump

_BRANCH = re.compile(r"^(call|jmp|loop\w*|j[a-z]+)\s+0x([0-9a-f]+)$")
_HEX = re.compile(r"0x([0-9a-f]+)")


class Insn(NamedTuple):
    addr: int
    raw: bytes
    text: str

    def branch_target(self) -> int | None:
        m = _BRANCH.match(self.text)
        return int(m.group(2), 16) if m else None


class Line(NamedTuple):
    offset: int         # from the function start
    shown: str
    insn: shape.Insn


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


def lines(code: Sequence[shape.Insn], blob: bytes, hi: int,
          absolute: tuple[int, int],
          callee: Callable[[int], str] | None = None) -> list[Line]:
    """The lines of the instructions `code`, whose bytes are `blob`, of a
    function that ends at `hi`. `callee` names the target of a branch that
    leaves it."""
    def address(m: re.Match) -> str:
        return "<abs>" if absolute[0] <= int(m.group(1), 16) < absolute[1] \
            else m.group(0)

    if not code:
        return []
    lo = code[0].at
    texts = {insn.addr: insn for insn in decode(blob, lo)}
    out = []
    for insn in code:
        text = texts.get(insn.at)
        target = text.branch_target() if text else None
        if text is None:
            shown = shape.mnemonic(insn.token)
        elif target is None:
            shown = _HEX.sub(address, text.text)
        elif lo <= target < hi:
            shown = f"{text.text.split()[0]} +0x{target - lo:x}"
        else:
            shown = f"{text.text.split()[0]} " \
                    f"<{callee(target) if callee else 'fn'}>"
        out.append(Line(insn.at - lo, shown, insn))
    return out


def side_by_side(a: list[Line], b: list[Line], width: int = 46) -> list[str]:
    """Rows `left  mark  right`. Marks: blank equal, `~` equal apart from a
    branch offset or callee, `#` equal apart from a number, `|` different,
    `<` / `>` on one side only."""
    def cell(line: Line | None) -> str:
        return f"+{line.offset:04x}  {line.shown}" if line else ""

    def row(left: Line | None, mark: str, right: Line | None) -> str:
        return f"{cell(left):<{width}.{width}} {mark} {cell(right)}".rstrip()

    def mark(left: Line, right: Line) -> str:
        if left.insn.compared != right.insn.compared:
            return "#"
        return " " if left.shown == right.shown else "~"

    rows = []
    for tag, i1, i2, j1, j2 in shape.matching([x.insn for x in a],
                                              [x.insn for x in b]):
        if tag == "equal":
            for left, right in zip(a[i1:i2], b[j1:j2]):
                rows.append(row(left, mark(left, right), right))
            continue
        paired = min(i2 - i1, j2 - j1)
        for k in range(paired):
            rows.append(row(a[i1 + k], "|", b[j1 + k]))
        for left in a[i1 + paired:i2]:
            rows.append(row(left, "<", None))
        for right in b[j1 + paired:j2]:
            rows.append(row(None, ">", right))
    return rows


def around(rows: list[str], width: int, context: int | None) -> list[str]:
    """Only the rows with a mark other than `~`, and `context` rows on both
    sides of each; every row when `context` is None."""
    if context is None:
        return rows
    keep: set[int] = set()
    for i, text in enumerate(rows):
        if text[width + 1:width + 2] not in ("", " ", "~"):
            keep.update(range(i - context, i + context + 1))
    out, last = [], -1
    for i in sorted(k for k in keep if 0 <= k < len(rows)):
        if i != last + 1:
            out.append("...")
        out.append(rows[i])
        last = i
    if last + 1 < len(rows):
        out.append("...")
    return out
