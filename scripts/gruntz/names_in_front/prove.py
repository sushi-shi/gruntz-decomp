"""gruntz.names_in_front.prove - the told compiler against the plain one.

    the source --c2.exe with a row of no function--> the plain compiler's object, byte for byte
    the source with `typedef`s in front of every function --plain compiler--> its codes
        = the codes of the unchanged source, each function told the counts
          that it has there

The second compares with real names, which a count stands for. They come into
a copy of the source below build/, never into the source: another number of them
in front of each function, so each round gives every function of the unit other
counts, and other keys to the names in front that it looks at. In a unit without a precompiled header one more round has them in
front of everything, which moves the keys of the headers' names. Then each function is told its counts alone, and no other may
change.
"""

from __future__ import annotations

import random
import re
from concurrent.futures import ProcessPoolExecutor

from gruntz.core.paths import BUILD, REPO
from gruntz.names_in_front import compiler, objects, trial
from gruntz.names_in_front.compiler import Count

WORK = BUILD / compiler.TOLD / "prove"
#: A row of no function: the patched back end with nothing to tell.
NOBODY = "no function"
#: So many sources with names in front of their functions, and at most so many
#: names in front of one. In the second they begin with FAR more, so that the
#: keys of a large unit pass 65,535.
ROUNDS, NAMES, FAR = 4, 700, 12000
#: The round with so many names in front of the first line.
TOP, AT_TOP = "top", 777
LABEL = re.compile(r"^RVA\(0x([0-9a-f]+)\b", re.I)


def with_names(text: str, numbers) -> str:
    """The source with names declared in front of every function that has a
    label; `numbers` gives how many."""
    out, made = [], 0
    for line in text.split("\n"):
        if LABEL.match(line):
            number = next(numbers)
            out += [f"typedef int NameInFront{made + k};" for k in range(number)]
            made += number
        out.append(line)
    return "\n".join(out)


def _numbers(unit: str, number):
    """The numbers of names of one round, the same in every run."""
    chance = random.Random(f"{unit} {number}")
    if number == 1:
        yield FAR
    while True:
        yield chance.randrange(1, NAMES)


def _round(task: tuple) -> tuple[dict[str, Count], dict[str, str], set[str]]:
    """Of the unit's front and one round: ({function: its counts behind the real
    names}, {function: its code there}, the functions to which our source gives
    another code when they are told these counts)."""
    from gruntz.manifest import by_unit
    front, number = task
    source = REPO / by_unit()[front.unit]["source"]
    copy = WORK / f"{front.unit}.{number}.cpp"
    copy.parent.mkdir(parents=True, exist_ok=True)
    text = source.read_text(encoding="latin-1")
    text = "".join(f"typedef int NameInFront{k};\n" for k in range(AT_TOP)) + text \
        if number == TOP else with_names(text, _numbers(front.unit, number))
    copy.write_text(text, encoding="latin-1")
    try:
        with trial.front(front.unit, copy) as named:
            real = objects.copies(trial.compiled(named, {})[0], named.counts)
            _data, output = trial.compiled(named, {}, search=True, ask=True)
    finally:
        copy.unlink(missing_ok=True)
    # A name in front of a function can stand behind some of the real ones: in
    # the same source, or in a header in the round that has them at the top.
    keys = trial.looked_at(output)
    counts = {name: count._replace(headers=tuple(sorted(keys.get(name, {}).items())))
              for name, count in named.counts.items()
              if name in front.counts and name in real
              and count != front.counts[name]}
    told = objects.copies(trial.compiled(
        front, {name: [count] for name, count in counts.items()}, search=True)[0], counts)
    return (counts, {name: real[name][0].digest for name in counts},
            {name for name in counts if told[name][0].digest != real[name][0].digest})


def _alone(task: tuple[trial.Front, str, Count, dict[str, str]]) -> list[str]:
    """The functions, but this one, that change when it is told its counts."""
    front, name, count, plain = task
    found = objects.functions(trial.compiled(front, {name: count})[0])
    return [other for other, digest in plain.items()
            if other != name and found.get(other) != digest]


def unit(name: str, pool: ProcessPoolExecutor) -> tuple[list[str], int, int, int]:
    """(what is not as it should be, functions, comparisons with real names, how
    many of those had other code than ours); prints the unit's line."""
    from gruntz.graph.trial import built
    from gruntz.manifest import by_unit
    made, wrong = [], []
    for told in (None, {NOBODY: Count(1, 1)}):
        with built(name, WORK / name, told=told) as done:
            made.append(done.object.read_bytes())
    if made[0] != made[1]:
        wrong.append(f"{name}: a back end that is told nothing makes another object")
    with trial.front(name) as front:
        plain = objects.functions(trial.compiled(front, {})[0])
        if plain != objects.functions(made[0]):
            wrong.append(f"{name}: the back end alone makes another function")
        ours = {function: copies[0].digest for function, copies in objects.copies(
            made[0], front.counts).items()}
        rounds = list(pool.map(_round, [(front, number) for number in [
            *range(ROUNDS), *([] if "pch" in by_unit()[name] else [TOP])]]))
        for counts, _codes, others in rounds:
            wrong += [f"{name}: not as behind real names with {counts[function].names} in front "
                      f"and {counts[function].made} made: {function}"
                      for function in sorted(others)]
        first = rounds[0][0]
        for function, others in zip(first, pool.map(_alone, [
                (front, function, count, plain) for function, count in first.items()])):
            if others:
                wrong.append(f"{name}: telling {function} changes {' '.join(others)}")
    compared = sum(len(codes) for _counts, codes, _others in rounds)
    moved = sum(code != ours[function] for _counts, codes, _others in rounds
                for function, code in codes.items())
    print(f"[names-in-front] {name}: {len(first)} function(s), {compared} comparisons with real "
          f"names in front, {moved} with other code than ours, {len(wrong)} wrong", flush=True)
    return wrong, len(first), compared, moved


def main(units: list[str], jobs: int) -> int:
    import shutil

    from gruntz.tool import limits
    wrong, functions, compared, moved = [], 0, 0, 0
    try:
        with limits.pool(jobs) as pool:
            for name in units:
                found, *numbers = unit(name, pool)
                wrong += found
                functions, compared, moved = (a + b for a, b in zip(
                    (functions, compared, moved), numbers))
    finally:
        for name in units:
            shutil.rmtree(WORK / name, ignore_errors=True)
    for text in wrong:
        print(f"[names-in-front] {text}")
    print(f"[names-in-front] {len(units)} unit(s): {functions} function(s) told one at a time, "
          f"{compared} comparisons with real names, {moved} with other code than ours, "
          f"{len(wrong)} wrong")
    return int(bool(wrong))
