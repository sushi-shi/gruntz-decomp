from __future__ import annotations

import struct
import unittest

from gruntz.compare import eh_tables as eh
from gruntz.compare.eh_tables import Action, Handler, State, Tables, Try

CSTRING, CFOO, DELETE = "??1CString@@QAE@XZ", "??1CFoo@@UAE@XZ", "??3@YAXPAX@Z"
ARRAY = "??_I@YGXPAXIHP6EX0@Z@Z"
HANDLER = "___CxxFrameHandler"
FUNCTION = "?Run@CThing@@QAEXXZ"
BASE, TEXT, FUNCLETS, TABLES = 0x400000, 0x1000, 0x1800, 0x3000
CODE = {CSTRING: 0x1400, CFOO: 0x1410, DELETE: 0x1420, ARRAY: 0x1430,
        HANDLER: 0x1440}

#: funclets as cl writes them: pieces of bytes, ("call", name) for the field of
#: a call or jump and ("push", name) for an address
LOCAL = [b"\x8d\x4d\xe0\xe9", ("call", CSTRING)]
MEMBER = [b"\x8b\x4d\xf0\x83\xc1\x44\xe9", ("call", CFOO)]
POINTER = [b"\x8b\x4d\xf0\xe9", ("call", CFOO)]
NEW = [b"\x8b\x45\xec\x50\xe8", ("call", DELETE), b"\x59\xc3"]
FLAGGED = [b"\x8b\x45\xe8\x83\xe0\x01\x85\xc0\x74\x08\x8b\x4d\x08\xe9",
           ("call", CSTRING), b"\xc3"]
ELEMENTS = [b"\x68", ("push", CSTRING), b"\x6a\x04\x6a\x08\x8b\x45\xf0\x83\xc0"
            b"\x10\x50\xe8", ("call", ARRAY), b"\xc3"]
#: a base behind a NULL test: a jump inside the funclet
BEHIND_TEST = [b"\x83\x7d\xf0\x00\x74\x0d\x8b\x45\xf0\x83\xc0\x08\x89\x45\xec"
               b"\xe9\x07\x00\x00\x00\xc7\x45\xec\x00\x00\x00\x00"
               b"\x8b\x4d\xec\xe9", ("call", CFOO)]


def assemble(states, tries=()):
    """(function, funclets, tables, fields); a field is (block, site, kind,
    name), where a name may be (block, offset)."""
    fields = []
    funclets, places = bytearray(), []
    for _to, pieces in states:
        places.append(len(funclets) if pieces is not None else None)
        for piece in pieces or ():
            if isinstance(piece, bytes):
                funclets += piece
            else:
                fields.append(("x", len(funclets), *piece))
                funclets += bytes(4)
    stub = len(funclets)
    fields += [("x", stub + 1, "push", ("d", 0)),
               ("x", stub + 6, "call", HANDLER)]
    funclets += b"\xb8" + bytes(4) + b"\xe9" + bytes(4)

    data = bytearray(struct.pack("<IiIiIiII", 0x19930520, len(states), 0,
                                 len(tries), 0, 0, 0, 0))
    fields.append(("d", 8, "push", ("d", 32)))
    for (to, _pieces), place in zip(states, places):
        if place is not None:
            fields.append(("d", len(data) + 4, "push", ("x", place)))
        data += struct.pack("<iI", to, 0)
    if tries:
        fields.append(("d", 16, "push", ("d", len(data))))
        arrays = len(data) + 20 * len(tries)
        for low, high, top, handlers in tries:
            fields.append(("d", len(data) + 16, "push", ("d", arrays)))
            data += struct.pack("<iiiiI", low, high, top, len(handlers), 0)
            arrays += 16 * len(handlers)
        for *_range, handlers in tries:
            for descriptor in handlers:
                if descriptor:
                    fields.append(("d", len(data) + 4, "push", descriptor))
                fields.append(("d", len(data) + 12, "push", ("f", 4)))
                data += bytes(16)
    function = b"\x6a\xff\x68" + bytes(4) + b"\xc3"
    fields.append(("f", 3, "push", ("x", stub)))
    return function, bytes(funclets), bytes(data), fields


def as_object(states, tries=()) -> eh.Object:
    function, funclets, data, fields = assemble(states, tries)
    numbers = {"f": 1, "x": 2, "d": 3}
    symbols = [(FUNCTION, 1, 0)] + [(n, 0, 0) for n in
                                    (*CODE, "??_R0?AVCError@@@8")]
    index = {name: k for k, (name, *_rest) in enumerate(symbols)}
    relocations = {"f": [], "x": [], "d": []}
    for block, site, kind, name in fields:
        if isinstance(name, tuple):
            label = f"$L{name[0]}{name[1]}"
            if label not in index:
                index[label] = len(symbols)
                symbols.append((label, numbers[name[0]], name[1]))
            name = label
        relocations[block].append(struct.pack(
            "<IIH", site, index[name], 20 if kind == "call" else 6))
    names, table = bytearray(4), bytearray()
    for name, number, value in symbols:
        table += struct.pack("<IIIhHBB", 0, len(names), value, number, 0, 2, 0)
        names += name.encode() + b"\0"
    struct.pack_into("<I", names, 0, len(names))
    headers, body = bytearray(), bytearray()
    for key, name, raw, kind in (("f", b".text", function, 0x60500020),
                                 ("x", b".text$x", funclets, 0x60500020),
                                 ("d", b".xdata$x", data, 0x40300040)):
        at = 20 + 3 * 40 + len(body)
        headers += struct.pack("<8sIIIIIIHHI", name, 0, 0, len(raw), at,
                               at + len(raw), 0, len(relocations[key]), 0, kind)
        body += raw + b"".join(relocations[key])
    head = struct.pack("<HHIIIHH", 0x14C, 3, 0, 20 + 3 * 40 + len(body),
                       len(symbols), 0, 0)
    return eh.Object(head + bytes(headers + body + table + names))


class Image:
    """What `Retail` needs of a PE."""
    image_base = BASE

    def __init__(self, blocks: dict[int, bytes]):
        self.memory = bytearray(0x4000)
        for at, data in blocks.items():
            self.memory[at:at + len(data)] = data

    def read(self, rva: int, size: int) -> bytes | None:
        return bytes(self.memory[rva:rva + size]) \
            if 0 <= rva and rva + size <= len(self.memory) else None

    def text_span(self) -> tuple[int, int]:
        return TEXT, 0x2000


def as_image(states, tries=(), thunk: str | None = None) -> eh.Retail:
    function, funclets, data, fields = assemble(states, tries)
    at = {"f": TEXT, "x": FUNCLETS, "d": TABLES}
    blocks = {"f": bytearray(function), "x": bytearray(funclets),
              "d": bytearray(data)}
    extra = {0x3800: bytes(8) + b".?AVCError@@\0"}
    for block, site, kind, name in fields:
        if isinstance(name, tuple):
            target = at[name[0]] + name[1]
        elif name.startswith("??_R0"):
            target = 0x3800
        elif name == thunk:             # through the jump table
            target = 0x1500
            extra[target] = b"\xe9" + struct.pack("<i", CODE[name] - target - 5)
        else:
            target = CODE[name]
        value = target + BASE if kind == "push" else target - (at[block] + site + 4)
        struct.pack_into("<i", blocks[block], site, value)
    image = Image({at[key]: bytes(raw) for key, raw in blocks.items()} | extra)
    return eh.Retail(image, {rva: name for name, rva in CODE.items()})


def ours(states, tries=()) -> Tables | None:
    return eh.of_object(as_object(states, tries), {FUNCTION: (1, 0, 8)}, FUNCTION)


def retail(states, tries=(), **options) -> Tables | None:
    return eh.of_retail(as_image(states, tries, **options), TEXT, 8)


class DecodeTests(unittest.TestCase):
    STATES = [(-1, LOCAL), (0, MEMBER), (1, NEW), (1, None), (0, FLAGGED),
              (-1, ELEMENTS), (-1, POINTER), (-1, BEHIND_TEST)]

    def test_every_form_of_an_action(self):
        got = ours(self.STATES).states
        self.assertEqual((*got[:5], *got[6:]), (
            State(-1, Action((CSTRING,), eh.LOCAL, 0, -0x20)),
            State(0, Action((CFOO,), eh.MEMBER, 0x44, -0x10)),
            State(1, Action((DELETE,), eh.POINTER, 0, -0x14)),
            State(1, None),
            State(0, Action((CSTRING,), eh.POINTER, 0, 8, True)),
            State(-1, Action((CFOO,), eh.POINTER, 0, -0x10)),
            State(-1, Action((CFOO,), eh.POINTER, 0, -0x14))))
        array = got[5].action
        self.assertEqual((array.callees, array.subject, array.offset,
                          array.count, array.size),
                         ((CSTRING, ARRAY), eh.MEMBER, 0x10, 4, 8))

    def test_the_image_gives_the_same_tables_as_the_object(self):
        self.assertEqual(retail(self.STATES), ours(self.STATES))
        self.assertEqual(retail(self.STATES, thunk=CSTRING), ours(self.STATES))

    def test_try_blocks(self):
        tries = [(0, 1, 2, ["??_R0?AVCError@@@8", None])]
        states = [(-1, None), (0, LOCAL), (-1, None)]
        expected = (Try(0, 1, 2, (Handler(".?AVCError@@", 0),
                                  Handler("...", 0))),)
        self.assertEqual(ours(states, tries).tries, expected)
        self.assertEqual(retail(states, tries).tries, expected)

    def test_a_function_without_a_frame_has_no_tables(self):
        obj = as_object([(-1, LOCAL)])
        self.assertIsNone(obj.stub(1, 4, 8))
        image = as_image([(-1, LOCAL)])
        self.assertIsNone(eh.of_retail(image, CODE[CFOO], 16))

    def test_a_stub_without_a_funcinfo_is_unreadable(self):
        image = as_image([(-1, LOCAL)])
        image.pe.memory[TABLES] = 0
        self.assertFalse(image.is_stub(FUNCLETS + 8))
        with self.assertRaises(eh.Unreadable):
            eh.tables(image, FUNCLETS + 8)


class DifferenceTests(unittest.TestCase):
    def found(self, mine, theirs, **options):
        return eh.differences(ours(mine), retail(theirs), **options)

    def test_equal_tables(self):
        self.assertEqual(self.found([(-1, LOCAL), (0, NEW)],
                                    [(-1, LOCAL), (0, NEW)], slots=True), [])

    def test_a_state_retail_has_and_ours_lacks(self):
        got = self.found([(-1, MEMBER), (-1, NEW)],
                         [(-1, MEMBER), (0, LOCAL), (-1, NEW)])
        self.assertEqual(got, [
            "retail has one more state, 1 (inside 0, ~CFoo at +0x44), which "
            "destroys a CString on the frame; ours lacks it between its "
            "states 0 and 1"])

    def test_a_state_only_ours_has(self):
        got = self.found([(-1, LOCAL), (-1, NEW)], [(-1, LOCAL)])
        self.assertEqual(len(got), 1)
        self.assertTrue(got[0].startswith("ours has one more state, 1, which "
                                          "frees the memory of a `new`"))
        self.assertTrue(got[0].endswith("retail lacks it behind its state 0"))

    def test_states_that_cannot_be_told_apart_are_named_as_a_range(self):
        got = self.found([(-1, NEW)] * 2 + [(-1, LOCAL)],
                         [(-1, NEW)] * 4 + [(-1, LOCAL)])
        self.assertEqual(len(got), 1)
        self.assertTrue(got[0].startswith(
            "retail has 2 more states among its states 0 to 3, each of which"))
        self.assertTrue(got[0].endswith("ours has 2 there"))

    def test_the_place_on_the_frame_decides_between_equal_actions(self):
        other = [b"\x8b\x45\xe0\x50\xe8", ("call", DELETE), b"\x59\xc3"]
        pairs = eh.match(ours([(-1, NEW), (-1, other)]).states,
                         retail([(-1, NEW), (-1, NEW), (-1, other)]).states)
        self.assertEqual(pairs[1], 2)

    def test_a_state_without_an_action_is_said_to_be_removed_code(self):
        got = self.found([(-1, LOCAL)], [(-1, LOCAL), (-1, None)])
        self.assertIn("has no action (an object in code the compiler removed",
                      got[0])

    def test_another_member_of_the_same_class(self):
        other = [b"\x8b\x4d\xf0\x83\xc1\x48\xe9", ("call", CFOO)]
        self.assertEqual(self.found([(-1, other)], [(-1, MEMBER)]), [
            "state 0: retail destroys a CFoo at +0x44 of an object (a member "
            "or a base); ours (state 0) destroys a CFoo at +0x48 of an object "
            "(a member or a base)"])

    def test_the_same_objects_in_another_order(self):
        got = self.found([(-1, LOCAL), (-1, NEW)], [(-1, NEW), (-1, LOCAL)])
        self.assertEqual(len(got), 1)
        self.assertTrue(got[0].startswith("in another order: what "))

    def test_another_scope(self):
        got = self.found([(-1, MEMBER), (-1, LOCAL)], [(-1, MEMBER), (0, LOCAL)])
        self.assertEqual(got, [
            "state 1 (~CString) goes back to state 0 (~CFoo at +0x44) in "
            "retail, to the outside in ours: another scope"])

    def test_no_frame_on_one_side(self):
        self.assertTrue(eh.differences(None, retail([(-1, LOCAL)]))[0]
                        .startswith("ours has no exception frame; retail has "
                                    "1 state, the first destroys a CString"))
        self.assertEqual(eh.differences(None, None), [])

    def test_the_place_on_the_frame_counts_only_when_asked(self):
        other = [b"\x8d\x4d\xd0\xe9", ("call", CSTRING)]
        self.assertEqual(self.found([(-1, other)], [(-1, LOCAL)]), [])
        self.assertEqual(self.found([(-1, other)], [(-1, LOCAL)], slots=True), [
            "state 0 (~CString): the object lies at [ebp-0x20] in retail, at "
            "[ebp-0x30] in ours"])

    def test_handlers(self):
        states = [(-1, None), (-1, None)]
        mine = [(0, 0, 1, [None])]
        theirs = [(0, 0, 1, ["??_R0?AVCError@@@8"])]
        self.assertEqual(eh.differences(ours(states, mine),
                                        retail(states, theirs)),
                         ["try block 0: retail catches .?AVCError@@, ours ..."])
        self.assertEqual(eh.differences(ours(states), retail(states, theirs)),
                         ["retail has 1 try block, ours 0"])


class NameTests(unittest.TestCase):
    def test_class_of_a_destructor(self):
        for name, expected in ((CSTRING, "CString"), (CFOO, "CFoo"),
                               ("??1Inner@Outer@@QAE@XZ", "Outer::Inner"),
                               ("??_GCFoo@@UAEPAXI@Z", "CFoo"),
                               ("??1?$CList@HH@@UAE@XZ", "??1?$CList@HH@@UAE@XZ"),
                               (DELETE, DELETE)):
            self.assertEqual(eh.class_of(name), expected)


if __name__ == "__main__":
    unittest.main()
