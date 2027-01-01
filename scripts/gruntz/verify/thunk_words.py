"""gruntz.verify.thunk_words - a word list tried on retail's jump table.

    gruntz verify thunk-order --words FILE --class C
    gruntz verify thunk-order --words FILE --functions F... [--together]

Each word becomes the method name of each chosen function, which keeps its
class and signature, and only the names that fit are printed. A list finds
chance hits in proportion to its length, so the report ends with the number
that unrelated names would give.

With `--together` one word has to fit every function of a group at once. The
chances multiply, which is what makes a long list mean something.

With `--bounds fitting` our own names in order bound the slots too, except those
of the group itself, and each hit shows the chance under the wide slot as well.
"""

from __future__ import annotations

import math
import re
import sys
from pathlib import Path
from typing import NamedTuple

from gruntz.verify import thunk_bounds
from gruntz.verify import thunk_order as order
from gruntz.verify.thunk_order import Parts, Table, Thunk

PLAIN = "{word}"
#: lines of one group that are printed; more than that is a list too long
SHOWN = 20
_IDENTIFIER = re.compile(r"[A-Za-z_]\w*")
_PLACE = re.compile(r"\{[wW]ord\}")


class Aim(NamedTuple):
    thunk: Thunk
    patterns: tuple = ()       # its own patterns; () = the ones of the run


class Hit(NamedTuple):
    word: str
    names: tuple               # (thunk, decorated name), every function's
    count: int = 1             # ways to sign them all: one per set of types


class Result(NamedTuple):
    aims: list                 # the group
    tried: int                 # different names
    expected: float            # hits unrelated names would give
    hits: list


def read_words(source: str) -> tuple[list[str], int]:
    """(distinct identifiers, lines that are none) of a list, `-` = stdin."""
    text = sys.stdin.read() if source == "-" else \
        Path(source).read_text(errors="replace")
    words, strange = {}, 0
    for line in text.splitlines():
        word = line.split("#", 1)[0].strip()
        if _IDENTIFIER.fullmatch(word):
            words[word] = None
        elif word:
            strange += 1
    return list(words), strange


def check_pattern(pattern: str) -> str:
    if not _PLACE.search(pattern) or \
            not _IDENTIFIER.fullmatch(_PLACE.sub("x", pattern)):
        raise SystemExit("thunk-order: a pattern is an identifier with {Word} "
                         f"(first letter capital) or {{word}} (as listed), not {pattern!r}")
    return pattern


def expand(pattern: str, word: str) -> str:
    return pattern.replace("{Word}", word[:1].upper() + word[1:]).replace(PLAIN, word)


def nameable(thunk: Thunk) -> bool:
    """Has the function a name of ours that a word can replace?"""
    parts = order.split(thunk.name)
    return not thunk.reason and not thunk.proof and parts is not None \
        and not parts.head.startswith("?")


def select(table: Table, spec: str) -> list[Aim]:
    """The functions of `F` or `F=PATTERN`: every overload of `Class::Method`,
    or `*::Method` in every class."""
    wanted, sep, pattern = spec.partition("=")
    own = (check_pattern(pattern),) if sep else ()
    if wanted.startswith("*::"):
        head = wanted[3:]
        found = [t for t in table.thunks if nameable(t)
                 and order.split(t.name).head == head and order.split(t.name).scope]
    else:
        found = [t for t in table.find(wanted) if nameable(t)]
    if not found:
        raise SystemExit(f"thunk-order: retail has no judged jump to {wanted} "
                         "whose name a word could replace")
    return [Aim(thunk, own) for thunk in found]


def _tails(type_: str, changes: int) -> list[str]:
    """The function types to try: its own first, then the variations."""
    found = order.signature(type_) if changes else None
    if found is None:
        return [type_]
    return list(dict.fromkeys(
        [type_, *map(order.spell, order.variations(found, changes))]))


def search(table: Table, aims: list[Aim], words, patterns=(PLAIN,),
           changes: int = 0) -> Result:
    """Try every word on one group of functions: a hit fits all of them.

    Functions of one signature vary it together. The present name is not
    tried."""
    # names that change together bound none of each other's slots
    mates = frozenset(aim.thunk.index for aim in aims)
    # the narrowest slot first: most words stop there
    aims = sorted(aims, key=lambda aim: table.chance(aim.thunk.index, without=mates))
    bunches: dict[str, list] = {}
    for aim in aims:
        parts = order.split(aim.thunk.name)
        modulus, good = table.accepts(aim.thunk.index, mates)
        bunches.setdefault(parts.type, []).append(
            (aim, parts.scope, modulus, good))
    bunches = [(_tails(type_, changes), members) for type_, members in bunches.items()]
    chance = 1.0
    for tails, members in bunches:
        chance *= min(1.0, len(tails) * math.prod(
            len(good) / modulus for _aim, _scope, modulus, good in members))
    runs = [()] if all(aim.patterns for aim in aims) else \
        [(pattern,) for pattern in patterns]
    now = tuple(order.split(aim.thunk.name).head for aim in aims)
    tried, hits, seen = 0, [], set()
    for word in words:
        for run in runs:
            heads = {aim.thunk.index: expand((aim.patterns or run)[0], word)
                     for aim in aims}
            key = tuple(heads.values())
            if key in seen or key == now and not changes:
                continue
            seen.add(key)
            tried += 1
            names, count = [], 1
            for tails, members in bunches:
                fitting = _fitting(tails, members, heads)
                if not fitting:
                    break
                count *= len(fitting)
                names += [(aim.thunk, order.join(Parts(
                    heads[aim.thunk.index], scope, tail)))
                    for tail in fitting for aim, scope, _m, _g in members]
            else:
                hits.append(Hit(word, tuple(names), count))
    return Result(aims, tried, tried * chance, hits)


def _fitting(tails, members, heads) -> list[str]:
    """The types with which the functions of one bunch all fit their slots."""
    left = tails
    for aim, scope, modulus, good in members:
        state = order.feed(0, order.join(Parts(heads[aim.thunk.index], scope, "")))
        left = [tail for tail in left
                if order.feed(state, tail) % order.HASH_MODULUS % modulus in good]
        if not left:
            break
    return left


def related(table: Table, aims: list[Aim]) -> list[list[Aim]]:
    """The functions that have one name with one of `aims`: its overloads, and
    for a virtual function the overrides in other classes. A function that
    stands alone makes no group."""
    out: dict[tuple, dict] = {}
    for aim in aims:
        parts = order.split(aim.thunk.name)
        group = out.setdefault((parts.scope, parts.head), {})
        group[aim.thunk.index] = aim
        for thunk in table.thunks:
            theirs = order.split(thunk.name) if nameable(thunk) else None
            if theirs and theirs.head == parts.head and (
                    theirs.scope == parts.scope
                    or parts.type[0] in "UME" and theirs.type == parts.type):
                group[thunk.index] = Aim(thunk)
    distinct = {tuple(sorted(group)): list(group.values()) for group in out.values()}
    return [group for group in distinct.values() if len(group) > 1]


def _family(table: Table, name: str, members) -> str:
    """How a name does on the other functions that share ours and its type."""
    theirs = order.split(name)
    if len(members) < 2:
        return ""
    good = sum(1 for t in members if table.judge(t.index, order.join(
        Parts(theirs.head, order.split(t.name).scope, theirs.type))).fits)
    return f"; {good} of the {len(members)} that share its name and type fit"


def verdict(hits: int, expected: float, words: int) -> str:
    """What the numbers allow to conclude."""
    text = f"{hits:,} hit(s); unrelated names would give " + (
        f"{expected:,.0f}" if expected >= 10 else f"{expected:.2g}")
    if expected >= 0.5 and hits <= expected + 2 * math.sqrt(expected):
        text += ": no more than chance, so this list settles nothing"
    elif expected >= 0.5:
        text += ": some of these are chance, and the numbers do not say which"
    elif hits:
        text += f" (at least one by chance: {1 - math.exp(-expected):.2g})"
    if expected >= 1:
        room = int(words / expected)
        text += "\n  " + (f"{room:,} words give one chance hit here" if room > 1 else
                          "a single word gives a chance hit here: name fewer "
                          "functions") + "; --together asks several slots at once"
    return text


def report(table: Table, results: list[Result], words: int) -> list[str]:
    lines, total, expected, cut = [], 0, 0.0, False
    for result in sorted(results, key=lambda r: r.expected):
        family = table.family(result.aims[0].thunk) \
            if result.hits and len(result.aims) == 1 else []
        expected += result.expected
        total += sum(hit.count for hit in result.hits)
        shown = []
        for hit in result.hits:
            if len(result.aims) > 1:
                shown.append(f"  {hit.word}: fits all {len(result.aims)}")
            for thunk, name in hit.names:
                shown.append(
                    f"  {'  ' if len(result.aims) > 1 else ''}"
                    f"{thunk_bounds.chances(table, thunk):>6}  "
                    f"{thunk.target:#010x}  {name}"
                    f"   (now {order.split(thunk.name).head}"
                    + ("" if len(result.aims) > 1 else _family(table, name, family))
                    + ")")
            if len(shown) >= SHOWN:
                break
        lines += shown
        more = len(result.hits) - result.hits.index(hit) - 1 if result.hits else 0
        if more:
            cut = True
            lines.append(f"  ... {more} more word(s) for {result.aims[0].thunk.name}")
    if cut:
        lines.append("  every hit: " + order.write_hits("words", [
            [len(result.aims), len(result.aims), f"{thunk.target:#010x}", name]
            for result in results for hit in result.hits for thunk, name in hit.names]))
    tried = sum(r.tried for r in results)
    what = f"{len(results)} function(s)" if all(len(r.aims) == 1 for r in results) \
        else f"{len(results)} group(s) of {sum(len(r.aims) for r in results)} functions"
    return [f"{words:,} word(s) on {what}: {tried:,} names tried", *lines,
            verdict(total, expected, words)]


def run(table: Table, *, source: str, owner: str = "", unit: str = "", functions=(),
        patterns=(), changes: int = 0, together: bool = False) -> list[str]:
    patterns = tuple(check_pattern(p) for p in patterns) or (PLAIN,)
    if functions:
        found = {aim.thunk.index: aim for spec in functions
                 for aim in select(table, spec)}
        aims = list(found.values())
    else:
        aims = [Aim(t) for t in table.judged if nameable(t)
                and (not owner or order.owner(t.name) == owner)
                and (not unit or t.unit == unit)]
        if not aims:
            raise SystemExit(f"thunk-order: {owner or unit} has no function whose "
                             "name a word could replace")
        judged = len(aims)
        aims = [aim for aim in aims if not table.fits(aim.thunk)]
        if not aims:
            return [f"{owner or unit}: all {judged} names fit; nothing to search"]
    words, strange = read_words(source)
    if not words:
        raise SystemExit(f"thunk-order: no identifier in {source}")
    sets = [[aim] for aim in aims] if not together else \
        [aims] if functions else related(table, aims)
    if not sets:
        return [f"{owner or unit}: no function out of place has an overload or "
                "an override; search without --together"]
    results = [search(table, group, words, patterns, changes) for group in sets]
    lines = report(table, results, len(words))
    if strange:
        lines.append(f"  {strange} line(s) of the list are no identifier")
    still = sum(1 for aim in aims
                if order.signature(order.split(aim.thunk.name).type) is None)
    if changes and still:
        lines.append(f"  {still} function(s) have types the reader does not vary: "
                     "tried with their own signature only")
    return lines
