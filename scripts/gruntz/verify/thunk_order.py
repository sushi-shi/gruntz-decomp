"""gruntz.verify.thunk_order - retail's jump table as a test of function NAMES.

An incremental link gives every external function of the command-line objects
a five-byte jump at the head of .text. link 5.10 writes those jumps in the
order of its table of external symbols, which is a hash of each symbol's whole
DECORATED name (link.exe 0x430e47; docs/vc5/thunk-order.md):

    h = 0;  for c in name:  h = h + (h ^ (h >> 1)) + c*0x40001     (uint32)
    h = h mod 0x1eca9d3b
    B = the largest power of two <= N          (N = buckets of the table)
    bucket = h mod 2B, less B where that is not below N
    order  = buckets ascending; inside a bucket the name met last comes first

So the slot a retail function's jump stands in bounds the bucket of the name
it had: class, method, calling convention, constness, access, return and
parameter types. The bounds come from names nobody chose here: destructors
and deleting destructors of the classes retail's RTTI names, and functions
the toolchain's own libraries define under the same decorated name.

    gruntz verify thunk-order                  proof, totals, the worst units
                                               and classes
    gruntz verify thunk-order --unit U         one unit's functions
    gruntz verify thunk-order --class C        one class's functions
    gruntz verify thunk-order --bounds fitting the same reports with each slot
                                               bounded by our own names too, where
                                               they stand in order (thunk_bounds.py)
    gruntz verify thunk-order --window F       the bucket interval retail's
                                               neighbours leave function F
    gruntz verify thunk-order --candidates F=A,B
                                               would another name fit F's slot;
                                               A is a decorated name, a plain
                                               identifier or Class::Method
    gruntz verify thunk-order --try 'F: <C++ declaration>'
                                               the same for a declaration, which
                                               cl decorates with the types of
                                               the unit's own headers
    gruntz verify thunk-order --signatures F   which other result, parameter
                                               types, constness or access fit
    gruntz verify thunk-order --words FILE --class C
                                               try each word of a list as the name
                                               of each function of C that does not
                                               fit; prints the hits and how many
                                               chance would give (thunk_words.py)
    gruntz verify thunk-order --access         classes whose functions fit as
                                               protected or private members
    gruntz verify thunk-order --rename OLD=NEW how many functions whose names
                                               mention identifier OLD fit
                                               before and after the rename
    gruntz verify thunk-order --pairs          two names that each fit and cannot
                                               both be right, by the order inside
                                               the buckets (thunk_pairs.py); with
                                               --unit, --class or --candidates,
                                               the pairs of those names
    gruntz verify thunk-order --externals      our external symbols by kind,
                                               against retail's number of them
    gruntz verify thunk-order --tsv PATH       one row per function
    gruntz verify thunk-order --gate           exit 1 when the rule does not
                                               reproduce our own link, or a
                                               proven name is out of place

F is a retail rva, a decorated name or Class::Method. A candidate that fits is
also tried on every function with the same method name and signature (the
overrides of one virtual), which is a far stronger test than one slot.

A miss is certain: the decorated name is not the original. A hit is evidence
in proportion to the interval: `chance` is the share of all buckets it holds,
the probability that a wrong name fits. A function that is not judged is
listed with the reason and never counted as fitting.
"""

from __future__ import annotations

import argparse
import itertools
import math
import re
import sys
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import NamedTuple

from gruntz.manifest import unit_name
from gruntz.verify import thunk_bounds

HASH_MODULUS = 0x1ECA9D3B
#: buckets of a new table, and sixteenths of a symbol per bucket it tolerates
FIRST_BUCKETS, FULL = 0x400, 48
#: what bounds a slot: the names nobody here chose, or every name in order
PROVEN, FITTING = "proven", "fitting"


# --- the rule -----------------------------------------------------------------

def feed(state: int, text: str) -> int:
    """The hash state behind `text`; bytes count as signed."""
    for byte in text.encode("latin-1"):
        char = byte if byte < 128 else byte - 256
        state = (state + (state ^ (state >> 1)) + char * 0x40001) & 0xFFFFFFFF
    return state


def symbol_hash(name: str) -> int:
    """link 5.10's hash of a decorated name."""
    return feed(0, name) % HASH_MODULUS


def bucket(value: int, buckets: int) -> int:
    """The bucket of a hash in a linear-hash table of `buckets` buckets."""
    split = 1 << (buckets.bit_length() - 1)
    index = value % (2 * split)
    return index if index < buckets else index - split


def table_size(symbols: int) -> int:
    """Buckets of a table holding `symbols` names: it grows by one bucket
    while symbols * 16 / buckets, rounded down, is above 48."""
    return max(FIRST_BUCKETS, symbols * 16 // (FULL + 1) + 1)


def symbols_for(buckets: int) -> tuple[int, int]:
    """The least and the most names a grown table of `buckets` buckets holds."""
    return (-(-(buckets - 1) * (FULL + 1) // 16), -(-buckets * (FULL + 1) // 16) - 1)


def table_order(names, buckets: int | None = None) -> list[str]:
    """Distinct `names`, given in the order the linker met them, in the order
    its table enumerates them."""
    met = {name: index for index, name in reversed(list(enumerate(names)))}
    buckets = buckets or table_size(len(met))
    return sorted(met, key=lambda name: (bucket(symbol_hash(name), buckets),
                                         -met[name]))


# --- decorated names ----------------------------------------------------------

# the function type behind a qualified name: access and storage, the const
# letter of a member, the calling convention
_TYPE = re.compile(r"@@(?=(?:[ABEFIJMNQRUV][A-D]|[CDKLSTYZ])[AEGI])")
_HEAD = re.compile(r"\?(?:(?P<name>[A-Za-z_]\w*)@|(?P<code>\?(?:_[0-9A-Z]|[0-9A-Z])))")
_IDENTIFIER = re.compile(r"[A-Za-z_]\w*")
_CODES = {"?0": "constructor", "?1": "destructor", "?_G": "deleting destructor",
          "?_E": "deleting destructor"}


class Parts(NamedTuple):
    head: str          # `Name` or the operator code (`?0`, `?_G`)
    scope: str         # the raw qualified scope: `CGrunt`, `Nested@CGrunt`, ``
    type: str          # access, convention, return and parameter types


def split(decorated: str) -> Parts | None:
    """The parts of a decorated C++ function name; None for any other."""
    head = _HEAD.match(decorated)
    if not head:
        return None
    # `?Name@Scope@@type`; a file-scope name has no scope, so its own `@` is
    # the first of the two in front of the type
    rest = decorated[head.end() - (1 if head["name"] else 0):]
    kind = _TYPE.search(rest)
    if not kind:
        return None
    return Parts(head["name"] or head["code"], rest[:kind.start()].lstrip("@"),
                 rest[kind.end():])


def join(parts: Parts) -> str:
    if parts.head.startswith("?"):
        return f"?{parts.head}{parts.scope}@@{parts.type}"
    return f"?{parts.head}@{parts.scope + '@@' if parts.scope else '@'}{parts.type}"


def owner(decorated: str) -> str:
    """The class of a member function (`Outer::Inner`, a template by its raw
    name), '' for a free function."""
    parts = split(decorated)
    if not parts or not parts.scope:
        return ""
    names = parts.scope.split("@")
    if all(_IDENTIFIER.fullmatch(name) for name in names):
        return "::".join(reversed(names))
    template = re.match(r"\?\$(\w+)@", parts.scope)
    return template[1] + "<>" if template else parts.scope


def kind(decorated: str) -> str:
    parts = split(decorated)
    if not parts:
        return "C function"
    if parts.head in _CODES:
        return _CODES[parts.head]
    if parts.head.startswith("?"):
        return "operator or helper"
    if not parts.scope or parts.type[0] in "YZ":
        return "free function"
    return "static member" if parts.type[0] in "CDKLST" else "member function"


def respell(decorated: str, alternative: str) -> str:
    """`decorated` with another method name, or another class and method; an
    alternative that is itself decorated is taken as it stands."""
    if alternative[:1] in ("?", "_", "@") and not _IDENTIFIER.fullmatch(alternative) \
            or decorated.startswith("_"):
        return alternative
    parts = split(decorated)
    if parts is None:
        return alternative
    *scopes, name = alternative.split("::")
    scope = "@".join(reversed(scopes)) if scopes else parts.scope
    if name.startswith("~") or (scopes and name == scopes[-1]) \
            or parts.head.startswith("?"):
        name = parts.head                  # a special member keeps its code
    return join(Parts(name, scope, parts.type))


def mentions(decorated: str, identifier: str) -> re.Pattern | None:
    """The pattern that finds `identifier` as a whole name inside `decorated`,
    or None when it is not there."""
    pattern = re.compile(
        r"(?:(?<=^\?)|(?<=[@?VUT$])|(?<=W4)|(?<=^\?\?[0-9A-Z])|(?<=^\?\?_[0-9A-Z]))"
        + re.escape(identifier) + r"(?=@)")
    return pattern if pattern.search(decorated) else None


def rename(decorated: str, old: str, new: str) -> str:
    """`decorated` as if the identifier `old` (a class, enum or function) were
    spelled `new` everywhere."""
    pattern = mentions(decorated, old)
    return pattern.sub(new, decorated) if pattern else decorated


# --- signatures ---------------------------------------------------------------

class Signature(NamedTuple):
    access: str                # access, constness and calling convention
    result: str
    parameters: tuple          # without argument back-references
    ending: str                # `@Z`, or `ZZ` behind an ellipsis


_PLAIN = "CDEFGHIJKMNOX"
#: what a result and a parameter are tried as: the arithmetic types in the
#: order a 1997 Windows programmer used them, then untyped and text pointers
RESULTS = ("X", "H", "_N", "I", "J", "K", "D", "E", "F", "G", "M", "N",
           "PAX", "PAD", "PBD")
PARAMETERS = ("H", "I", "J", "K", "_N", "D", "E", "F", "G", "M", "N",
              "PAX", "PBX", "PAD", "PBD", "PAH", "PAUHWND__@@", "PAUtagRECT@@",
              "PAUtagPOINT@@", "UtagPOINT@@")


def _skip_name(text: str, at: int) -> int:
    """The end of a qualified name; ValueError for a template's."""
    while text[at] != "@":
        if text[at] == "?":
            raise ValueError(text)
        at = at + 1 if text[at].isdigit() else text.index("@", at) + 1
    return at + 1


def _skip_type(text: str, at: int) -> int:
    code = text[at]
    if code.isdigit() or code in _PLAIN:
        return at + 1
    if code == "_":
        return at + 2
    if code in "VUT":
        return _skip_name(text, at + 1)
    if code == "W":
        return _skip_name(text, at + 2)
    if code in "PQAR" and text[at + 1] in "ABCD" or text[at:at + 2] in (
            "?A", "?B", "?C", "?D"):
        return _skip_type(text, at + 2)
    raise ValueError(text)         # function and member pointers, arrays


def signature(type_: str) -> Signature | None:
    """The types of a decorated function type; None where this small reader
    does not follow them (templates, function pointers)."""
    match = re.match(r"(?:[ABEFIJMNQRUV][A-D]|[CDKLSTYZ])[AEGI]", type_)
    if not match:
        return None
    try:
        at = _skip_type(type_, match.end())
        result, parameters, seen = type_[match.end():at], [], []
        if type_[at:] == "XZ":
            return Signature(match[0], result, (), "XZ")
        while type_[at] not in "@Z":
            end = _skip_type(type_, at)
            token = type_[at:end]
            if token.isdigit():
                token = seen[int(token)]
            elif len(token) > 1:
                seen.append(token)
            parameters.append(token)
            at = end
        ending = type_[at:]
    except (IndexError, ValueError):
        return None
    return Signature(match[0], result, tuple(parameters), ending) \
        if ending in ("@Z", "ZZ") else None


def spell(found: Signature) -> str:
    """A signature decorated: a longer type met before is its number."""
    if not found.parameters:
        return found.access + found.result + ("XZ" if found.ending != "ZZ" else "ZZ")
    out, seen = [], []
    for token in found.parameters:
        if token in seen:
            out.append(str(seen.index(token)))
            continue
        if len(token) > 1 and len(seen) < 10:
            seen.append(token)
        out.append(token)
    return found.access + found.result + "".join(out) + \
        ("@Z" if found.ending == "XZ" else found.ending)


def variations(found: Signature, changes: int):
    """Every signature that differs from `found` in at most `changes` of its
    result and parameters, each with the constness and access it could have."""
    places = [found.result, *found.parameters]
    # a type replaced takes its class names out of the numbering later types
    # use, so a signature with numbered names keeps its class types
    numbered = re.search(r"(?:[VUT@]|W4)[0-9]", "".join(places))
    open_ = [index for index, token in enumerate(places)
             if not (numbered and "@" in token)]
    head = found.access
    if len(head) == 3:
        flags = {head} | {a + c + head[2] for a in "QUMIAE" for c in "AB"
                          if (a in "UME") == (head[0] in "UVMNEF")}
    else:
        flags = {head}
    seen = set()
    for count in range(changes + 1):
        for chosen in itertools.combinations(open_, count):
            for types in itertools.product(
                    *(RESULTS if at == 0 else PARAMETERS for at in chosen)):
                trial = list(places)
                for at, token in zip(chosen, types):
                    trial[at] = token
                if tuple(trial) in seen:
                    continue
                seen.add(tuple(trial))
                for access in sorted(flags, key=lambda a: a != head):
                    yield Signature(access, trial[0], tuple(trial[1:]), found.ending)


# --- retail's table -----------------------------------------------------------

@dataclass
class Thunk:
    index: int
    stub: int                  # rva of the jump
    target: int                # rva of the function
    name: str = ""             # our decorated name for it
    unit: str = ""
    proof: str = ""            # why the name itself is certain: rtti | library
    reason: str = ""           # why it is not judged ('' = judged)
    hash: int = field(default=0, compare=False)


class Verdict(NamedTuple):
    fits: bool
    bucket: int
    low: int                   # the interval, for the table size it fits with
    high: int
    buckets: int
    tie: bool                  # shares its bucket with a bounding name


def longest(values) -> list[int]:
    """Length of the longest non-decreasing run ending at each value."""
    ends, out = [], []
    for value in values:
        at = bisect_right(ends, value)
        if at == len(ends):
            ends.append(value)
        else:
            ends[at] = value
        out.append(at + 1)
    return out


def certain(samples: list[tuple[int, int]]) -> tuple[int, list[tuple[int, int]]]:
    """(length, members) of what every longest ordered run of (slot, bucket)
    samples has in common: a sample with no rival at its rank."""
    if not samples:
        return 0, []
    up = longest(value for _slot, value in samples)
    down = longest(-value for _slot, value in reversed(samples))[::-1]
    best = max(up)
    kept = [(rank, sample) for rank, tail, sample in zip(up, down, samples)
            if rank + tail - 1 == best]
    crowd = Counter(rank for rank, _sample in kept)
    return best, [sample for rank, sample in kept if crowd[rank] == 1]


class Table:
    """Retail's jump table with our names, bounded by the proven ones.

    With the bounds `fitting`, the names of ours that stand in ascending order
    with all the proven ones bound a slot as well. The function a slot is asked
    about never bounds it, and neither does a name that some equally long run
    does without."""

    def __init__(self, thunks: list[Thunk], sizes=None, bounds: str = PROVEN):
        self.thunks = thunks
        self.bounds = PROVEN
        for thunk in thunks:
            thunk.hash = symbol_hash(thunk.name) if thunk.name else 0
        self.proven = [t for t in thunks if t.proof and not t.reason]
        self.sizes, self.in_order = self._sizes(sizes or range(FIRST_BUCKETS, 0x2001))
        self._chains, self._accepts, self._sides = {}, {}, {}
        for size in self.sizes:
            _best, chain = certain([(t.index, bucket(t.hash, size))
                                    for t in self.proven])
            self._chains[size] = ([slot for slot, _b in chain],
                                  [value for _slot, value in chain])
        if bounds == FITTING and self.sizes:
            # the names near the end of the table tell its sizes apart
            runs = {size: self._run(size) for size in self.sizes}
            best = max(length for length, _names in runs.values())
            self.sizes = [size for size in self.sizes if runs[size][0] == best]
            self.bounds = FITTING

    def _sizes(self, tried) -> tuple[list[int], int]:
        """The table sizes under which most proven names are in order."""
        if not self.proven:
            return [], 0
        scores = defaultdict(list)
        hashes = [t.hash for t in self.proven]
        # a wrong size leaves a sample in no order at all: 40 names find the
        # few sizes worth the whole list
        sample = hashes[::max(1, len(hashes) // 40)]
        near = [size for size in tried
                if max(longest(bucket(h, size) for h in sample)) * 4
                > len(sample) * 3]
        for size in near or tried:
            scores[max(longest(bucket(h, size) for h in hashes))].append(size)
        best = max(scores)
        return scores[best], best

    @property
    def size(self) -> int:
        """One table size for figures that need a single one."""
        return self.sizes[len(self.sizes) // 2]

    def _ends(self, index: int, size: int) -> tuple[int, int]:
        """The slots of the proven names around slot `index`, -1 and the number
        of slots where there is none."""
        slots, _values = self._chains[size]
        at = bisect_left(slots, index)
        after = at + 1 if at < len(slots) and slots[at] == index else at
        return (slots[at - 1] if at else -1,
                slots[after] if after < len(slots) else len(self.thunks))

    def _samples(self, first: int, last: int, size: int, without=frozenset()
                 ) -> list[tuple[int, int]]:
        """(slot, bucket) of our names between two slots that fit between their
        proven neighbours."""
        out = []
        for thunk in self.thunks[first + 1:last]:
            if thunk.reason or thunk.proof or thunk.index in without:
                continue
            low, high = self.window(thunk.index, size, PROVEN)
            value = bucket(thunk.hash, size)
            if low <= value <= high:
                out.append((thunk.index, value))
        return out

    def _run(self, size: int) -> tuple[int, list[int]]:
        """(length, slots) of our names in the longest ascending run that holds
        every proven name. Each of our names fits between its proven neighbours,
        so the run is the longest one of each stretch between two of them."""
        slots, _values = self._chains[size]
        length, names = 0, []
        for first, last in zip([-1, *slots], [*slots, len(self.thunks)]):
            best, kept = certain(self._samples(first, last, size))
            length += best
            names += [slot for slot, _value in kept]
        return length, names

    def run(self) -> tuple[int, list[int]]:
        """(names of ours in the longest ascending run, the slots of those no
        other run of that length leaves out)."""
        return self._run(self.size)

    def sides(self, index: int, size: int | None = None, bounds: str | None = None,
              without=frozenset()) -> tuple[Thunk | None, Thunk | None]:
        """The names that bound slot `index`, None at either end of the table.
        Those of the slots `without` are left out."""
        size, bounds = size or self.size, bounds or self.bounds
        key = index, size, bounds, without
        if key not in self._sides:
            first, last = self._ends(index, size)
            if bounds == FITTING:
                _best, kept = certain(self._samples(first, last, size,
                                                    {index, *without}))
                for slot, _value in kept:
                    first = max(first, slot) if slot < index else first
                    last = min(last, slot) if slot > index else last
            self._sides[key] = (self.thunks[first] if first >= 0 else None,
                                self.thunks[last] if last < len(self.thunks) else None)
        return self._sides[key]

    def window(self, index: int, size: int | None = None, bounds: str | None = None,
               without=frozenset()) -> tuple[int, int]:
        """The buckets the neighbours leave slot `index`."""
        size = size or self.size
        before, after = self.sides(index, size, bounds, without)
        return (bucket(before.hash, size) if before else 0,
                bucket(after.hash, size) if after else size - 1)

    def accepts(self, index: int, without=frozenset()) -> tuple[int, frozenset]:
        """(modulus, residues): a name fits slot `index` when its hash is one
        of the residues modulo the modulus."""
        key = index, without
        if key not in self._accepts:
            modulus = 2 << (max(self.sizes).bit_length() - 1)
            good = set()
            for size in self.sizes:
                low, high = self.window(index, size, without=without)
                split = 1 << (size.bit_length() - 1)
                for step in range(0, modulus, 2 * split):
                    good.update(range(step + low, step + high + 1))
                    # residues at or past the size wrap to the lower half
                    good.update(range(step + max(size, low + split),
                                      step + min(2 * split - 1, high + split) + 1))
            self._accepts[key] = modulus, frozenset(good)
        return self._accepts[key]

    def judge(self, index: int, name: str | None = None, bounds: str | None = None,
              without=frozenset()) -> Verdict:
        """Does `name` (default: ours) belong in slot `index`?"""
        value = self.thunks[index].hash if name is None else symbol_hash(name)
        verdict = None
        for size in sorted(self.sizes, key=lambda n: (n != self.size, n)):
            low, high = self.window(index, size, bounds, without)
            at = bucket(value, size)
            found = Verdict(low <= at <= high, at, low, high, size,
                            at in (low, high))
            if found.fits:
                return found
            verdict = verdict or found
        return verdict

    def chance(self, index: int, bounds: str | None = None, without=frozenset()
               ) -> float:
        """The probability that an unrelated name fits slot `index`."""
        low, high = self.window(index, None, bounds, without)
        return (high - low + 1) / self.size

    @property
    def judged(self) -> list[Thunk]:
        """The functions whose name is ours to get right."""
        return [t for t in self.thunks if not t.reason and not t.proof]

    def fits(self, thunk: Thunk, bounds: str | None = None) -> bool:
        return self.judge(thunk.index, None, bounds).fits

    def family(self, thunk: Thunk) -> list[Thunk]:
        """Every function with `thunk`'s method name and signature, one per
        class: the overrides of one virtual, or a repeated member."""
        parts = split(thunk.name)
        if not parts or not parts.scope or parts.head in _CODES:
            return [thunk]
        out = []
        for other in self.thunks:
            theirs = split(other.name) if not other.reason else None
            if theirs and theirs.scope and theirs.head == parts.head \
                    and theirs.type == parts.type:
                out.append(other)
        return out

    def find(self, wanted: str) -> list[Thunk]:
        """The jumps of a retail rva, a decorated name or `Class::Method`."""
        if re.fullmatch(r"(?:0x)?[0-9a-fA-F]{5,8}", wanted) and \
                (wanted.lower().startswith("0x") or not _IDENTIFIER.fullmatch(wanted)):
            rva = int(wanted, 16)
            return [t for t in self.thunks if t.target == rva]
        exact = [t for t in self.thunks if t.name == wanted]
        if exact or wanted.startswith("?"):
            return exact
        *scopes, name = wanted.split("::")
        scope = "@".join(reversed(scopes))
        out = []
        for thunk in self.thunks:
            parts = split(thunk.name)
            if parts and parts.scope == scope and (
                    parts.head == name
                    or parts.head == "?0" and scopes and name == scopes[-1]
                    or parts.head == "?1" and name.startswith("~")):
                out.append(thunk)
        return out


def name_pair(first: Thunk, second: Thunk, buckets: int) -> None:
    """Two jumps to one deleting destructor are cl's `??_G` and the weak
    `??_E` that stands for it: the lower bucket has the earlier slot."""
    scalar = first.name
    vector = "??_E" + scalar[4:]
    if bucket(symbol_hash(vector), buckets) < bucket(symbol_hash(scalar), buckets):
        scalar, vector = vector, scalar
    first.name, second.name = scalar, vector


_RTTI_CLASS = re.compile(rb"\.\?A[VU]([^\x00 ]{1,200}?@@)\x00")


def rtti_scopes(image: bytes) -> set[str]:
    """The decorated scope of every class an RTTI descriptor names."""
    return {match[1].decode("latin-1").removesuffix("@@")
            for match in _RTTI_CLASS.finditer(image)}


def proof(name: str, rtti: set[str], library: set[str]) -> str:
    """Why a decorated name is certain without any choice of ours."""
    parts = split(name)
    if parts and parts.head in ("?1", "?_G", "?_E") and parts.scope in rtti \
            and parts.type[:3] in ("UAE", "MAE"):
        return "rtti"
    return "library" if name in library else ""


def build(jumps: list[tuple[int, int]], functions: dict[int, tuple[str, str]],
          rtti: set[str], library: set[str], bounds: str = PROVEN) -> Table:
    """The table of `jumps` ((stub, target) in address order); `functions`
    maps a retail rva to (our decorated name, unit)."""
    thunks = []
    by_target = defaultdict(list)
    for index, (stub, target) in enumerate(jumps):
        name, unit = functions.get(target, ("", ""))
        thunk = Thunk(index, stub, target, name, unit)
        if not name:
            thunk.reason = "no name is claimed for its target"
        thunks.append(thunk)
        by_target[target].append(thunk)
    pairs = []
    for same in by_target.values():
        if len(same) == 2 and same[0].name.startswith("??_G"):
            pairs.append(same)
        elif len(same) > 1:
            for thunk in same:
                thunk.reason = thunk.reason or "several jumps lead to its body"
    # the slot of each half depends on the table size only where a bucket
    # wraps, so any size near retail's settles it
    single = [t for t in thunks if not t.reason and len(by_target[t.target]) == 1]
    for thunk in single:
        thunk.proof = proof(thunk.name, rtti, library)
    if not any(t.proof for t in single):
        for first, second in pairs:
            first.reason = second.reason = "no proven name bounds the table"
        return Table(thunks)
    size = Table([Thunk(k, 0, 0, t.name, proof=t.proof)
                  for k, t in enumerate(x for x in single if x.proof)]).size
    for first, second in pairs:
        name_pair(first, second, size)
        for thunk in (first, second):
            thunk.proof = proof(thunk.name, rtti, library)
    return Table(thunks, bounds=bounds)


# --- the tree -----------------------------------------------------------------

def jumps(pe) -> list[tuple[int, int]]:
    from gruntz.verify import link_layout
    return sorted(link_layout.thunk_table(pe).items())


class Survey(NamedTuple):
    table: Table
    unjudged: list          # (rva, name, unit, reason) with no jump in retail


def survey(bounds: str = PROVEN) -> Survey:
    """Retail's table under the present tree's names."""
    from gruntz.core.paths import retail_exe
    from gruntz.core.pe import image
    from gruntz.graph import archives
    from gruntz.model import resolve
    from gruntz.verify.undefined_closure import lib_symbols

    functions, claimed = {}, []
    for binding in resolve().functions:
        if binding.name:
            functions[binding.rva] = (binding.name, binding.unit)
            if binding.channel.startswith("src"):
                claimed.append(binding)
    table = build(jumps(image()), functions,
                  rtti_scopes(retail_exe().read_bytes()), lib_symbols(), bounds)
    game = {row.unit for row in archives.read_order() if row.kind == "cmdline"}
    placed = {t.target for t in table.thunks}
    external = _external_functions(game)
    unjudged = []
    for binding in claimed:
        if binding.rva in placed:
            continue
        if binding.unit not in game:
            reason = "library object: only command-line objects have jumps"
        elif binding.name in external.get(binding.unit, ()):
            reason = "external in our object, but retail has no jump to it"
        else:
            reason = "internal linkage, or not emitted by its own object"
        unjudged.append((binding.rva, binding.name, binding.unit, reason))
    return Survey(table, unjudged)


def _external_functions(units, objs_dir: Path | None = None) -> dict[str, set[str]]:
    """unit -> what of its object gets a jump: external code and the weak
    externals (`??_E`) that stand for it."""
    from gruntz.core.coff import IMAGE_SCN_CNT_CODE, Coff
    from gruntz.core.paths import BUILD
    out = {}
    for unit in units:
        path = (objs_dir or BUILD / "objdiff/base") / f"{unit}.obj"
        if not path.is_file():
            continue
        coff = Coff(path)
        out[unit] = {
            name for name, _value, section, storage in coff.symbols
            if storage == 105 or storage == 2 and section > 0
            and coff.section_chars[section - 1] & IMAGE_SCN_CNT_CODE}
    return out


def verdict_text(table: Table, thunk: Thunk) -> str:
    if thunk.reason:
        return "not judged: " + thunk.reason
    return "fits" if table.fits(thunk) else "out"


def verdicts() -> dict[str, tuple[str, str]]:
    """decorated name -> (`fits` | `out` | `not judged: <reason>`, unit)."""
    found = survey()
    out = {}
    for rva, name, unit, reason in found.unjudged:
        out.setdefault(name, ("not judged: " + reason.split(":", 1)[0], unit))
    for thunk in found.table.thunks:
        if thunk.name:
            out[thunk.name] = (verdict_text(found.table, thunk), thunk.unit)
    return out


class Proof(NamedTuple):
    """How the rule does on the image our own linker wrote."""
    same: int                 # slots that hold the predicted function
    slots: int
    names: int                # external symbols of the replayed link
    buckets: int
    reason: str = ""          # why nothing was compared
    first: str = ""           # the first wrong slot

    @property
    def holds(self) -> bool:
        return not self.reason and self.slots > 0 and self.same == self.slots

    def line(self) -> str:
        if self.reason:
            return f"rule on our own link: not compared ({self.reason})"
        return (f"rule on our own link: {self.same:,} of {self.slots:,} jumps "
                f"stand where it puts them ({self.names:,} external symbols, "
                f"{self.buckets:,} buckets)" + (f"; first wrong: {self.first}"
                                                if self.first else ""))


def compare_own(externals, defined: set[str], destinations: list[int],
                addresses: dict[str, int]) -> Proof:
    """The predicted table of a link against the table in its image.

    `externals` are the symbols in the order the linker met them, `defined`
    the functions of the command-line objects, `destinations` what the image's
    jumps lead to and `addresses` the map's rva of each public.
    """
    names = list(dict.fromkeys(externals))
    buckets = table_size(len(names))
    predicted = [name for name in table_order(names, buckets) if name in defined]
    same, first = 0, ""
    for index, destination in enumerate(destinations):
        name = predicted[index] if index < len(predicted) else "(nothing)"
        if addresses.get(name) == destination:
            same += 1
        elif not first:
            first = f"slot {index}, predicted {name}, goes to {destination:#x}"
    slots = max(len(destinations), len(predicted))
    if slots and same == len(destinations) and same < slots:
        first = f"{slots - same} predicted jump(s) are not in the image"
    return Proof(same, slots, len(names), buckets, first=first)


class OwnLink(NamedTuple):
    """Our own link, replayed: the table link.exe makes of our objects."""
    line: object              # archives.LinkLine
    state: object             # archives.Search, run
    defined: set              # the functions that get a jump


def own_link(objs_dir: Path | None = None, archives_dir: Path | None = None
             ) -> OwnLink:
    """Replay the link of the objects in `objs_dir` (default: the build's);
    `archives_dir` holds the archives LIB.EXE made of them, where they exist."""
    from gruntz import graph
    from gruntz.core.paths import REPO
    from gruntz.graph import archives, link
    from gruntz.verify import link_tier
    objs_dir = objs_dir or REPO / graph.BASE_DIR
    built = archives_dir or link_tier.CAND.with_suffix(".archives")
    line = archives.link_line(link.collect_objs(objs_dir))
    state = archives.predict(line, built={
        library.name: built / library.name for library, _members in line.libraries
        if library.kind == "archive" and (built / library.name).is_file()})
    return OwnLink(line, state, set().union(*_external_functions(
        (p.stem for p in line.cmdline), objs_dir).values()))


def prove(exe: Path | None = None, objs_dir: Path | None = None,
          own: OwnLink | None = None) -> Proof:
    """Replay our own link (or take the replayed `own`) and compare its jump
    table."""
    from gruntz import graph
    from gruntz.core.paths import REPO
    from gruntz.core.pe import Pe
    from gruntz.graph import link
    from gruntz.verify import link_tier
    exe, objs_dir = exe or link_tier.CAND, objs_dir or REPO / graph.BASE_DIR
    mapfile = exe.with_suffix(".map")

    def refuse(reason):
        return Proof(0, 0, 0, 0, reason)
    if not exe.is_file() or not mapfile.is_file():
        return refuse("no candidate image: run `gruntz link`")
    if any(p.stat().st_mtime > exe.stat().st_mtime
           for p in link.collect_objs(objs_dir)):
        return refuse("the candidate is older than the objects: run `gruntz link`")
    own = own or own_link(objs_dir, exe.with_suffix(".archives"))
    return compare_own(own.state.externals, own.defined,
                       [target for _stub, target in jumps(Pe(exe))],
                       link_tier.parse_map(mapfile))


# --- reporting ----------------------------------------------------------------

def _rate(table: Table, thunks) -> tuple[int, int, float]:
    """(judged, fitting, expected by chance) of some thunks."""
    thunks = [t for t in thunks if not t.reason and not t.proof]
    return (len(thunks), sum(1 for t in thunks if table.fits(t)),
            sum(table.chance(t.index) for t in thunks))


def displaced(table: Table, parts=(3, 4, 5, 7)) -> float:
    """How many of our names fit the slot of ANOTHER function, a third to a
    seventh of the table away: the chance rate measured on the names."""
    judged = table.judged
    if len(judged) < 2:
        return 0.0
    hits = sum(1 for part in parts for at, thunk in enumerate(judged)
               if table.judge(judged[(at + len(judged) // part) % len(judged)].index,
                              thunk.name).fits)
    return hits / len(parts)


def external_range(table: Table) -> tuple[int, int]:
    """How many external symbols retail's link can have had."""
    return symbols_for(min(table.sizes))[0], symbols_for(max(table.sizes))[1]


def _groups(table: Table, key) -> list[tuple[str, int, int, float]]:
    """(group, judged, fitting, chance), the most out of place first."""
    groups = defaultdict(list)
    for thunk in table.judged:
        name = key(thunk)
        if name:
            groups[name].append(thunk)
    rows = [(name, *_rate(table, members)) for name, members in groups.items()]
    return sorted(rows, key=lambda row: (-(row[1] - row[2]), row[2], row[0]))


def _group_lines(rows, title: str, top: int | None) -> list[str]:
    lines = [f"{title:48} {'judged':>6} {'fit':>5} {'out':>5} {'chance':>7}"]
    for name, judged, fits, chance in rows[:top]:
        lines.append(f"  {name[:46]:46} {judged:6} {fits:5} {judged - fits:5} "
                     f"{chance:7.1f}")
    if top is not None and len(rows) > top:
        lines.append(f"  ... {len(rows) - top} more")
    return lines


def summary(found: Survey, proof_: Proof | None, top: int = 10) -> list[str]:
    table = found.table
    lines = [] if proof_ is None else [proof_.line()]
    if not table.sizes:
        return [*lines, "no proven name: retail's table cannot be bounded"]
    proven = Counter(t.proof for t in table.proven)
    lines.append(
        f"retail: {len(table.thunks):,} jumps, {min(table.sizes):,} to "
        f"{max(table.sizes):,} buckets; {table.in_order:,} of "
        f"{len(table.proven):,} proven names in order ("
        + ", ".join(f"{count} {name}" for name, count in proven.most_common()) + ")")
    if table.bounds == FITTING:
        lines += thunk_bounds.run_lines(table)
    low, high = external_range(table)
    lines.append(f"  that many buckets hold {low:,} to {high:,} external symbols"
                 + ("" if proof_ is None or proof_.reason else
                    f"; ours are {proof_.names - high:+,} to {proof_.names - low:+,}"))
    judged, fits, chance = _rate(table, table.thunks)
    widths = sorted(table.window(t.index)[1] - table.window(t.index)[0] + 1
                    for t in table.judged)
    lines.append(f"judged: {judged:,} functions; {fits:,} fit, {judged - fits:,} "
                 f"are out of place")
    if judged:
        lines.append(
            f"  chance: a wrong name fits {chance / judged:.2%} of the time "
            f"({chance:.1f} of these); our names put on other functions' slots "
            f"fit {displaced(table):.1f} times; the median interval is "
            f"{widths[len(widths) // 2]} buckets, the widest {widths[-1]}")
    for name, count, good, luck in sorted(
            ((label, *_rate(table, [t for t in table.judged
                                    if kind(t.name) == label]))
             for label in {kind(t.name) for t in table.judged}),
            key=lambda row: -row[1]):
        lines.append(f"  {name:22} {good:5} of {count:5} fit   (chance {luck:.1f})")
    if table.bounds == FITTING:
        lines += thunk_bounds.summary_lines(table, top)
    reasons = Counter(t.reason for t in table.thunks if t.reason)
    reasons.update(reason for _rva, _name, _unit, reason in found.unjudged)
    lines.append(f"not judged: {sum(reasons.values()):,} functions")
    lines += [f"  {count:6,}  {reason}" for reason, count in reasons.most_common()]
    lines += ["", *_group_lines(_groups(table, lambda t: t.unit),
                                "units, most names out of place first", top)]
    lines += ["", *_group_lines(_groups(table, lambda t: owner(t.name)),
                                "classes, most names out of place first", top)]
    # one wrong name repeated in many classes is the best lead there is
    shared = [row for row in _groups(table, _member) if row[1] >= 3]
    lines += ["", *_group_lines(shared, "one name and signature in several classes",
                                top)]
    return lines


def _member(thunk: Thunk) -> str:
    """`Name type` of an ordinary member function, '' for anything else."""
    parts = split(thunk.name)
    return f"{parts.head} {parts.type}" if parts and parts.scope \
        and not parts.head.startswith("?") else ""


def _row(table: Table, thunk: Thunk) -> str:
    if thunk.reason:
        return f"  -    {thunk.target:#010x}  {thunk.name}   ({thunk.reason})"
    if table.bounds == FITTING:
        return thunk_bounds.row(table, thunk)
    v = table.judge(thunk.index)
    mark = thunk.proof if thunk.proof and v.fits else "fits" if v.fits else "OUT"
    return (f"  {mark:7} {thunk.target:#010x}  {v.bucket:5} in {v.low:5}..{v.high:<5} "
            f"{table.chance(thunk.index):6.2%}  {thunk.name}"
            + ("   [shares a proven name's bucket: the order of first mention "
               "decides]" if v.fits and v.tie else ""))


def listing(found: Survey, title: str, belongs) -> list[str]:
    """Every function `belongs` selects, jumps first."""
    table = found.table
    mine = sorted((t for t in table.thunks if belongs(t.name, t.unit)),
                  key=lambda t: (t.target, t.index))
    judged, fits, chance = _rate(table, mine)
    rest = [row for row in found.unjudged if belongs(row[1], row[2])]
    lines = [f"{title}: {judged} judged, {fits} fit, {judged - fits} out of place "
             f"(chance {chance:.1f}); {sum(1 for t in mine if t.proof)} proven, "
             f"{len(rest)} not judged"]
    lines.append(thunk_bounds.ROW_HEAD if table.bounds == FITTING else
                 f"  {'':7} {'rva':10}  bucket in interval  chance   name")
    lines += [_row(table, thunk) for thunk in mine]
    lines += [f"  -       {rva:#010x}  {name}   ({reason})"
              for rva, name, _unit, reason in sorted(rest)]
    return lines


def window_lines(table: Table, thunk: Thunk) -> list[str]:
    """The interval of one slot and what stands around it."""
    low, high = table.window(thunk.index)
    before, after = table.sides(thunk.index)
    lines = [f"{thunk.name or '(unnamed)'}  {thunk.target:#x}, slot {thunk.index}",
             f"  buckets {low}..{high} of {table.size}: {high - low + 1} wide, a "
             f"wrong name fits {table.chance(thunk.index):.2%} of the time"
             + (f" (table sizes {min(table.sizes)}..{max(table.sizes)} are possible)"
                if len(table.sizes) > 1 else "")]
    if table.bounds == FITTING:
        lines += thunk_bounds.window_lines(table, thunk)
        before, after = table.sides(thunk.index, None, PROVEN)
    first = before.index if before else 0
    last = after.index if after else len(table.thunks) - 1
    lines.append("  retail's slots from one proven neighbour to the next:")
    for other in table.thunks[first:last + 1]:
        if other.reason:
            lines.append(f"  {'>' if other is thunk else ' '} {other.index:5} "
                         f"{'-':>6}  {other.name} ({other.reason})")
            continue
        v = table.judge(other.index)
        mark = other.proof or thunk_bounds.word(table, other).lower()
        lines.append(f"  {'>' if other is thunk else ' '} {other.index:5} "
                     f"{v.bucket:6}  {mark:8} {other.name}")
    return lines


def try_names(table: Table, thunk: Thunk, names: list[tuple[str, str]]) -> list[str]:
    """Judge each (label, decorated name) in `thunk`'s slot, and the change it
    makes on every function that shares the method name and signature."""
    low, high = table.window(thunk.index)
    lines = [f"{thunk.name}  {thunk.target:#x}, slot {thunk.index}: buckets "
             f"{low}..{high} of {table.size}, chance {thunk_bounds.chances(table, thunk)}"]
    family = table.family(thunk)
    # names that change together bound none of each other's slots
    mates = frozenset(t.index for t in family)
    for label, name in [("current", thunk.name), *names]:
        v = table.judge(thunk.index, name)
        mark = "fits" if v.fits else "no" if table.bounds == PROVEN or \
            not table.judge(thunk.index, name, PROVEN).fits else "wide"
        lines.append(f"  {mark:5} {v.bucket:5}  {name}"
                     + (f"   ({label})" if label else ""))
        ours, theirs = split(thunk.name), split(name)
        if len(family) < 2 or not theirs or not ours or \
                theirs.scope != ours.scope and theirs.head == ours.head:
            continue
        others = [(t, name if t is thunk else
                   join(Parts(theirs.head, split(t.name).scope, theirs.type)))
                  for t in family]
        good = [t for t, spelled in others
                if table.judge(t.index, spelled, without=mates).fits]
        lines.append(
            f"               the same name and signature in {len(family)} classes: "
            f"{len(good)} fit (chance "
            f"{sum(table.chance(t.index, without=mates) for t in family):.2g})")
    return lines


def solve(table: Table, thunk: Thunk, changes: int, names=()) -> tuple[int, int, list]:
    """(functions tested, names tried, [(fitting, decorated name)]) over the
    variations of `thunk`'s signature and the method `names` (default: its
    own), on every function that shares its name and signature."""
    ours = split(thunk.name)
    found = signature(ours.type) if ours else None
    if found is None:
        return 0, 0, []
    family = table.family(thunk)
    mates = frozenset(t.index for t in family)
    tests = [(split(member.name).scope, *table.accepts(member.index, mates))
             for member in sorted(family,
                                  key=lambda t: table.chance(t.index))]
    types = [(text[:-3], text[-3:]) for text in map(spell, variations(found, changes))]
    # a name must do for most of the overrides
    needed = max(1, len(tests) * 2 // 3)
    tried, hits = 0, []
    for head in names or [ours.head]:
        states, stems = [], []
        for scope, _modulus, _good in tests:
            states.append(feed(0, join(Parts(head, scope, ""))))
            stems.append({})
        for stem, tail in types:
            tried += 1
            left, fits = len(tests) - needed, 0
            for state, cache, (_scope, modulus, good) in zip(states, stems, tests):
                if stem not in cache:
                    cache[stem] = feed(state, stem)
                if feed(cache[stem], tail) % HASH_MODULUS % modulus in good:
                    fits += 1
                elif left:
                    left -= 1
                else:
                    break
            else:
                hits.append((fits, join(Parts(head, ours.scope, stem + tail))))
    hits.sort(key=lambda hit: -hit[0])
    return len(tests), tried, hits


#: Hits of a search that are printed; a file gets all of them when there are more.
SHOWN = 40


def write_hits(name: str, rows: list) -> str:
    """Every hit of a search, (fitting slots, tested slots, rva, decorated
    name) a row, in a file of build/gen/thunk-order; its path."""
    from gruntz.core.paths import BUILD, REPO
    from gruntz.core.tsv import write
    path = BUILD / "gen/thunk-order" / (
        re.sub(r"[^\w.-]+", "_", name).strip("_")[:80] + ".tsv")
    write(path, [f"# gruntz verify thunk-order: every hit of the search for {name}."],
          ["fits", "of", "rva", "name"], rows)
    return str(path.relative_to(REPO)) if path.is_relative_to(REPO) else str(path)


def solve_lines(table: Table, thunk: Thunk, changes: int, names=(),
                top: int = SHOWN) -> list[str]:
    tested, tried, hits = solve(table, thunk, changes, names)
    lines = [f"{thunk.name}  {thunk.target:#x}: {tested} function(s) share the "
             f"method name and signature; {tried:,} other names tried"]
    if not tested:
        return [lines[0], "  its signature holds types this reader does not vary"]
    family = table.family(thunk)
    mates = frozenset(t.index for t in family)
    chance = sum(table.chance(t.index, without=mates) for t in family) / len(family)
    if len(hits) > top:
        lines.append(f"  {len(hits):,} hits, all of them in " + write_hits(
            "signatures " + thunk.name,
            [[fits, tested, f"{thunk.target:#010x}", name] for fits, name in hits]))
    for fits in sorted({count for count, _name in hits}, reverse=True):
        names_ = [name for count, name in hits if count == fits]
        if top <= 0:
            lines.append(f"  {fits} of {tested} fit: {len(names_)} more")
            continue
        expected = tried * math.comb(tested, fits) * chance ** fits
        lines.append(f"  {fits} of {tested} fit: {len(names_)} (unrelated names: "
                     f"{expected:.2g})")
        lines += ["     " + name for name in names_[:top]]
        if len(names_) > top:
            lines.append(f"     ... {len(names_) - top} more")
        top -= len(names_)
    if not hits:
        lines.append("  none fits: the method's name is wrong too, or its "
                     "signature holds a type outside the tried ones")
    return lines


def rename_lines(table: Table, old: str, new: str) -> list[str]:
    """Every function whose decorated name mentions `old`, before and after."""
    touched = [t for t in table.thunks if not t.reason and mentions(t.name, old)]
    if not touched:
        return [f"{old}: no retail jump belongs to a name that mentions it"]
    mates = frozenset(t.index for t in touched)
    before = {t.index for t in touched if table.judge(t.index, without=mates).fits}
    after = {t.index for t in touched if table.judge(
        t.index, rename(t.name, old, new), without=mates).fits}
    chance = sum(table.chance(t.index, without=mates) for t in touched)
    lines = [f"{old} -> {new}: {len(touched)} function(s) mention it; {len(before)} "
             f"fit as {old}, {len(after)} as {new} (chance {chance:.1f})"]
    for thunk in touched:
        was, now = thunk.index in before, thunk.index in after
        if was or now or len(touched) <= 12:
            lines.append(f"  {'fits' if was else 'no':4} -> {'fits' if now else 'no':4} "
                         f"{thunk.target:#010x}  {rename(thunk.name, old, new)}")
    return lines


_ACCESS = {"QUS": "public", "IMK": "protected", "AEC": "private"}


def access_fits(table: Table) -> list[tuple[str, int, float, list]]:
    """[(class, functions tried, hits expected by chance, [(thunk, access,
    name)])] of the member functions that are out of place as declared and fit
    under another access, for the classes with more hits than chance gives."""
    tried, chance, hits = Counter(), Counter(), defaultdict(list)
    for thunk in table.judged:
        parts = split(thunk.name)
        if not parts or not parts.scope or table.fits(thunk):
            continue
        letters = next((s for s in ("QIA", "UME", "SKC") if parts.type[0] in s), "")
        name = owner(thunk.name)
        for letter in letters.replace(parts.type[0], ""):
            tried[name] += 1
            chance[name] += table.chance(thunk.index)
            other = join(parts._replace(type=letter + parts.type[1:]))
            if table.judge(thunk.index, other).fits:
                word = next(w for s, w in _ACCESS.items() if letter in s)
                hits[name].append((thunk, word, other))
    rows = [(name, tried[name], chance[name], found) for name, found in hits.items()
            if len(found) > 1 and len(found) > 3 * chance[name]]
    return sorted(rows, key=lambda row: (-len(row[3]), row[0]))


def access_lines(table: Table, only: str = "") -> list[str]:
    rows = [row for row in access_fits(table) if only in ("", row[0])]
    lines = [f"classes with functions that fit only under another access: {len(rows)}"]
    for name, tried, chance, hits in rows:
        lines.append(f"{name}: {len(hits)} of {tried} tries fit (chance {chance:.1f})")
        lines += [f"  {word:9} {table.chance(thunk.index):6.2%}  {other}"
                  for thunk, word, other in hits]
    return lines


def write_tsv(path: Path, found: Survey) -> int:
    from gruntz.core.tsv import write
    table, rows = found.table, []
    for t in table.thunks:
        if t.reason:
            rows.append([t.index, f"{t.target:#010x}", t.unit, owner(t.name), t.name,
                         "", "", "", "", "not judged", t.reason])
            continue
        v = table.judge(t.index)
        rows.append([t.index, f"{t.target:#010x}", t.unit, owner(t.name), t.name,
                     v.bucket, v.low, v.high, f"{table.chance(t.index):.4f}",
                     thunk_bounds.word(table, t).lower(),
                     f"proven by {t.proof}" if t.proof else
                     "shares a proven name's bucket" if v.fits and v.tie else ""])
    for rva, name, unit, reason in found.unjudged:
        rows.append(["", f"{rva:#010x}", unit, owner(name), name, "", "", "", "",
                     "not judged", reason])
    header = ["slot", "rva", "unit", "class", "name", "bucket", "low", "high",
              "chance", "verdict", "note"]
    if table.bounds == FITTING:
        header += thunk_bounds.COLUMNS
        for row in rows:
            row += thunk_bounds.cells(table, row[0], row[9])
    write(path, ["# gruntz verify thunk-order: one row per jump of retail's "
                 "incremental table, then the functions without one."],
          header, rows)
    return len(rows)


def parse_candidates(specs: list[str]) -> dict[str, list[str]]:
    out: dict[str, list[str]] = {}
    for spec in specs:
        # a decorated name holds no `=`, so the first one separates
        wanted, sep, rest = spec.partition("=")
        names = [name for name in rest.split(",") if name]
        if not sep or not wanted or not names:
            raise SystemExit("thunk-order: --candidates wants FUNCTION=name1,name2, "
                             f"not {spec!r}")
        out.setdefault(wanted, []).extend(names)
    return out


def _one(table: Table, wanted: str) -> Thunk:
    hits = [t for t in table.find(wanted) if not t.reason]
    if not hits:
        raise SystemExit(f"thunk-order: retail has no judged jump to {wanted}")
    if len({t.target for t in hits}) > 1:
        raise SystemExit(f"thunk-order: {wanted} is overloaded; name one by its "
                         "rva: " + ", ".join(f"{t.target:#x} {t.name}" for t in hits))
    return hits[0]


def gate_findings(found: Survey, proof_: Proof) -> list[str]:
    """What must hold whatever our names are."""
    out = []
    if not proof_.holds:
        out.append(proof_.line())
    table = found.table
    if not table.proven or not table.judged:
        out.append("no function could be judged, so a clean result would be vacuous")
    if table.in_order < len(table.proven):
        out += [f"proven name out of place: {t.name} ({t.target:#x})"
                for t in table.proven if not table.fits(t)] \
            or [f"{len(table.proven) - table.in_order} proven name(s) out of order"]
    out += [f"{name} ({rva:#x}, {unit}): {reason}"
            for rva, name, unit, reason in found.unjudged
            if reason.startswith("external in our object")]
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(
        prog="gruntz verify thunk-order", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unit", type=unit_name, metavar="U", help="list one unit's functions")
    ap.add_argument("--class", dest="owner", metavar="C",
                    help="list one class's functions")
    ap.add_argument("--bounds", choices=(PROVEN, FITTING), default=PROVEN,
                    help="what bounds a slot: the proven names only (default), or "
                         "every name in the longest ascending run that holds all "
                         "the proven ones. With `fitting` the summary also lists "
                         "the names that fit their wide slot and contradict their "
                         "neighbours, and the names reviewed as proven that are "
                         "out of place")
    ap.add_argument("--window", metavar="F", action="append", default=[],
                    help="print the bucket interval of one function and the "
                         "slots around it")
    ap.add_argument("--candidates", metavar="F=A,B", nargs="+", default=[],
                    help="judge other names in one function's slot")
    ap.add_argument("--try", dest="declarations", metavar="'F: DECL'",
                    action="append", default=[],
                    help="compile a declaration and judge its decorated name")
    ap.add_argument("--signatures", metavar="F", action="append", default=[],
                    nargs="?", const="",
                    help="try the signature with other result and parameter "
                         "types, constness and access, on every function that "
                         "shares it; with --words and no F, vary the signatures "
                         "of the searched functions as well")
    ap.add_argument("--changes", type=int, metavar="N",
                    help="with --signatures: types changed at once (default 2, "
                         "1 with --names or --words)")
    ap.add_argument("--words", metavar="FILE",
                    help="try every word of a list (one a line, - for stdin) as "
                         "the name of every function of --class or --unit that "
                         "does not fit, or of the --functions; prints only the "
                         "hits and the number chance would give")
    ap.add_argument("--functions", metavar="F", nargs="+", default=[],
                    help="with --words: these functions, whether or not they fit. "
                         "Class::Method takes every overload, *::Method every "
                         "class; F=PATTERN gives one function a pattern of its own")
    ap.add_argument("--pattern", metavar="P", nargs="+", default=[],
                    help="with --words: names made of a word, as 'Get{Word}' "
                         "'Set{Word}' (first letter capital) or 'on_{word}' (as "
                         "listed)")
    ap.add_argument("--together", action="store_true",
                    help="with --words: a word has to fit all of the --functions "
                         "at once; with --class or --unit, a function and its "
                         "overloads and overrides")
    ap.add_argument("--names", metavar="FILE", type=Path,
                    help="with --signatures: also try every identifier of a "
                         "text file as the method's name. Only a name that "
                         "several overrides share is settled this way")
    ap.add_argument("--access", action="store_true",
                    help="list the classes whose functions fit as protected or "
                         "private members more often than chance allows; with "
                         "--class, that class only")
    ap.add_argument("--pairs", action="store_true",
                    help="list our names that fit their slots and contradict "
                         "another name by the order inside the buckets, the one "
                         "in most pairs first. With --candidates the first name "
                         "given for each function stands in its slot")
    ap.add_argument("--rename", metavar="OLD=NEW", action="append", default=[],
                    help="judge every function that mentions an identifier, "
                         "before and after renaming it")
    ap.add_argument("--tsv", metavar="PATH", type=Path, help="one row per function")
    ap.add_argument("--top", type=int, default=10, metavar="N",
                    help="units and classes in the summary (default 10, 0 = all)")
    ap.add_argument("--externals", action="store_true",
                    help="count the external symbols of our link by kind, "
                         "against the number retail's table can have held; "
                         "--tsv then writes one row per symbol")
    ap.add_argument("--no-proof", action="store_true",
                    help="skip the comparison with our own link")
    ap.add_argument("--gate", action="store_true",
                    help="exit 1 when the rule does not reproduce our own link, "
                         "a proven name is out of place, or an external function "
                         "of ours has no jump in retail")
    a = ap.parse_args(argv)

    from gruntz.walls import check_unit
    unit = check_unit(a.unit)
    wanted = parse_candidates(a.candidates)
    renames = [spec.partition("=") for spec in a.rename]
    if any(not (old and sep and new) for old, sep, new in renames):
        ap.error("--rename wants OLD=NEW")
    # the first colon that is not part of a `::`
    tries = [re.split(r"(?<!:):(?!:)", spec, maxsplit=1) for spec in a.declarations]
    if any(len(one) != 2 or not all(map(str.strip, one)) for one in tries):
        ap.error("--try wants 'FUNCTION: declaration'")
    if a.words is None and (a.functions or a.pattern or a.together):
        ap.error("--functions, --pattern and --together belong to --words")
    if a.words is not None and not (unit or a.owner or a.functions):
        ap.error("--words wants --class C, --unit U or --functions F")
    if a.words is None and "" in a.signatures:
        ap.error("--signatures wants a function")
    if a.gate and a.bounds != PROVEN:
        ap.error("--gate takes the proven bounds only")

    found = survey(a.bounds)
    table, out = found.table, []
    if a.externals:
        from gruntz.verify import link_externals
        rows, rest = link_externals.survey()
        print("\n".join(link_externals.report(rows, rest, external_range(table))))
        if a.tsv is not None:
            count = link_externals.write_tsv(a.tsv, rows)
            print(f"thunk-order: wrote {count} row(s) to {a.tsv}", file=sys.stderr)
        return 0
    if a.words is not None:
        from gruntz.verify import thunk_words
        print("\n".join(thunk_words.run(
            table, source=a.words, owner=a.owner or "", unit=unit or "",
            functions=a.functions, patterns=a.pattern, together=a.together,
            changes=(1 if a.changes is None else a.changes) if a.signatures else 0)))
        return 0
    asked = bool(unit or a.owner or a.window or wanted or renames or tries
                 or a.signatures or a.access or a.pairs)
    own = own_link() if a.gate or a.pairs or not (asked or a.no_proof) else None
    proof_ = prove(own=own) if a.gate or not (asked or a.no_proof) else None
    if a.pairs:
        from gruntz.verify import thunk_pairs
        instead = {thunk.index: respell(thunk.name, names[0])
                   for spec, names in wanted.items()
                   for thunk in [_one(table, spec)]}
        print("\n".join(thunk_pairs.lines(
            table, thunk_pairs.met_order(own),
            lambda thunk: (not unit or thunk.unit == unit)
            and (not a.owner or owner(thunk.name) == a.owner)
            and (not instead or thunk.index in instead), instead)))
        return 0
    if unit:
        out += listing(found, unit, lambda _name, owned: owned == unit)
    if a.access:
        out += access_lines(table, a.owner or "")
    elif a.owner:
        out += listing(found, a.owner, lambda name, _unit: owner(name) == a.owner)
    for spec in a.window:
        out += window_lines(table, _one(table, spec))
    for spec, names in wanted.items():
        thunk = _one(table, spec)
        out += try_names(table, thunk,
                         [("", respell(thunk.name, name)) for name in names])
    if tries:
        from gruntz.tool import ToolError
        from gruntz.verify import thunk_probe
        for spec, text in tries:
            thunk = _one(table, spec.strip())
            try:
                name = thunk_probe.decorate(thunk.unit, thunk.name, text.strip())
            except ToolError as error:
                print("\n".join(out), flush=True)
                print(f"thunk-order: {error}", file=sys.stderr)
                return 2
            out += try_names(table, thunk, [(" ".join(text.split()), name)])
    if a.signatures:
        names = sorted(set(_IDENTIFIER.findall(a.names.read_text(errors="replace")))) \
            if a.names else ()
        changes = a.changes if a.changes is not None else 1 if names else 2
        for spec in a.signatures:
            out += solve_lines(table, _one(table, spec), changes, names)
    for old, _sep, new in renames:
        out += rename_lines(table, old, new)
    if not asked:
        out += summary(found, proof_, a.top or None)
        if own is not None:
            from gruntz.verify import thunk_pairs
            wrong = thunk_pairs.pairs(table, thunk_pairs.met_order(own))
            out += ["", thunk_pairs.count_line(wrong)]
    print("\n".join(out))
    if a.tsv is not None:
        count = write_tsv(a.tsv, found)
        print(f"thunk-order: wrote {count} row(s) to {a.tsv}", file=sys.stderr)
    if a.gate:
        findings = gate_findings(found, proof_)
        for finding in findings:
            print(f"thunk-order: {finding}", file=sys.stderr)
        return 1 if findings else 0
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
