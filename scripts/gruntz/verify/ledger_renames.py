"""gruntz.verify.ledger_renames - which row of a review list is which after a
rename.

A list keys its rows by name, so a rename makes one row vanish and another
appear. This module says which pairs are one item, and `ledger.merge` then
carries the verdict and the note over. The renames come from

    --renames FILE        lines `old<TAB>new`: row keys, or names
    --rename OLD=NEW      one name: CFoo::m_a=CFoo::m_b, CFoo=CBar, A.cpp=B.cpp
    --renames-since REV   `git diff -B -M REV`: renamed files, and identifiers that
                          stand in an otherwise unchanged place of a changed
                          line. Default: the last commit that wrote the list
    the list itself       a vanished row whose verdict is `rename:<new>`

    the two texts         of a function, for its local variables (ledger_locals)

Every source only PROPOSES spellings. A pair is made when the tree has a row
under the proposed key, the list has none (or one that moves on itself), and no
other proposal is as good. So a word that was renamed in one class and not in
another does no harm. What stays undecided is reported and not carried.
"""

from __future__ import annotations

import math
import re
import subprocess
import tomllib
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from functools import lru_cache, partial
from itertools import product
from pathlib import Path
from typing import Callable

from gruntz.core import cxx
from gruntz.core.paths import REPO

#: A word of a row key or of a fact: an identifier or a source file name.
_WORD = re.compile(r"[A-Za-z_]\w*(?:\.(?:cpp|hpp|inl|h|c)\b)?")
#: The same in a name cl decorated, where a class follows its type code.
_DECORATED = re.compile(r"(?:(?<=[VUT])|(?<=W4)|(?<!\w))[A-Za-z_]\w*")
#: Given by hand: outranks anything a diff suggests.
GIVEN = 1_000_000
#: At most so many spellings are tried for one text.
LIMIT = 512


class Renames:
    def __init__(self) -> None:
        self.votes: dict[str, Counter] = defaultdict(Counter)   # word -> new words
        self.back: dict[str, Counter] = defaultdict(Counter)    # new word -> old words
        self.texts: dict[str, str] = {}                         # whole keys and names
        self.files: dict[str, str] = {}                         # old path -> new path
        # path -> its text in the revision the list describes, and in the tree
        self.before: Callable[[str], str] | None = None
        self.now: Callable[[str], str] = tree_text

    def word(self, old: str, new: str, weight: int = 1) -> None:
        if old != new:
            self.votes[old][new] += weight
            self.back[new][old] += weight

    def given(self, old: str, new: str) -> None:
        """One rename a person stated: a row key, a qualified name or a word."""
        old, new = old.strip(), new.strip()
        self.texts[old] = new
        if old.startswith(("src/", "include/")):
            old, new = Path(old).name, Path(new).name
        before, after = _WORD.findall(old), _WORD.findall(new)
        if len(before) == len(after):
            for one, other in zip(before, after):
                self.word(one, other, GIVEN)

    def _spellings(self, text: str, votes: dict[str, Counter]) -> dict[str, float]:
        pattern = _DECORATED if text.startswith(("?", "_?")) else _WORD
        words = [word for word in dict.fromkeys(pattern.findall(text)) if word in votes]
        options = [[(word, math.inf), *votes[word].most_common()] for word in words]
        while math.prod(map(len, options)) > LIMIT:
            max(options, key=len).pop()
        out: dict[str, float] = {}
        for choice in product(*options):
            chosen = {word: new for word, (new, _weight) in zip(words, choice)}
            spelled = pattern.sub(lambda m: chosen.get(m[0], m[0]), text)
            weight = min((weight for _new, weight in choice), default=math.inf)
            out[spelled] = max(out.get(spelled, 0), weight)
        return out

    def later(self, text: str) -> dict[str, float]:
        """{spelling after the renames: how well it is supported}, the text
        itself included."""
        out = self._spellings(text, self.votes)
        if text in self.texts:
            out[self.texts[text]] = math.inf
        return out

    def earlier(self, text: str) -> dict[str, float]:
        """The spellings `text` can have had before them."""
        return self._spellings(text, self.back)

    def leads(self, old: str, new: str) -> bool:
        return old == new or new in self.later(old)


def tree_text(path: str) -> str:
    try:
        return (REPO / path).read_text(errors="replace")
    except OSError:
        return ""


@lru_cache(maxsize=None)
def text_at(rev: str, path: str) -> str:
    """A file of a revision, "" where it has none."""
    try:
        return _git("show", f"{rev}:{path}")
    except ValueError:
        return ""


def identifier_votes(before: str, after: str) -> Counter:
    """{(old, new): count}: identifiers that stand in the same place of two
    versions of some lines, whatever the line breaks."""
    old, new = cxx.tokens(before), cxx.tokens(after)
    if len(old) == len(new):
        blocks = [(0, len(old), 0)]
    else:
        blocks = [(i1, i2, j1) for tag, i1, i2, j1, j2 in
                  SequenceMatcher(None, old, new, autojunk=False).get_opcodes()
                  if tag == "replace" and i2 - i1 == j2 - j1]
    votes = Counter()
    for start, stop, other in blocks:
        for one, two in zip(old[start:stop], new[other:other + stop - start]):
            if one != two and cxx.is_identifier(one) and cxx.is_identifier(two):
                votes[one, two] += 1
    return votes


def read_diff(renames: Renames, text: str) -> None:
    """The renames of a `git diff -B -M -U0`."""
    moved_from = ""
    minus: list[str] = []
    plus: list[str] = []

    def hunk() -> None:
        if minus and plus:
            for (one, two), count in identifier_votes("\n".join(minus),
                                                      "\n".join(plus)).items():
                renames.word(one, two, count)
        minus.clear()
        plus.clear()
    header = True
    for line in text.splitlines():
        if line.startswith("diff --git "):
            hunk()
            header = True
        elif line.startswith("@@ "):
            hunk()
            header = False
        elif header:
            if line.startswith("rename from "):
                moved_from = line[len("rename from "):]
            elif line.startswith("rename to "):
                renames.files[moved_from] = line[len("rename to "):]
                renames.word(Path(moved_from).name,
                             Path(renames.files[moved_from]).name, GIVEN)
        elif line.startswith("-"):
            minus.append(line[1:])
        elif line.startswith("+"):
            plus.append(line[1:])
    hunk()


def read_units(renames: Renames, before: list[dict], now: list[dict]) -> None:
    """The units whose stem changed: one unit has the same source, or the file
    it was renamed to."""
    stems = {unit["source"]: unit["unit"] for unit in now}
    for unit in before:
        source = renames.files.get(unit["source"], unit["source"])
        if source in stems:
            renames.word(unit["unit"], stems[source], GIVEN)


def _git(*argv: str) -> str:
    proc = subprocess.run(["git", *argv], cwd=REPO, capture_output=True, text=True,
                          errors="replace")
    if proc.returncode:
        raise ValueError(f"git {argv[0]}: {proc.stderr.strip()}")
    return proc.stdout


def add_arguments(parser) -> None:
    group = parser.add_argument_group(
        "renames", "carry the verdict and the note of a row whose name changed "
                   "to the row with the new name (docs/cleanup/README.md)")
    group.add_argument("--renames", metavar="FILE", type=Path,
                       help="lines `old<TAB>new`: row keys or names")
    group.add_argument("--rename", metavar="OLD=NEW", action="append", default=[],
                       help="one renamed identifier, qualified name or file; repeatable")
    group.add_argument("--renames-since", metavar="REV", default="",
                       help="read renames from the source diff against REV "
                            "(default: the last commit that wrote the list)")


def from_arguments(path: Path, args) -> Renames:
    """The renames the arguments name, and those of the source diff; none for
    the modes that read the list as it is. Raises ValueError on a malformed
    one."""
    renames = Renames()
    if args.gate or args.todo or args.stats:
        return renames
    since = args.renames_since
    if not since:
        try:
            since = _git("log", "-1", "--format=%H", "--", str(path)).strip()
        except ValueError:
            since = ""                     # no history to compare with
    if since:
        read_diff(renames, _git("diff", "-B", "-M", "-U0", "--no-color", "--no-ext-diff",
                                since, "--", "src", "include"))
        from gruntz import manifest
        try:
            before = tomllib.loads(_git("show", f"{since}:config/units.toml"))
        except ValueError:
            before = {}                    # the revision had no manifest
        read_units(renames, before.get("unit", []), manifest.units())
        renames.before = partial(text_at, since)
    pairs = [text.split("=", 1) for text in args.rename]
    if args.renames is not None:
        try:
            lines = args.renames.read_text().splitlines()
        except OSError as exc:
            raise ValueError(f"--renames: {exc}") from None
        pairs += [line.split("\t") for line in lines
                  if line.strip() and not line.startswith("#")]
    for pair in pairs:
        if len(pair) != 2 or not all(part.strip() for part in pair):
            raise ValueError(f"not a rename (old and new wanted): {'='.join(pair)!r}")
        renames.given(*pair)
    return renames


def own_name(label: str) -> str:
    """`CFoo::m_a` -> `m_a`: the part a rename of the item itself changes."""
    return label.rsplit("::", 1)[-1]


def _target(name: str, verdict: str) -> str:
    """The full new name a `rename:<new>` verdict asks for, "" for another."""
    head, _, new = verdict.partition(":")
    if head != "rename" or not new:
        return ""
    return new if "::" in new or "::" not in name else f"{name.rsplit('::', 1)[0]}::{new}"


def pair(spec, old_rows: dict[str, dict], fresh: dict[str, dict], renames: Renames):
    """({new key: old row}, [(old key, [new keys])] that stay undecided, old
    keys whose row is not the one that has the key now) for the rows of a list
    (`old_rows`, by key) and the tree's rows now (`fresh`).

    A key can change hands: CTriggerMgr becomes CGruntMgr and another class
    CTriggerMgr. The row under that key then belongs to the class that left it,
    and is given on only when it has a new place itself."""
    pairs: dict[str, dict] = {}
    settled: set[str] = set()
    if spec.holds_locals:
        from gruntz.verify import ledger_locals
        pairs, settled = ledger_locals.moves(old_rows, fresh, renames, spec.skeleton)
    vanished = [row for key, row in old_rows.items()
                if key not in fresh and key not in settled]
    added = {key for key in fresh if key not in old_rows and key not in pairs}
    by_label = defaultdict(list)
    if spec.label_identifies:
        for key, row in fresh.items():
            by_label[row[spec.label]].append(key)
        for old in vanished:
            # a renamed class renames the keys of its members
            if target := _target(old[spec.label], old.get("verdict", "")):
                renames.word(own_name(old[spec.label]), own_name(target))
    same = defaultdict(list)
    if spec.skeleton is not None:
        for key in added:
            same[spec.skeleton(key)].append(key)
    claims = Counter(spec.skeleton(old[spec.key]) for old in vanished) if same else {}
    support: dict[str, float] = {}
    undecided = []

    def places(old: dict) -> dict[str, float]:
        """{key of the tree: support} for every spelling `old` can have now."""
        key = old[spec.key]
        found = {new: weight for new, weight in renames.later(key).items()
                 if new in fresh and new != key}
        if spec.label_identifies:
            names = renames.later(old[spec.label])
            target = _target(old[spec.label], old.get("verdict", ""))
            for name in renames.later(target) if target else ():
                names[name] = math.inf
            for name, weight in names.items():
                for new in by_label.get(name, ()):
                    if new != key:
                        found[new] = max(found.get(new, 0), weight)
        return found

    def best(found: dict[str, float]) -> list[str]:
        most = max(found.values(), default=0)
        return sorted(key for key, weight in found.items() if weight == most)

    def settle(old: dict, moving: frozenset[str]) -> bool:
        """Give `old` its place; False when it has none."""
        found = places(old)
        free = {key: weight for key, weight in found.items() if key in added}
        if not free and spec.skeleton is not None and not moving:
            own = spec.skeleton(old[spec.key])
            if claims.get(own, 0) == 1:
                free = {key: weight for text, weight in renames.later(own).items()
                        for key in same.get(text, ())}
        if free:
            keys = best(free)
            if len(keys) > 1:
                undecided.append((old[spec.key], keys))
                return False
            key, weight = keys[0], free[keys[0]]
            if key in pairs:
                rival = pairs[key]
                if support[key] == weight and rival is not None:
                    undecided.extend((row[spec.key], [key]) for row in (rival, old))
                    pairs[key] = None
                if support[key] >= weight:
                    return False
            pairs[key], support[key] = old, weight
            return True
        # every place is a key the list has already: does its row move on?
        taken = {key: weight for key, weight in found.items()
                 if key in old_rows and key not in pairs and key not in moving
                 and key not in settled}
        keys = best(taken)
        if len(keys) == 1 and settle(old_rows[keys[0]], moving | {old[spec.key]}):
            pairs[keys[0]], support[keys[0]] = old, taken[keys[0]]
            return True
        return False
    for old in vanished:
        settle(old, frozenset())
    return {key: row for key, row in pairs.items() if row is not None}, undecided, settled
