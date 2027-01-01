"""gruntz.names_in_front.search - which counts make a function exact.

What to try next and what to tell, from what is known: `Function`, pure. And
the run of it over a unit: `Search`.

A point is (so many names more in front, so many made more, the names of the
headers so much higher) than the function has in our unit. The code of a
function is a digest; only distinct ones are compared with retail. The back end
compares the low 16 bits of a key: the nine lowest against each other, the rest
against the keys of other names (docs/vc5/names-in-front.md). So 512 counts in
a row are a window, and 22 further windows stand for the other 127.

    1  each kind of count alone: 120 counts of our window, and one of the others.
       A function that none of them changes is done: the counts are not its
       problem.
    2  every count of our window, for a kind that changes it there
    3  nothing exact yet: the counts that gave other code inside the window in
       each window that gave other code, then every code that one kind gives
       with every code that another gives
    4  an exact point: the whole windows around it, which shows the runs and
       lets the told counts stand in their middle

The third kind is never told. Names of headers have no count of their own: they
stand anywhere in front of the function, and a name that comes or goes moves
those behind it. Where the function looks at one, step 4 says how far they
can move until the row does not fit any more.
"""

from __future__ import annotations

import itertools
import sys
import time
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field

from gruntz.names_in_front import table
from gruntz.names_in_front.compiler import Count
from gruntz.names_in_front.table import EXACT, PERIOD, SCREEN, WINDOWS

Point = tuple[int, int, int]
NAMES, MADE, HEADERS = range(3)
OURS: Point = (0, 0, 0)
#: One count of every window but ours.
FAR = [PERIOD * number for number in WINDOWS]
#: The most points of one part of step 3 for one function.
PRODUCTS = 400
#: Seconds between two lines about one round.
PAUSE = 20


def line(kind: int, at: Point, counts) -> list[Point]:
    """The points that differ from `at` in one kind of count."""
    return [(*at[:kind], n, *at[kind + 1:]) for n in counts]


def window(kind: int, number: int) -> range:
    """The counts of the window that holds this one. Names come to the headers
    and go from them, so theirs has our own count in the middle."""
    half = PERIOD // 2 if kind == HEADERS else 0
    first = number - (number + half) % PERIOD
    return range(first, first + PERIOD)


def screen(kind: int) -> list[int]:
    """Step 1."""
    first = window(kind, 0)[0]
    return sorted({0, *(first + n for n in SCREEN), *(FAR if kind != HEADERS else ()),
                   *(range(-32, 32) if kind == HEADERS else ())})


@dataclass
class Function:
    count: Count                                        # as it is in our unit
    points: dict[Point, str] = field(default_factory=dict)      # point -> digest
    scores: dict[str, float] = field(default_factory=dict)      # digest -> percent

    @property
    def kinds(self) -> tuple[int, ...]:
        """What can be told. A function without a name of its own has no count
        in front."""
        return (NAMES, MADE) if self.count.names else (MADE,)

    def told(self, point: Point) -> Count:
        return Count(self.count.names and self.count.names + point[NAMES],
                     self.count.made + point[MADE], point[HEADERS])

    def _missing(self, points: list[Point]) -> list[Point]:
        return [point for point in points if point not in self.points]

    def codes(self, kind: int, at: Point = OURS, counts=None) -> dict[str, list[int]]:
        """{digest: counts of this kind}, where the others are those of `at`."""
        found: dict[str, list[int]] = {}
        for point, digest in sorted(self.points.items()):
            if all(point[k] == at[k] for k in (NAMES, MADE, HEADERS) if k != kind) \
                    and (counts is None or point[kind] in counts):
                found.setdefault(digest, []).append(point[kind])
        return found

    def moves(self, kind: int, at: Point = OURS, counts=None) -> bool:
        return len(self.codes(kind, at, counts)) > 1

    def exact(self, kind: int, at: Point, counts=None) -> list[int]:
        """The counts of this kind that make it exact, the others as in `at`."""
        return sorted(n for digest, found in self.codes(kind, at, counts).items()
                      if self.scores.get(digest, 0.0) >= EXACT for n in found)

    def unscored(self) -> dict[str, Point]:
        """{digest: the first point that gives it} of the codes not compared."""
        found: dict[str, Point] = {}
        for point, digest in sorted(self.points.items()):
            if digest not in self.scores:
                found.setdefault(digest, point)
        return found

    def start(self) -> Point | None:
        """An exact point that can be told: with one kind of count changed if
        that is enough, in our window if that is enough."""
        for near in (True, False):
            for kind in self.kinds:
                if fits := self.exact(kind, OURS, window(kind, 0) if near else None):
                    number = table.middle(table.longest(fits)) if near else fits[0]
                    return line(kind, OURS, [number])[0]
        both = [point for point, digest in self.points.items()
                if not point[HEADERS] and self.scores.get(digest, 0.0) >= EXACT]
        return min(both, key=lambda point: (sum(point), point), default=None)

    def settled(self) -> Point | None:
        """The point to tell: from the start to the middle of the run of names
        that fit there, then to the middle of the run of made ones that fit
        with that. A count that is ours already stays."""
        point = self.start()
        for kind in (NAMES, MADE) if point else ():
            if point[kind] and point in self.points:
                fits = self.exact(kind, point, window(kind, point[kind]))
                point = line(kind, point, [table.middle(table.around(point[kind], fits))])[0]
        return point

    def _base(self) -> list[Point]:
        return self._missing([point for kind in self.kinds
                              for point in line(kind, OURS, screen(kind))])

    def _ours(self) -> list[Point]:
        return self._missing([point for kind in self.kinds
                              if self.moves(kind, OURS, window(kind, 0))
                              for point in line(kind, OURS, window(kind, 0))])

    def _windows(self) -> list[Point]:
        """Every code of our window, looked for in the windows that gave others."""
        found = []
        for kind in self.kinds:
            inside = [counts[0] for counts in self.codes(kind, OURS, window(kind, 0)).values()]
            others = [counts[0] for counts in self.codes(kind, OURS, {0, *FAR}).values()]
            found += line(kind, OURS, [far + near for far in others for near in inside][:PRODUCTS])
        return self._missing(found)

    def _products(self) -> list[Point]:
        """Every code of the one kind with every code of the other."""
        if len(self.kinds) < 2:
            return []
        plain = self.points[OURS]
        names, made = ([counts[0] for digest, counts in self.codes(kind).items()
                        if digest != plain] for kind in (NAMES, MADE))
        return self._missing([(n, m, 0) for n, m in itertools.product(names, made)][:PRODUCTS])

    def _around(self) -> list[Point]:
        """What is missing around the point to tell. A kind that changes
        nothing beside our own count may do so there."""
        point = self.settled()
        for kind in (*self.kinds, HEADERS):
            counts = window(kind, point[kind]) if self.tells(kind, point) else screen(kind)
            if points := self._missing(line(kind, point, counts)):
                return points
        return []

    def tells(self, kind: int, point: Point) -> bool:
        """Whether a row has to say this kind: where it is not ours, or where
        another would change the function."""
        return bool(point[kind] or self.moves(kind) or self.moves(kind, point))

    def wanted(self) -> list[Point]:
        """The points to try next; none when nothing is left to learn from the
        codes compared so far."""
        if points := self._base() or self._ours():
            return points
        if self.unscored():
            return []
        if self.start() is not None:
            return self._around()
        return self._windows() or self._products()

    def without(self) -> float:
        return self.scores[self.points[OURS]]

    def _tellable(self) -> dict[Point, str]:
        return {point: digest for point, digest in self.points.items() if not point[HEADERS]}

    def changes(self) -> bool:
        """Whether any count gives other code than ours."""
        return len(set(self._tellable().values())) > 1

    def best(self) -> tuple[float, Point]:
        """The best score, and the point nearest to ours that gives it."""
        scores = {point: self.scores[digest] for point, digest in self._tellable().items()}
        most = max(scores.values())
        return most, min((point for point, score in scores.items() if score >= most - table.EPS),
                         key=lambda point: (sum(point), point))


def row(rva: int, unit: str, name: str, function: Function) -> table.Row | None:
    """What the table says for the function; None when it needs no row or none
    helps."""
    point = function.settled()
    if point is None or function.without() >= EXACT:
        return None
    tell = function.told(point)
    told, fits = [0, 0], [None, None, None]
    for kind in (*function.kinds, HEADERS):
        if function.tells(kind, point):
            ours = tell[kind] - point[kind]
            first, last = table.around(point[kind], function.exact(
                kind, point, window(kind, point[kind])))
            fits[kind] = (ours + first, ours + last)
            if kind != HEADERS:
                told[kind] = tell[kind]
    return table.Row(rva, unit, name, Count(*told), *fits, function.without())


# --------------------------------------------------------------------------- #
# the run over a unit
# --------------------------------------------------------------------------- #
class Search:
    """Units tried with other counts. What is found is saved as it comes in
    build/told/trial/<unit>.json: a search that is stopped goes on from there,
    as long as the unit's source, headers, flags and retail object are the
    same. `tell` gets a line for each round of trials as it begins."""

    def __init__(self, jobs: int, tell=lambda line: None):
        self.jobs, self.tell = jobs, tell
        self.pool: ProcessPoolExecutor | None = None

    def __enter__(self) -> "Search":
        self.pool = ProcessPoolExecutor(self.jobs)
        return self

    def __exit__(self, *_exc) -> None:
        self.pool.shutdown(cancel_futures=True)

    def unit(self, unit: str, more: dict[str, list[Point]] | None = None) -> dict[str, Function]:
        """Every function of the unit that is below 100 without a row, tried
        until nothing is left to learn. With `more` only these points."""
        from gruntz.names_in_front import trial
        key = trial.key(unit)
        functions = loaded(trial.saved(unit), key)
        if functions is not None and not self._next(functions, more):
            return functions
        with trial.front(unit) as front:
            if functions is None:
                functions = self._begin(front)
            self._save(unit, key, functions)
            while points := self._next(functions, more):
                self._try(front, functions, points)
                self._save(unit, key, functions)
        return functions

    def _begin(self, front) -> dict[str, Function]:
        from gruntz.names_in_front import trial
        names = sorted(front.counts)
        codes, scores = self.pool.submit(trial.scored, (front, {}, names)).result()
        below = [name for name, pct in scores.items() if pct < EXACT]
        for name in sorted(set(below) - front.counts.keys()):
            print(f"{front.unit}: the back end has no function {name}", file=sys.stderr)
        return {name: Function(front.counts[name], {OURS: codes[name]},
                               {codes[name]: scores[name]})
                for name in below if name in front.counts}

    @staticmethod
    def _next(functions: dict[str, Function], more) -> dict[str, list[Point]]:
        """{function: points to try or to compare}."""
        found = {}
        for name, function in functions.items():
            points = function.wanted() if more is None else \
                [p for p in more.get(name, []) if p not in function.points]
            if points := points or list(function.unscored().values()):
                found[name] = points
        return found

    def _try(self, front, functions: dict[str, Function],
             points: dict[str, list[Point]]) -> None:
        """One compile tries one point of each function: what one function is
        told changes no other. A known point is one to be compared."""
        from gruntz.names_in_front import trial
        tasks: dict[bool, list[dict[str, Point]]] = {True: [], False: []}
        for name, wanted in points.items():
            rounds = tasks[wanted[0] in functions[name].points]
            for number, point in enumerate(wanted):
                if number == len(rounds):
                    rounds.append({})
                rounds[number][name] = point
        def work(rounds):
            return [(front, {name: functions[name].told(point) for name, point in told.items()},
                     list(told)) for told in rounds]
        for kind, rounds in tasks.items():
            if rounds:
                self.tell(f"{front.unit}: {len(rounds)} "
                          + ("codes compared with retail" if kind else "counts tried")
                          + f" for {len(rounds[0])} function(s)")
        started = said = time.monotonic()
        for number, (told, codes) in enumerate(
                zip(tasks[False], self.pool.map(trial.digests, work(tasks[False]))), 1):
            if time.monotonic() - said > PAUSE:
                said = time.monotonic()
                self.tell(f"{front.unit}: {number} of {len(tasks[False])} after "
                          f"{said - started:.0f} s")
            for name, point in told.items():
                functions[name].points[point] = codes[name]
        for told, (codes, scores) in zip(tasks[True], self.pool.map(trial.scored, work(tasks[True]))):
            for name, point in told.items():
                function = functions[name]
                if codes[name] != function.points[point]:
                    raise RuntimeError(f"{front.unit}: {name} is not the same twice with {point}")
                function.scores[codes[name]] = scores.get(name, 0.0)

    @staticmethod
    def _save(unit: str, key: str, functions: dict[str, Function]) -> None:
        from gruntz.names_in_front import trial
        trial.save(unit, {"key": key, "functions": {
            name: {"count": list(f.count), "scores": f.scores,
                   "points": [[*point, digest] for point, digest in sorted(f.points.items())]}
            for name, f in functions.items()}})


def loaded(data: dict | None, key: str | None) -> dict[str, Function] | None:
    """What was saved, if it is of this key (None: of any)."""
    if data is None or key not in (None, data.get("key")):
        return None
    return {name: Function(Count(*f["count"]), {tuple(point): digest for *point, digest in f["points"]},
                           dict(f["scores"]))
            for name, f in data["functions"].items()}
