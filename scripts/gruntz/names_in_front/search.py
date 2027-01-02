"""gruntz.names_in_front.search - which counts make a function exact.

What to try next and what to tell, from what is known: `Function`, pure. And
the run of it over a unit: `Search`.

A point is (so many names more in front, so many made more, the names of the
headers so much higher) than the function has in our unit. The code of a
function is a digest; only distinct ones are compared with retail. The back end
looks at the low 16 bits of a key: the lowest against each other, the rest
against the keys of other names (docs/vc5/names-in-front.md). So 512 counts in
a row are a window, and there are 128.

    1  so many names more in front of everything, each number below UNIFORM[0].
       Such a number moves every name of a function, as missing names would. A
       function that one makes exact is done. The number is told once for all
       functions of the unit that it makes exact (`groups`), and the same one in
       as many units as it fits (`levelled`). If the unit needs more than one,
       those up to UNIFORM[1] are tried as well
    2  each of the two counts alone: every one of our window, and one of every
       other
    3  nothing exact yet: the whole of each window that gave other code, and each
       count with which key 65,536 falls between two names of the function; then
       every code that one count gives with every code that the other gives
    4  nothing exact yet: the two counts moved together, as names in front of
       the function move them, again with the whole windows that give other code
    5  nothing exact yet: the same with the names in front, alone and together
       with the two counts, then every code of each of the three
    6  an exact point: the numbers of step 1 up to UNIFORM[1]. If none fits, the
       whole windows around the point, which shows the runs and lets the told
       counts stand in their middle
    7  where the function looks at names in front: which ones, one by one. Each
       that matters is told its key

Names of headers have no count of their own: they stand anywhere in front of
the function, each at its distance. The search moves them all together, a row
tells the keys of the few that matter.
"""

from __future__ import annotations

import itertools
import sys
import time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field

from gruntz.names_in_front import table
from gruntz.names_in_front.compiler import Count
from gruntz.names_in_front.table import EXACT, PERIOD, WINDOWS
from gruntz.tool import limits

Point = tuple[int, int, int]
NAMES, MADE, HEADERS = range(3)
OURS: Point = (0, 0, 0)
#: At each multiple of it a key starts again from 0 in a hash.
BOUNDARY = 0x10000
#: One count of every window but ours.
FAR = [PERIOD * number for number in range(1, WINDOWS)]
#: So far is the key of one name moved, to see whether it matters: to other
#: values of each of its bits.
MOVES = [sign * (1 << bit) for bit in range(13) for sign in (1, -1)]
#: So many numbers of names in front of everything are tried for every function;
#: and for one that is exact with other counts, or of a unit that needs several.
UNIFORM = (2048, 8192)
#: At most so many compiles for it.
UNIFORM_COMPILES = 512
#: No function has so many names; the next one is then in another file.
MOST_NAMES = 2000
#: The most points of one step for one function.
PRODUCTS = 4000
#: So many codes of one function are compared with retail: those that differ
#: from it in the fewest bytes. Most functions have fewer; a few have hundreds.
COMPARED = 48
#: Seconds between two lines about one round.
PAUSE = 20


def line(kind: int, at: Point, counts) -> list[Point]:
    """The points that differ from `at` in one kind of count."""
    return [(*at[:kind], n, *at[kind + 1:]) for n in counts]


def together(kinds: tuple[int, ...], counts) -> list[Point]:
    """The points at which these kinds of count are all so much more than ours."""
    return [tuple(n if kind in kinds else 0 for kind in (NAMES, MADE, HEADERS)) for n in counts]


def window(kind: int, number: int) -> range:
    """The counts of the window that holds this one. Names come to the headers
    and go from them, so theirs has our own count in the middle."""
    half = PERIOD // 2 if kind == HEADERS else 0
    first = number - (number + half) % PERIOD
    return range(first, first + PERIOD)


def alone(kind: int) -> list[int]:
    """One kind of count: our window, and one count of every other."""
    return [*window(kind, 0), *FAR]


@dataclass
class Function:
    count: Count                                        # as it is in our unit
    points: dict[Point, str] = field(default_factory=dict)      # point -> digest
    scores: dict[str, float] = field(default_factory=dict)      # digest -> percent
    apart: dict[str, int] = field(default_factory=dict)         # digest -> bytes unlike retail's
    #: The names in front that matter at `final`, with their keys; None until
    #: step 7 has looked.
    headers: tuple[tuple[str, int], ...] | None = None
    sayable: bool = True        # whether these keys give the code of `final`
    #: Where the names of the next function begin, of each kind: between `count`
    #: and there are the function's own.
    ends: tuple[int, int] = (0, 0)
    #: How many pairs of its operands a name orders, and temporaries alone.
    orders: tuple[int, int] | None = None
    #: The moves of every name together that make it exact, of those below
    #: `reach`.
    uniform: list[table.Run] = field(default_factory=list)
    reach: int = 0
    #: Its score today, where the search is older than what stands in front of it.
    now: float | None = None
    #: The move of the names in front that the functions of the unit agree on.
    agreed: int = 0

    @property
    def kinds(self) -> tuple[int, ...]:
        """What can be told. A function without a name of its own has no count
        in front."""
        return (NAMES, MADE) if self.count.names else (MADE,)

    @property
    def fitting(self) -> frozenset[int]:
        """The numbers of names more in front of everything that make it exact."""
        return frozenset(move for first, last in self.uniform
                         for move in range(first, last + 1)) - {0}

    def solved(self) -> bool:
        """Whether a row makes it exact, if the row can be said."""
        return bool(self.fitting) or self.settled() is not None

    def done(self) -> bool:
        """Whether a search has nothing left to do for it beside `wanted`."""
        if self.fitting:
            return True
        tried = self.reach >= UNIFORM[self.settled() is not None] or not self.count.names
        return tried and self.headers is not None and (self.solved() or self.orders is not None)

    def told(self, point: Point) -> Count:
        return Count(self.count.names and self.count.names + point[NAMES],
                     self.count.made + point[MADE], shift=point[HEADERS])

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
        """{digest: the first point that gives it} of the codes that are to be
        compared and are not."""
        found: dict[str, Point] = {}
        for point, digest in sorted(self.points.items()):
            found.setdefault(digest, point)
        nearest = sorted(found, key=lambda digest: self.apart.get(digest, 0))[:COMPARED]
        return {digest: found[digest] for digest in found
                if digest not in self.scores and digest in nearest}

    def start(self) -> Point | None:
        """An exact point: with one count changed if that is enough, in our
        window if that is enough, and with the names in front where they are if
        that is enough."""
        for near in (True, False):
            for kind in self.kinds:
                if fits := self.exact(kind, OURS, window(kind, 0) if near else None):
                    number = table.middle(table.longest(fits)) if near else fits[0]
                    return line(kind, OURS, [number])[0]
        if self.agreed in self.exact(HEADERS, OURS):
            return 0, 0, self.agreed
        return min((point for point, digest in self.points.items()
                    if self.scores.get(digest, 0.0) >= EXACT), default=None,
                   key=lambda point: (point[HEADERS] != 0, sum(map(bool, point)),
                                      sum(map(abs, point)), point))

    def settled(self) -> Point | None:
        """The point to tell: from the start, for one kind of count after the
        other, to the middle of the run that fits there. A count that is ours
        already stays."""
        point = self.start()
        if point == (0, 0, self.agreed):
            return point
        for kind in (HEADERS, NAMES, MADE) if point else ():
            if point[kind] and point in self.points:
                fits = self.exact(kind, point, window(kind, point[kind]))
                point = line(kind, point, [table.middle(table.around(point[kind], fits))])[0]
        return point

    def _base(self) -> list[Point]:
        return self._missing([point for kind in self.kinds
                              for point in line(kind, OURS, alone(kind))])

    def _across(self, kinds: tuple[int, ...]) -> list[int]:
        """The counts at which some names of the function have passed the boundary
        and others have not. They are as many as it has names."""
        found: set[int] = set()
        for kind in set(kinds) & {NAMES, MADE}:
            first, end = self.count[kind], self.ends[kind]
            if first and end - first < MOST_NAMES:
                found.update(n for key in range(first, end + 1)
                             for n in [-key % BOUNDARY] if n)
        return sorted(found)

    def _moved(self, *kinds: int) -> list[Point]:
        """What is missing of a move of these kinds together: our window, one
        count of every other and those across the boundary, then the whole of
        each window that gave other code."""
        near = window(kinds[0], 0)
        if points := self._missing(together(kinds, [*near, *FAR, *self._across(kinds)])):
            return points
        far: dict[str, int] = {}
        for number in (0, *FAR):
            far.setdefault(self.points[together(kinds, [number])[0]], number)
        return self._missing(together(kinds, [n for number in far.values()
                                              for n in window(kinds[0], number)]))

    def _products(self, kinds) -> list[Point]:
        """Every code of each kind with every code of the others."""
        each = [sorted((counts[0] for counts in self.codes(kind).values()), key=abs)
                if kind in kinds else [0] for kind in (NAMES, MADE, HEADERS)]
        points = sorted(itertools.product(*each), key=lambda point: sum(map(bool, point)))
        return self._missing(points[:PRODUCTS])

    def _around(self) -> list[Point]:
        """What is missing around the point to tell. A kind that changes
        nothing beside our own count may do so there."""
        point = self.settled()
        for kind in (*self.kinds, HEADERS):
            counts = {*alone(kind), *window(kind, point[kind])}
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
        if self.fitting:
            return []
        if points := self._base():
            return points
        if self.unscored():
            return []
        if self.start() is not None:
            return self._around()
        steps = [lambda: [point for kind in self.kinds for point in self._moved(kind)],
                 lambda: self._products(self.kinds),
                 *([lambda: self._moved(NAMES, MADE)] if NAMES in self.kinds else []),
                 lambda: self._moved(HEADERS),
                 lambda: self._moved(*self.kinds, HEADERS),
                 lambda: self._products((*self.kinds, HEADERS))]
        for step in steps:
            if points := step():
                return points
        return []

    def without(self) -> float:
        return self.scores[self.points[OURS]]

    def score_now(self) -> float:
        return self.without() if self.now is None else self.now

    def final(self) -> Point:
        """The point to tell, or the one with the best score."""
        if self.fitting:
            return (table.middle(table.longest(self.fitting)),) * 3
        return self.settled() or self.best()[1]

    def changes(self) -> bool:
        """Whether any count gives other code than ours."""
        return bool(self.fitting) or len(set(self.points.values())) > 1

    def best(self) -> tuple[float, Point]:
        """The best score, and the point nearest to ours that gives it."""
        if self.fitting:
            return EXACT, self.final()
        scores = {point: self.scores.get(digest, 0.0) for point, digest in self.points.items()}
        most = max(scores.values())
        return most, min((point for point, score in scores.items() if score >= most - table.EPS),
                         key=lambda point: (point[HEADERS] != 0, sum(map(abs, point)), point))


def agree(functions: dict[str, Function]) -> None:
    """A name has one key in a unit. So the functions that are exact when the
    names in front move get the same move, as far as one fits them all."""
    fits = {name: set(f.exact(HEADERS, OURS, window(HEADERS, 0))) for name, f in functions.items()
            if f.start() and f.start()[:HEADERS] == (0, 0)}
    moves = sorted(set().union(*fits.values()), key=lambda move: (
        -sum(move in found for found in fits.values()), abs(move), move))
    for name, found in fits.items():
        functions[name].agreed = next((move for move in moves if move in found), 0)


def counts_of(function: Function) -> Count:
    """What gives the function its best code: exact, or the best score."""
    if function.fitting:
        return Count(shift=function.final()[NAMES])
    return function.told(function.final())._replace(headers=function.headers or (), shift=0)


def row(rva: int, unit: str, name: str, function: Function) -> table.Row | None:
    """What the table says for the function; None when it needs no row or none
    helps."""
    if function.fitting and function.without() < EXACT:
        first, last = table.longest(function.fitting)
        ours = function.count.names
        return table.Row(rva, unit, name, Count(ours + table.middle((first, last))),
                         (ours + first, ours + last), None, function.without(), rva)
    point = function.settled()
    if point is None or function.without() >= EXACT or not function.sayable:
        return None
    tell, told, fits = counts_of(function), [0, 0], [None, None]
    for kind in function.kinds:
        if function.tells(kind, point):
            told[kind] = tell[kind]
            ours = tell[kind] - point[kind]
            first, last = table.around(point[kind], function.exact(
                kind, point, window(kind, point[kind])))
            fits[kind] = (ours + first, ours + last)
    return table.Row(rva, unit, name, Count(*told, tell.headers), *fits, function.without())


#: (unit, function) -> its address and its text as `verify.fingerprints` has it
Marks = dict[tuple[str, str], tuple[int, str]]
Group = tuple[tuple[str, ...], frozenset[int]]      # functions, the moves that fit them all


def groups(functions: dict[str, Function]) -> list[Group]:
    """The functions with a move that makes them exact, by as few moves as will
    do: again and again the one that fits the most of them."""
    left, found = {name: function.fitting for name, function in functions.items()}, []
    while left := {name: moves for name, moves in left.items() if moves}:
        fits = Counter(move for moves in left.values() for move in moves)
        most, sets = max(fits.values()), {}
        for move in sorted(fits):
            if fits[move] == most:
                sets.setdefault(tuple(name for name in left if move in left[name]), set()).add(move)
        # of the sets of functions the one with the widest run of moves
        members, moves = max(sets.items(), key=lambda item: (
            -(run := table.longest(item[1]))[0] + run[1], -run[0]))
        found.append((members, frozenset(moves)))
        left = {name: moves for name, moves in left.items() if name not in members}
    return found


def apart(functions: dict[str, Function]) -> dict[str, Function]:
    """The functions of a unit that needs several numbers of those tried so
    far: a further one may do for more of them."""
    if len(groups(functions)) < 2:
        return {}
    return {name: f for name, f in functions.items() if f.fitting and f.reach < UNIFORM[1]}


def levelled(fitting: list[frozenset[int]], used: list[int]) -> list[int]:
    """One move for each group, of those that fit it, with as few different ones
    as will do: first those that are in use, then the one that fits the most."""
    chosen: dict[int, int] = {}
    def take(move: int) -> None:
        chosen.update({number: move for number, moves in enumerate(fitting)
                       if number not in chosen and move in moves})
    for move, _units in Counter(used).most_common():
        take(move)
    while left := [moves for number, moves in enumerate(fitting) if number not in chosen]:
        fits = Counter(move for moves in left for move in moves)
        most = max(fits.values())
        take(table.middle(table.longest([move for move in fits if fits[move] == most])))
    return [chosen[number] for number in range(len(fitting))]


def grouped(rows: list[table.Row], functions: dict[str, Function], unit_groups: list[Group],
            moves: list[int]) -> list[table.Row]:
    """The rows of a unit, where each group is told its move by the function of
    it that is compiled first."""
    done = {row.function: row for row in rows}
    for (members, fitting), move in zip(unit_groups, moves):
        leader = min(members, key=lambda name: (functions[name].count.made,
                                                functions[name].count.names))
        ours = functions[leader].count.names
        first, last = table.around(move, fitting)
        for name in members:
            done[name] = done[name]._replace(
                count=Count(ours + move) if name == leader else Count(),
                names_fit=(ours + first, ours + last) if name == leader else None,
                made_fit=None, leader=done[leader].rva)
    return [done[row.function] for row in rows]


# --------------------------------------------------------------------------- #
# the run over a unit
# --------------------------------------------------------------------------- #
def ends(counts: dict[str, Count], name: str) -> tuple[int, int]:
    """Where the next function's names begin, of each kind."""
    own = counts[name]
    return tuple(min((count[kind] for count in counts.values() if count[kind] > own[kind]),
                     default=own[kind] + MOST_NAMES) for kind in (NAMES, MADE))


def replace_headers(count: Count, keys: dict[str, int]) -> Count:
    return count._replace(headers=tuple(sorted(keys.items())), shift=0)


class Search:
    """Units tried with other counts. What is found is saved as it comes in
    build/told/trial/<unit>.json: a search that is stopped goes on from there,
    as long as the unit's source, headers, flags and retail object are the
    same. `tell` gets a line for each round of trials as it begins. `marks`
    says which function of today is which of an earlier search (`remembered`).
    With `keep` one that no count made exact then is not searched again."""

    def __init__(self, jobs: int, tell=lambda line: None, marks: Marks | None = None,
                 keep: bool = False):
        self.jobs, self.tell, self.marks, self.keep = jobs, tell, marks or {}, keep
        self.workers = self.pool = None

    def __enter__(self) -> "Search":
        self.workers = limits.pool(self.jobs)
        self.pool: ProcessPoolExecutor = self.workers.__enter__()
        return self

    def __exit__(self, *exc) -> None:
        self.workers.__exit__(*exc)

    def unit(self, unit: str, more: dict[str, list[Point]] | None = None) -> dict[str, Function]:
        """Every function of the unit that is below 100 without a row, tried
        until nothing is left to learn. With `more` only these points."""
        from gruntz.names_in_front import trial
        key = trial.key(unit)
        functions = loaded(trial.saved(unit), key)
        if functions is not None and all(any(f.ends) for f in functions.values()) \
                and not self._next(functions, more) \
                and (more is not None or all(f.done() for f in functions.values())
                     and not apart(functions)):
            return functions
        with trial.front(unit) as front:
            if functions is None:
                functions = self._begin(front)
                if self.keep:
                    known = verdicts(unit, self.marks)
                    functions.update({name: known[name] for name in functions if name in known})
            for name, function in functions.items():
                if function.count == front.counts[name] or not any(function.ends):
                    function.ends = ends(front.counts, name)
            self._singles(front, functions)
            if more is None:
                self._uniform(front, functions, UNIFORM[0])
            self._save(unit, key, functions)
            while points := self._next(functions, more):
                self._try(front, functions, points)
                self._save(unit, key, functions)
            for name, function in functions.items():
                if more is None and function.headers is None and not function.fitting:
                    function.headers, function.sayable = self._in_front(front, name, function)
            if open_ := {name: f.count for name, f in functions.items()
                         if more is None and f.orders is None and not f.solved()}:
                for name, found in trial.orders(front, open_).items():
                    functions[name].orders = found
            if more is None:
                self._uniform(front, {name: f for name, f in functions.items() if f.settled()},
                              UNIFORM[1])
                self._uniform(front, apart(functions), UNIFORM[1], further=True)
            self._save(unit, key, functions)
        return functions

    def _uniform(self, front, functions: dict[str, Function], end: int,
                 further: bool = False) -> None:
        """Step 1: every number below `end`, for the functions that no smaller
        one makes exact, or `further` for the others too. A code that was not met before is compared when it has
        retail's bytes: the names that they refer to can still be others. A
        function of which few copies fit into a compile gets fewer numbers."""
        from gruntz.names_in_front import trial
        functions = {name: function for name, function in functions.items()
                     if function.count.names and function.reach < end
                     and (further or not function.fitting)}
        def moved(name: str, moves) -> list[Count]:
            return [functions[name].told((n, n, n)) for n in moves]
        size = {name: front.copies[name] for name in functions}
        todo = {name: range(function.reach, max(function.reach, min(end, UNIFORM_COMPILES * size[name])))
                for name, function in functions.items()}
        rounds = [{name: part for name in functions
                   if (part := todo[name][at * size[name]:(at + 1) * size[name]])}
                  for at in range(max((-(-len(todo[name]) // size[name]) for name in functions),
                                      default=0))]
        tasks = [(front, {name: moved(name, moves) for name, moves in round_.items()})
                 for round_ in rounds]
        if tasks:
            self._say(front, tasks, sum(map(len, todo.values())), "numbers in front of everything tried",
                      len(functions))
        codes: dict[str, dict[str, list[int]]] = {name: {} for name in functions}
        for round_, made in zip(rounds, self._map(front, trial.digests, tasks)):
            for name, found in made.items():
                for move, (digest, apart) in zip(round_[name], found):
                    codes[name].setdefault(digest, []).append(move)
                    functions[name].apart.setdefault(digest, apart)
        new = [(name, digest) for name, found in codes.items() for digest in found
               if digest not in functions[name].scores and not functions[name].apart[digest]]
        for (name, digest), (_codes, scores) in zip(new, self._map(front, trial.scored, [
                (front, {name: moved(name, codes[name][digest][:1])[0]}, [name])
                for name, digest in new])):
            functions[name].scores[digest] = scores.get(name, 0.0)
        for name, function in functions.items():
            function.uniform = table.runs({*function.fitting, *(
                move for digest, moves in codes[name].items()
                if function.scores.get(digest, 0.0) >= EXACT for move in moves)})
            function.reach = end

    def _in_front(self, front, name: str, function: Function) -> tuple[tuple, bool]:
        """Step 7: the names in front that the function looks at and that matter
        at its final point, with their keys there; whether telling these keys
        gives the code that moving all names gave."""
        from gruntz.names_in_front import trial
        point = function.final()
        if not point[HEADERS] and not (function.settled() and function.tells(HEADERS, point)):
            return (), True
        wanted, told = function.points[point], function.told(point)
        _data, output = trial.compiled(front, {name: [told]}, search=True, ask=True)
        keys = {front_: key + point[HEADERS]
                for front_, key in trial.looked_at(output).get(name, {}).items()
                if key + point[HEADERS] > max(MOVES)}

        def codes(variants: list[dict[str, int]]) -> list[str]:
            counts = [replace_headers(told, variant) for variant in variants]
            size = front.copies[name]
            tasks = [(front, {name: counts[at:at + size]}) for at in range(0, len(counts), size)]
            return [digest for made in self._map(front, trial.digests, tasks)
                    for digest, _apart in made[name]]
        moved = [(front_, move) for front_ in keys for move in MOVES]
        found = codes([{**keys, front_: keys[front_] + move} for front_, move in moved])
        matter = {front_: keys[front_] for (front_, _move), code in zip(moved, found)
                  if code != wanted}
        for chosen in (matter, keys):
            if codes([chosen]) == [wanted]:
                return tuple(sorted(chosen.items())), True
        self.tell(f"{front.unit}: {name} has its best code when every name in front moves by "
                  f"{point[HEADERS]}, and not with the keys of those that it looks at")
        return (), False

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

    def _singles(self, front, functions: dict[str, Function]) -> None:
        """A few functions are compiled differently the second time, whatever
        they are told. They get a compile of their own for each count."""
        from gruntz.names_in_front import trial
        plain = {name: [f.count] * 3 for name, f in functions.items() if front.copies[name] > 2}
        for name, codes in self.pool.submit(trial.digests, (front, plain)).result().items():
            if len(set(codes)) > 1:
                self._single(front, name)

    def _single(self, front, name: str) -> None:
        front.copies[name] = 1
        self.tell(f"{front.unit}: one compile for each count of {name}")

    @staticmethod
    def _next(functions: dict[str, Function], more) -> dict[str, list[Point]]:
        """{function: points to try or to compare}."""
        agree(functions)
        found = {}
        for name, function in functions.items():
            points = function.wanted() if more is None else \
                [p for p in more.get(name, []) if p not in function.points]
            if points := points or list(function.unscored().values()):
                found[name] = points
        return found

    def _try(self, front, functions: dict[str, Function],
             points: dict[str, list[Point]]) -> None:
        """What one function is told changes no other. So one compile tries
        many points of every function, and one comparison takes one known point
        of each."""
        from gruntz.names_in_front import trial
        new = {name: wanted for name, wanted in points.items()
               if wanted[0] not in functions[name].points}
        parts = {name: [wanted[at:at + front.copies[name]]
                        for at in range(0, len(wanted), front.copies[name])]
                 for name, wanted in new.items()}
        rounds = [{name: part[at] for name, part in parts.items() if part[at:]}
                  for at in range(max(map(len, parts.values()), default=0))]
        self._say(front, rounds, sum(map(len, new.values())), "counts tried", len(new))
        for told, codes in zip(rounds, self._map(front, trial.digests, [
                (front, {name: [functions[name].told(point) for point in wanted]
                         for name, wanted in told.items()}) for told in rounds])):
            for name, wanted in told.items():
                function = functions[name]
                function.points.update(zip(wanted, (digest for digest, _apart in codes[name])))
                function.apart.update(codes[name])

        known = {name: wanted for name, wanted in points.items() if name not in new}
        pairs = [{name: wanted[at] for name, wanted in known.items() if wanted[at:]}
                 for at in range(max(map(len, known.values()), default=0))]
        self._say(front, pairs, sum(map(len, known.values())), "codes compared with retail",
                  len(known))
        for told, (codes, scores) in zip(pairs, self._map(front, trial.scored, [
                (front, {name: functions[name].told(point) for name, point in told.items()},
                 list(told)) for told in pairs])):
            for name, point in told.items():
                function = functions[name]
                if codes.get(name) == function.points.get(point):
                    function.scores[codes[name]] = scores.get(name, 0.0)
                elif front.copies[name] > 1:
                    # Not the code of the same count alone: all of it again.
                    self._single(front, name)
                    ours = function.points[OURS]
                    functions[name] = Function(function.count, {OURS: ours},
                                               {ours: function.scores[ours]})
                elif point in function.points:
                    raise RuntimeError(f"{front.unit}: {name} is not the same twice with {point}")

    def _say(self, front, rounds: list, number: int, what: str, functions: int) -> None:
        if rounds:
            self.tell(f"{front.unit}: {number} {what} for {functions} function(s), in "
                      f"{len(rounds)} compiles")

    def _map(self, front, work, tasks: list):
        """`work` on each task, with a line now and then."""
        started = said = time.monotonic()
        for number, result in enumerate(self.pool.map(work, tasks), 1):
            if time.monotonic() - said > PAUSE:
                said = time.monotonic()
                self.tell(f"{front.unit}: {number} of {len(tasks)} compiles after "
                          f"{said - started:.0f} s")
            yield result

    def _save(self, unit: str, key: str, functions: dict[str, Function]) -> None:
        from gruntz.names_in_front import trial
        trial.save(unit, {"key": key, "functions": {
            name: {"mark": self.marks.get((unit, name)), "count": [f.count.names, f.count.made], "scores": f.scores, "apart": f.apart, "headers": f.headers,
                   "sayable": f.sayable, "ends": f.ends, "orders": f.orders,
                   "uniform": f.uniform, "reach": f.reach,
                   "points": [[*point, digest] for point, digest in sorted(f.points.items())]}
            for name, f in functions.items()}})


def remembered(unit: str, marks: Marks) -> dict[str, Function]:
    """What the last search of the unit found, for its functions of today: those
    at the same address with the same text, whatever their name. A search is
    about all values of a count, so another number of names in front does not
    change what it found."""
    from gruntz.names_in_front import trial
    from gruntz.verify.fingerprints import SAME, compare
    data = trial.saved(unit)
    if data is None:
        return {}
    functions = loaded(data, None)
    then = {saved["mark"][0]: (saved["mark"][1], functions[name])
            for name, saved in data["functions"].items() if saved.get("mark")}
    return {name: then[rva][1] for (owner, name), (rva, text) in marks.items()
            if owner == unit and rva in then and compare(then[rva][0], text) == SAME}


def verdicts(unit: str, marks: Marks) -> dict[str, Function]:
    """The functions of `remembered` that no count made exact."""
    return {name: function for name, function in remembered(unit, marks).items()
            if not function.solved() and function.done()}


def loaded(data: dict | None, key: str | None) -> dict[str, Function] | None:
    """What was saved, if it is of this key (None: of any)."""
    if data is None or key not in (None, data.get("key")):
        return None
    return {name: Function(Count(*f["count"]), {tuple(point): digest for *point, digest in f["points"]},
                           dict(f["scores"]), dict(f["apart"]),
                           None if f["headers"] is None else tuple(map(tuple, f["headers"])),
                           f["sayable"], tuple(f.get("ends", (0, 0))),
                           f.get("orders") and tuple(f["orders"]),
                           [tuple(run) for run in f.get("uniform") or []], f.get("reach", 0))
            for name, f in data["functions"].items()}
