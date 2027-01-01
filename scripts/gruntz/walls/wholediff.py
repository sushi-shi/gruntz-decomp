"""gruntz walls diff - one whole function, ours and retail's, side by side.

    gruntz walls diff <rva|mangled|CClass::Member> [--context N] [--summary]

Every instruction of both sides in one aligned listing, from the normalized
pair objdiff scored. A row that agrees shows the instruction once (`=` stands
for retail's). A row that differs is marked with its class:

    R  register     the same instruction in other registers
    S  stack slot   the same instruction on another [esp+N]
    O  order        the same instruction stands elsewhere on the other side;
                    the row names where
    V  operand      another immediate, displacement or width
    C  call target  a call that reaches another function
    G  referent     the same instruction on another global, string or vtable
    B  branch       a jump whose destination is another place of the function,
                    or on another condition
    <  only ours    no counterpart in retail
    >  only retail  no counterpart in ours

Branch displacements are compared by where they lead, so an instruction of
another size above them makes no difference. Switch tables are data and are not
listed (`gruntz walls switchmap`). The classes say what differs and not why:
`walls diagnose` names the wall, `walls semdiff` compares the operands as sets.
"""

from __future__ import annotations

import argparse
import re
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from typing import NamedTuple

from gruntz.walls.semdiff import Line, pair_lines

SAME, REGISTER, STACK, ORDER, OPERAND, CALL, REFERENT, BRANCH, OURS, RETAIL = \
    " ", "R", "S", "O", "V", "C", "G", "B", "<", ">"
CLASSES = ((REGISTER, "register"), (STACK, "stack slot"), (ORDER, "order"),
           (OPERAND, "operand"), (CALL, "call target"), (REFERENT, "referent"),
           (BRANCH, "branch"), (OURS, "only ours"), (RETAIL, "only retail"))

_JUMP = re.compile(r"^(j\w+|loop\w*)\s+0x([0-9a-f]+)$")
_CALL = re.compile(r"^call\s+0x([0-9a-f]+)$")
_REGISTER = re.compile(r"\b(?:(e(?:[abcd]x|[sd]i|bp))|([abcd]x|[sd]i|bp)|([abcd][lh]))\b")
_STACK = re.compile(r"(\[esp(?:\+\w+(?:\*\d)?)?)[+-]0x[0-9a-f]+\]")
_NUMBER = re.compile(r"\b0x[0-9a-f]+\b")
#: how far from its place, in instructions, an instruction counts as moved: the
#: very same one, and one that also got other registers
MOVE_WINDOW, LOOSE_WINDOW = 40, 8
#: a gap with more pairs than this is listed one side after the other
GAP_CELLS = 400_000


class Insn(NamedTuple):
    addr: int
    text: str                     # as shown; a transfer inside the function has no address
    ref: str                      # the relocation's target, "" without one
    goes: int | None              # destination of a jump inside the function

    @property
    def op(self) -> str:
        return self.text.split(" ", 1)[0]


class Row(NamedTuple):
    mark: str
    ours: Insn | None
    retail: Insn | None
    elsewhere: int | None = None  # ORDER: the offset on the other side


def instructions(lines: list[Line], own: str) -> list[Insn]:
    out = []
    for line in lines:
        text, ref, goes = line.asm, line.ref or "", None
        call, jump = _CALL.match(text), _JUMP.match(text)
        if call:
            # a self call has a relocation on one side only
            ref = ref or (own if int(call[1], 16) == 0 else "")
            text = "call" if ref else text
        elif jump and not ref:
            text, goes = jump[1], int(jump[2], 16)
        elif jump:
            text = jump[1]
        elif ref == own:
            # the offset of a switch table moves with the size of the function
            text = _NUMBER.sub("table", text)
        out.append(Insn(line.addr, text, ref, goes))
    return out


def _registers(text: str) -> str:
    return _REGISTER.sub(lambda m: "r32" if m[1] else "r16" if m[2] else "r8", text)


def _slots(text: str) -> str:
    return _STACK.sub(r"\1+N]", text)


def _shape(insn: Insn) -> tuple:
    """What two aligned instructions must share: everything but the choice of
    registers and stack slots."""
    return _slots(_registers(insn.text)), insn.ref


def _exact(insn: Insn) -> tuple:
    return insn.text, insn.ref


def _likeness(a: Insn, b: Insn) -> int:
    """How well two instructions of a gap pair; 0 when they do not."""
    if a.op != b.op:
        return 1 if a.goes is not None and b.goes is not None else 0
    score = 2
    score += _NUMBER.sub("N", _shape(a)[0]) == _NUMBER.sub("N", _shape(b)[0])
    return score + 2 * (bool(a.ref) and a.ref == b.ref)


def _pair_gap(ours: list[int], retail: list[int], a: list[Insn], b: list[Insn]):
    """The heaviest order-preserving pairing of what an alignment left over."""
    n, m = len(ours), len(retail)
    if not n or not m or n * m > GAP_CELLS:
        return []
    best = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            like = _likeness(a[ours[i]], b[retail[j]])
            best[i][j] = max(best[i + 1][j], best[i][j + 1],
                             like + best[i + 1][j + 1] if like else 0)
    pairs, i, j = [], 0, 0
    while i < n and j < m:
        like = _likeness(a[ours[i]], b[retail[j]])
        if like and best[i][j] == like + best[i + 1][j + 1]:
            pairs.append((ours[i], retail[j]))
            i, j = i + 1, j + 1
        elif best[i][j] == best[i + 1][j]:
            i += 1
        else:
            j += 1
    return pairs


def _moved(ours: list[int], retail: list[int], a: list[Insn], b: list[Insn],
           place) -> dict[int, int]:
    """{index in ours: index in retail} of leftovers that are the same
    instruction a little further on; the nearest copy is taken."""
    moves = {}
    for alike, window in ((_exact, MOVE_WINDOW), (_shape, LOOSE_WINDOW)):
        waiting = defaultdict(list)
        for j in set(retail).difference(moves.values()):
            waiting[alike(b[j])].append(j)
        for i in ours:
            copies = waiting.get(alike(a[i]), []) if i not in moves else []
            near = min(copies, key=lambda j: (abs(j - place(i)), j), default=None)
            if near is not None and abs(near - place(i)) <= window:
                moves[i] = near
                copies.remove(near)
    return moves


def _mark(ours: Insn, retail: Insn, leads_alike) -> str:
    if ours.goes is not None and retail.goes is not None:
        return SAME if ours.op == retail.op and leads_alike(ours.goes, retail.goes) \
            else BRANCH
    if ours.ref != retail.ref:
        return CALL if ours.op == retail.op == "call" else REFERENT
    if ours.text == retail.text:
        return SAME
    if _slots(ours.text) == _slots(retail.text):
        return STACK
    return REGISTER if _shape(ours) == _shape(retail) else OPERAND


def align(a: list[Insn], b: list[Insn]) -> list[Row]:
    """Both sides as rows, each in its own order."""
    matcher = SequenceMatcher(None, [_shape(x) for x in a], [_shape(x) for x in b],
                              autojunk=False)
    blocks = matcher.get_matching_blocks()          # ends with (len(a), len(b), 0)
    partner = {i + k: j + k for i, j, size in blocks for k in range(size)}
    gaps, i0, j0 = [], 0, 0
    for i, j, size in blocks:
        gaps.append((list(range(i0, i)), list(range(j0, j))))
        i0, j0 = i + size, j + size

    def place(i: int) -> int:
        """Where retail stands when ours is at i."""
        block = max((x for x in blocks if x[0] <= i), default=blocks[0])
        return block[1] + i - block[0]
    moves = _moved([i for gap in gaps for i in gap[0]], [j for gap in gaps for j in gap[1]],
                   a, b, place)
    taken = set(moves.values())
    for ours, retail in gaps:
        partner.update(_pair_gap([i for i in ours if i not in moves],
                                 [j for j in retail if j not in taken], a, b))

    offsets_a, offsets_b = {x.addr: i for i, x in enumerate(a)}, {x.addr: j for j, x in enumerate(b)}

    def landing(index: int | None, side: dict, size: int) -> int | None:
        """The first aligned instruction at or after a destination."""
        while index is not None and index < size and index not in side:
            index += 1
        return index
    back = {j: i for i, j in partner.items()}

    def leads_alike(ours: int, retail: int) -> bool:
        i = landing(offsets_a.get(ours), partner, len(a))
        j = landing(offsets_b.get(retail), back, len(b))
        if i is None or j is None:
            return i is j                           # both leave the listed code
        return partner.get(i, len(b)) == j
    came_from = {j: i for i, j in moves.items()}
    rows, j = [], 0

    def retail_until(stop: int) -> None:
        nonlocal j
        while j < stop:
            source = came_from.get(j)
            rows.append(Row(RETAIL, None, b[j]) if source is None
                        else Row(ORDER, None, b[j], a[source].addr))
            j += 1
    for i, insn in enumerate(a):
        if i in partner:
            retail_until(partner[i])
            rows.append(Row(_mark(insn, b[j], leads_alike), insn, b[j]))
            j += 1
        elif i in moves:
            rows.append(Row(ORDER, insn, None, b[moves[i]].addr))
        else:
            rows.append(Row(OURS, insn, None))
    retail_until(len(b))
    return rows


def counts(rows: list[Row]) -> Counter:
    """Differences by class; a moved instruction has a row on each side and
    counts once."""
    out = Counter(row.mark for row in rows if row.mark != SAME)
    if out[ORDER]:
        out[ORDER] //= 2
    return out


class Tally(NamedTuple):
    """How much of a function stands beside its counterpart. It still moves
    where objdiff gives two versions of a hard function the same 0.00."""
    aligned: int                  # instructions with one of the other side beside them
    same: int                     # of those, the ones without a difference
    total: int                    # of the longer side

    def __str__(self) -> str:
        return f"{self.aligned}/{self.total} aligned, {self.same} the same"


def tally(rows: list[Row]) -> Tally:
    ours = sum(row.ours is not None for row in rows)
    retail = sum(row.retail is not None for row in rows)
    return Tally(sum(row.ours is not None and row.retail is not None for row in rows),
                 sum(row.mark == SAME for row in rows), max(ours, retail))


def tallies(unit: str, names, pair=None) -> dict[str, Tally]:
    """The tallies of some functions of a unit; one that a side lacks has none."""
    from gruntz.walls import semdiff
    out = {}
    for name in names:
        try:
            ours, retail = semdiff.function_lines(unit, name, pair or semdiff.NORM)
        except (OSError, ValueError):
            continue                   # no such object, or not in it
        if ours and retail:
            out[name] = tally(align(instructions(ours, name), instructions(retail, name)))
    return out


def summary(rows: list[Row]) -> str:
    found = counts(rows)
    return ", ".join(f"{name} {found[mark]}" for mark, name in CLASSES if found[mark]) \
        or "no difference"


WIDTH = 50


def _cell(insn: Insn | None, whole: bool) -> str:
    if insn is None:
        return ""
    text = insn.text if insn.goes is None else f"{insn.text} {insn.goes:#x}"
    if insn.ref:
        ref = insn.ref if whole or len(insn.ref) <= 40 else insn.ref[:37] + "..."
        text += f"  {{{ref}}}"
    return text


def listing(rows: list[Row], context: int | None = None) -> list[str]:
    """The rows as text; with `context` only the differences and so many rows
    around each."""
    shown = range(len(rows))
    if context is not None:
        shown = sorted({k for i, row in enumerate(rows) if row.mark != SAME
                        for k in range(max(0, i - context), min(len(rows), i + context + 1))})
    lines, last = [], -1
    for index in shown:
        if index != last + 1:
            lines.append("    ...")
        last = index
        mark, ours, retail, elsewhere = rows[index]
        left = f"{ours.addr:4x}  {_cell(ours, mark != SAME)}" if ours else ""
        right = (f"{retail.addr:4x}  {'=' if mark == SAME else _cell(retail, True)}"
                 if retail else "")
        if elsewhere is not None:
            note = f"[{'retail' if ours else 'ours'} {elsewhere:x}]"
            left, right = (left, note) if ours else (note, right)
        lines.append(f"{mark} {left:<{WIDTH}} | {right}".rstrip())
    if last != len(rows) - 1:
        lines.append("    ...")
    return lines


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls diff", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("token", help="hex rva, mangled name, or CClass::Member")
    ap.add_argument("-C", "--context", type=int, metavar="N",
                    help="only the differing instructions and N around each "
                         "(default: the whole function)")
    ap.add_argument("--summary", action="store_true",
                    help="only the counts of each class of difference")
    args = ap.parse_args(argv)
    binding, ours, retail = pair_lines(args.token)
    a, b = instructions(ours, binding.name), instructions(retail, binding.name)
    rows = align(a, b)
    found = tally(rows)
    print(f"{binding.name}  0x{binding.rva:06x}  [{binding.unit}]")
    print(f"  ours {len(a)} instructions, retail {len(b)}: {found}; {summary(rows)}")
    if args.summary or found.same == len(a) == len(b):
        return 0
    print(f"  {'ours':<{WIDTH}} | retail")
    print("\n".join(listing(rows, args.context)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
