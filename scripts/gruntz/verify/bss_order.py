"""gruntz.verify.bss_order - retail .bss order as a test of global NAMES.

cl 5.0 does not lay a translation unit's uninitialised globals out in
declaration order. c1xx emits them from its end-of-TU walk over the global
scope's symbol hash table, so their order inside the unit's .bss block is a
function of their names (docs/vc5/data-layout.md):

    h = 0;  for c in name:  h = h*4 + (h >> 4) + c            (uint32)
    check16 = (h >> 16) ^ (h & 0xFFFF)
    bucket  = check16 & 0x3FF
    walk    = buckets ascending; inside a bucket LIFO by first declaration

A file-scope symbol hashes its plain identifier; a class static or a
function-local static hashes its decorated name. A definition with a constant
zero initializer (`int g = 0;`) is not in the walk: it follows every walked
symbol, in definition order.

Each unit's .bss symbols come from its own object (build/objdiff/base), their
retail addresses from the Model's data claims, and their initializers from the
`DATA()`-pinned definitions in the unit's source. A unit is judged only when
this model reproduces the order cl gave OUR object; then the retail address
order is compared with the predicted one. A walked global out of place has a
name (or an initializer) the original did not have.

    gruntz verify bss-order                       summary + every failing unit
    gruntz verify bss-order --unit U              one unit's full table
    gruntz verify bss-order --candidates NAME=a,b would another name fit; with
                                                  several NAMEs, also the fit
                                                  with each first alternative
                                                  applied together
    gruntz verify bss-order --tsv PATH            one row per global
    gruntz verify bss-order --gate                exit 1 when a unit fails

A report, not a tier gate: it exits 0 unless --gate is given.
"""

from __future__ import annotations

import argparse
import bisect
import re
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import NamedTuple

from gruntz.manifest import unit_name

#: the global scope table has 1024 buckets
GLOBAL_BUCKET_MASK = 0x3FF

_CNT_UNINITIALIZED_DATA = 0x80
_LNK_COMDAT = 0x1000
_EXTERNAL, _STATIC = 2, 3

WALK, INIT = "walk", "init"


def name_hash(name: str) -> int:
    """c1xx's identifier hash over the name's bytes."""
    h = 0
    for byte in name.encode("latin-1"):
        h = (h * 4 + (h >> 4) + byte) & 0xFFFFFFFF
    return h


def check16(name: str) -> int:
    h = name_hash(name)
    return ((h >> 16) ^ h) & 0xFFFF


def bucket(name: str) -> int:
    return check16(name) & GLOBAL_BUCKET_MASK


def walk_order(names) -> list[str]:
    """`names` (in first-declaration order) in the order the walk emits them."""
    names = list(names)
    first = {}
    for index, name in enumerate(names):
        first.setdefault(name, index)
    return sorted(first, key=lambda n: (bucket(n), -first[n]))


class Hashed(NamedTuple):
    name: str          # the bytes c1xx hashes
    scope: str         # 'file' | 'class' | 'local' | 'namespace' | 'other'
    numbered: bool     # carries a compiler ordinal ($S<n>): not a source name


# cl wraps a datum with no external linkage as `_<name>$S<n>`; a claim keeps
# the bare `$S`.
_INTERNAL = re.compile(r"^_(.+)\$S[0-9]*$")
_FILE_SCOPE = re.compile(r"^\?([A-Za-z_]\w*)@@3")
_LOCAL = re.compile(r"^\?[A-Za-z_$]\w*@\?(?:[0-9]|[A-P]+@)\?\?")
# the storage-class digit that ends a scoped datum's qualified name:
# 0..2 a static member (private/protected/public), 3 a namespace-scope datum
_STORAGE_CLASS = re.compile(r"@@([0-9])")
_ANONYMOUS = re.compile(r"\?%|\?A0x")
_ORDINAL = re.compile(r"\$S[0-9]+")
_IDENT = re.compile(r"^\??([A-Za-z_$][\w$]*)")


def hashed_name(symbol: str) -> Hashed:
    """What c1xx hashed for the datum cl spelled `symbol` in the object."""
    internal = _INTERNAL.match(symbol)
    if internal:
        name = internal[1]
    elif symbol.startswith("?"):
        name = symbol
    else:
        name = symbol[1:] if symbol.startswith("_") else symbol
    numbered = bool(_ORDINAL.search(name))
    if not name.startswith("?"):
        return Hashed(name, "file", numbered)
    plain = _FILE_SCOPE.match(name)
    if plain:
        return Hashed(plain[1], "file", numbered)
    if _LOCAL.match(name):
        return Hashed(name, "local", numbered)
    scoped = _STORAGE_CLASS.search(name)
    if scoped and not _ANONYMOUS.search(name):
        if scoped[1] in "012":
            return Hashed(name, "class", numbered)
        if scoped[1] == "3":
            return Hashed(name, "namespace", numbered)
    return Hashed(name, "other", numbered)


def identifier(hashed: str) -> str:
    """The source identifier at the head of a hashed name."""
    match = _IDENT.match(hashed)
    return match[1] if match else hashed


def respell(hashed: str, alternative: str) -> str:
    """`hashed` with its identifier replaced; a `?` alternative is verbatim."""
    if alternative.startswith("?") or not hashed.startswith("?"):
        return alternative
    return "?" + alternative + hashed[1 + len(identifier(hashed)):]


class Decl(NamedTuple):
    position: int      # offset of the DATA() pin in the source text
    initialized: bool  # the declarator carries `= ...`
    text: str


def declarations(text: str) -> dict[int, Decl]:
    """rva -> the definition each `DATA(rva)` pins in one source text."""
    from gruntz.verify.srcscan import DATA_RE, blank_comments
    clean = blank_comments(text)
    out = {}
    for pin in DATA_RE.finditer(clean):
        i, depth, quote, initialized = pin.end(), 0, "", False
        while i < len(clean):
            c = clean[i]
            if quote:
                if c == "\\":
                    i += 1
                elif c == quote:
                    quote = ""
            elif c in "\"'":
                quote = c
            elif c in "({[":
                depth += 1
            elif c in ")}]":
                depth -= 1
            elif c == "=" and depth == 0:
                initialized = True
            elif c == ";" and depth == 0:
                break
            i += 1
        out[int(pin[1], 16)] = Decl(pin.start(), initialized,
                                    " ".join(clean[pin.end():i].split()))
    return out


class Retail(NamedTuple):
    rva: int
    zero: bool         # retail holds only zero bytes there
    space: str         # the census region: 'bss' is the loader-zero tail


class ObjectSymbol(NamedTuple):
    symbol: str
    storage: str       # 'bss' | 'comdat' | 'common'
    place: tuple       # (section, offset): the object's own order


def object_bss(coff) -> list[ObjectSymbol]:
    """Every uninitialised datum a `gruntz.core.coff.Coff` object defines."""
    out = []
    for name, value, section, storage_class in coff.symbols:
        if name.startswith(".") or storage_class not in (_EXTERNAL, _STATIC):
            continue
        if section == 0:
            if storage_class == _EXTERNAL and value:
                out.append(ObjectSymbol(name, "common", (0, 0)))
            continue
        if section < 0:
            continue
        flags = coff.section_chars[section - 1]
        if flags & _CNT_UNINITIALIZED_DATA:
            out.append(ObjectSymbol(
                name, "comdat" if flags & _LNK_COMDAT else "bss",
                (section, value)))
    return out


@dataclass
class Global:
    symbol: str
    hashed: str
    scope: str
    numbered: bool
    storage: str
    own: int | None                 # rank in our object's .bss block
    rva: int | None = None
    emit: str = WALK
    decl: Decl | None = None
    reason: str = ""                # why it is not judged ('' = judged)
    retail_rank: int | None = None
    predicted_rank: int | None = None
    fits: bool | None = None
    note: str = ""
    renamed: bool = False           # hashed name replaced by a candidate

    @property
    def bucket(self) -> int:
        return bucket(self.hashed)

    @property
    def key(self) -> tuple:
        """Predicted emission key: the walk first, then definition order."""
        if self.emit == INIT:
            return (1, self.decl.position)
        return (0, self.bucket)

@dataclass
class UnitResult:
    unit: str
    source: str
    globals: list[Global] = field(default_factory=list)
    span: int = 0                   # first to last symbol of our own block
    reason: str = ""                # why the unit is not judged
    ties: list[tuple[Global, Global, bool | None]] = field(default_factory=list)
    unseen: list[str] = field(default_factory=list)   # claimed, not in .bss
    foreign: list[tuple[int, str]] = field(default_factory=list)

    @property
    def judged(self) -> list[Global]:
        return [g for g in self.globals if not g.reason]

    @property
    def misplaced(self) -> list[Global]:
        return [g for g in self.judged if g.fits is False]

    @property
    def status(self) -> str:
        """'fits' | 'fails' | 'not-judged' | 'too-few'."""
        if self.reason:
            return "not-judged"
        if len(self.judged) < 2:
            return "too-few"
        return "fails" if self.misplaced else "fits"


def _longest_nondecreasing(keys: list) -> set[int]:
    """Indexes of one longest non-decreasing subsequence of `keys`."""
    best, back = [], []
    for i, key in enumerate(keys):
        length, prev = 1, -1
        for j in range(i):
            if keys[j] <= key and best[j] + 1 > length:
                length, prev = best[j] + 1, j
        best.append(length)
        back.append(prev)
    if not keys:
        return set()
    i = max(range(len(keys)), key=lambda n: (best[n], -n))
    kept = set()
    while i >= 0:
        kept.add(i)
        i = back[i]
    return kept


def _guarded_scopes(symbols) -> list[str]:
    """`@<scope>@4` of every function whose local statics carry a dynamic-init
    guard byte (`?$S<n>@<scope>@4EA`)."""
    out = []
    for sym in symbols:
        name = hashed_name(sym.symbol).name
        if name.startswith("?$S") and name.endswith("@4EA"):
            out.append(name[name.index("@"):-2])
    return out


def _claim_key(symbol: str) -> str:
    from gruntz.core import msvc_names
    return msvc_names.static_key(symbol) or msvc_names.mask(symbol)


def collect(unit: str, source: str, symbols: list[ObjectSymbol],
            claims: dict[str, set], decls: dict[int, Decl],
            dynamic: set[str] = frozenset(), *,
            c_unit: bool = False) -> UnitResult:
    """Join one unit's object symbols to their retail addresses and decide
    which of them can be judged.

    `claims` maps a claim key to its {Retail}; `dynamic` names the globals a
    `$E` helper initializes at startup.
    """
    result = UnitResult(unit, source)
    guarded = _guarded_scopes(symbols)
    keys = Counter(_claim_key(s.symbol) for s in symbols)
    block = sorted((s for s in symbols if s.storage == "bss"),
                   key=lambda s: s.place)
    own = {s.symbol: rank for rank, s in enumerate(block)}
    if block:
        result.span = block[-1].place[1] - block[0].place[1]
    for sym in sorted(symbols, key=lambda s: (s.storage != "bss", s.place,
                                              s.symbol)):
        hashed = hashed_name(sym.symbol)
        g = Global(sym.symbol, hashed.name, hashed.scope, hashed.numbered,
                   sym.storage, own.get(sym.symbol))
        result.globals.append(g)
        key = _claim_key(sym.symbol)
        found = claims.get(key, ())
        zero = True
        if len(found) == 1 and keys[key] == 1:
            (retail,) = found
            g.rva, zero = retail.rva, retail.zero
        g.decl = decls.get(g.rva) if g.rva is not None else None
        if g.decl is not None and g.decl.initialized \
                and identifier(g.hashed) not in dynamic \
                and not any(scope in g.hashed for scope in guarded):
            g.emit = INIT
        if sym.storage == "comdat":
            g.reason = "COMDAT section: the linker places it on its own"
        elif sym.storage == "common":
            g.reason = "COMMON: the linker places it"
        elif g.numbered:
            g.reason = "compiler-numbered name ($S<n>), not a source name"
        elif g.scope == "namespace":
            g.reason = "namespace scope: walked from the namespace's own table"
        elif g.scope == "other":
            g.reason = "scope not modelled (anonymous namespace or unparsed)"
        elif keys[key] > 1:
            g.reason = "several symbols of the object share its claim name"
        elif not found:
            g.reason = "no retail address is claimed for it"
        elif len(found) > 1:
            g.reason = "several retail addresses are claimed for it"
        elif not zero:
            g.reason = "retail holds non-zero bytes there: initialised data"

    present = {_claim_key(s.symbol) for s in symbols}
    result.unseen = sorted(
        key for key, found in claims.items()
        if key not in present and not _ORDINAL.search(key)
        and any(retail.space == "bss" for retail in found))

    if c_unit:
        result.reason = "C translation unit: c1 is a different front end"
    else:
        # The model must first reproduce what cl did with OUR source.
        modelled = [g for g in result.globals
                    if g.storage == "bss" and g.scope not in ("namespace", "other")]
        for before, after in zip(modelled, modelled[1:]):
            if before.key > after.key:
                result.reason = (
                    "the model does not reproduce our own object's order ("
                    f"{before.hashed} is emitted before {after.hashed})")
                break
    if result.reason:
        for g in result.globals:
            g.reason = g.reason or "its unit is not judged"
    return result


def separate(results: list[UnitResult]) -> None:
    """Keep each unit's globals to ONE retail block.

    An object contributes one contiguous .bss block. A unit whose globals span
    no more than twice its own object's block is taken as one. A wider unit is
    cut wherever most of another unit's globals sit between two of its own -
    another contribution lies there - and only its largest group stays judged.
    """
    owned = sorted((g.rva, index) for index, r in enumerate(results)
                   for g in r.judged)
    rvas = [rva for rva, _index in owned]
    totals = Counter(index for _rva, index in owned)
    apart = []
    for index, r in enumerate(results):
        mine = sorted(r.judged, key=lambda g: g.rva)
        if len(mine) < 2 or mine[-1].rva - mine[0].rva <= 2 * r.span:
            continue
        groups = [[mine[0]]]
        for before, g in zip(mine, mine[1:]):
            between = Counter(
                owner for _rva, owner in
                owned[bisect.bisect_right(rvas, before.rva):
                      bisect.bisect_left(rvas, g.rva)] if owner != index)
            if any(2 * count > totals[owner]
                   for owner, count in between.items()):
                groups.append([g])
            else:
                groups[-1].append(g)
        home = max(groups, key=len)
        apart += [g for group in groups if group is not home for g in group]
    for g in apart:
        g.reason = ("apart from its unit's retail block: another unit's "
                    "block lies between")
    spans = []
    for r in results:
        rvas = [g.rva for g in r.judged]
        if len(rvas) >= 2:
            spans.append((min(rvas), max(rvas), r))
    for r in results:
        for g in r.judged:
            for low, high, owner in spans:
                if owner is not r and low < g.rva < high:
                    owner.foreign.append((g.rva, r.unit))


def judge(result: UnitResult) -> UnitResult:
    """Rank the judged globals and mark the ones out of place."""
    result.ties = []
    for g in result.globals:
        g.retail_rank = g.predicted_rank = g.fits = None
        g.note = ""
    judged = sorted(result.judged, key=lambda g: g.rva)
    if len(judged) < 2:
        for g in judged:
            g.note = "the only judged global of its unit: nothing to order"
        return result
    predicted = sorted(judged, key=lambda g: (g.key, g.own))
    for rank, g in enumerate(predicted, 1):
        g.predicted_rank = rank
    kept = _longest_nondecreasing([g.key for g in judged])
    for index, g in enumerate(judged):
        g.retail_rank = index + 1
        g.fits = index in kept

    # Same bucket: the order is LIFO by first declaration, which a name
    # cannot decide. Our object's own order is the only witness, and only
    # for the names it was compiled with.
    walked = defaultdict(list)
    for g in predicted:
        if g.emit == WALK:
            walked[g.bucket].append(g)
    for group in walked.values():
        for first, second in zip(group, group[1:]):
            agrees = None if first.renamed or second.renamed \
                else first.rva < second.rva
            result.ties.append((first, second, agrees))
            for g, other in ((first, second), (second, first)):
                g.note = (g.note + "; " if g.note else "") + \
                    f"ties with {identifier(other.hashed)}"
    return result


def analyse(unit: str, source: str, symbols: list[ObjectSymbol],
            claims: dict[str, set], decls: dict[int, Decl],
            dynamic: set[str] = frozenset(), *,
            c_unit: bool = False) -> UnitResult:
    """Collect and judge one unit on its own."""
    return judge(collect(unit, source, symbols, claims, decls, dynamic,
                         c_unit=c_unit))


class Window(NamedTuple):
    low: int | None        # bucket bounds; None = no walked name can fit
    high: int | None
    below: Global | None   # the in-place neighbours the bounds come from
    above: Global | None


def window(result: UnitResult, target: Global) -> Window:
    """The bucket range `target`'s name must hash into, from the globals that
    are in place around it in retail order."""
    others = sorted((g for g in result.judged if g is not target),
                    key=lambda g: g.rva)
    kept = _longest_nondecreasing([g.key for g in others])
    placed = [g for i, g in enumerate(others) if i in kept]
    below = [g for g in placed if g.rva < target.rva]
    above = [g for g in placed if g.rva > target.rva]
    if below and below[-1].emit == INIT:
        return Window(None, None, below[-1], above[0] if above else None)
    walked_above = [g for g in above if g.emit == WALK]
    low = below[-1].bucket if below else 0
    high = walked_above[0].bucket if walked_above else GLOBAL_BUCKET_MASK
    return Window(low, high, below[-1] if below else None,
                  walked_above[0] if walked_above else None)


def verdict(win: Window, name: str) -> str:
    """'fits' | 'ties' | 'no' for a hashed `name` against a bucket window."""
    if win.low is None:
        return "no"
    b = bucket(name)
    if not win.low <= b <= win.high:
        return "no"
    edges = [g.bucket for g in (win.below, win.above) if g is not None]
    return "ties" if b in edges else "fits"


# --- the tree -----------------------------------------------------------------

def _claims(model) -> dict[str, dict[str, set]]:
    """unit -> claim key -> {Retail} over every data claim a unit makes (the
    winner of an address and the claims it outranked). `zero`: retail holds
    only zero bytes there, on disk or as loader zero-fill. This image has no
    .bss header and the head of its uninitialised data is file-backed, so the
    section table alone cannot tell the two apart."""
    from gruntz.sema.image import retail
    image = retail()
    out: dict[str, dict[str, set]] = defaultdict(lambda: defaultdict(set))
    for binding in model.data:
        stored = image.read(binding.rva, max(binding.size, 1))
        zero = stored is not None and not any(stored)
        for claim in (binding, *binding.aliases):
            if claim.unit and claim.name:
                out[claim.unit][_claim_key(claim.name)].add(
                    Retail(binding.rva, zero, binding.space))
    return out


def _dynamic(model) -> dict[str, set[str]]:
    """unit -> the globals its RVA_DYNINIT pins name as `$E` helper owners."""
    out: dict[str, set[str]] = defaultdict(set)
    for binding in model.functions:
        for claim in binding.aliases:
            if claim.channel == "src_dyninit":
                out[claim.unit].add(claim.name.rsplit("::", 1)[-1])
    return out


def _named(g: Global, name: str) -> bool:
    return name in (g.symbol, g.hashed, identifier(g.hashed))


def rename(results: list[UnitResult], names: dict[str, str]) -> list[Global]:
    """Respell the hashed name of every global `names` mentions (by symbol,
    hashed name or identifier); returns the globals it changed. Call `judge`
    again afterwards. The unit's own-object check was made under OUR names
    and still stands."""
    changed = []
    for r in results:
        for g in r.globals:
            name = next((n for n in names if _named(g, n)), None)
            if name is not None:
                g.hashed, g.renamed = respell(g.hashed, names[name]), True
                changed.append(g)
    return changed


def survey() -> list[UnitResult]:
    """One UnitResult per manifest unit whose object defines .bss data."""
    from gruntz import manifest
    from gruntz.core.coff import Coff
    from gruntz.core.paths import BUILD, REPO
    from gruntz.model import resolve

    model = resolve()
    claims, dynamic = _claims(model), _dynamic(model)
    results = []
    for entry in manifest.units():
        unit, source = entry["unit"], entry["source"]
        obj = BUILD / "objdiff/base" / f"{unit}.obj"
        if not obj.is_file():
            results.append(UnitResult(
                unit, source, reason="no object (run `gruntz build`)"))
            continue
        try:
            coff = Coff(obj)
        except ValueError as error:
            results.append(UnitResult(
                unit, source, reason=f"unreadable object: {error}"))
            continue
        symbols = object_bss(coff)
        if not symbols:
            continue
        path = REPO / source
        decls = declarations(path.read_text(errors="replace")) \
            if path.is_file() else {}
        results.append(collect(
            unit, source, symbols, claims.get(unit, {}), decls,
            dynamic.get(unit, set()),
            c_unit=entry.get("flags") == "c" or source.endswith(".c")))
    separate(results)
    for r in results:
        judge(r)
    return results


# --- reporting ----------------------------------------------------------------

def _name(g: Global, width: int = 56) -> str:
    text = g.hashed
    return text if len(text) <= width else text[:width - 3] + "..."


def _table(result: UnitResult, everything: bool) -> list[str]:
    lines = [f"   {'':1} {'retail':>6}  {'rva':10}  {'pred':>4}  {'bucket':>6}  "
             f"{'how':4}  name"]
    rows = sorted(result.judged, key=lambda g: g.rva)
    for g in rows:
        mark = "*" if g.fits is False else " "
        lines.append(
            f"   {mark} {g.retail_rank or '-':>6}  {g.rva:#010x}  "
            f"{g.predicted_rank or '-':>4}  {g.bucket:#06x}  {g.emit:4}  "
            f"{_name(g)}" + (f"   [{g.note}]" if g.note else ""))
    if everything:
        rest = [g for g in result.globals if g.reason]
        if rest:
            lines.append("   not judged:")
        for g in sorted(rest, key=lambda g: (g.rva is None, g.rva or 0,
                                              g.symbol)):
            rva = f"{g.rva:#010x}" if g.rva is not None else "-"
            lines.append(f"     {rva:10}  {g.bucket:#06x}  {_name(g)}"
                         f"   ({g.reason})")
    return lines


def _unit_block(result: UnitResult, everything: bool = False) -> list[str]:
    judged, bad = result.judged, result.misplaced
    head = f"== {result.unit}  ({result.source})  "
    if result.reason:
        lines = [head + f"NOT JUDGED: {result.reason}"]
    elif len(judged) < 2:
        lines = [head + f"{len(judged)} judged global(s): nothing to order"]
    else:
        lines = [head + f"{len(judged)} judged, {len(bad)} out of place"
                 + ("" if bad else " - fits")]
    lines += _table(result, everything)
    for first, second, agrees in result.ties:
        lines.append(
            f"   tie {identifier(first.hashed)} / {identifier(second.hashed)} "
            f"(bucket {first.bucket:#x}): not judged by name"
            + ("" if agrees is None else
               "; our object's order agrees with retail" if agrees else
               "; our object's order is the REVERSE of retail - the first "
               "declarations are swapped"))
    if result.foreign:
        units = sorted({u for _rva, u in result.foreign})
        lines.append(f"   {len(result.foreign)} judged global(s) of other "
                     f"unit(s) lie inside this unit's retail range: "
                     + ", ".join(units))
    if everything and result.unseen:
        lines.append(f"   {len(result.unseen)} .bss claim(s) the object does "
                     f"not define as uninitialised data: "
                     + ", ".join(result.unseen[:8])
                     + (" ..." if len(result.unseen) > 8 else ""))
    return lines


def _summary(results: list[UnitResult]) -> list[str]:
    by_status = Counter(r.status for r in results)
    checked = by_status["fits"] + by_status["fails"]
    fails = [r for r in results if r.status == "fails"]
    by_name = sum(1 for r in fails
                  if any(g.emit == WALK for g in r.misplaced))
    tested = sum(1 for r in results if r.status == "fits"
                 and sum(1 for g in r.judged if g.emit == WALK) >= 2)
    lines = [
        f"bss-order: {len(results)} unit(s) define uninitialised data",
        f"  checked       {checked:4}  (two or more judged globals)",
        f"  fit           {by_status['fits']:4}  ({tested} order two or more "
        f"walked globals; the other {by_status['fits'] - tested} test no name)",
        f"  fail          {by_status['fails']:4}  ({by_name} with a walked "
        f"global out of place, {len(fails) - by_name} only in the "
        f"zero-initialised tail)",
        f"  not judged    {by_status['not-judged'] + by_status['too-few']:4}",
    ]
    reasons = Counter(_short(r.reason) for r in results
                      if r.status == "not-judged")
    reasons["fewer than two judged globals"] = by_status["too-few"]
    for reason, count in reasons.most_common():
        if count:
            lines.append(f"      {count:4}  {reason}")
    globals_ = [g for r in results for g in r.globals]
    judged = [g for g in globals_ if not g.reason]
    lines.append(f"  globals       {len(globals_):4}  ({len(judged)} judged, "
                 f"{sum(1 for g in judged if g.fits is False)} out of place)")
    for reason, count in Counter(
            _short(g.reason) for g in globals_ if g.reason).most_common():
        lines.append(f"      {count:4}  not judged: {reason}")
    ties = [t for r in results for t in r.ties]
    if ties:
        agree = sum(1 for _a, _b, agrees in ties if agrees)
        lines.append(f"  tied pairs    {len(ties):4}  (same bucket, not judged "
                     f"by name; our object's order agrees with retail in "
                     f"{agree}, is reversed in "
                     f"{sum(1 for _a, _b, agrees in ties if agrees is False)})")
    # One header static reaches every including unit, so a single wrong name
    # there fails them all: name those first.
    homes = Counter(g.hashed for g in judged)
    shared = Counter(g.hashed for g in judged
                     if g.fits is False and homes[g.hashed] > 1)
    if shared:
        lines.append("  out of place in several units (a shared header "
                     "static):")
        for name, count in shared.most_common(12):
            lines.append(f"      {count:4} of {homes[name]:<4}  {name}")
    return lines


def _short(reason: str) -> str:
    return reason.split(" (", 1)[0].split(":", 1)[0]


def write_tsv(path: Path, results: list[UnitResult]) -> int:
    from gruntz.core.tsv import write
    rows = []
    for r in results:
        for g in sorted(r.globals, key=lambda g: (g.rva is None, g.rva or 0,
                                                  g.symbol)):
            rows.append([
                r.unit, g.symbol, g.hashed,
                f"{g.rva:#010x}" if g.rva is not None else "",
                g.retail_rank or "", g.predicted_rank or "",
                "not-judged" if g.fits is None else "yes" if g.fits else "no",
                f"{g.bucket:#05x}", g.emit, g.reason or g.note])
    write(path, ["# gruntz verify bss-order: one row per .bss global a unit's "
                 "object defines."],
          ["unit", "name", "hashed_name", "rva", "retail_rank",
           "predicted_rank", "fits", "bucket", "emit", "note"], rows)
    return len(rows)


def _parse_candidates(specs: list[str]) -> dict[str, list[str]]:
    out: dict[str, list[str]] = {}
    for spec in specs:
        name, sep, alternatives = spec.partition("=")
        names = [a for a in alternatives.split(",") if a]
        if not sep or not name or not names:
            raise SystemExit(f"bss-order: --candidates wants NAME=alt1,alt2, "
                             f"not {spec!r}")
        out.setdefault(name, []).extend(names)
    return out


def _candidates(results: list[UnitResult], wanted: dict[str, list[str]]) -> list[str]:
    """Each alternative on its own, against the globals in place around it."""
    lines = []
    for name, alternatives in wanted.items():
        hits = [(r, g) for r in results for g in r.globals if _named(g, name)]
        if not hits:
            lines.append(f"candidates for {name}: no listed unit's object "
                         f"defines such a .bss global")
            continue
        tally = {alt: Counter() for alt in [None, *alternatives]}
        detail = []
        for r, g in hits:
            head = f"candidates for {name} in {r.unit}"
            if g.reason:
                detail.append(f"{head}: not judged ({g.reason})")
                continue
            if g.emit == INIT:
                detail.append(
                    f"{head}: zero-initialised in our source, so it follows "
                    f"the walk in definition order and its name is not tested")
                continue
            win = window(r, g)
            if win.low is None:
                detail.append(
                    f"{head}: retail puts it after {identifier(win.below.hashed)}"
                    f", which is zero-initialised - no walked name fits there")
                for alt in tally:
                    tally[alt]["no"] += 1
                continue
            after = identifier(win.below.hashed) if win.below else "the start"
            before = identifier(win.above.hashed) if win.above \
                else "the end of the walk"
            detail.append(f"{head}: retail {g.rva:#010x}, bucket window "
                          f"{win.low:#05x}..{win.high:#05x} (after {after}, "
                          f"before {before})")
            for alt in [None, *alternatives]:
                spelled = g.hashed if alt is None else respell(g.hashed, alt)
                result = verdict(win, spelled)
                tally[alt][result] += 1
                detail.append(
                    f"   {result:4}  {bucket(spelled):#05x}  {spelled}"
                    + ("   (current)" if alt is None else "")
                    + ("   - same bucket as a neighbour: first-declaration "
                       "order decides" if result == "ties" else ""))
        if len(hits) > 4:
            lines.append(f"candidates for {name}: {len(hits)} unit(s) define "
                         f"it (--unit U lists one)")
            for alt, counts in tally.items():
                lines.append(
                    f"   {alt or name + ' (current)':32}  fits "
                    f"{counts['fits']}, ties {counts['ties']}, no "
                    f"{counts['no']}  of {sum(counts.values())} judged")
        else:
            lines += detail
    return lines


def _together(before: list[UnitResult], after: list[UnitResult],
              changed: list[Global], names: dict[str, str],
              unit: str | None) -> list[str]:
    """Every first alternative applied at once: the neighbours of a renamed
    global are often renamed globals themselves (one header's statics)."""
    touched = {id(g) for g in changed}
    was = {r.unit: r.status for r in before}
    units = [r for r in after if any(id(g) in touched for g in r.globals)]
    spelled = ", ".join(f"{old}={new}" for old, new in names.items())
    status = Counter(r.status for r in units)
    lines = [f"together ({spelled}): {len(units)} unit(s) define them; "
             f"{status['fits']} fit, {status['fails']} fail, "
             f"{status['not-judged'] + status['too-few']} not judged "
             f"(with the current names: "
             f"{sum(1 for r in units if was[r.unit] == 'fits')} fit, "
             f"{sum(1 for r in units if was[r.unit] == 'fails')} fail)"]
    if unit is not None:
        for r in units:
            lines += _unit_block(r)
    return lines


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(
        prog="gruntz verify bss-order", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unit", type=unit_name, metavar="U",
                    help="print one unit's full table, including the globals "
                         "that are not judged and why; with --candidates, "
                         "test the names in this unit only")
    ap.add_argument("--candidates", metavar="NAME=alt1,alt2", nargs="+",
                    default=[],
                    help="for the global NAME, show the bucket window its "
                         "retail neighbours leave and whether each "
                         "alternative name hashes into it; given several "
                         "NAMEs, also judge the units with every first "
                         "alternative applied together")
    ap.add_argument("--tsv", metavar="PATH", type=Path,
                    help="write one row per global: unit, name, hashed name, "
                         "rva, retail rank, predicted rank, fits")
    ap.add_argument("--gate", action="store_true",
                    help="exit 1 when a unit fails or nothing could be "
                         "checked (the default is to report and exit 0)")
    a = ap.parse_args(argv)

    from gruntz.walls import check_unit
    unit = check_unit(a.unit)
    wanted = _parse_candidates(a.candidates)
    results = survey()
    listed = [r for r in results if unit is None or r.unit == unit]

    if wanted:
        print("\n".join(_candidates(listed, wanted)))
        if len(wanted) > 1:
            names = {name: alts[0] for name, alts in wanted.items()}
            renamed = survey()
            scope = [r for r in renamed if unit is None or r.unit == unit]
            changed = rename(scope, names)
            for r in scope:
                judge(r)
            print("\n".join(_together(listed, scope, changed, names, unit)))
    elif unit is not None:
        if not listed:
            print(f"bss-order: {unit}'s object defines no uninitialised data")
        for r in listed:
            print("\n".join(_unit_block(r, everything=True)))
    else:
        print("\n".join(_summary(results)))
        fails = sorted((r for r in results if r.status == "fails"),
                       key=lambda r: (-len(r.misplaced), r.unit))
        for r in fails:
            print()
            print("\n".join(_unit_block(r)))
    if a.tsv is not None:
        count = write_tsv(a.tsv, listed)
        print(f"bss-order: wrote {count} row(s) to {a.tsv}", file=sys.stderr)

    failing = [r for r in listed if r.status == "fails"]
    checked = [r for r in listed if r.status in ("fits", "fails")]
    if a.gate and not checked:
        print("bss-order: no unit could be checked, so a clean result would "
              "be vacuous. Run `gruntz build` and re-run.", file=sys.stderr)
        return 1
    return 1 if a.gate and failing else 0


if __name__ == "__main__":
    raise SystemExit(main())
