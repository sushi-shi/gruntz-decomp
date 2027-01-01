"""gruntz.names_in_front.prove - the told compiler against the plain one.

    the source --c2.exe that is told nothing--> the plain compiler's object, byte for byte
    N `typedef`s in front of a function's definition --plain compiler--> its code
        = its code when c2.exe is told N more of both counts, and the source stays

The second compares with real names, which a count stands for. They come into
a copy of the source below build/, never into the source. One function at a
time is told, and no other may change.
"""

from __future__ import annotations

import re
from concurrent.futures import ProcessPoolExecutor

from gruntz.core.paths import BUILD, REPO
from gruntz.names_in_front import compiler, objects, trial
from gruntz.names_in_front.compiler import Count

WORK = BUILD / compiler.TOLD / "prove"
#: A row of no function: the patched back end with nothing to tell.
NOBODY = "no function"
#: So many names, when a search has not found a count that changes the function.
NAMES = (100, 300)


def definition(text: str, rva: int) -> int | None:
    """Where the function's label stands in its unit's source: the line."""
    label = re.compile(rf"^\s*RVA\(0x0*{rva:x}\b", re.I)
    return next((at for at, line in enumerate(text.split("\n")) if label.match(line)), None)


def with_names(text: str, at: int, names: int) -> str:
    """The source with so many names declared in front of line `at`."""
    lines = text.split("\n")
    return "\n".join([*lines[:at], *(f"typedef int NameInFront{k};" for k in range(names)),
                      *lines[at:]])


def _real(task: tuple[str, str, int, int]) -> str | None:
    """The function's digest behind N real names, by the plain compiler."""
    from gruntz.graph.trial import built
    from gruntz.manifest import by_unit
    unit, name, at, names = task
    source = REPO / by_unit()[unit]["source"]
    work = WORK / f"{unit}.{at}.{names}"
    copy = WORK / f"{unit}.{at}.{names}.cpp"
    copy.parent.mkdir(parents=True, exist_ok=True)
    copy.write_text(with_names(source.read_text(encoding="latin-1"), at, names), encoding="latin-1")
    try:
        with built(unit, work, source=copy) as made:
            return objects.functions(made.object.read_bytes()).get(name)
    finally:
        copy.unlink(missing_ok=True)


def _told(task: tuple[trial.Front, str, int, dict[str, str]]) -> tuple[str, list[str]]:
    """(the function's digest when it is told N more, the others that change)."""
    front, name, names, plain = task
    count = front.counts[name]
    found = objects.functions(trial.compiled(
        front, {name: Count(count.names + names, count.made + names)})[0])
    return found[name], [other for other, digest in plain.items()
                         if other != name and found.get(other) != digest]


def counts_of(unit: str, name: str) -> tuple[int, ...]:
    """The numbers of names to prove a function with: some that change it, as a
    search found them, and NAMES."""
    from gruntz.names_in_front.search import NAMES as IN_FRONT, OURS, loaded, window
    function = (loaded(trial.saved(unit), trial.key(unit)) or {}).get(name)
    if function is None or not function.moves(IN_FRONT):
        return NAMES
    found = [counts[len(counts) // 2]
             for counts in function.codes(IN_FRONT, OURS, window(IN_FRONT, 0)).values()]
    return tuple(sorted({*NAMES, *found} - {0}))[:8]


def unit(name: str, pool: ProcessPoolExecutor, where: dict) -> list[str]:
    """What is not as it should be; prints what was compared."""
    from gruntz.graph.trial import built
    from gruntz.manifest import by_unit
    text = (REPO / by_unit()[name]["source"]).read_text(encoding="latin-1")
    wrong = []
    made = []
    for told in (None, {NOBODY: Count(1, 1)}):
        with built(name, WORK / name, told=told) as done:
            made.append(done.object.read_bytes())
    if made[0] != made[1]:
        wrong.append(f"{name}: a back end that is told nothing makes another object")
    with trial.front(name) as front:
        plain = objects.functions(trial.compiled(front, {})[0])
        if plain != objects.functions(made[0]):
            wrong.append(f"{name}: the back end alone makes another function")
        tasks = [(function, at, names) for function in sorted(front.counts)
                 if front.counts[function].names and function in plain
                 and (at := definition(text, where.get((name, function), -1))) is not None
                 for names in counts_of(name, function)]
        real = pool.map(_real, [(name, *task) for task in tasks])
        told = pool.map(_told, [(front, function, names, plain) for function, _at, names in tasks])
        changed = 0
        for (function, _at, names), code, (answer, others) in zip(tasks, real, told):
            changed += code != plain[function]
            if answer != code:
                wrong.append(f"{name}: not as {names} real names: {function}")
            if others:
                wrong.append(f"{name}: telling {function} changes {' '.join(others)}")
    print(f"[names-in-front] {name}: told nothing, the object is the plain compiler's; "
          f"{len(tasks)} trials of {len({task[0] for task in tasks})} function(s) with real names, "
          f"{changed} with other code than ours, {len(wrong)} wrong", flush=True)
    return wrong


def main(units: list[str], jobs: int) -> int:
    import shutil

    from gruntz.names_in_front.verb import addresses
    wrong, where = [], addresses()
    try:
        with ProcessPoolExecutor(jobs) as pool:
            for name in units:
                wrong += unit(name, pool, where)
    finally:
        shutil.rmtree(WORK, ignore_errors=True)
    print("\n".join(wrong))
    return int(bool(wrong))
