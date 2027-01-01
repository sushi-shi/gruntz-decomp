"""gruntz.verify.ledger_locals - which local variable is which after an edit.

The key of a bare-number row ends with the local variable or parameter that
receives the number:

    value:c:Play.cpp@S@CPlay@F@Scroll#I#@delta/via:UNARY_OPERATOR
    ----- function ---------------------- local -- site ---------

A local's name is a word like any other, so the word rules of ledger_renames
would pair a local that was removed with an unrelated new one. Here the two
versions of the function's own text decide. They are laid side by side with
every name that could have changed blanked out, and `a` has become `b` when
most places of `a` hold `b` now and most places of `b` held `a`. Two locals
that exchanged their names are followed, and a local that is gone has no
successor.

    moves(old_rows, fresh, renames)   ({new key: old row}, settled old keys)

A settled key has been decided here: its row goes where `moves` says or
nowhere, never to the row that has its key now.
"""

from __future__ import annotations

import re
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from functools import lru_cache
from typing import NamedTuple

from gruntz.core import cxx

_KEY = re.compile(r"(?P<function>[^:]+:c:.*@F@(?P<name>~?\w+)#(?:.*#)?(?:\d+|S)?@)"
                  r"(?P<local>\w+)(?P<site>/via:.*)?$")
_FILE = re.compile(r"^c:[^@]*@")
#: what stands for a name that may have changed
BLANK = "\0"
#: two stretches of more tokens than this are not compared token by token
LARGEST = 4_000_000


class Local(NamedTuple):
    kind: str                  # `value`, `operand(<)`
    function: str              # `c:Play.cpp@S@CPlay@F@Scroll#I#@`
    name: str                  # the function's own name
    local: str
    site: str                  # the operations between the number and the local


def read(key: str) -> Local | None:
    match = _KEY.match(key)
    if not match:
        return None
    kind, function = match["function"].split(":", 1)
    return Local(kind, function, match["name"], match["local"], match["site"] or "")


def definitions(tokens: list[str], name: str) -> list[str]:
    """Parameters and body of every function called `name`, one after the
    other."""
    plain = name.lstrip("~")
    out: list[str] = []

    def closing(at: int, opens: str, closes: str) -> int:
        depth = 0
        for index in range(at, len(tokens)):
            depth += (tokens[index] == opens) - (tokens[index] == closes)
            if depth == 0:
                return index
        return len(tokens)
    at = 0
    while at < len(tokens) - 1:
        at += 1
        if tokens[at] != "(" or tokens[at - 1] != plain or \
                (at > 1 and tokens[at - 2] == "~") != name.startswith("~"):
            continue
        end = closing(at, "(", ")") + 1
        while end < len(tokens) and tokens[end] == "const":
            end += 1
        if end < len(tokens) and tokens[end] == ":":       # base and member list
            while end < len(tokens) and tokens[end] not in ("{", ";"):
                end = closing(end, "(", ")") + 1 if tokens[end] == "(" else end + 1
        if end >= len(tokens) or tokens[end] != "{":
            continue
        end = closing(end, "{", "}") + 1
        out += tokens[at:end]
        at = end - 1
    return out


def _statements(tokens: list[str]) -> list[tuple[int, int]]:
    spans, start = [], 0
    for index, token in enumerate(tokens, 1):
        if token in (";", "{", "}"):
            spans.append((start, index))
            start = index
    return [*spans, (start, len(tokens))] if start < len(tokens) else spans


def _places(old: list[str], new: list[str]):
    """Pairs of indices of the same place in two token lists: statement by
    statement, and token by token where the statements differ."""
    ours, theirs = _statements(old), _statements(new)
    matcher = SequenceMatcher(None, [tuple(old[a:b]) for a, b in ours],
                              [tuple(new[a:b]) for a, b in theirs], autojunk=False)
    for tag, i1, i2, j1, j2 in matcher.get_opcodes():
        if tag == "equal":
            for one, two in zip(ours[i1:i2], theirs[j1:j2]):
                yield from zip(range(*one), range(*two))
        elif tag == "replace":
            a, b = ours[i1][0], ours[i2 - 1][1]
            c, d = theirs[j1][0], theirs[j2 - 1][1]
            if (b - a) * (d - c) > LARGEST:
                continue
            inner = SequenceMatcher(None, old[a:b], new[c:d], autojunk=False)
            for start, other, size in inner.get_matching_blocks():
                yield from zip(range(a + start, a + start + size),
                               range(c + other, c + other + size))


def _votes(old: list[str], new: list[str], blank_old: set[str], blank_new: set[str],
           found: dict[str, str]) -> dict[str, Counter]:
    """{old name: {new name: places}} of the blanked names, with the pairs
    already `found` as landmarks."""
    marks = {name: f"{BLANK}{index}" for index, name in enumerate(found.values())}
    ours = [marks[found[t]] if t in found else BLANK if t in blank_old else t
            for t in old]
    theirs = [marks.get(t, BLANK if t in blank_new else t) for t in new]
    votes: dict[str, Counter] = defaultdict(Counter)
    for one, two in _places(ours, theirs):
        if ours[one] == BLANK == theirs[two]:
            votes[old[one]][new[two]] += 1
    return votes


def successors(old: list[str], new: list[str], unsure_old: set[str],
               unsure_new: set[str]) -> dict[str, list[str]]:
    """{name in `old`: what it can be called in `new`, the likeliest first}.

    Names that only one side has can have changed. A name both sides have is
    the same local on both, unless it is one of the `unsure` (its row differs)
    and two thirds of its places agree on another."""
    before, after = Counter(old), Counter(new)
    only_old = {t for t in before if t not in after and cxx.is_identifier(t)}
    only_new = {t for t in after if t not in before and cxx.is_identifier(t)}

    def matched(votes: dict[str, Counter], times: int, of: int) -> dict[str, list[str]]:
        """The partners with more than `of`/`times` of both names' places."""
        return {name: [partner for partner, count in partners.most_common()
                       if times * count > of * max(before[name], after[partner])]
                for name, partners in votes.items()}
    found: dict[str, str] = {}
    votes = _votes(old, new, only_old | unsure_old, only_new | unsure_new, {})
    likely = matched(votes, 3, 1)
    for name, partners in matched(votes, 3, 2).items():
        if partners and partners[0] != name and (name in after or partners[0] in before):
            found[name] = partners[0]
    while True:
        votes = _votes(old, new, only_old, only_new, found)
        sure = {name: partners[0] for name, partners in matched(votes, 2, 1).items()
                if partners}
        if not sure:
            break
        found.update(sure)
        only_old, only_new = only_old - set(sure), only_new - set(sure.values())
    taken = set(found.values())
    out = {name: [partner, *(other for other in likely.get(name, ())
                             if other not in taken)]
           for name, partner in found.items()}
    for name, partners in matched(votes, 3, 1).items():
        # a third of the places is little: both comparisons have to say so
        if partners := [partner for partner in partners if partner in likely.get(name, ())]:
            out[name] = partners
    return out


def _homes(function: str, heads: dict[str, list], renames, skeleton) -> list[str]:
    """What the function's key prefix can be in the tree now: under its name or
    the name it was given, with other parameter types, or in another file."""
    def anywhere(text: str) -> str:
        return _FILE.sub("c:@", text)
    for shape in (str, skeleton, anywhere):
        if shape is None:
            continue
        later = renames.later(shape(function))
        near = {head: later[shape(head)] for head in heads if shape(head) in later}
        if near:
            return sorted(near)
    return []


def _likeness(old: list[str], new: list[str]) -> float:
    return 2 * sum(1 for _pair in _places(old, new)) / (len(old) + len(new) or 1)


def moves(old_rows: dict[str, dict], fresh: dict[str, dict], renames, skeleton=None,
          facts=("values", "sites")) -> tuple[dict[str, dict], set[str]]:
    def functions(rows: dict[str, dict]) -> dict[str, list]:
        out = defaultdict(list)
        for key, row in rows.items():
            if (local := read(key)) is not None:
                out[local.function].append((local, key, row))
        return out

    def same(key: str) -> bool:
        return key in fresh and key in old_rows and all(
            str(old_rows[key].get(f, "")) == str(fresh[key].get(f, "")) for f in facts)
    pairs: dict[str, dict] = {}
    settled: set[str] = set()
    if renames.before is None:
        return pairs, settled              # no earlier text to read
    before = lru_cache(maxsize=None)(lambda path: cxx.tokens(renames.before(path)))
    now = lru_cache(maxsize=None)(lambda path: cxx.tokens(renames.now(path)))
    heads = functions(fresh)
    for function, rows in functions(old_rows).items():
        if all(same(key) for _local, key, _row in rows) \
                and len(heads.get(function, ())) == len(rows):
            continue
        old = definitions(before(rows[0][2]["owner"]), rows[0][0].name)
        texts = {home: definitions(now(heads[home][0][2]["owner"]), heads[home][0][0].name)
                 for home in _homes(function, heads, renames, skeleton)} if old else {}
        texts = {home: text for home, text in texts.items() if text}
        if not texts:
            continue
        # another function can have the name now: the text says which is this one
        home = next(iter(texts)) if len(texts) == 1 else \
            max(texts, key=lambda home: _likeness(old, texts[home]))
        new, theirs = texts[home], heads[home]
        unsure = {local.local for local, key, _row in rows if not same(key)}
        unsure_now = {local.local for local, key, _row in theirs if not same(key)}
        found = successors(old, new, unsure, unsure_now)
        gained = {names[0] for names in found.values()}
        present = set(new)
        for local, key, row in rows:
            if key in renames.texts or local.local not in old:
                continue               # said by hand, or written by a macro
            names = found.get(local.local) or (
                [local.local] if local.local in present - gained else [])
            settled.add(key)
            places = [f"{local.kind}:{home}{name}{local.site}" for name in names]
            place = next((p for p in places if p in fresh), None)
            if place is not None and place not in pairs:
                pairs[place] = row
    # a row that stays where it was is no rename
    for key in [key for key, row in pairs.items() if old_rows.get(key) is row]:
        del pairs[key]
        settled.discard(key)
    return pairs, settled
