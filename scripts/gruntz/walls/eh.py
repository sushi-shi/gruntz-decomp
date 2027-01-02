"""gruntz.walls.eh - the exception tables of one function, ours beside retail's.

    gruntz walls eh <rva|name> [--try [PLACE=]FILE]

A function that owns something to destroy has a table of states: one for each
object that is alive at some point, in the order in which the source makes
them, with the state to go back to and what undoes it (a destructor, operator
delete for a `new` whose constructor did not finish). The table is the
source's: it holds below 100 as well, whatever the registers are. A state that
retail has and ours lacks is an object, a temporary or a `new` of a class with
a constructor that our source lacks at that place.

A state without an action belongs to an object in code the compiler removed,
such as a TRACE whose argument makes a CString: nothing else shows it.

Each row is: the state, the state it goes back to, what undoes it, where the
frame has the object, and at which offset the code enters the state first (a
state the code never enters alone has none). objdiff does not compare any of this
(`gruntz verify eh-data` does, for every function).
"""

from __future__ import annotations

import argparse
from functools import lru_cache
from pathlib import Path

from gruntz.compare import eh_tables as eh
from gruntz.core.paths import BUILD

BASE_OBJS = BUILD / "objdiff/base"
NORM = BUILD / "objdiff/compare-new"


@lru_cache(maxsize=1)
def world():
    """(retail's side, its names, {rva: size})."""
    from gruntz.core.pe import image
    from gruntz.model import resolve
    functions = resolve().functions
    names = eh.Names(functions)
    return (eh.Retail(image(), names.by_rva), names,
            {b.rva: b.size for b in functions})


def sides(path: Path, name: str, rva: int) -> tuple:
    """(our tables, retail's) of a function in the object at `path`."""
    from gruntz.walls import pairscan
    retail, names, sizes = world()
    obj = eh.Object(path, names.canonical)
    functions = pairscan.functions(obj.obj)
    if name not in functions:
        raise eh.Unreadable(f"{path.name} does not define {name}")
    return (eh.of_object(obj, functions, name),
            eh.of_retail(retail, rva, sizes[rva]))


def stores(unit: str, name: str, pair: Path) -> tuple[dict, dict]:
    """{state: offset of the first instruction that enters it}, ours and
    retail's, from the normalized pair."""
    from gruntz.delink.coffx import Obj
    from gruntz.walls import eh_frame, pairscan
    out = []
    for side in (pair / "base" / f"{unit}.obj",
                 pair / "target" / f"{unit}.c.obj"):
        first: dict[int, int] = {}
        if side.is_file():
            obj = Obj(side)
            where = pairscan.functions(obj).get(name)
            insns = pairscan.insns(obj, *where) if where else []
            for at, state in (eh_frame.eh_states(insns)[1]
                              if insns and eh_frame.has_eh(insns) else ()):
                if state is not None:
                    first.setdefault(state, at)
        out.append(first)
    return out[0], out[1]


def _cell(states, k: int, entered: dict) -> str:
    state = states[k]
    slot = f"  [ebp{eh._signed(state.action.slot)}]" if state.action else ""
    at = f"  +0x{entered[k]:x}" if k in entered else ""
    return f"{k:>3} -> {state.to:<3} {eh.brief(state.action)}{slot}{at}"


def rows(ours: eh.Tables | None, retail: eh.Tables | None,
         entered: tuple[dict, dict] = ({}, {})) -> list[tuple]:
    """(ours, mark, retail) per state; `|` other action, `<` / `>` one side."""
    a = ours.states if ours else ()
    b = retail.states if retail else ()
    pairs = eh.match(a, b)
    out, j = [], 0
    for i in range(len(a)):
        to = pairs.get(i)
        left = _cell(a, i, entered[0])
        if to is None:
            out.append((left, "<", ""))
            continue
        out += [("", ">", _cell(b, k, entered[1])) for k in range(j, to)]
        out.append((left, " " if eh._key(a[i]) == eh._key(b[to]) else "|",
                    _cell(b, to, entered[1])))
        j = to + 1
    out += [("", ">", _cell(b, k, entered[1])) for k in range(j, len(b))]
    return out


def report(name: str, rva: int, unit: str, ours, retail,
           entered: tuple[dict, dict]) -> None:
    def size(tables) -> str:
        if tables is None:
            return "no exception frame"
        return eh._count(len(tables.states), "state") + (
            f", {eh._count(len(tables.tries), 'try block')}"
            if tables.tries else "")

    print(f"{name}  0x{rva:06x}  [{unit}]")
    print(f"  ours {size(ours)}; retail {size(retail)}")
    found = eh.differences(ours, retail)
    for line in found or ["the tables are equal"]:
        print(f"  {line}")
    table = rows(ours, retail, entered)
    if table:
        width = max(len("ours"), *(len(left) for left, _m, _r in table))
        print(f"\n  {'ours':<{width}}   retail")
        for left, mark, right in table:
            print(f"  {left:<{width}} {mark} {right}".rstrip())


def main(argv=None) -> int:
    from gruntz.graph import trial
    from gruntz.walls.semdiff import _locate
    ap = argparse.ArgumentParser(prog="gruntz walls eh", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("token", help="hex rva, mangled name, or CClass::Member")
    trial.option(ap, "compare the tables of a trial")
    args = trial.parse(ap, argv)
    binding, why = _locate(args.token)
    if binding is None:
        raise SystemExit(f"[eh] {why}")

    def show(path: Path, name: str, pair: Path) -> None:
        report(binding.name, binding.rva, binding.unit,
               *sides(path, name, binding.rva),
               stores(binding.unit, binding.name, pair))

    if args.tries:
        def tried(made) -> None:
            here = {theirs: ours for ours, theirs in made.names.items()}
            trial.normalize(made)
            show(made.object, here.get(binding.name, binding.name), made.pair)
        return trial.show(binding.unit, args.tries, "eh", tried,
                          only=binding.name)
    path = BASE_OBJS / f"{binding.unit}.obj"
    if not path.is_file():
        raise SystemExit(f"[eh] no compiled object {path} (run `gruntz match "
                         f"{binding.unit}` first)")
    try:
        show(path, binding.name, NORM)
    except eh.Unreadable as error:
        raise SystemExit(f"[eh] {error}") from None
    return 0
