"""gruntz.sibling.search - find a function in a build by the shape of its code.

Two searches, both for functions whose bytes do not occur unchanged:

  by shape    the same tokens from the first instruction to the last, at any
              place where a function can start;
  by content  the start whose code shares the most rare runs of tokens, taken
              when no other function of retail resembles it more.

Neither needs a symbol or an order of the link, so they also work in a game
that was linked from the same library objects in another order. Chance hits are
kept out by length, by uniqueness in the build and in retail, and by the
neighbours: inside one object of a library the functions keep their distance,
so a neighbour already found says where this one should be.
"""

from __future__ import annotations

from bisect import bisect_left
from collections import Counter, defaultdict
from typing import Iterable, NamedTuple

from gruntz.sibling import shape
from gruntz.sibling.codes import Codes
from gruntz.sibling.image import Program, ends_a_function

#: A function of fewer instructions is never looked for by shape or content.
MIN_INSTRUCTIONS = 12
#: A shape found once and with no neighbour to confirm it needs this many.
ALONE = 24
#: This long, a shape found once is as good as one a neighbour confirms.
LONG = 60

#: Tokens that select the candidate starts of a shape.
HEAD = 6
#: Tokens in a run, and in how many starts of a build a run may occur.
RUN, COMMON = 4, 24
#: Least resemblance of a partner found by content: beside a neighbour, alone.
BESIDE_RATIO, ALONE_RATIO = 0.4, 0.65
#: A partner found alone must be this much better than the next one.
MARGIN = 0.15

#: A neighbour speaks for functions this close to it in retail.
REACH = 0x3000

SURE, LIKELY = "sure", "likely"


class Hit(NamedTuple):
    rva: int
    how: str            # shape, content; with "beside" when a neighbour agrees
    confidence: str


class Neighbours:
    """Places already certain: {retail rva: sibling rva}."""

    def __init__(self, anchors: dict[int, int]):
        self.anchors = dict(anchors)
        self._order = sorted(self.anchors)

    def add(self, more: dict[int, int]) -> None:
        self.anchors.update(more)
        self._order = sorted(self.anchors)

    def near(self, rva: int, each: int = 3) -> list[int]:
        """The nearest certain functions on both sides, within REACH."""
        i = bisect_left(self._order, rva)
        around = self._order[max(i - each, 0):i] + [
            r for r in self._order[i:i + each + 1] if r != rva][:each]
        return [r for r in around if abs(r - rva) <= REACH]

    def agree(self, rva: int, start: int) -> bool:
        """True when a neighbour stands about as far from `start` in the
        build as it stands from `rva` in retail, and on the same side."""
        for other in self.near(rva):
            retail = rva - other
            there = start - self.anchors[other]
            if retail * there > 0 and \
                    abs(retail - there) <= 0x40 + abs(retail) // 3:
                return True
        return False

    def predicted(self, rva: int) -> list[int]:
        return [self.anchors[other] + rva - other for other in self.near(rva)]


def tokens(insns) -> tuple[bytes, ...]:
    return tuple(x.token for x in insns)


class ShapeIndex:
    """Every place of a program where a function can start, by the tokens of
    its first instructions."""

    def __init__(self, prog: Program, codes: Codes):
        self.codes = codes
        self._heads: dict[tuple, list[int]] = defaultdict(list)
        base, text = prog.text_rva, prog.text
        places = set(prog.starts())
        places.update(base + off for off in range(-base % 16, len(text), 16)
                      if ends_a_function(text, off, prog.absolute_range))
        for rva in sorted(places):
            head = codes.read(rva, 15 * HEAD, HEAD)
            if len(head) == HEAD:
                self._heads[tokens(head)].append(rva)

    def find(self, wanted: tuple[bytes, ...]) -> list[int]:
        """Starts where exactly these tokens stand."""
        prog = self.codes.prog
        return [rva for rva in self._heads.get(wanted[:HEAD], ())
                if shape.stands_at(prog.text, rva - prog.text_rva, wanted)]


def by_shape(wanted: dict[int, tuple[bytes, ...]], copies: Counter,
             index: ShapeIndex, neighbours: Neighbours,
             taken: set[int] = frozenset()) -> dict[int, Hit]:
    """{retail rva: hit}. `wanted` gives the tokens of each function; `copies`
    counts the retail functions that have those tokens; `taken` are the places
    that hold another function's bytes."""
    hits = {rva: [p for p in index.find(toks) if p not in taken]
            for rva, toks in wanted.items() if len(toks) >= MIN_INSTRUCTIONS}
    out: dict[int, Hit] = {}

    def take(alone: bool) -> None:
        for rva, places in hits.items():
            if rva in out or not places:
                continue
            length = len(wanted[rva])
            beside = [p for p in places if neighbours.agree(rva, p)]
            if len(beside) == 1 or (beside and copies[wanted[rva]] > 1):
                # several equal bodies side by side: the nearest prediction
                guesses = neighbours.predicted(rva)
                best = min(beside, key=lambda p: min(abs(p - g)
                                                     for g in guesses))
                out[rva] = Hit(best, "shape, beside its neighbour", SURE)
            elif alone and len(places) == 1 and copies[wanted[rva]] == 1 \
                    and length >= ALONE:
                out[rva] = Hit(places[0], "shape, found once",
                               SURE if length >= LONG else LIKELY)

    # what a neighbour confirms first; what is found once then confirms more
    take(False)
    take(True)
    neighbours.add({rva: hit.rva for rva, hit in out.items()
                    if hit.confidence == SURE})
    take(False)
    return out


class ContentIndex:
    """The starts of a program by the runs of tokens in their code."""

    def __init__(self, starts: Iterable[int], codes: Codes):
        self._runs: dict[int, list[int]] = defaultdict(list)
        for rva in starts:
            for run in runs(codes.insns(rva)):
                self._runs[run].append(rva)

    def candidates(self, insns, limit: int = 4) -> list[int]:
        votes: Counter = Counter()
        for run in runs(insns):
            where = self._runs.get(run, ())
            if 0 < len(where) <= COMMON:
                for rva in where:
                    votes[rva] += 1.0 / len(where)
        return [rva for rva, _v in votes.most_common(limit)]


def runs(insns) -> set[int]:
    toks = [x.token for x in insns]
    return {hash(tuple(toks[i:i + RUN])) for i in range(len(toks) - RUN + 1)}


def by_content(missing: list[int], ours: Codes, theirs: Codes,
               here: ContentIndex, there: ContentIndex,
               neighbours: Neighbours, taken: set[int]) -> dict[int, Hit]:
    """{retail rva: hit} for functions with no copy and no equal shape.
    `here` indexes all of retail's functions, `there` the build's starts;
    `taken` are the starts that belong to another retail function."""
    scored: list[tuple[float, int, int, bool]] = []
    for rva in missing:
        left = ours.insns(rva)
        if len(left) < MIN_INSTRUCTIONS:
            continue
        for start in there.candidates(left):
            if start in taken:
                continue
            got = _resemblance(left, theirs.insns(start))
            if got >= BESIDE_RATIO:
                scored.append((got, rva, start, neighbours.agree(rva, start)))
    others: dict[tuple[str, int], list[float]] = defaultdict(list)
    for got, rva, start, _beside in scored:
        others["here", rva].append(got)
        others["there", start].append(got)

    def claimed_by_another(rva: int, start: int, got: float) -> bool:
        """Another function of retail is more like the code at `start`."""
        right = theirs.insns(start)
        return any(_resemblance(ours.insns(other), right) > got
                   for other in here.candidates(right) if other != rva)

    out: dict[int, Hit] = {}
    used: set[int] = set()
    # a partner beside a neighbour goes before a better one elsewhere
    for got, rva, start, beside in sorted(scored, key=lambda s: (-s[3], -s[0],
                                                                 s[1], s[2])):
        if rva in out or start in used:
            continue
        length = len(ours.insns(rva))
        if beside:
            sure = got >= 0.6 and length >= ALONE
            hit = Hit(start, "content, beside its neighbour",
                      SURE if sure else LIKELY)
        elif got >= ALONE_RATIO and length >= ALONE \
                and _clear(others["here", rva], got) \
                and _clear(others["there", start], got):
            sure = got >= 0.85 and length >= LONG
            hit = Hit(start, "content, found once", SURE if sure else LIKELY)
        else:
            continue
        if claimed_by_another(rva, start, got):
            continue
        out[rva] = hit
        used.add(start)
    return out


def _resemblance(left, right) -> float:
    if not left or not right or not 1 / 3 <= len(left) / len(right) <= 3:
        return 0.0
    return shape.ratio(left, right, BESIDE_RATIO)


def _clear(scores: list[float], got: float) -> bool:
    """`got` leaves every other score behind by MARGIN."""
    rest = sorted(scores, reverse=True)
    rest.remove(got)
    return not rest or got - rest[0] >= MARGIN
