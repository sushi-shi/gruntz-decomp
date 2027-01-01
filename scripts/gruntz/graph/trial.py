"""gruntz.graph.trial - one unit compiled outside the build and scored.

    a source --cl--> <work>/base/<unit>.obj --normalize, objdiff--> {function: percent}

A trial (`--try`) replaces files of the tree, for this compile only:

    FILE                       the unit's own source
    include/A/B.h=FILE         a header, in any unit that includes it
    src/A/B.cpp=FILE,include/A/B.h=FILE
                               several at once

Replaced headers lie in a folder that cl searches before include/. A header of
the project's precompiled header gets an image of its own.

The steps of `gruntz match` on a private copy of one unit's pairing: trials run
side by side and never touch the tree, build/objdiff or the ninja state. The
retail objects are the ones the last build delinked, so a function is scored
under the name the build's labels give it. `gruntz match --try`,
`gruntz walls inline-trace --try`, `inline-solve --try` and `gruntz
names-in-front` compile through here.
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

#: Scratch of `--try`; a run removes its own.
SCRATCH = BUILD / "try"


class Variant(NamedTuple):
    """What one `--try` replaces."""
    given: str                 # as it was written
    source: Path | None        # the unit's own source
    files: dict                # {path in the tree: the file in its place}


def variant(text: str) -> Variant:
    """The type of a `--try` argument; ValueError says what is wrong."""
    source, files = None, {}
    for part in text.split(","):
        place, sep, path = part.partition("=")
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
    return Variant(text, source, files)


class Built(NamedTuple):
    unit: str
    work: Path
    given: str                 # the trial as it was written
    source: Path               # the file that cl was given
    flags: list                # of the unit, without the told count and the pch
    object: Path               # as cl wrote it, until `normalize`
    pch: tuple | None = None   # (header, image) it was compiled from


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


def _image(unit: str, work: Path, files: dict, flags: list, told: int):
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
            pch.create(REPO / row["source"], image, row["header"], flags,
                       names_in_front=told)
            return row["header"], image
    return pch.for_unit(unit, names_in_front=told)


@contextmanager
def built(unit: str, work: Path, *, source: Path | None = None,
          names_in_front: int = 0, files: dict | None = None, given: str = ""):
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
    try:
        if source is not None:
            from gruntz.tool.wine import winepath
            compiled = work / spec["source"]
            compiled.parent.mkdir(parents=True)
            shutil.copyfile(source, compiled)
            flags += [f"/I{winepath(folder.resolve())}"
                      for folder in dict.fromkeys((source.parent, own.parent))]
        for place, path in files.items():
            (work / place).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, work / place)
        out = work / "base" / f"{unit}.obj"
        with _searched_first(work / "include" if files else None):
            image = _image(unit, work, files, profile, names_in_front)
            compile_unit(compiled, out, flags, names_in_front=names_in_front, pch=image)
            yield Built(unit, work, given, compiled, flags, out, image)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def normalize(made: Built) -> None:
    """Pair the trial's object with retail's, both normalized in `work`."""
    from gruntz.compare import normalize as pairing
    pairing.normalize(made.work / "base", REPO / graph.TARGET_DIR, made.work,
                      [made.unit], quiet=True)


def score(made: Built) -> dict[str, float]:
    """{function: percent} of a trial that is not normalized yet."""
    from gruntz.compare import project
    from gruntz.tool import objdiff
    from gruntz.verify import scores as report
    normalize(made)
    project.project([made.unit], REPO / graph.TARGET_DIR, made.work)
    found = report.functions(report.load(
        objdiff.report(made.work, made.work / "report.json")))
    return {name: pct for (owner, name), pct in found.items() if owner == made.unit}


def scores(unit: str, work: Path, *, source: Path | None = None,
           names_in_front: int = 0) -> dict[str, float]:
    """Compile `unit` into `work` and score it."""
    with built(unit, work, source=source, names_in_front=names_in_front) as made:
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
    """The unit built with the trial's files, told the count the build tells
    it."""
    from gruntz import names_in_front
    from gruntz.tool import ToolError
    source, headers = part_of(unit, one)
    if source is None and not headers:
        raise ToolError(f"{unit} reads none of {', '.join(one.files)}")
    try:
        with built(unit, SCRATCH / f"{unit}.{os.getpid()}", source=source, files=headers,
                   names_in_front=names_in_front.told(unit), given=one.given) as made:
            yield made
    finally:
        try:
            SCRATCH.rmdir()                # empty unless another trial runs
        except OSError:
            pass


def argument(text: str) -> Variant:
    """`variant` for argparse."""
    import argparse
    try:
        return variant(text)
    except ValueError as error:
        raise argparse.ArgumentTypeError(str(error)) from None


#: The text of every verb's `--try`.
HELP = ("compile FILE in place of the unit's source, or PLACE=FILE (such as "
        "include/Gruntz/Foo.h=/tmp/Foo.h) in place of a file of the tree; a comma "
        "joins several files into one trial. Neither the tree nor the build "
        "changes. Repeat it to compare trials")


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
