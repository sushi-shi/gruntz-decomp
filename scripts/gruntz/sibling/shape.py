"""gruntz.sibling.shape - a function's instructions with the numbers left out.

The same source compiled around another class layout gives the same
instructions with other numbers in them: a member at 0x3c for 0x34, another
size, another constant. A TOKEN is one instruction without its numbers:
opcode, operand kinds, registers and scale. Displacements, immediates and
branch distances are the instruction's NUMBERS and are compared apart.

Two encodings of one instruction that differ only in the size of a number
(`push 8` / `push 0x100`, `[esi+0x7c]` / `[esi+0x80]`, `[esi]` / `[esi+4]`,
the short forms for EAX) have the same token: a member that moves across 0x80
changes the encoding and not the code. The width is kept with each number.

Kinds of numbers:

  member    the displacement from a register
  frame     the displacement from ESP (or a frame EBP), the frame's own size
  constant  an immediate
  address   a value inside the image, filled by the linker
  branch    a jump inside the function
  callee    a call or jump that leaves it

The decoder covers what the 32-bit compilers of 1997-1999 emit. It works on
bytes alone and is fast enough to read whole programs; `gruntz.sibling.listing`
uses objdump for what a person reads.
"""

from __future__ import annotations

import struct
from collections import Counter
from difflib import SequenceMatcher
from typing import NamedTuple, Sequence

MEMBER, FRAME, CONSTANT = "member", "frame", "constant"
ADDRESS, BRANCH, CALLEE = "address", "branch", "callee"
#: What the linker or the position decides; equal whenever the kinds are.
FILLED = (ADDRESS, BRANCH, CALLEE)

_PREFIX = frozenset((0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0x66, 0x67,
                     0xF0, 0xF2, 0xF3))


def _tables():
    """(modrm?, immediate kind) per one-byte opcode and per 0F opcode.
    Immediate kinds: 0 none, 1 imm8, 2 imm16, 4 imm32 (16 with prefix 66),
    5 rel8, 6 rel32, 7 moffs32, 8 imm16+imm8, 9 far pointer, 10 group F6/F7."""
    one = [(False, 0)] * 256
    for base in range(0, 0x40, 8):
        for low in range(4):
            one[base + low] = (True, 0)
        one[base + 4], one[base + 5] = (False, 1), (False, 4)
    for op in (0x62, 0x63, *range(0x84, 0x90), 0xC4, 0xC5,
               *range(0xD0, 0xD4), *range(0xD8, 0xE0), 0xFE, 0xFF):
        one[op] = (True, 0)
    for op, kind in ((0x69, 4), (0x6B, 1), (0x80, 1), (0x81, 4), (0x82, 1),
                     (0x83, 1), (0xC0, 1), (0xC1, 1), (0xC6, 1), (0xC7, 4),
                     (0xF6, 10), (0xF7, 10)):
        one[op] = (True, kind)
    for op in (0x6A, 0xA8, 0xCD, 0xD4, 0xD5, *range(0xB0, 0xB8),
               *range(0xE4, 0xE8)):
        one[op] = (False, 1)
    for op in (0x68, 0xA9, *range(0xB8, 0xC0)):
        one[op] = (False, 4)
    for op in (*range(0x70, 0x80), *range(0xE0, 0xE4), 0xEB):
        one[op] = (False, 5)
    one[0xE8] = one[0xE9] = (False, 6)
    for op in range(0xA0, 0xA4):
        one[op] = (False, 7)
    one[0xC2] = one[0xCA] = (False, 2)
    one[0xC8], one[0x9A], one[0xEA] = (False, 8), (False, 9), (False, 9)

    two = [(True, 0)] * 256
    for op in range(0x80, 0x90):
        two[op] = (False, 6)
    for op in (0x05, 0x06, 0x08, 0x09, 0x0B, *range(0x30, 0x38), 0x77, 0xA0,
               0xA1, 0xA2, 0xA8, 0xA9, 0xAA, *range(0xC8, 0xD0)):
        two[op] = (False, 0)
    for op in (0x70, 0x71, 0x72, 0x73, 0xA4, 0xAC, 0xBA, 0xC2, 0xC4, 0xC5,
               0xC6):
        two[op] = (True, 1)
    return one, two


_ONE, _TWO = _tables()
_IMM = {1: 1, 2: 2, 5: 1, 6: 4, 7: 4}
_SIGNED = {1: "<b", 2: "<h", 4: "<i"}


class Insn(NamedTuple):
    at: int                     # address of the instruction
    size: int
    token: bytes
    numbers: tuple              # ((kind, value, width), ...) as written
    target: int | None = None   # of a direct branch

    @property
    def end(self) -> int:
        return self.at + self.size

    @property
    def compared(self) -> tuple:
        """The numbers as they are compared: no value for a filled one."""
        return tuple((k, None if k in FILLED else v)
                     for k, v, _w in self.numbers)


def _field(buf: bytes, at: int, width: int) -> int:
    return struct.unpack_from(_SIGNED[width], buf, at)[0]


def step(buf: bytes, i: int) -> tuple | None:
    """(size, token, displacement, immediate, branch) of the instruction at
    `i`: the first two numbers as (base register or -1, value, width) and
    (value, width), the branch as its distance. None past the end."""
    n, start = len(buf), i
    wide = 4
    prefixes = b""
    while i < n and buf[i] in _PREFIX:
        prefixes += buf[i:i + 1]
        if buf[i] == 0x66:
            wide = 2
        i += 1
        if i - start > 4:
            return None
    if i >= n:
        return None
    op = buf[i]
    i += 1
    two = op == 0x0F
    if two:
        if i >= n:
            return None
        op = buf[i]
        i += 1
        has_modrm, kind = _TWO[op]
    else:
        has_modrm, kind = _ONE[op]
    disp = None
    tail = b""
    if has_modrm:
        if i >= n:
            return None
        modrm = buf[i]
        i += 1
        mod, reg, rm = modrm >> 6, modrm >> 3 & 7, modrm & 7
        if kind == 10:
            kind = (1 if op == 0xF6 else 4) if reg < 2 else 0
        if mod == 3:
            tail = bytes((modrm,))
        else:
            sib, base = b"", rm
            if rm == 4:
                if i >= n:
                    return None
                sib = buf[i:i + 1]
                base = sib[0] & 7
                i += 1
            width = (0, 1, 4)[mod]
            if mod == 0 and base == 5:
                base, width = -1, 4
            if i + width > n:
                return None
            disp = (base, _field(buf, i, width) if width else 0, width)
            i += width
            # one form for every width of a displacement from a register
            tail = bytes(((0 if base < 0 else 0x40) | modrm & 0x3F,)) + sib
    if kind == 4:
        width = wide
    elif kind == 8:
        width = 3
    elif kind == 9:
        width = 6
    else:
        width = _IMM.get(kind, 0)
    if i + width > n:
        return None
    value = branch = None
    if kind in (5, 6):
        branch = _field(buf, i, width)
    elif kind == 7:
        disp = (-1, _field(buf, i, 4), 4)
    elif kind in (8, 9):
        value = (0, width)
    elif width:
        value = (_field(buf, i, width), width)
    i += width

    if two:
        head = bytes((0x0F, op))
    else:
        # one opcode for the forms that differ in the width of a number or
        # in naming EAX
        if op < 0x40 and op & 7 in (4, 5):
            head, tail = (b"\x80", b"\x81")[op & 1], bytes((0xC0 | op & 0x38,))
        elif op in (0xA8, 0xA9):
            head, tail = (b"\xf6", b"\xf7")[op & 1], b"\xc0"
        elif 0xA0 <= op <= 0xA3:
            head, tail = (b"\x8a", b"\x8b", b"\x88", b"\x89")[op - 0xA0], b"\x05"
        elif 0x70 <= op <= 0x7F:
            head = bytes((0x0F, op + 0x10))
        else:
            head = {0x83: b"\x81", 0x6A: b"\x68", 0x6B: b"\x69",
                    0xEB: b"\xe9"}.get(op) or bytes((op,))
    return i - start, prefixes + head + tail, disp, value, branch


def decode(buf: bytes, address: int, absolute: tuple[int, int],
           limit: int | None = None) -> list[Insn]:
    """The instructions of one function's bytes loaded at `address`, up to
    the first table it stores behind its code (or `limit` instructions).
    `absolute` is the [lo, hi) of values that are addresses in the image."""
    lo, hi = address, address + len(buf)
    framed = buf.startswith((b"\x55\x8b\xec", b"\x55\x89\xe5"))
    out: list[Insn] = []
    i, cut = 0, len(buf)
    while i < cut and (limit is None or len(out) < limit):
        got = step(buf, i)
        if got is None or i + got[0] > cut:
            break
        size, token, disp, value, branch = got
        numbers = []
        target = None
        if disp is not None:
            base, v, width = disp
            if absolute[0] <= v < absolute[1]:
                numbers.append((ADDRESS, v, width))
                if lo + i < v < hi:             # its own table: code ends there
                    cut = min(cut, v - lo)
            elif base == 4 or (base == 5 and framed):
                numbers.append((FRAME, v, width))
            else:
                numbers.append((MEMBER if base >= 0 else CONSTANT, v, width))
        if value is not None:
            v, width = value
            if width == 4 and absolute[0] <= v < absolute[1]:
                numbers.append((ADDRESS, v, width))
                if lo + i < v < hi:
                    cut = min(cut, v - lo)
            elif token in (b"\x81\xec", b"\x81\xc4"):   # sub / add esp, N
                numbers.append((FRAME, v, width))
            else:
                numbers.append((CONSTANT, v, width))
        if branch is not None:
            target = lo + i + size + branch
            inside = lo <= target < hi and token != b"\xe8"
            numbers.append((BRANCH if inside else CALLEE, target,
                            1 if size < 5 else 4))
        out.append(Insn(lo + i, size, token, tuple(numbers), target))
        i += size
    return out


def stands_at(buf: bytes, i: int, tokens: Sequence[bytes]) -> bool:
    """True when the instructions from `i` on have exactly these tokens."""
    for token in tokens:
        got = step(buf, i)
        if got is None or got[1] != token:
            return False
        i += got[0]
    return True


# -- names ----------------------------------------------------------------------

_ARITH = ("add", "or", "adc", "sbb", "and", "sub", "xor", "cmp")
_SHIFT = ("rol", "ror", "rcl", "rcr", "shl", "shr", "shl", "sar")
_UNARY = ("test", "test", "not", "neg", "mul", "imul", "div", "idiv")
_FF = ("inc", "dec", "call", "call", "jmp", "jmp", "push", "?")
_CC = ("o", "no", "b", "ae", "e", "ne", "be", "a",
       "s", "ns", "p", "np", "l", "ge", "le", "g")
_PLAIN = {0x84: "test", 0x85: "test", 0x86: "xchg", 0x87: "xchg", 0x8D: "lea",
          0x8F: "pop", 0x90: "nop", 0x98: "cwde", 0x99: "cdq", 0x9B: "fwait",
          0xC2: "ret", 0xC3: "ret", 0xC6: "mov", 0xC7: "mov", 0xC9: "leave",
          0xCC: "int3", 0xE8: "call", 0xE9: "jmp", 0x68: "push", 0x69: "imul",
          0xA4: "movs", 0xA5: "movs", 0xA6: "cmps", 0xA7: "cmps", 0xAA: "stos",
          0xAB: "stos", 0xAC: "lods", 0xAD: "lods", 0xAE: "scas", 0xAF: "scas",
          0x9E: "sahf", 0xE3: "jecxz"}
_FMEM = (("fadd", "fmul", "fcom", "fcomp", "fsub", "fsubr", "fdiv", "fdivr"),
         ("fld", "?", "fst", "fstp", "fldenv", "fldcw", "fnstenv", "fnstcw"),
         ("fiadd", "fimul", "ficom", "ficomp", "fisub", "fisubr", "fidiv",
          "fidivr"),
         ("fild", "?", "fist", "fistp", "?", "fld", "?", "fstp"),
         ("fadd", "fmul", "fcom", "fcomp", "fsub", "fsubr", "fdiv", "fdivr"),
         ("fld", "?", "fst", "fstp", "frstor", "?", "fnsave", "fnstsw"),
         ("fiadd", "fimul", "ficom", "ficomp", "fisub", "fisubr", "fidiv",
          "fidivr"),
         ("fild", "?", "fist", "fistp", "fbld", "fild", "fbstp", "fistp"))
_FREG = (_FMEM[0], ("fld", "fxch", "fnop", "?", "?", "?", "?", "?"),
         ("?",) * 8, ("?",) * 8,
         ("fadd", "fmul", "fcom", "fcomp", "fsubr", "fsub", "fdivr", "fdiv"),
         ("ffree", "?", "fst", "fstp", "fucom", "fucomp", "?", "?"),
         ("faddp", "fmulp", "?", "fcompp", "fsubrp", "fsubp", "fdivrp", "fdivp"),
         ("?", "?", "?", "?", "fnstsw", "?", "?", "?"))
_D9 = {0xE0: "fchs", 0xE1: "fabs", 0xE4: "ftst", 0xE8: "fld1", 0xEB: "fldpi",
       0xEE: "fldz", 0xF1: "fyl2x", 0xF3: "fpatan", 0xFA: "fsqrt",
       0xFB: "fsincos", 0xFC: "frndint", 0xFE: "fsin", 0xFF: "fcos"}


def split(token: bytes) -> tuple[bytes, bytes, bytes]:
    """(prefixes, opcode, operand bytes) of a token."""
    i = 0
    while i < len(token) - 1 and token[i] in _PREFIX:
        i += 1
    j = i + (2 if token[i] == 0x0F and i + 1 < len(token) else 1)
    return token[:i], token[i:j], token[j:]


def mnemonic(token: bytes) -> str:
    prefixes, opcode, operand = split(token)
    digit = operand[0] >> 3 & 7 if operand else 0
    op = opcode[-1]
    if len(opcode) == 2:
        if 0x80 <= op <= 0x8F:
            name = "j" + _CC[op & 15]
        elif 0x90 <= op <= 0x9F:
            name = "set" + _CC[op & 15]
        else:
            name = {0xAF: "imul", 0xB6: "movzx", 0xB7: "movzx", 0xBE: "movsx",
                    0xBF: "movsx", 0xA4: "shld", 0xAC: "shrd", 0xA5: "shld",
                    0xAD: "shrd"}.get(op, f"0f{op:02x}")
    elif op < 0x40 and op & 7 < 4:
        name = _ARITH[op >> 3]
    elif op in (0x80, 0x81):
        name = _ARITH[digit]
    elif 0x40 <= op <= 0x5F:
        name = ("inc", "dec", "push", "pop")[op - 0x40 >> 3]
    elif 0x88 <= op <= 0x8C or op == 0x8E or 0xB0 <= op <= 0xBF:
        name = "mov"
    elif 0x91 <= op <= 0x97:
        name = "xchg"
    elif op in (0xC0, 0xC1, 0xD0, 0xD1, 0xD2, 0xD3):
        name = _SHIFT[digit]
    elif op in (0xF6, 0xF7):
        name = _UNARY[digit]
    elif op in (0xFE, 0xFF):
        name = _FF[digit]
    elif 0xD8 <= op <= 0xDF:
        if operand[0] < 0xC0:
            name = _FMEM[op - 0xD8][digit]
        else:
            name = _D9.get(operand[0]) if op == 0xD9 else None
            name = name or _FREG[op - 0xD8][digit]
    else:
        name = _PLAIN.get(op, f"{op:02x}")
    if name in ("movs", "stos", "cmps", "scas", "lods"):
        if 0xF3 in prefixes:
            name = "rep " + name
        elif 0xF2 in prefixes:
            name = "repnz " + name
    return name


def without_registers(token: bytes) -> tuple:
    """The instruction with its registers left out as well: the opcode, its
    digit where that is part of the opcode, and the kinds of its operands.
    `[a+b]` and `[b+a]`, and the two encodings of `op r,r`, come out equal."""
    prefixes, opcode, operand = split(token)
    op = opcode[-1]
    if len(opcode) == 1 and not operand:
        if 0x40 <= op <= 0x5F or 0xB0 <= op <= 0xBF:
            return prefixes, op & 0xF8
        if 0x90 <= op <= 0x97:
            return prefixes, 0x90 if op == 0x90 else 0x91
        return prefixes, op
    if not operand:
        return prefixes, opcode
    modrm = operand[0]
    fixed = op in (0x80, 0x81, 0x8F, 0xC0, 0xC1, 0xC6, 0xC7, 0xF6, 0xF7, 0xFE,
                   0xFF, 0xBA) or 0xD0 <= op <= 0xDF
    digit = modrm >> 3 & 7 if fixed else None
    if modrm >= 0xC0:
        where = "reg"
        if 0xD8 <= op <= 0xDF:
            digit = modrm
        elif len(opcode) == 1 and (op < 0x40 or op in (0x88, 0x89, 0x8A, 0x8B)):
            opcode = bytes((op & ~2,))          # the direction bit
    elif modrm >> 6 == 0 and modrm & 7 == 5:
        where = "absolute"
    elif modrm & 7 == 4 and operand[1] >> 3 & 7 != 4:
        where = f"indexed*{1 << (operand[1] >> 6)}"
    else:
        where = "memory"
    return prefixes, opcode, digit, where


def swapped(a: bytes, b: bytes) -> bool:
    """The two tokens differ only in which operand of a sum comes first:
    `[ecx+eax]` against `[eax+ecx]`."""
    pa, oa, xa = split(a)
    pb, ob, xb = split(b)
    return (pa, oa) == (pb, ob) and len(xa) == len(xb) == 2 \
        and xa[0] == xb[0] and xa[0] < 0xC0 and xa[0] & 7 == 4 \
        and xa[1] >> 6 == xb[1] >> 6 == 0 and xa[1] != xb[1] \
        and (xa[1] >> 3 & 7, xa[1] & 7) == (xb[1] & 7, xb[1] >> 3 & 7)


# -- comparison -------------------------------------------------------------------

def matching(a: Sequence[Insn], b: Sequence[Insn]) -> list[tuple]:
    """difflib's opcodes over the two token sequences. Instructions equal with
    their numbers are paired first, so a run of stores to neighbouring members
    is not paired one off, and what is left between them by token. Where
    another layout leaves few equal numbers that pairs wrongly; the tokens
    alone are taken when they pair more."""
    ta, tb = [x.token for x in a], [x.token for x in b]
    if ta == tb:
        return [("equal", 0, len(a), 0, len(b))] if a else []
    out: list[tuple] = []

    def add(tag, i1, i2, j1, j2):
        if out and out[-1][0] == tag == "equal":
            tag0, p1, _p2, q1, _q2 = out.pop()
            out.append((tag0, p1, i2, q1, j2))
        else:
            out.append((tag, i1, i2, j1, j2))

    full = SequenceMatcher(None, [(x.token, x.compared) for x in a],
                           [(x.token, x.compared) for x in b], autojunk=False)
    for tag, i1, i2, j1, j2 in full.get_opcodes():
        if tag != "replace":
            add(tag, i1, i2, j1, j2)
            continue
        part = SequenceMatcher(None, ta[i1:i2], tb[j1:j2], autojunk=False)
        for t, p1, p2, q1, q2 in part.get_opcodes():
            add(t, i1 + p1, i1 + p2, j1 + q1, j1 + q2)
    bare = SequenceMatcher(None, ta, tb, autojunk=False).get_opcodes()
    return bare if _paired(bare) > _paired(out) else out


def _paired(blocks: list[tuple]) -> int:
    return sum(i2 - i1 for tag, i1, i2, *_ in blocks if tag == "equal")


class Region(NamedTuple):
    """One stretch that differs: [lo, hi) on each side and how many
    instructions without a partner each has in it."""
    lo: int
    hi: int
    there_lo: int
    there_hi: int
    left: int
    right: int


def regions(a: Sequence[Insn], b: Sequence[Insn], blocks: list[tuple],
            near: int = 4) -> list[Region]:
    """The blocks that differ, two as one where fewer than `near` equal
    instructions stand between them. An empty side is a place, lo == hi."""
    def span(code, k1, k2):
        if k1 < k2:
            return code[k1].at, code[k2 - 1].end
        at = code[k1].at if k1 < len(code) else code[-1].end if code else 0
        return at, at

    out: list[Region] = []
    since = near
    for tag, i1, i2, j1, j2 in blocks:
        if tag == "equal":
            since = i2 - i1
            continue
        new = Region(*span(a, i1, i2), *span(b, j1, j2), i2 - i1, j2 - j1)
        if out and since < near:
            last = out.pop()
            new = Region(last.lo, new.hi, last.there_lo, new.there_hi,
                         last.left + new.left, last.right + new.right)
        out.append(new)
        since = 0
    return out


class Number(NamedTuple):
    kind: str
    left: int
    right: int
    resized: bool       # encoded in another width


def number_differences(a: Sequence[Insn], b: Sequence[Insn],
                       blocks: list[tuple]) -> list[Number]:
    """The numbers that differ between the instructions `blocks` pairs."""
    out = []
    for tag, i1, i2, j1, _j2 in blocks:
        if tag != "equal":
            continue
        for k in range(i2 - i1):
            x, y = a[i1 + k], b[j1 + k]
            for (ka, va, wa), (kb, vb, wb) in zip(x.numbers, y.numbers):
                if ka == kb and (ka in FILLED or va == vb):
                    continue
                if ka in (BRANCH, CALLEE) or kb in (BRANCH, CALLEE):
                    continue
                out.append(Number(ka if ka == kb else CONSTANT, va, vb,
                                  wa != wb))
    return out


def exchanged(numbers: list[Number]) -> dict[str, int]:
    """{kind: pairs} of numbers that changed places: a use of A here is a use
    of B there and a use of B a use of A. A member that moved gives no such
    pair; two operands or two locals in the other order do."""
    counts = Counter((n.kind, n.left, n.right) for n in numbers)
    out: Counter = Counter()
    for (kind, left, right), n in counts.items():
        if left < right and kind in (MEMBER, FRAME):
            out[kind] += min(n, counts.get((kind, right, left), 0))
    return {kind: n for kind, n in out.items() if n}


def locals_moved(numbers: list[Number]) -> bool:
    """Frame slots moved both up and down: the locals lie in another order.
    A larger or smaller frame moves them all one way."""
    ways = {n.right > n.left for n in numbers if n.kind == FRAME}
    return len(ways) == 2


def _plural(n: int, one: str, many: str | None = None) -> str:
    return f"{n} {one if n == 1 else many or one + 's'}"


def reading(a: Sequence[Insn], b: Sequence[Insn], blocks: list[tuple],
            numbers: list[Number]) -> tuple[str, str]:
    """(class, words): what kind of difference this is. Classes, from the one
    that says least about the source to the one that says most:

      layout     the same instructions; numbers differ as they do when a
                 class or a constant changed
      swap       only the order of two operands (or of two locals)
      registers  the same instructions in the same order, other registers
      order      the same instructions, another order
      mixed      registers and order
      revision   other instructions"""
    left = [x.token for tag, i1, i2, *_ in blocks if tag != "equal"
            for x in a[i1:i2]]
    right = [x.token for tag, _i, _j, j1, j2 in blocks if tag != "equal"
             for x in b[j1:j2]]
    moved = exchanged(numbers)
    notes = []
    if MEMBER in moved:
        notes.append(_plural(moved[MEMBER], "pair of operands",
                             "pairs of operands") + " exchanged")
    if FRAME in moved or locals_moved(numbers):
        notes.append("the locals lie in another order")
    also = "".join("; " + note for note in notes)
    if not left and not right:
        return "swap" if notes else "layout", "the same instructions" + also
    if Counter(left) == Counter(right):
        return "order", f"{_plural(len(left), 'instruction')} in another " \
                        f"place, none added" + also
    bare_left = [without_registers(t) for t in left]
    bare_right = [without_registers(t) for t in right]
    if bare_left == bare_right:
        if all(x == y or swapped(x, y) for x, y in zip(left, right)):
            places = _plural(len(left), "address", "addresses")
            return "swap", f"operand order only ({places})" + also
        return "registers", f"{_plural(len(left), 'instruction')} with other " \
                            f"registers, same order" + also
    if Counter(bare_left) == Counter(bare_right):
        return "mixed", f"{_plural(len(left), 'instruction')} with other " \
                        f"registers or in another place, none added" + also
    names_left = Counter(mnemonic(x.token) for x in a)
    names_right = Counter(mnemonic(x.token) for x in b)
    parts = []
    for what, more, less in (("only in retail", names_left, names_right),
                             ("only there", names_right, names_left)):
        extra = more - less
        if extra:
            shown = [f"{n} {name}" for name, n in extra.most_common(5)]
            if len(extra) > 5:
                shown.append("...")
            parts.append(f"{what}: {', '.join(shown)}")
    if not parts:
        return "mixed", "the same mnemonics, other operands" + also
    return "revision", "; ".join(parts) + also


class Verdict(NamedTuple):
    cls: str            # same-shape, same-mix, changed
    left: int           # instruction counts
    right: int
    differ: int         # instructions with no partner, of the longer side
    ratio: float        # difflib similarity of the two token sequences
    numbers: list[Number]
    kind: str           # what `reading` calls the difference
    words: str


SAME_SHAPE, SAME_MIX, CHANGED = "same-shape", "same-mix", "changed"


def compare(a: Sequence[Insn], b: Sequence[Insn]) -> Verdict:
    blocks = matching(a, b)
    same = _paired(blocks)
    numbers = number_differences(a, b, blocks)
    total = len(a) + len(b)
    if same == len(a) == len(b):
        cls = SAME_SHAPE
    elif Counter(mnemonic(x.token) for x in a) \
            == Counter(mnemonic(x.token) for x in b):
        cls = SAME_MIX
    else:
        cls = CHANGED
    kind, words = reading(a, b, blocks, numbers)
    return Verdict(cls, len(a), len(b), max(len(a), len(b)) - same,
                   2.0 * same / total if total else 1.0, numbers, kind, words)


def ratio(a: Sequence[Insn], b: Sequence[Insn], floor: float = 0.0) -> float:
    """`compare(a, b).ratio` by token alone; 0 as soon as the two multisets of
    tokens show that it cannot reach `floor`."""
    total = len(a) + len(b)
    if not total:
        return 1.0
    ta, tb = [x.token for x in a], [x.token for x in b]
    if 2.0 * sum((Counter(ta) & Counter(tb)).values()) / total < floor:
        return 0.0
    return SequenceMatcher(None, ta, tb, autojunk=False).ratio()


def summary(numbers: list[Number], limit: int = 6) -> str:
    """`member 0x34 there 0x3c (x5), ...`, the most frequent first."""
    counts = Counter((n.kind, n.left, n.right) for n in numbers)
    shown = [f"{kind} {_hex(left)} there {_hex(right)}"
             + (f" (x{n})" if n > 1 else "")
             for (kind, left, right), n in counts.most_common(limit)]
    if len(counts) > limit:
        shown.append(f"{len(counts) - limit} more")
    return ", ".join(shown)


def _hex(value: int) -> str:
    return f"-0x{-value:x}" if value < 0 else f"0x{value:x}"
