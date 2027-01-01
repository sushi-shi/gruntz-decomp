"""gruntz.sibling.tables - one table per build: every retail function's fate.

A row is a dict with `s` (status) and, where known, `a` (the RVA in that
build):

  same        the retail bytes occur unchanged (link-filled fields masked);
              `n` counts the occurrences
  short       too few fixed bytes; not compared
  same-shape  the same instructions with other numbers in them
  same-mix    other instructions of the same mnemonics
  changed     other mnemonics
  unplaced    a Gruntz build holds no copy and no counterpart could be placed
  absent      the same for a build of another game

The three in the middle carry `size`, the instruction counts `na`/`nb`,
`differ` (instructions without a partner), `nums` ([kind, retail's, there,
how often] for each number that differs between partners), `kind` and `words`
(`shape.reading`), and how the counterpart was found: `how` and `conf`.

Three ways find a counterpart. `gruntz.sibling.search` looks for the shape of
the code, in every build. A Gruntz build keeps the link order, so the nearest
unchanged neighbours on both sides bound a gap in both images, and the
function starts inside the two gaps are paired in order, with the resemblance
of the code deciding where the counts differ. What is then still missing is
looked for by content.

Tables are cached in build/sibling/, keyed by the build's sha256 and by a
digest of the retail image, the labelled extents and VERSION.
"""

from __future__ import annotations

import hashlib
import json
import sys
from bisect import bisect_left, bisect_right
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from multiprocessing import get_context
from pathlib import Path
from typing import Callable, NamedTuple

from gruntz.core.paths import BUILD
from gruntz.sibling import search, shape
from gruntz.sibling.codes import Codes
from gruntz.sibling.functions import Function
from gruntz.sibling.image import Program
from gruntz.sibling.mask import (Pattern, find_all, image_mask, make_pattern,
                                 matches_at)

#: Bump when a change here, in image.py, codes.py, shape.py or search.py
#: alters a table.
VERSION = 5
CACHE = BUILD / "sibling"

SAME, SHORT, ABSENT, UNPLACED = "same", "short", "absent", "unplaced"
#: A counterpart that is not retail's bytes, from the nearest to the farthest.
SECOND = (shape.SAME_SHAPE, shape.SAME_MIX, shape.CHANGED)
DIFFERENT = (*SECOND, UNPLACED)

#: What a counterpart is worth as evidence, the most first. The kinds are those
#: of `shape.reading`: a second compile of one source, then another revision,
#: then the same code around another layout.
WORTH = ("swap", "order", "registers", "mixed", "revision", "layout")

#: A duplicated body is resolved by its neighbours; this many hits are kept.
HIT_LIMIT = 64
#: A counterpart chosen by resemblance alone must reach this difflib ratio.
MIN_RATIO = 0.5
#: Inside a bounded gap the order of the starts is evidence too: a pair needs
#: only this ratio, and is sought this many places off the diagonal.
ALIGN_FLOOR = 0.3
ALIGN_BAND = 8
#: Without a bounding gap, candidate starts are taken this close to the
#: address a neighbour predicts.
NEAR = 0x400


def retail_pattern(ref: Program, fn: Function) -> Pattern:
    body = ref.body(fn.rva, fn.size)
    return make_pattern(body, image_mask(body, fn.rva, ref.code_range,
                                         ref.absolute_range))


def retail_patterns(ref: Program, functions: list[Function]) -> list[Pattern]:
    return [retail_pattern(ref, fn) for fn in functions]


# -- correspondence ---------------------------------------------------------

def correspond(rvas: list[int], patterns: list[Pattern], text: bytes,
               text_rva: int, limit: int = HIT_LIMIT):
    """(hits, anchors, weak) for functions listed in ascending rva.

    hits[k]   where function k's pattern occurs in `text` (RVAs)
    anchors   {k: rva} for a function whose place is certain: a single hit,
              or the one of several hits a certain neighbour predicts
    weak      {k: rva} for a function too short to search whose bytes do sit
              where a neighbour predicts; never used to place anything else
    """
    hits = [[text_rva + h for h in find_all(text, p, limit)] if p.comparable
            else [] for p in patterns]
    certain = {k: h[0] for k, h in enumerate(hits) if len(h) == 1}
    order = sorted(certain)

    def predictions(k: int):
        i = bisect_left(order, k)
        for j in (i - 1, i):
            if 0 <= j < len(order):
                n = order[j]
                yield certain[n] + rvas[k] - rvas[n]

    anchors, weak = dict(certain), {}
    for k, pattern in enumerate(patterns):
        if k in certain:
            continue
        for guess in predictions(k):
            if pattern.comparable:
                if guess in hits[k]:
                    anchors[k] = guess
                    break
            elif matches_at(text, guess - text_rva, pattern):
                weak[k] = guess
                break
    return hits, anchors, weak


class Gap(NamedTuple):
    """What bounds a run of unplaced functions: the nearest certain neighbour
    on each side as (retail rva, sibling rva), or None at an end of the list."""
    before: tuple[int, int] | None
    after: tuple[int, int] | None

    def predict(self, rva: int) -> list[int]:
        """Where each existing neighbour says the function at `rva` is."""
        out = []
        if self.before:
            out.append(self.before[1] + rva - self.before[0])
        if self.after:
            out.append(self.after[1] - (self.after[0] - rva))
        return out

    @property
    def bounded(self) -> bool:
        """Both neighbours exist and still stand in retail's order, no
        further apart than twice their retail distance plus a page."""
        if not (self.before and self.after):
            return False
        retail = self.after[0] - self.before[0]
        sibling = self.after[1] - self.before[1]
        return 0 < sibling <= 2 * retail + 0x1000


def _between(starts: list[int], lo: int, hi: int) -> list[int]:
    return starts[bisect_right(starts, lo):bisect_left(starts, hi)]


def align(score: Callable[[int, int], float], m: int, n: int,
          floor: float = ALIGN_FLOOR, band: int = ALIGN_BAND) -> dict[int, int]:
    """{i: j}: the order-preserving pairing of m left items with n right
    items that maximises the summed (score - floor) over pairs scoring above
    `floor`. Only pairs within `band` places of the diagonal are scored."""
    best = [[0.0] * (n + 1) for _ in range(m + 1)]
    took = [[False] * (n + 1) for _ in range(m + 1)]
    for i in range(1, m + 1):
        for j in range(1, n + 1):
            value = max(best[i - 1][j], best[i][j - 1])
            if abs((i - 1) * n - (j - 1) * m) <= band * max(m, n):
                gain = score(i - 1, j - 1) - floor
                if gain > 0 and best[i - 1][j - 1] + gain > value:
                    value = best[i - 1][j - 1] + gain
                    took[i][j] = True
            best[i][j] = value
    pairs: dict[int, int] = {}
    i, j = m, n
    while i and j:
        if took[i][j]:
            pairs[i - 1] = j - 1
            i, j = i - 1, j - 1
        elif best[i - 1][j] >= best[i][j - 1]:
            i -= 1
        else:
            j -= 1
    return pairs


def place(targets: list[int], gap: Gap, retail_starts: list[int],
          sibling_starts: list[int], ratio: Callable[[int, int], float]
          ) -> dict[int, tuple[int | None, str]]:
    """{retail rva: (sibling rva, how)} for the unplaced functions of one gap.

    how is
      anchored  both neighbours predict the same known start;
      order     the gap holds as many starts on each side, and the pairs that
                resemble each other all sit at equal positions;
      similar   paired by resemblance, keeping the order of the starts (or,
                without a bounded gap, the best-resembling start near the
                predicted address);
      ``        no start qualifies (the rva maps to None).
    `ratio(retail rva, sibling rva)` scores one pair, 0..1.
    """
    out: dict[int, tuple[int | None, str]] = {}
    if not gap.bounded:
        for rva in targets:
            guesses = gap.predict(rva)
            near: set[int] = set()
            for guess in guesses:
                near.update(_between(sibling_starts, guess - NEAR - 1,
                                     guess + NEAR + 1))
            best, score = None, MIN_RATIO
            for start in sorted(near, key=lambda s: min(abs(s - g)
                                                        for g in guesses)):
                got = ratio(rva, start)
                if got > score:
                    best, score = start, got
            out[rva] = (best, "similar") if best is not None else (None, "")
        return out

    inside = _between(sibling_starts, gap.before[1], gap.after[1])
    known = set(inside)
    rest = []
    for rva in targets:
        low, high = gap.predict(rva)
        if low == high and low in known:
            out[rva] = (low, "anchored")
        else:
            rest.append(rva)
    if not rest:
        return out
    ours = _between(retail_starts, gap.before[0], gap.after[0])
    pairs = align(lambda i, j: ratio(ours[i], inside[j]),
                  len(ours), len(inside))
    in_step = len(ours) == len(inside) and all(i == j for i, j in pairs.items())
    for rva in rest:
        i = ours.index(rva) if rva in ours else None
        if i is None:
            out[rva] = (None, "")
        elif i in pairs:
            out[rva] = (inside[pairs[i]], "order" if in_step else "similar")
        elif in_step:
            out[rva] = (inside[i], "order")
        else:
            out[rva] = (None, "")
    return out


# -- one build ----------------------------------------------------------------

def second_version(row: dict) -> bool:
    """The row is another compiled version, not only another layout."""
    return row["s"] in SECOND and row["kind"] != "layout"


def layout_pairs(table: dict[int, dict]) -> set[tuple[str, int, int]]:
    """{(kind, retail's number, the build's)} of the functions that differ
    from retail by their class layout alone: what the layout explains."""
    return {(kind, left, right) for row in table.values()
            if row["s"] == shape.SAME_SHAPE and row["kind"] == "layout"
            for kind, left, right, _n in row["nums"] if kind != shape.FRAME}


def worth(row: dict) -> tuple:
    """Sorts the rows of one function, the best evidence first."""
    if row["s"] in SECOND:
        return (WORTH.index(row["kind"]), row["conf"] != search.SURE,
                row["differ"], sum(n for *_x, n in row["nums"]))
    return (len(WORTH) + (row["s"] != SAME),)


def _row(here: list, there: list, size: int, hit: search.Hit) -> dict:
    verdict = shape.compare(here, there)
    numbers = Counter((n.kind, n.left, n.right) for n in verdict.numbers)
    return {"s": verdict.cls, "a": hit.rva, "how": hit.how,
            "conf": hit.confidence, "size": size, "na": verdict.left,
            "nb": verdict.right, "differ": verdict.differ,
            "kind": verdict.kind, "words": verdict.words,
            "resized": sum(n.resized for n in verdict.numbers),
            "nums": [[*key, n] for key, n in numbers.most_common()]}


class Reference:
    """Retail's functions, decoded and indexed once for every build."""

    def __init__(self, ref: Program, functions: list[Function]):
        self.program, self.functions = ref, functions
        self.rvas = [f.rva for f in functions]
        self.patterns = retail_patterns(ref, functions)
        self.codes = Codes(ref, {f.rva: f.size for f in functions}, self.rvas)
        self.tokens = {rva: search.tokens(self.codes.insns(rva))
                       for rva in self.rvas}
        self.copies = Counter(self.tokens.values())
        self.content = search.ContentIndex(self.rvas, self.codes)
        self.starts = sorted(set(ref.starts()) | set(self.rvas))


def build_table(ref: Reference, sib: Program, family: str) -> dict[int, dict]:
    functions, patterns, rvas = ref.functions, ref.patterns, ref.rvas
    gruntz = family == "gruntz"
    hits, anchors, weak = correspond(rvas, patterns, sib.text, sib.text_rva)
    rows: dict[int, dict] = {}
    missing = []
    for k, fn in enumerate(functions):
        if not patterns[k].comparable:
            rows[fn.rva] = {"s": SHORT}
            if gruntz and k in weak:
                rows[fn.rva]["a"] = weak[k]
        elif hits[k]:
            rows[fn.rva] = {"s": SAME, "n": len(hits[k]),
                            "a": anchors.get(k, hits[k][0])}
            if k not in anchors:
                rows[fn.rva]["ambiguous"] = True
        else:
            missing.append(fn.rva)
    if not missing:
        return rows

    certain = {rvas[k]: a for k, a in anchors.items()}
    ours = ref.codes
    theirs = Codes(sib, {}, sorted(set(certain.values())))
    neighbours = search.Neighbours(certain)
    taken = {at for found in hits for at in found}

    def settle(found: dict[int, search.Hit]) -> None:
        for rva, hit in found.items():
            here = ours.insns(rva)
            if hit.how.startswith("shape"):
                # retail's instruction count states the extent
                there = theirs.read(hit.rva, 2 * ours.sizes[rva] + 64,
                                    len(here))
                size = there[-1].end - there[0].at
                theirs.sizes[hit.rva] = size
            there, size = theirs.code(hit.rva)
            rows[rva] = _row(here, there, size, hit)
            missing.remove(rva)

    settle(search.by_shape({rva: ref.tokens[rva] for rva in missing},
                           ref.copies, search.ShapeIndex(sib, theirs),
                           neighbours, taken))
    if gruntz:
        settle(_by_order(ref, list(missing), neighbours.anchors, sib, theirs))
    if missing:
        taken.update(row["a"] for row in rows.values() if "a" in row)
        settle(search.by_content(list(missing), ours, theirs, ref.content,
                                 search.ContentIndex(sib.starts(), theirs),
                                 neighbours, taken))
    for rva in missing:
        rows[rva] = {"s": UNPLACED if gruntz else ABSENT}
    return rows


def _by_order(ref: Reference, missing: list[int], certain: dict[int, int],
              sib: Program, theirs: Codes) -> dict[int, search.Hit]:
    """The counterparts the link order of a Gruntz build places."""
    order = sorted(certain)

    def ratio(a: int, b: int) -> float:
        left, right = ref.codes.insns(a), theirs.insns(b)
        if not left or not right or not 1 / 3 <= len(left) / len(right) <= 3:
            return 0.0
        return shape.ratio(left, right, ALIGN_FLOOR)

    gaps: dict[tuple, list[int]] = {}
    for rva in missing:
        i = bisect_left(order, rva)
        gaps.setdefault((order[i - 1] if i else None,
                         order[i] if i < len(order) else None), []).append(rva)
    out = {}
    for (before, after), members in gaps.items():
        gap = Gap((before, certain[before]) if before is not None else None,
                  (after, certain[after]) if after is not None else None)
        for rva, (start, how) in place(members, gap, ref.starts,
                                       sib.starts(), ratio).items():
            if start is not None:
                out[rva] = search.Hit(start, how, search.LIKELY
                                      if how == "similar" else search.SURE)
    return out


# -- cache --------------------------------------------------------------------

def reference_digest(ref: Program, functions: list[Function]) -> str:
    h = hashlib.sha256(f"{VERSION}:{ref.sha256}".encode())
    for fn in functions:
        h.update(f"{fn.rva:x}:{fn.size:x};".encode())
    return h.hexdigest()[:24]


def _cache_path(sha256: str) -> Path:
    return CACHE / f"table-{sha256[:16]}.json"


def _load_cached(sha256: str, digest: str) -> dict[int, dict] | None:
    try:
        doc = json.loads(_cache_path(sha256).read_text())
    except (OSError, ValueError):
        return None
    if doc.get("reference") != digest or doc.get("sha256") != sha256:
        return None
    return {int(k, 16): v for k, v in doc["rows"].items()}


def _store(sha256: str, digest: str, rows: dict[int, dict]) -> None:
    CACHE.mkdir(parents=True, exist_ok=True)
    path = _cache_path(sha256)
    tmp = path.with_suffix(f".{sha256[16:24]}.tmp")
    tmp.write_text(json.dumps({
        "reference": digest, "sha256": sha256,
        "rows": {f"0x{rva:x}": row for rva, row in sorted(rows.items())}}))
    tmp.replace(path)


_WORK: Reference | None = None       # set before fork


def _compute(job: tuple[str, str, str]) -> tuple[str, dict[int, dict]]:
    key, path, family = job
    return key, build_table(_WORK, Program(path), family)


def load_tables(ref: Program, functions: list[Function],
                builds: list[tuple[str, Path, str, str]],
                jobs: int = 8, refresh: bool = False) -> dict[str, dict[int, dict]]:
    """{key: rows} for builds given as (key, path, family, sha256); computes
    and caches what is not cached for today's labels."""
    global _WORK
    digest = reference_digest(ref, functions)
    out: dict[str, dict[int, dict]] = {}
    todo = []
    for key, path, family, sha256 in builds:
        rows = None if refresh else _load_cached(sha256, digest)
        if rows is None:
            todo.append((key, str(path), family, sha256))
        else:
            out[key] = rows
    if todo:
        print(f"[sibling] comparing {len(functions)} functions with "
              f"{len(todo)} build(s) ...", file=sys.stderr)
        _WORK = Reference(ref, functions)
        sha_of = {key: sha256 for key, _p, _f, sha256 in todo}
        work = [(key, path, family) for key, path, family, _s in todo]
        if jobs > 1 and len(work) > 1:
            with ProcessPoolExecutor(max_workers=min(jobs, len(work)),
                                     mp_context=get_context("fork")) as pool:
                done = list(pool.map(_compute, work))
        else:
            done = [_compute(job) for job in work]
        _WORK = None
        for key, rows in done:
            _store(sha_of[key], digest, rows)
            out[key] = rows
    return {key: out[key] for key, *_ in builds}
