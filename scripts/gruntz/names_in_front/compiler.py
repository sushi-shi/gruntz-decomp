"""gruntz.names_in_front.compiler - a back end that is told counts, per function.

    c2.exe                                build/told/<digest>/c2.exe
    | the driver takes the next function  | its name is looked up in `.told`   |
    | its own names are read              | their first key F; told N: + N - F |
    | an operand is hashed by its name's  | ... by the key, and what is added  |
    |   key; names are walked by theirs   |                                    |

The front end of Visual C++ 5.0 gives every declared name the next value of one
counter, its key; the back end goes on counting for the names it makes itself.
It puts the operands of a commutative operation in the order of a hash, and the
hash of a name is made of its key (docs/vc5/names-in-front.md). So the code of a
function follows from counts that other code decides:

    names    the counter where the front end meets the function's definition:
             the key of its first parameter or local
    made     the counter where the back end begins the function: the first key
             for the parameters and locals of the bodies expanded in it
    headers  for a name that is declared in front, such as a global: its key

The told copy reads the keys of a function as if the counts were the told ones,
while it compiles this one function: where it hashes them, and where it goes
over names in the order of their keys. That is what declarations in front of
the function's definition, or of the global's, would do.

Eight places of c2.exe are patched, each with a jump into a section that the
copy has more (`.told`). For a function that is not in the table they compute
what the instructions they replace compute. Nothing else differs: no name is
declared and the keys themselves stay, and with them the `$S` names.

`cl /B2<path>` makes the driver run that copy instead of its own c2.exe, so
the rest of the toolchain stays the pinned one in the nix store.

Only this one file is known. Another c2.exe is refused by its hash rather than
patched at an offset that means something else there.
"""

from __future__ import annotations

import hashlib
import os
import struct
import time
from pathlib import Path
from typing import NamedTuple

BACK_END = "c2.exe"
#: c2.exe imports it, and a program finds its libraries beside itself.
LIBRARY = "mspdb50.dll"
#: c2.exe of Visual C++ 5.0 Service Pack 3 (the pinned toolchain's).
SHA256 = "e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae"
#: Told copies: build/told/<digest>/c2.exe.
TOLD = "told"
#: Keys from here on are a function's own temporaries, which the front end
#: counts down from 0x3fffff for each function. Nothing in front moves them.
TEMPORARY = 0x3F0000


class Count(NamedTuple):
    """What one function is told; 0 leaves a count as it is.

    The functions of one `group` are told one number together. The first that
    is compiled has it, as its `names`. By as much as that differs from ours,
    all names count more for the whole group: the own ones, the made ones and
    those in front. That is what names in front of everything would do."""
    names: int = 0
    made: int = 0
    headers: tuple[tuple[str, int], ...] = ()       # (a name in front, its key)
    shift: int = 0              # only a search: every name in front so much higher
    group: int = 0


def counted(data: list) -> Count:
    """A Count from what JSON made of `(names, made, headers, group)`."""
    names, made, headers, group = data
    return Count(names, made, tuple((name, key) for name, key in headers), 0, group)


IMAGE_BASE = 0x400000
#: Addresses in c2.exe: the record of the function in work, the back end's own
#: counter, the front end's last count, the stream of names, the list of the
#: functions to compile, printf.
ADDRESSES = {"function": 0x495F1C, "counter": 0x491050, "declared": 0x497DF8,
             "stream": 0x490B84, "functions": 0x4973D4, "printf": 0x48D098,
             "walked": 0x491090, "walked_to": 0x491098}
#: {the code that goes there: (place, the bytes there, where c2.exe goes on)}.
HOOKS = {
    # mov ecx, [function] of the driver's loop, in front of the function's reader
    "begin": (0x4533C4, "8b0d1c5f4900", 0x4533CA),
    # mov ecx, [stream] of the reader, behind the function's own names
    "own": (0x428175, "8b0d840b4900", 0x42817B),
    # mov eax, [r+0x28]; mov esi, eax: the key of a name, to be hashed
    "hash1": (0x40548E, "8b42288bf0", 0x405493),
    "hash2": (0x4054B8, "8b40288bf0", 0x4054BD),
    # mov ebx, [r+0x28]; jmp: the key of a name, to choose one of 64 lists
    "list1": (0x41802D, "8b5828eb98", 0x417FCA),
    "list2": (0x418035, "8b5a28eb90", 0x417FCA),
    # push esi; mov esi, edx; push edi; mov edi, ecx: the next name of a scope
    "walk": (0x42105E, "568bf2578bf9", 0x421064),
    # sub esp, 8; push ebx; push ebp; push esi: the names of a body that is
    # expanded get keys of the back end, in the order of their scope
    "expand": (0x44AC08, "83ec08535556", 0x44AC0E),
}
#: And for one that is asked what it looks at: mov eax, [ecx+0xc]; mov ecx,
#: [edx+0xc], the comparison of two operands.
ASK_HOOKS = {"order": (0x408D58, "8b410c8b4a0c", 0x408D5E)}
#: The scope of every name outside functions, which is never walked as told.
GLOBAL_SCOPE = 0x48FB68
#: So many names a body may have to be walked as told.
NAMES = 0x4000
#: And for a search: mov ecx, [functions], where the driver's loop begins.
SEARCH_HOOKS = {"next_function": (0x4537A2, "8b0dd4734900", 0x4537A8)}
#: The `.told` section. `name:` is a label, `=name` its address, `>name` a
#: jump's distance in one byte and `>>name` in four; the rest is code. EBP is
#: the function's name. The reader of `own` reads the function in work and, in
#: the middle of that, the bodies to expand in it: EDI is the record of what it
#: has read, and the names hang in the scope at [ESI+0x10].
#: A scope is a word and 1,024 lists, by the ten low bits of a name's key, which
#: stands at +0x28; the newest name is the first of its list. What goes over a
#: scope list by list follows the keys, so it has to go as they would stand with
#: the told ones: `walk` gives the name behind EDX in the scope ECX, to each
#: number first the made names that belong there, then the own ones, then those
#: declared in front (a body that is expanded has some). `expand` puts all names
#: of the scope EDX in that order into its first list.
CODE = """
told_names: 00000000   told_made: 00000000      # of the function in work
first:      00000000                            # the key of its first own name
add_made:   00000000                            # what is added to a key: made,
add_names:  00000000                            # own
add_front:  00000000                            # or declared in front
in_front:   00000000                            # the told keys of names in front
symbol:     00000000                            # the name that is hashed
moved_by:   00000000                            # where the move of its group stands
is_told:    00000000                            # whether anything is added
number:     00000000   group:     00000000      # where `walk` is
begin:    60  8b0d =function  8b6918            # pushad; ecx = function; ebp = its name
          bb =table                             # ebx = table
next:     8b3b  85ff  74 >found                 # edi = [ebx]; the last row: all zero
          8bf5                                  # esi = ebp
same:     8a06  3a07  75 >other                 # the same byte?
          46  47  84c0  75 >same                # up to the end of both names
          eb >found
other:    83c318  eb >next
found:    AGAIN
          8b4304  a3 =told_names                # ebx = the function's row
          8b430c  a3 =add_front
          8b4310  a3 =in_front
          8b5308  8915 =told_made
          85d2  74 >made_done                   # made: what is missing to the told count
          2b15 =counter
made_done: 8b4314  a3 =moved_by  85c0  74 >alone
          8b10  8915 =add_front                 # in a group: by as much as it
alone:    8915 =add_made
          33c0  a3 =add_names  a3 =is_told
          61  8b0d =function  e9 >>begin_on
own:      60  3b3d =function  0f85 >>own_end    # pushad; not for a body it expands
          8b5e10  ba 00003f00  33c9             # edx = the lowest key of ...
list:     8b448b04                              # ... the 1,024 lists
name:     85c0  74 >list_done
          395028  73 >higher
          8b5028
higher:   8b00  eb >name
list_done: 41  81f9 00040000  72 >list
          8915 =first
          33c0                                  # names: what is missing to the told count
          8b0d =told_names  85c9  74 >own_done
          81fa 00003f00  74 >own_done           # a function without a name of its own
          8bc1  2bc2
own_done: 8b0d =moved_by  85c9  74 >own_alone
          833d =told_names 00  75 >first_of_group
          8b01
first_of_group: 8901  a3 =add_made  a3 =add_front
own_alone: a3 =add_names
          0b05 =add_made  a3 =is_told
          LOG
own_end:  61  8b0d =stream  e9 >>own_on
key:      3d 00003f00  73 >key_done             # eax = a key: a temporary's stays
          3b05 =declared  73 >key_made
          3b05 =first  72 >key_front
          0305 =add_names  c3
key_front: ASK
          0305 =add_front                       # zero but in a search
          833d =in_front 00  74 >key_done
          60  8b1d =in_front  8b2d =symbol  8b6d18    # the told key of this name?
front:    8b3b  85ff  74 >front_none
          8bf5
letter:   8a06  3a07  75 >front_other
          46  47  84c0  75 >letter
          8b4304  8944241c                      # it is what popad gives eax
front_none: 61  c3
front_other: 83c308  eb >front
key_made: 0305 =add_made
key_done: c3
hash1:    8915 =symbol  8b4228  e8 >>key  8bf0  e9 >>hash1_on
hash2:    a3 =symbol  8b4028  e8 >>key  8bf0  e9 >>hash2_on
list1:    a3 =symbol  8b5828  eb >listed
list2:    8915 =symbol  8b5a28
listed:   50  8bc3  e8 >>key  8bd8  58  e9 >>list1_on
walk:     81f9 =global  74 >walk_natural
          833d =is_told 00  75 >walk_told
walk_natural: 56  8bf2  57  8bf9  e9 >>walk_on
walk_told: 52  53  56  57                       # edi = the scope, esi = a name
          8bf9  8bf2  85d2  75 >follow
          33c0  a3 =number  a3 =group
chain:    a1 =group  33c9  83f802  74 >natural   # a body's own names stay
          8b0c85 =add_made                      # the list they really stand in:
natural:   f7d9  030d =number  81e1 ff030000     # ecx = (number - added) & 0x3ff
          8b748f04  eb >test
follow:   8b36
test:     85f6  74 >chain_done
          8b4628  33c9                          # ecx = the group of the name
          3b05 =declared  73 >known
          41  3b05 =first  73 >known
          41
known:    3b0d =group  75 >follow
          8bc6  eb >walk_end
chain_done: ff05 =group  833d =group 03  72 >chain
          8325 =group 00
          ff05 =number  813d =number 00040000  72 >chain
          33c0
walk_end: a3 =walked_to  893d =walked
          5f  5e  5b  5a  c3
expand:   833d =is_told 00  74 >expand_natural
          60  8bfa  33db  33d2                  # edi = the scope, ebx = a number
gather:   8bcf  e8 >>walk_told  85c0  74 >gathered
          89049d =names  43  8bd0
          81fb =most  72 >gather
          cc                                    # more than NAMES
gathered: 83c704  8bd7  b9 00040000  f3ab       # every list empty
          85db  74 >linked
          8bfa  be =names
link:     ad  8907  8bf8  4b  75 >link          # all names in the first
          832700
linked:   61
expand_natural: 83ec08  53  55  56  e9 >>expand_on
"""
#: One that is asked for it also prints each name in front that is hashed, with
#: its key: printf("F %s %d\n", ...), and the hashes of each two operands that
#: only their hashes order: printf("O %d %d\n", ...).
ASK = """60  8b0d =symbol  50  ff7118  68 =asked  ff15 =printf  83c40c  61"""
ASKED = """
asked:    46202573202564 0a00
ordered:  4f202564202564 0a00
order:    8b410c  8b4a0c  60
          8bd0  33d1  81e2 0000ffff  75 >order_end    # another rank
          3bc1  74 >order_end
          51  50  68 =ordered  ff15 =printf  83c40c
order_end: 61  e9 >>order_on
"""
#: A copy for a search prints each function's name and its two counts as they
#: are: printf(format, first, counter, name).
LOG = "ff7718  ff35 =counter  52  68 =format  ff15 =printf  83c410"
FORMAT = b"%d %d %s\n\0"
#: And it compiles a function as often as it has rows, one behind the other in
#: the function's section. A row is used once: its name becomes the empty one.
#: If the next row has the same name, the function goes back to the head of the
#: list (+0x66 is the next one, bit 1 of +0x6a says that it is done).
AGAIN = """
          8b03  85c0  74 >used                  # eax = the row's name; none: no row
          c703 =empty
          3b4318  75 >used
          8b0d =function  890d =again
used:"""
NEXT_FUNCTION = """
again:    00000000
empty:    00000000
next_function: a1 =again  85c0  74 >others
          83606afd  8b0d =functions  894866  a3 =functions
          33c9  890d =again
others:   8b0d =functions  e9 >>next_function_on
"""


def assembled(code: str, base: int, known: dict[str, int]) -> tuple[bytes, dict[str, int]]:
    """`CODE` for the address `base`, and {label: address}."""
    words = [word for line in code.splitlines() for word in line.split("#")[0].split()]
    sizes = {"=": 4, ">>": 4, ">": 1}

    def kind(word: str) -> str:
        return next((mark for mark in ("=", ">>", ">") if word.startswith(mark)), "")

    labels, at = dict(known), base
    for word in words:
        if word.endswith(":"):
            labels[word[:-1]] = at
        else:
            at += sizes[kind(word)] if kind(word) else len(word) // 2
    out = bytearray()
    for word in words:
        if word.endswith(":"):
            continue
        mark = kind(word)
        if not mark:
            out += bytes.fromhex(word)
            continue
        to, size = labels[word[len(mark):]], sizes[mark]
        value = to if mark == "=" else to - (base + len(out) + size)
        out += value.to_bytes(size, "little", signed=mark != "=")
    return bytes(out), labels


def _section(base: int, counts: dict[str, list[Count]], search: bool,
             ask: bool = False) -> tuple[bytes, dict[str, int]]:
    """The `.told` section for the address `base`, and where its labels are."""
    known = {**ADDRESSES, "global": GLOBAL_SCOPE, "most": NAMES, **{
        f"{name}_on": on for name, (_at, _old, on) in {
            **HOOKS, **SEARCH_HOOKS, **ASK_HOOKS}.items()}}
    code = CODE
    for mark, used, text in (("LOG", search, LOG), ("AGAIN", search, AGAIN), ("ASK", ask, ASK)):
        code = code.replace(mark, text if used else "")
    code += (NEXT_FUNCTION if search else "") + (ASKED if ask else "")
    size = len(assembled(code, base, {**known, "table": 0, "format": 0, "names": 0})[0])

    # Behind the code: the rows and a row of zeros, the lists of told keys, the
    # names, room for the names of one body.
    told = [(name, count) for name in sorted(counts) for count in counts[name]]
    lists = list(dict.fromkeys(count.headers for _name, count in told if count.headers))
    words = list(dict.fromkeys([*(name for name, _count in told),
                                *(name for keys in lists for name, _key in keys)]))
    known["table"] = at = base + size
    at += 24 * (len(told) + 1)
    list_at, text_at = {(): 0}, {}
    for keys in lists:
        list_at[keys] = at
        at += 8 * len(keys) + 4
    groups = sorted({count.group for _name, count in told} - {0})
    moves_at = {0: 0, **{group: at + 4 * number for number, group in enumerate(groups)}}
    at += 4 * len(groups)
    strings = bytearray()
    for word in words:
        text_at[word] = at + len(strings)
        strings += word.encode("latin-1") + b"\0"
    known["format"] = at + len(strings)
    strings += FORMAT if search else b""
    strings += bytes(-len(strings) % 4)
    known["names"] = at + len(strings)
    body, labels = assembled(code, base, known)
    rows = b"".join(struct.pack("<IIIiII", text_at[name], count.names, count.made, count.shift,
                                list_at[count.headers], moves_at[count.group])
                    for name, count in told)
    keys_ = b"".join(b"".join(struct.pack("<II", text_at[name], key) for name, key in keys)
                     + bytes(4) for keys in lists)
    return body + rows + bytes(24) + keys_ + bytes(4 * len(groups)) + strings, labels


def patch() -> bytes:
    """The code of an empty table: what two searches must have alike."""
    return _section(IMAGE_BASE, {}, True)[0]


def back_end(stock: bytes, counts: dict[str, Count]) -> bytes:
    """The bytes of a c2.exe that is told `counts`, {decorated name: Count}."""
    return _patched(stock, {name: [count] for name, count in counts.items()}, False)


def searching(stock: bytes, counts: dict[str, list[Count]], ask: bool = False) -> bytes:
    """One that compiles each of these functions with each of its counts, one
    copy behind the other, and prints the counts it finds. With `ask` also the
    names in front whose keys it reads."""
    return _patched(stock, counts, True, ask)


def _patched(stock: bytes, counts: dict[str, list[Count]], search: bool,
             ask: bool = False) -> bytes:
    if hashlib.sha256(stock).hexdigest() != SHA256:
        raise ValueError("this c2.exe is not the one of Visual C++ 5.0 SP3 "
                         "that gruntz.names_in_front.compiler knows")
    for name, told in counts.items():
        for count in told:
            if not all(0 <= number < TEMPORARY for number in (
                    count.names, count.made, *(key for _name, key in count.headers))):
                raise ValueError(f"{name}: {tuple(count)} are no counts of names")
    data = bytearray(stock)
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    sections, optional = struct.unpack_from("<H12xH", data, pe + 6)
    align, file_align = struct.unpack_from("<II", data, pe + 24 + 32)
    table = pe + 24 + optional
    headers = [struct.unpack_from("<8sIIII", data, table + 40 * i) for i in range(sections)]
    if table + 40 * (sections + 1) > struct.unpack_from("<I", data, pe + 24 + 60)[0]:
        raise ValueError("c2.exe has no room for the header of another section")

    rva = struct.unpack_from("<I", data, pe + 24 + 56)[0]                  # SizeOfImage
    body, labels = _section(IMAGE_BASE + rva, counts, search, ask)
    for name, (place_, old, _on) in {
            **HOOKS, **(SEARCH_HOOKS if search else {}), **(ASK_HOOKS if ask else {})}.items():
        before = bytes.fromhex(old)
        at = next(pointer + place_ - IMAGE_BASE - start
                  for _name, _size, start, raw, pointer in headers
                  if start <= place_ - IMAGE_BASE < start + raw)
        if data[at:at + len(before)] != before:
            raise ValueError(f"c2.exe does not hold the expected code at {place_:#x}")
        jump = b"\xe9" + struct.pack("<i", labels[name] - (place_ + 5))
        data[at:at + len(before)] = jump.ljust(len(before), b"\x90")
    data += bytes(-len(data) % file_align)
    raw = body + bytes(-len(body) % file_align)
    # Behind what is stored, `expand` has room for the names of one body.
    size = len(body) + 4 * NAMES
    struct.pack_into("<8sIIIIIIHHI", data, table + 40 * sections, b".told", size, rva,
                     len(raw), len(data), 0, 0, 0, 0, 0xE0000060)           # code and data, rwx
    struct.pack_into("<H", data, pe + 6, sections + 1)
    struct.pack_into("<I", data, pe + 24 + 56, rva + size + -size % align)
    return bytes(data + raw)


#: Seconds after which a folder that nobody touched is no other process's.
ABANDONED = 3600


def abandoned(folder: Path) -> bool:
    """Whether a folder of copies or trials can be deleted. Another run in this
    worktree may be using one that this run does not know."""
    try:
        return time.time() - folder.stat().st_mtime > ABANDONED
    except OSError:
        return False


def place(path: Path, wanted: bytes) -> None:
    """Write `wanted` unless it is there. Safe against two compiles at once:
    the file appears by one atomic rename."""
    try:
        if path.read_bytes() == wanted:
            return
    except OSError:
        pass
    path.parent.mkdir(parents=True, exist_ok=True)
    fresh = path.with_name(f".{path.name}.{os.getpid()}")
    try:
        fresh.write_bytes(wanted)
        fresh.replace(path)
    except OSError:
        fresh.unlink(missing_ok=True)
        raise


def told(stock: Path, library: Path, folder: Path, counts: dict[str, Count]) -> Path:
    """`folder`/<digest>/c2.exe for these counts, made if it is missing or not
    what `back_end` gives today, with the library it needs beside it."""
    wanted = back_end(Path(stock).read_bytes(), counts)
    copy = Path(folder) / hashlib.sha256(wanted).hexdigest()[:16] / BACK_END
    place(copy.with_name(LIBRARY), Path(library).read_bytes())
    place(copy, wanted)
    os.utime(copy.parent)               # in use (`abandoned`)
    return copy


def flag(counts: dict[str, Count]) -> list[str]:
    """The cl flags that tell the compiler these counts: none without any, so a
    unit without a row is compiled exactly as before."""
    if not counts:
        return []
    from gruntz.core.paths import BUILD
    from gruntz.tool import ToolError
    from gruntz.tool.wine import era_tool, winepath
    try:
        copy = told(era_tool(BACK_END), era_tool(LIBRARY), BUILD / TOLD, counts)
    except ValueError as e:
        raise ToolError(str(e)) from e
    return [f"/B2{winepath(copy)}"]
