"""gruntz.compare.eh_tables - a function's exception tables, decoded and compared.

cl gives every /GX function that owns something to destroy a table: one STATE
per object that is alive at some point, each with the state to go back to and
the ACTION that undoes it, a few instructions that call a destructor or
operator delete. The table follows from the source (the objects, their scopes
and the order in which they are made), not from register allocation, so it can
be compared while the code still differs.

objdiff does not compare it. The function's code mentions the table once, in
its prologue, and only by name:

    push OFFSET stub                    in the function
    stub: mov eax, OFFSET FuncInfo      in .text$x
          jmp ___CxxFrameHandler
    FuncInfo { magic, states, unwind map, try blocks, try map, ... }
    unwind map: { to state, action } per state

`ours` reads them out of an object as cl wrote it, `Retail` out of the image,
and `differences` says in words what retail has and ours lacks.
"""

from __future__ import annotations

import re
import struct
from collections import Counter
from pathlib import Path
from typing import NamedTuple

from gruntz.delink.coffx import Obj
from gruntz.delink.eh_band import (FUNCINFO_MAGIC, JMP_REL32, MOV_EAX_IMM32,
                                   PUSH_IMM32, STUB_SIZE)
from gruntz.sibling import shape

MEM_EXECUTE = 0x20000000
#: the shortest funclet that is followed without a known end
FUNCLET_LIMIT = 64

LOCAL, POINTER, MEMBER = "local", "pointer", "member"


class Action(NamedTuple):
    """What undoes one state."""
    callees: tuple[str, ...]        # names, as retail's labels spell them
    subject: str                    # local, pointer, member
    offset: int                     # of a member from the pointer
    slot: int                       # where the frame has the object (EBP)
    flagged: bool = False           # only when a flag of the frame is set
    count: int = 0                  # of an array
    size: int = 0                   # of an array's element

    @property
    def key(self) -> tuple:
        """What the source decides; the slot is left to the compiler."""
        return (self.callees, self.subject, self.offset, self.flagged,
                self.count, self.size)


class State(NamedTuple):
    to: int
    action: Action | None


class Handler(NamedTuple):
    type: str               # the type descriptor's name, '...' for all
    adjectives: int


class Try(NamedTuple):
    low: int
    high: int
    top: int
    handlers: tuple[Handler, ...]


class Tables(NamedTuple):
    states: tuple[State, ...]
    tries: tuple[Try, ...]


class Unreadable(ValueError):
    """The bytes are no exception tables."""


# -- the two sides --------------------------------------------------------------

class Object:
    """The tables in one object file. A place is (section, offset)."""

    def __init__(self, path: Path | str | bytes, canonical=lambda name: name):
        """`canonical` gives a symbol the name retail's labels use."""
        self.obj = Obj(path)
        self.canonical = canonical
        self._relocations: dict[int, dict[int, str]] = {}
        self._places = {}
        for index, value, section in self.obj.iter_symbols():
            if section > 0:
                self._places.setdefault(self.obj.sym_name(index),
                                        (section, value))

    def _reloc(self, section: int) -> dict[int, str]:
        got = self._relocations.get(section)
        if got is None:
            got = self._relocations[section] = self.obj.relocations(section)
        return got

    def read(self, place, size: int) -> bytes:
        data = self.obj.section_payload(place[0])
        got = data[place[1]:place[1] + size]
        if len(got) != size:
            raise Unreadable(f"section {place[0]} ends before the tables do")
        return got

    def upto(self, place, size: int) -> bytes:
        return self.obj.section_payload(place[0])[place[1]:place[1] + size]

    def pointer(self, place):
        name = self._reloc(place[0]).get(place[1])
        if name is None or name not in self._places:
            return None
        section, value = self._places[name]
        return section, value + struct.unpack("<i", self.read(place, 4))[0]

    def name(self, place, insn: shape.Insn, size: int) -> str | None:
        """The symbol outside the funclet of `size` bytes at `place` that the
        last field of `insn` refers to."""
        name = self._reloc(place[0]).get(
            place[1] + insn.at + insn.size - 4)
        return self.canonical(name) if name else None

    def type_name(self, place) -> str:
        name = self._reloc(place[0]).get(place[1])
        if name is None:
            return "..."
        # ??_R0?AVCFoo@@@8 describes .?AVCFoo@@
        found = re.fullmatch(r"\?\?_R0(.*)@8", name)
        return "." + found.group(1) if found else name

    def stub(self, section: int, start: int, end: int):
        """The registration stub the function at [start, end) pushes."""
        code = self.obj.section_payload(section)
        for site in sorted(self._reloc(section)):
            if start < site < end and code[site - 1] == PUSH_IMM32:
                place = self.pointer((section, site))
                if place is None or not self.obj.section_table[
                        place[0] - 1]["characteristics"] & MEM_EXECUTE:
                    continue
                if self.is_stub(place):
                    return place
        return None

    def is_stub(self, place) -> bool:
        head = self.upto(place, STUB_SIZE)
        return len(head) == STUB_SIZE and head[0] == MOV_EAX_IMM32 \
            and head[5] == JMP_REL32


class Retail:
    """The tables in the image. A place is an RVA."""

    def __init__(self, pe, names: dict[int, str]):
        self.pe, self.names = pe, names
        self.text = pe.text_span()

    def read(self, place: int, size: int) -> bytes:
        got = self.pe.read(place, size)
        if got is None:
            raise Unreadable(f"0x{place:x} is outside the image")
        return got

    def upto(self, place: int, size: int) -> bytes:
        return self.pe.read(place, min(size, self.text[1] - place)) or b""

    def pointer(self, place: int) -> int | None:
        value = struct.unpack("<I", self.read(place, 4))[0]
        return value - self.pe.image_base if value else None

    def through_thunk(self, rva: int) -> int:
        """The function behind an entry of the jump table."""
        if rva not in self.names and self.text[0] <= rva < self.text[1]:
            code = self.pe.read(rva, 5)
            if code and code[0] == JMP_REL32:
                return rva + 5 + struct.unpack_from("<i", code, 1)[0]
        return rva

    def name(self, place: int, insn: shape.Insn, size: int) -> str | None:
        field = place + insn.at + insn.size - 4
        value = struct.unpack("<i", self.read(field, 4))[0]
        if insn.token[:1] == b"\x68":
            rva = value - self.pe.image_base
        else:
            rva = field + 4 + value
        if not self.text[0] <= rva < self.text[1] \
                or place <= rva < place + size:
            return None
        rva = self.through_thunk(rva)
        return self.names.get(rva, f"0x{rva:06x}")

    def type_name(self, place: int) -> str:
        at = self.pointer(place)
        if at is None:
            return "..."
        return self.upto_zero(at + 8)

    def upto_zero(self, rva: int) -> str:
        out = b""
        while b"\0" not in out and len(out) < 512:
            out += self.read(rva + len(out), 16)
        return out.split(b"\0")[0].decode("latin-1")

    def stub(self, rva: int, size: int) -> int | None:
        code = self.read(rva, size)
        at = code.find(PUSH_IMM32)
        while 0 <= at < size - 4:
            place = struct.unpack_from("<I", code, at + 1)[0] \
                - self.pe.image_base
            if self.text[0] <= place < self.text[1] - STUB_SIZE \
                    and self.is_stub(place):
                return place
            at = code.find(PUSH_IMM32, at + 1)
        return None

    def is_stub(self, place: int) -> bool:
        head = self.read(place, STUB_SIZE)
        if head[0] != MOV_EAX_IMM32 or head[5] != JMP_REL32:
            return False
        info = self.pointer(place + 1)
        magic = self.pe.read(info, 4) if info is not None and info > 0 else None
        return magic == struct.pack("<I", FUNCINFO_MAGIC)


# -- decoding -------------------------------------------------------------------

def _shift(place, by: int):
    return (place[0], place[1] + by) if isinstance(place, tuple) else place + by


def _words(side, place, count: int) -> tuple[int, ...]:
    return struct.unpack(f"<{count}i", side.read(place, 4 * count))


def tables(side, stub) -> Tables:
    """The tables behind a registration stub."""
    info = side.pointer(_shift(stub, 1))
    if info is None:
        raise Unreadable("the stub names no FuncInfo")
    magic, count, _map, tries, _blocks = _words(side, info, 5)
    if magic != FUNCINFO_MAGIC or not 0 <= count < 0x10000 \
            or not 0 <= tries < 0x1000:
        raise Unreadable("no FuncInfo behind the stub")
    entries = []
    if count:
        unwind = side.pointer(_shift(info, 8))
        for k in range(count):
            entry = _shift(unwind, 8 * k)
            entries.append((_words(side, entry, 1)[0],
                            side.pointer(_shift(entry, 4))))
    # a funclet ends where the next one or the stub begins
    starts = sorted({place for _to, place in entries if place is not None}
                    | {stub})
    after = dict(zip(starts, starts[1:]))

    def length(place) -> int:
        end = after.get(place)
        if end is None or _distance(place, end) <= 0:
            return FUNCLET_LIMIT
        return _distance(place, end)

    states = tuple(State(to, action(side, place, length(place))
                         if place is not None else None)
                   for to, place in entries)
    blocks = []
    if tries:
        first = side.pointer(_shift(info, 16))
        for k in range(tries):
            block = _shift(first, 20 * k)
            low, high, top, catches = _words(side, block, 4)
            array = side.pointer(_shift(block, 16))
            blocks.append(Try(low, high, top, tuple(
                Handler(side.type_name(_shift(array, 16 * c + 4)),
                        _words(side, _shift(array, 16 * c), 1)[0])
                for c in range(catches))))
    return Tables(states, tuple(blocks))


def _distance(a, b) -> int:
    if isinstance(a, tuple):
        return b[1] - a[1] if a[0] == b[0] else 0
    return b - a


def action(side, place, size: int) -> Action:
    """Read one funclet: where the object is and what is called for it."""
    code = shape.decode(side.upto(place, size), 0, (0, 0))
    callees: list[str] = []
    pushed: list[int] = []
    subject, offset, slot, flagged = POINTER, 0, 0, False
    for insn in code:
        head, operand = insn.token[:1], insn.token[1:2]
        if head in (b"\xe8", b"\xe9"):
            name = side.name(place, insn, size) if insn.size == 5 else None
            if name is None:
                continue                            # inside the funclet
            callees.append(name)
            if head == b"\xe9":
                break
        elif head == b"\xc3":
            break
        elif head == b"\x68":
            name = side.name(place, insn, size) if insn.size == 5 else None
            if name is not None:
                callees.append(name)
            else:
                pushed.append(insn.numbers[0][1])
        elif head in (b"\x8d", b"\x8b") and operand[0] & 0xC7 == 0x45:
            # lea / mov of a register from [ebp+slot]
            subject = LOCAL if head == b"\x8d" else POINTER
            slot, offset = insn.numbers[0][1], 0
        elif head == b"\x81" and operand[0] & 0xF8 == 0xC0:     # add r,N
            offset = insn.numbers[0][1]
        elif head == b"\x81" and operand[0] & 0xF8 == 0xE8:     # sub r,N
            offset = -insn.numbers[0][1]
        elif head == b"\x81" and operand[0] & 0xF8 == 0xE0:     # and r,flag
            flagged = True
    if subject == POINTER and offset:
        subject = MEMBER
    count = elements = 0
    if len(pushed) >= 2 and callees and is_array_iterator(callees[-1]):
        count, elements = pushed[-2], pushed[-1]
    return Action(tuple(callees), subject, offset, slot, flagged, count,
                  elements)


# -- words ----------------------------------------------------------------------

def is_array_iterator(name: str) -> bool:
    return name.startswith(("??_I", "??_M"))


def class_of(name: str) -> str:
    """`CFoo` of the destructor `??1CFoo@@QAE@XZ`; the name itself when it is
    a template or something else."""
    if not name.startswith(("??1", "??_G", "??_E")):
        return name
    text = name[3:] if name.startswith("??1") else name[4:]
    scopes = text.split("@@")[0].split("@")
    if any(not re.fullmatch(r"\w+", part) for part in scopes):
        return name
    return "::".join(reversed(scopes))


def describe(act: Action | None) -> str:
    if act is None:
        return "has no action (an object in code the compiler removed, such " \
               "as the argument of a TRACE)"
    if not act.callees:
        return "has an action this tool cannot read"
    last = act.callees[-1]
    when = ", when a flag says it was made" if act.flagged else ""
    if is_array_iterator(last) and len(act.callees) > 1:
        what = f"an array of {act.count} {class_of(act.callees[0])}"
    elif last.startswith("??3"):
        return "frees the memory of a `new` whose constructor did not " \
               "finish (operator delete)" + when
    elif last.startswith(("??1", "??_G", "??_E")):
        what = f"a {class_of(last)}"
    else:
        return f"calls {' and '.join(act.callees)}" + when
    where = {LOCAL: "on the frame",
             POINTER: "through a pointer (the first base, an argument, "
                      "the returned object)",
             MEMBER: f"at {_signed(act.offset)} of an object (a member or a "
                     f"base)"}[act.subject]
    return f"destroys {what} {where}{when}"


def _signed(value: int) -> str:
    return f"-0x{-value:x}" if value < 0 else f"+0x{value:x}"


def brief(act: Action | None) -> str:
    """`describe` in a few words, for a table."""
    if act is None or not act.callees:
        return "nothing"
    last = act.callees[-1]
    flag = " if made" if act.flagged else ""
    if is_array_iterator(last) and len(act.callees) > 1:
        name = f"~{class_of(act.callees[0])}[{act.count}]"
    elif last.startswith("??3"):
        return "operator delete" + flag
    elif last.startswith(("??1", "??_G", "??_E")):
        name = f"~{class_of(last)}"
    else:
        name = last
    where = {LOCAL: "", POINTER: " by pointer",
             MEMBER: f" at {_signed(act.offset)}"}[act.subject]
    return name + where + flag


# -- comparison -----------------------------------------------------------------

def _likeness(a: State, b: State) -> int:
    """How much two states are worth as a pair: the same action, the same
    action on an object at another place, and where the choice is free the same
    place on the frame."""
    if a.action is None or b.action is None:
        return 1000 if a.action is b.action else 0
    if a.action.key == b.action.key:
        worth = 1000
    elif a.action.callees and a.action.callees == b.action.callees:
        worth = 400
    else:
        return 0
    return worth + (a.action.slot == b.action.slot)


def match(ours: tuple[State, ...], retail: tuple[State, ...]) -> dict[int, int]:
    """{our state: retail's}, in order, worth the most."""
    m, n = len(ours), len(retail)
    best = [[0] * (n + 1) for _ in range(m + 1)]
    for i in range(m - 1, -1, -1):
        for j in range(n - 1, -1, -1):
            worth = _likeness(ours[i], retail[j])
            best[i][j] = max(best[i + 1][j], best[i][j + 1],
                             worth and best[i + 1][j + 1] + worth)
    pairs, i, j = {}, 0, 0
    while i < m and j < n:
        worth = _likeness(ours[i], retail[j])
        if worth and best[i][j] == best[i + 1][j + 1] + worth:
            pairs[i] = j
            i, j = i + 1, j + 1
        elif best[i][j] == best[i + 1][j]:
            i += 1
        else:
            j += 1
    return pairs


def _run(states: tuple[State, ...], k: int) -> tuple[int, int]:
    """The states around `k` that cannot be told from it, first and last."""
    def same(j: int) -> bool:
        return states[j].to == states[k].to and states[j].action == states[k].action
    low = high = k
    while low and same(low - 1):
        low -= 1
    while high + 1 < len(states) and same(high + 1):
        high += 1
    return low, high


def _surplus(states: tuple[State, ...], single: list[int], who: str, whom: str,
             place) -> list[str]:
    """What the states that only one side has are; `place(k)` says where they
    would stand on the other side."""
    out, seen = [], set()
    for k in single:
        low, high = _run(states, k)
        if low in seen:
            continue
        seen.add(low)
        number = sum(low <= other <= high for other in single)
        what = describe(states[k].action)
        if low == high:
            out.append(f"{who} has one more state, {k}{_inside(states, k)}, "
                       f"which {what}; {whom} lacks it {place(k)}")
        else:
            more = "one more state" if number == 1 else f"{number} more states"
            out.append(f"{who} has {more} among its states {low} to {high}, "
                       f"each of which {what}; {whom} has "
                       f"{high - low + 1 - number} there")
    return out


def differences(ours: Tables | None, retail: Tables | None,
                slots: bool = False) -> list[str]:
    """What differs, in words, retail's side first. `slots` also compares where
    the frame has the objects, which follows the code and is only worth
    saying when that is equal."""
    if ours is None and retail is None:
        return []
    if ours is None:
        first = next((s.action for s in retail.states if s.action), None)
        return [f"ours has no exception frame; retail has "
                f"{_count(len(retail.states), 'state')}"
                + (f", the first {describe(first)}" if first else "")]
    if retail is None:
        first = next((s.action for s in ours.states if s.action), None)
        return [f"retail has no exception frame; ours has "
                f"{_count(len(ours.states), 'state')}"
                + (f", the first {describe(first)}" if first else "")]
    out = []
    pairs = match(ours.states, retail.states)
    back = {q: p for p, q in pairs.items()}
    only_ours = [k for k in range(len(ours.states)) if k not in pairs]
    only_retail = [k for k in range(len(retail.states)) if k not in back]
    moved = Counter(_key(ours.states[k]) for k in only_ours) \
        & Counter(_key(retail.states[k]) for k in only_retail)
    out += _surplus(retail.states, [k for k in only_retail
                                    if not moved[_key(retail.states[k])]],
                    "retail", "ours", lambda k: _between(back, k))
    out += _surplus(ours.states, [k for k in only_ours
                                  if not moved[_key(ours.states[k])]],
                    "ours", "retail", lambda k: _between(pairs, k))
    for k, at in pairs.items():
        if _key(ours.states[k]) != _key(retail.states[at]):
            out.append(f"state {at}: retail {describe(retail.states[at].action)}"
                       f"; ours (state {k}) "
                       f"{describe(ours.states[k].action)}")
    for key, number in moved.items():
        here = next(k for k in only_ours if _key(ours.states[k]) == key)
        there = next(k for k in only_retail if _key(retail.states[k]) == key)
        out.append(f"in another order: what {describe(retail.states[there].action)}"
                   f" is state {there} in retail and {here} in ours"
                   + (f" ({number} such)" if number > 1 else ""))
    back[-1] = -1
    for mine, theirs in sorted(pairs.items(), key=lambda row: row[1]):
        to, want = ours.states[mine].to, retail.states[theirs].to
        if want in back and back[want] != to and to in (*pairs, -1):
            out.append(f"state {theirs} ({brief(retail.states[theirs].action)})"
                       f" goes back to {_state(retail.states, want)} in retail"
                       f", to {_state(ours.states, to)} in ours: another scope")
    if slots and not out:
        for mine, theirs in sorted(pairs.items()):
            a, b = ours.states[mine].action, retail.states[theirs].action
            if a and b and a.slot != b.slot:
                out.append(f"state {theirs} ({brief(b)}): the object lies at "
                           f"[ebp{_signed(b.slot)}] in retail, at "
                           f"[ebp{_signed(a.slot)}] in ours")
    if len(ours.tries) != len(retail.tries):
        out.append(f"retail has {_count(len(retail.tries), 'try block')}, ours "
                   f"{len(ours.tries)}")
    else:
        for k, (a, b) in enumerate(zip(ours.tries, retail.tries)):
            if a.handlers != b.handlers:
                out.append(f"try block {k}: retail catches "
                           f"{_caught(b)}, ours {_caught(a)}")
            elif a != b and len(ours.states) == len(retail.states):
                out.append(f"try block {k} covers states {b.low} to {b.high} in"
                           f" retail, {a.low} to {a.high} in ours")
    return out


def _key(state: State):
    return state.action.key if state.action else None


def _count(n: int, what: str) -> str:
    return f"{n} {what}{'' if n == 1 else 's'}"


def _caught(block: Try) -> str:
    return " and ".join(h.type for h in block.handlers) or "nothing"


def _inside(states: tuple[State, ...], k: int) -> str:
    to = states[k].to
    return f" (inside {to}, {brief(states[to].action)})" \
        if 0 <= to < len(states) else ""


def _between(pairs: dict[int, int], k: int) -> str:
    """Where state `k` of one side would stand on the other; `pairs` maps this
    side's states to the other's."""
    before = max((j for j in pairs if j < k), default=None)
    after = min((j for j in pairs if j > k), default=None)
    if before is None and after is None:
        return "and has nothing like the others either"
    if before is None:
        return f"in front of its state {pairs[after]}"
    if after is None:
        return f"behind its state {pairs[before]}"
    return f"between its states {pairs[before]} and {pairs[after]}"


def _state(states: tuple[State, ...], k: int) -> str:
    if not 0 <= k < len(states):
        return "the outside"
    return f"state {k} ({brief(states[k].action)})"


# -- the tree's functions -------------------------------------------------------

class Names:
    """Retail's functions by address and the one name for each."""

    def __init__(self, bindings):
        self.by_rva: dict[int, str] = {}
        self._canonical: dict[str, str] = {}
        for b in bindings:
            if not b.name:
                continue
            self.by_rva[b.rva] = b.name
            self._canonical.setdefault(b.name, b.name)
            for claim in b.aliases:
                if claim.name:
                    self._canonical.setdefault(claim.name, b.name)

    def canonical(self, name: str) -> str:
        return self._canonical.get(name, name)


def of_object(obj: Object, functions: dict, name: str) -> Tables | None:
    """Our tables of one function; None when it has no exception frame.
    `functions` is `pairscan.functions(obj.obj)`."""
    stub = obj.stub(*functions[name])
    return tables(obj, stub) if stub is not None else None


def of_retail(retail: Retail, rva: int, size: int) -> Tables | None:
    stub = retail.stub(rva, size)
    return tables(retail, stub) if stub is not None else None
