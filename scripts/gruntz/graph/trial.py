"""gruntz.graph.trial - one unit compiled outside the build and scored.

    a source --cl--> <work>/base/<unit>.obj --normalize, objdiff--> {function: percent}

A trial (`--try`) replaces files of the tree, for this compile only:

    FILE                       the unit's own source
    include/A/B.h=FILE         a header, in any unit that includes it
    src/A/B.cpp=FILE,include/A/B.h=FILE
                               several at once
    FOLDER                     every file below its include/ and src/ that is not
                               the tree's, such as another worktree
    51421:53236=FUNCTION       the unit as it is, with other counts of names told
                               for one function (docs/tooling/names-in-front.md)

With `--count N` each of them, or the tree as it is, is compiled as if N names
more were declared in front of everything.

Replaced headers lie in a folder that cl searches before include/. A header of
the project's precompiled header gets an image of its own.

The steps of `gruntz match` on a private copy of one unit's pairing: trials run
side by side and never touch the tree, build/objdiff or the ninja state. The
retail objects are the ones the last build delinked. A function is paired with
retail's by its RVA label in the trial first and by its name second
(gruntz.graph.trial_names), so a trial may change a signature.

Every verb with a `--try` compiles through here: it takes the option from
`option`, and shows each trial with `show`, or collects them with `each`.
`gruntz names-in-front` scores its counts here too.
"""

from __future__ import annotations

import os
import shutil
import sys
from contextlib import contextmanager
from pathlib import Path
from typing import NamedTuple

from gruntz import graph
from gruntz.core.paths import BUILD, REPO

#: What a folder can replace.
SOURCES = (".h", ".hpp", ".inl", ".cpp", ".c")
#: Scratch of `--try`; a run removes its own.
SCRATCH = BUILD / "try"


class Variant(NamedTuple):
    """What one `--try` replaces."""
    given: str                 # as it was written
    source: Path | None        # the unit's own source
    files: dict                # {path in the tree: the file in its place}
    told: dict = {}            # {function: the counts of names it is told}
    more: int | None = None    # so many names more in front of everything, and
                               # nothing that the table tells

    def counted(self, more: int) -> "Variant":
        return self._replace(more=more, given=f"{self.given}, {more} names more in front")


#: The tree as it is, compiled again beside the build.
TREE = Variant("the tree", None, {})


def variant(text: str) -> Variant:
    """The type of a `--try` argument; ValueError says what is wrong."""
    from gruntz.names_in_front.table import parsed
    source, files, told = None, {}, {}
    for part in text.split(","):
        place, sep, path = part.partition("=")
        if sep and place.replace(":", "", 1).isdigit():
            told.update(parsed(part))
            continue
        if not sep and place and Path(place).is_dir():
            files.update(differing(Path(place)))
            continue
        if not sep:
            if source or not place:
                raise ValueError(f"{text!r} names two sources for one unit")
            source = Path(place)
            if source.suffix.lower() in (".h", ".hpp", ".inl"):
                raise ValueError(f"which header does {place} replace? Write "
                                 f"include/.../{source.name}={place}")
            continue
        where = Path(place)
        if where.is_absolute() and where.is_relative_to(REPO):
            where = where.relative_to(REPO)
        where = Path(os.path.normpath(where))
        if not path or where.parts[:1] not in (("include",), ("src",)):
            raise ValueError(f"{part!r}: PLACE=FILE, where PLACE is a path of the "
                             "tree under include/ or src/")
        files[where.as_posix()] = Path(path)
    return Variant(text, source, files, told)


def differing(folder: Path) -> dict[str, Path]:
    """{path in the tree: the file of `folder`} for every source and header below
    its include/ and src/ that the tree has otherwise or not at all."""
    import filecmp
    found = {}
    for top in ("include", "src"):
        for path in sorted((folder / top).rglob("*")):
            place = path.relative_to(folder)
            ours = REPO / place
            if path.suffix.lower() in SOURCES and path.is_file() and not (
                    ours.is_file() and filecmp.cmp(path, ours, shallow=False)):
                found[place.as_posix()] = path
    if not found:
        raise ValueError(f"{folder} has no file below include/ or src/ that is not the tree's")
    return found


class Built(NamedTuple):
    unit: str
    work: Path
    given: str                 # the trial as it was written
    source: Path               # the file that cl was given
    flags: list                # of the unit, without the told counts and the pch
    object: Path               # as cl wrote it
    pch: tuple | None = None   # (header, image) it was compiled from
    beside: tuple = ()         # folders of the source's quoted includes
    told: dict = {}            # {function: counts of names} its compiler is told
    names: dict = {}           # {name here: name of the build} of the functions
                               # that only their label pairs with retail's

    @property
    def pair(self) -> Path:
        """The normalized pair, laid out as build/objdiff/compare-new is, once
        `normalize` made it."""
        return self.work / "pair"

    def relabelled(self, only: str | None = None) -> list[str]:
        """What to say about the functions that were paired by their label, or
        about one of them."""
        return [f"paired by its RVA label: {theirs} is {ours} in the trial"
                for ours, theirs in sorted(self.names.items(), key=lambda row: row[1])
                if only in (None, theirs)]


@contextmanager
def _searched_first(folder: Path | None):
    """cl looks for headers in `folder` before any other: it reads the options
    of its variable CL in front of its command line."""
    if folder is None:
        yield
        return
    from gruntz.tool.wine import winepath
    before = os.environ.get("CL")
    os.environ["CL"] = " ".join(filter(None, [f"/I{winepath(folder.resolve())}", before]))
    try:
        yield
    finally:
        if before is None:
            del os.environ["CL"]
        else:
            os.environ["CL"] = before


def _image(unit: str, work: Path, files: dict, flags: list):
    """(header, image) for the unit: the build's, or one made here when a
    replaced header is part of it."""
    from gruntz.graph import pch
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import by_unit, load
    project = by_unit()[unit].get("pch")
    if files and project not in (None, pch.AUTO):
        row = pch.table(load())[project]
        if files.keys() & {row["source"], *Scanner().headers(row["source"])}:
            image = work / "pch" / f"{project}.pch"
            pch.create(REPO / row["source"], image, row["header"], flags)
            return row["header"], image
    return pch.for_unit(unit)


@contextmanager
def built(unit: str, work: Path, *, source: Path | None = None,
          told: dict | None = None, files: dict | None = None, given: str = ""):
    """`unit` compiled into `work`, which is removed afterwards.

    `source` replaces the unit's own file. It is compiled as `<work>/<the
    unit's path>`: an anonymous namespace is named for the path below src/. Its
    quoted includes are found beside `source`, then in the unit's directory.
    `files` replaces headers: {path in the tree: file}. With them the source is
    always a copy, which no store takes for the tree's own."""
    from gruntz.graph.cc import compile_unit
    from gruntz.manifest import by_unit, flag_profiles

    spec, files = by_unit()[unit], files or {}
    own = compiled = REPO / spec["source"]
    profile = list(flag_profiles()[spec["flags"]])
    flags = list(profile)
    if files and source is None:
        source = own
    shutil.rmtree(work, ignore_errors=True)
    beside = ()
    try:
        if source is not None:
            from gruntz.tool.wine import winepath
            compiled = work / spec["source"]
            compiled.parent.mkdir(parents=True)
            shutil.copyfile(source, compiled)
            beside = tuple(dict.fromkeys((source.parent.resolve(), own.parent)))
            flags += [f"/I{winepath(folder)}" for folder in beside]
        for place, path in files.items():
            (work / place).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, work / place)
        out = work / "base" / f"{unit}.obj"
        with _searched_first(work / "include" if files else None):
            image = _image(unit, work, files, profile)
            compile_unit(compiled, out, flags, told=told, pch=image)
            yield Built(unit, work, given, compiled, flags, out, image, beside, told or {})
    finally:
        shutil.rmtree(work, ignore_errors=True)


def normalize(made: Built) -> None:
    """Pair the trial's object with retail's, both normalized in `made.pair`."""
    from gruntz.compare import normalize as pairing
    from gruntz.graph import trial_names
    named = made.work / "named" / f"{made.unit}.obj"
    named.parent.mkdir(exist_ok=True)
    named.write_bytes(trial_names.renamed(made.object.read_bytes(), made.names))
    pairing.normalize(named.parent, REPO / graph.TARGET_DIR, made.pair,
                      [made.unit], quiet=True)


def score(made: Built) -> dict[str, float]:
    """{function: percent} of a trial that is not normalized yet, under the
    names of the build."""
    from gruntz.compare import project
    from gruntz.tool import objdiff
    from gruntz.verify import scores as report
    normalize(made)
    project.project([made.unit], REPO / graph.TARGET_DIR, made.pair)
    found = report.functions(report.load(
        objdiff.report(made.pair, made.pair / "report.json")))
    return {name: pct for (owner, name), pct in found.items() if owner == made.unit}


def scores(unit: str, work: Path, *, source: Path | None = None,
           told: dict | None = None) -> dict[str, float]:
    """Compile `unit` into `work` and score it."""
    with built(unit, work, source=source, told=told) as made:
        return score(made)


def part_of(unit: str, one: Variant) -> tuple[Path | None, dict]:
    """(source, headers) of a trial that this unit reads."""
    from gruntz.graph.scan import Scanner
    from gruntz.manifest import by_unit
    own = by_unit()[unit]["source"]
    source = one.source or one.files.get(own)
    headers = {place: path for place, path in one.files.items()
               if Path(place).suffix.lower() in (".h", ".hpp", ".inl")}
    if source is None:             # a new source can include anything
        read = set(Scanner().headers(own))
        headers = {place: path for place, path in headers.items() if place in read}
    return source, headers


@contextmanager
def tried(unit: str, one: Variant):
    """The unit built with the trial's files, told the counts the build tells
    it, its functions joined to retail's."""
    from gruntz import names_in_front
    from gruntz.graph import trial_names
    from gruntz.tool import ToolError
    source, headers = part_of(unit, one)
    if source is None and not headers and one.files and not one.told:
        raise ToolError(f"{unit} reads none of {', '.join(one.files)}")
    place, told = SCRATCH / f"{unit}.{os.getpid()}", names_in_front.told(unit)
    try:
        if one.more is not None:
            from gruntz.names_in_front.trial import with_more
            with built(unit, place, source=source, files=headers) as plain:
                told = with_more(plain, one.more)
        with built(unit, place, source=source, files=headers,
                   told={**told, **one.told}, given=one.given) as made:
            try:
                made = made._replace(names=trial_names.names(made, one.files))
            except trial_names.Unreadable as error:
                print(f"{one.given}: {error}, so its functions are paired by name alone",
                      file=sys.stderr)
            yield made
    finally:
        try:
            SCRATCH.rmdir()                # empty unless another trial runs
        except OSError:
            pass


def _argument(text: str) -> Variant:
    """`variant` for argparse."""
    import argparse
    try:
        return variant(text)
    except ValueError as error:
        raise argparse.ArgumentTypeError(str(error)) from None


#: The text of every verb's `--try`.
HELP = ("compile FILE in place of the unit's source, or PLACE=FILE (such as "
        "include/Gruntz/Foo.h=/tmp/Foo.h) in place of a file of the tree; a comma "
        "joins several files into one trial. FOLDER stands for every file below its "
        "include/ and src/ that is not the tree's, such as another worktree. NAMES:MADE=FUNCTION tells the "
        "compiler other counts of names for one function. Neither the tree nor "
        "the build changes. Repeat it to compare trials")


def option(parser, what: str) -> None:
    """Give a verb its `--try` and `--count`; `what` it does with a trial. Its
    arguments are then read with `parse`."""
    parser.add_argument("--try", dest="tries", metavar="[PLACE=]FILE[,...]",
                        type=_argument, action="append", default=[],
                        help=f"{what}: {HELP}")
    parser.add_argument("--count", dest="counts", metavar="N", type=_count, action="append",
                        default=[],
                        help="the same with N names more in front of everything than the unit "
                             "has, and without what config/exact/names-in-front.tsv tells it "
                             "(0: only that). With --try, each trial so; repeat it for several")


def _count(text: str) -> int:
    import argparse
    if not text.isdigit():
        raise argparse.ArgumentTypeError(f"{text!r} is no number of names")
    return int(text)


def parse(parser, argv: list[str] | None):
    """The arguments of a verb with `option`. Its trials are `args.tries`, each
    at every given count; the tree is one when only counts are given."""
    args = parser.parse_args(argv)
    if args.counts:
        args.tries = [one.counted(more) for one in args.tries or [TREE] for more in args.counts]
    return args


def missing(trials: list[Variant], verb: str) -> bool:
    """Names the files of the trials that do not exist."""
    gone = [str(path) for one in trials for path in filter(None, (one.source,
                                                                  *one.files.values()))
            if not path.is_file()]
    if gone:
        print(f"[{verb}] no such file: {' '.join(gone)}", file=sys.stderr)
    return bool(gone)


def each(unit: str, trials: list[Variant], verb: str, use) -> tuple[list, int]:
    """([(number, the trial as written, use(built))], failures): a trial that
    does not compile is reported and the next one made."""
    from gruntz.tool import ToolError
    found, failed = [], 0
    for number, one in enumerate(trials, 1):
        try:
            with tried(unit, one) as made:
                found.append((number, one.given, use(made)))
        except ToolError as error:
            failed += 1
            print(f"[{verb}] {one.given}: {error}", file=sys.stderr)
    return found, failed


def show(unit: str, trials: list[Variant], verb: str, use, *, heading: bool = True,
         only: str | None = None) -> int:
    """Let `use(built)` print each trial, under a heading of its own unless the
    output is data. `only` is the function that the verb is about. The exit
    code: 2 for a file that is not there, 1 when a trial has no answer."""
    from gruntz.tool import ToolError
    if missing(trials, verb):
        return 2

    def shown(made):
        if heading:
            print("\n".join([f"== {made.given}", *(f"  {x}" for x in made.relabelled(only))]),
                  flush=True)
        try:
            use(made)
        except (OSError, ValueError, SystemExit) as error:
            raise ToolError(str(error)) from None
    return 1 if each(unit, trials, verb, shown)[1] else 0


def as_json(unit: str, trials: list[Variant], verb: str, use) -> int:
    """Print what `use(built)` returns, a dict, for each trial as JSON: one
    object for one trial, `{"unit", "trial", ...}`, and a list for several."""
    import json

    from gruntz.tool import ToolError
    if missing(trials, verb):
        return 2

    def taken(made):
        try:
            return dict(unit=unit, trial=made.given, **use(made))
        except (OSError, ValueError, SystemExit) as error:
            raise ToolError(str(error)) from None
    found, failed = each(unit, trials, verb, taken)
    answers = [answer for _number, _given, answer in found]
    print(json.dumps(answers if len(trials) > 1 else answers[0] if answers else {}, indent=1))
    return 1 if failed else 0
