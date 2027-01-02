"""gruntz exact marks - what the exact link has to be told, and whether the
table still says it.

    gruntz exact marks                     is every row right, and needed, and
                                           is none missing? rc 1 if not
    gruntz exact marks --write             the table made again
    gruntz exact marks --write --kinds K   only the rows of these kinds
                                           (thunk, bss, order, mention)
    gruntz exact marks --source            what no row can say, for the source

The rows come from the present objects, the image `gruntz link` made of them
and retail. Nothing is written by hand: a name, a definition or a declaration
that is recovered in the source takes its rows away at the next --write.
docs/tooling/exact-link.md is the contract.
"""

from __future__ import annotations

import argparse
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path

from gruntz.core import msvc_names
from gruntz.exact import places as placing
from gruntz.exact import mentions, sections, storage, table, thunks, variables
from gruntz.exact.copy import ObjectCopy
from gruntz.exact.table import BSS, EVERY, MENTION, NONE, ORDER, THUNK, Mark
from gruntz.tool import ToolError

NAME = "the original name"
NUMBER = "retail's number of external symbols; the name is proven"
NEIGHBOUR = "the original name of this one or of the one that fits beside it"
LOST_PATH = "a name without the path of the source"
GUARD = "the number of declarations in front of it"
UNREAD = "the unused storage retail keeps behind it"
LENGTH = "its real length"
RTTI = "the declarations in front of it: the records follow a table walk"
EMITTED = "where the compiler first needs it"
MENTIONED = "the place of what mentions it: a function, or a class's record"


@dataclass
class World:
    """Everything the rows are made from, read once."""
    copies: dict[str, ObjectCopy]
    slots: list[thunks.Slot]
    facts: list                             # thunk_order.Thunk, slot by slot
    fits: list[bool]
    buckets: int                            # of our own table
    alone: list[str]                        # jumps only one of the links has
    places: placing.Places
    units: dict[str, tuple[list, dict]] = field(default_factory=dict)
    #: the library members our link loaded, in its order
    requests: list[mentions.Request] = field(default_factory=list)


# --- reading the tree -----------------------------------------------------------

def fresh() -> Path:
    """The candidate image; a ToolError when it is not of these objects."""
    from gruntz import graph
    from gruntz.core.paths import REPO
    from gruntz.graph import link
    exe = REPO / graph.CANDIDATE_EXE
    if not exe.is_file() or not exe.with_suffix(".map").is_file():
        raise ToolError("no candidate image: run `gruntz link`")
    late = [p.stem for p in link.collect_objs(REPO / graph.BASE_DIR)
            if p.stat().st_mtime > exe.stat().st_mtime]
    if late:
        raise ToolError(f"{len(late)} object(s) are newer than the candidate "
                        f"image ({', '.join(late[:4])}): run `gruntz link`")
    return exe


def world(marks: list[Mark] = ()) -> World:
    from gruntz import graph
    from gruntz.core.paths import REPO
    from gruntz.verify import link_segments, thunk_order
    exe = fresh()
    own = thunk_order.own_link()
    found = thunk_order.survey()
    facts, slots, fits, alone = read_slots(found.table, own, marks)
    copies = {p.stem: ObjectCopy(p.read_bytes())
              for p in sorted((REPO / graph.BASE_DIR).glob("*.obj"))}
    comparison = link_segments.load(exe)
    out = World(copies, slots, facts, fits,
                thunk_order.table_size(len(own.state.externals)), alone,
                placing.read(comparison, copies),
                requests=requests(own.state.pulls, comparison))
    for unit, copy in copies.items():
        read = variables.read(copy)
        if read:
            out.units[unit] = read, out.places.variables.get(unit, {})
    return out


def requests(pulls, comparison) -> list[mentions.Request]:
    """Every library member our link loaded, with where retail has it. The
    members of an import library share a name; each goes by its import."""
    from gruntz.graph.archives import unit_of
    places: dict[tuple[str, str], dict[str, int]] = defaultdict(dict)
    for item in comparison.cand.items:
        if item.pair is None or not item.owner:
            continue
        # a member of an import library is known by its public names only; its
        # jumps stand in the order the members arrived in
        label = item.owner.lower().split(":")
        section = item.segment if item.member is None \
            else item.member.section(item.secnum)["name"]
        key = item.name if label[-1].endswith(".dll") else label[-1]
        kept = places[label[0] if len(label) > 1 else "", key]
        kept[section] = min(kept.get(section, 1 << 32), item.pair.rva)
    out = []
    for pull in pulls:
        library = pull.library.lower().removesuffix(".lib")
        member = pull.member.partition("(")[2].rstrip(")").lower()
        found = places.get((library, pull.symbol.removeprefix("__imp_"))) \
            or places.get((library, member)) or places.get(("", member)) or {}
        out.append(mentions.Request(unit_of(pull.requester), pull.library,
                                    pull.symbol, found, unit_of(pull.member)))
    return out


def read_slots(found, own, marks
               ) -> tuple[list, list[thunks.Slot], list[bool], list[str]]:
    """Retail's jump table as `thunks.choose` takes it: (the facts of each
    jump, our name for it with when our own link met it and how dearly it is
    given up, whether the name fits, the jumps only one of the links has)."""
    from gruntz.verify.thunk_order import split
    plain = msvc_names.anonymous_namespaces
    met = {plain(name): index for index, name in enumerate(own.state.externals)}
    defined = {plain(name) for name in own.defined}
    ours = {library.name for library, _members in own.line.libraries
            if library.kind == "archive"}
    pinned = set()                  # what the toolchain's own objects mention
    for pull, module in zip(own.state.pulls, own.state.pulled):
        if pull.library not in ours:
            pinned.update(name for _role, name in module.symbols)
            pinned.update(module.includes)
    told = {mark.name: mark.name + mark.told for mark in marks
            if mark.kind == THUNK}
    facts = [t for t in found.thunks if t.name in defined]
    alone = [f"only retail has a jump to 0x{t.target:06x} {t.name}"
             for t in found.thunks if t.name not in defined]
    alone += [f"only our link has a jump to {name}"
              for name in sorted(defined - {t.name for t in facts})]
    fits = [not t.reason and found.judge(t.index).fits for t in facts]
    parts = [split(t.name) for t in facts]
    # a name that fits in several classes at once is hardly there by chance
    family = Counter((part.head, part.type) for part, good in zip(parts, fits)
                     if good and part)
    slots = []
    for thunk, good, part in zip(facts, fits, parts):
        if thunk.name in pinned:
            weight = thunks.PINNED
        elif "@?A0x" in thunk.name:
            weight = 0              # its name in the object holds a path of ours
        elif thunk.proof:
            weight = thunks.PROVEN
        elif good:
            weight = thunks.FITTING * (
                family[part.head, part.type] if part else 1)
        else:
            weight = thunks.REFUTED
        slots.append(thunks.Slot(thunk.name, met[thunk.name], weight,
                                 told.get(thunk.name, "")))
    return facts, slots, fits, alone


# --- making the rows --------------------------------------------------------------

def thunk_rows(seen: World) -> list[Mark]:
    chosen = thunks.choose(seen.slots, seen.buckets)
    places = thunks.place(seen.slots, chosen, seen.buckets)
    out = []
    for index, slot in enumerate(seen.slots):
        name = chosen.get(index) or thunks.stand_in(slot.name, places[index])
        if name == slot.name or slot.weight == thunks.PINNED:
            continue
        fact = seen.facts[index]
        why = LOST_PATH if not slot.weight else NUMBER if fact.proof \
            else NEIGHBOUR if seen.fits[index] else NAME
        out.append(Mark(THUNK, fact.unit, fact.target, slot.name,
                        told=name.removeprefix(slot.name), why=why))
    return sorted(out, key=lambda mark: (mark.rva, mark.name))


def bss_rows(seen: World) -> tuple[list[Mark], storage.Plan]:
    plan = storage.plan(seen.units, seen.places.storage, seen.places.command)
    told, out = plan.told, []
    for name, bucket in plan.shared.items():
        first = min(places[name] for _v, places in seen.units.values()
                    if name in places)
        out.append(Mark(BSS, EVERY, first, name,
                        told=f"{variables.BUCKET} 0x{bucket:03x}", why=NAME))
    for unit in sorted(told, key=lambda u: min(seen.units[u][1].values(),
                                               default=0)):
        have, places = seen.units[unit]
        size = {v.name: v.size for v in have}
        for name, bucket in told[unit].buckets.items():
            out.append(Mark(BSS, unit, places[name], name,
                            told=f"{variables.BUCKET} 0x{bucket:03x}",
                            why=GUARD if "$S" in name else NAME))
        for name, room in told[unit].rooms.items():
            out.append(Mark(BSS, unit, places.get(name, 0), name,
                            told=f"{variables.ROOM} 0x{room:x}",
                            why=UNREAD if room > size[name] else LENGTH))
    return out, plan


def order_rows(seen: World) -> list[Mark]:
    out = []
    for unit, where in seen.places.sections.items():
        copy = seen.copies[unit]
        names = sections.keys(copy)
        groups: dict[str, list[int]] = defaultdict(list)
        for number in names:
            if number in where:
                groups[copy.sections[number - 1].name].append(number)
        for group, numbers in groups.items():
            wanted = sorted(numbers, key=where.__getitem__)
            at = {names[number]: where[number] for number in numbers}
            for move in sections.moves([names[n] for n in numbers],
                                       [names[n] for n in wanted]):
                out.append(Mark(ORDER, unit, at[move.first], *move,
                                why=RTTI if "??_R" in move.first else EMITTED))
    # the rows of one object and section name keep their order
    first: dict[tuple, int] = {}
    for mark in out:
        key = mark.unit, mark.name.partition(":")[0]
        first[key] = min(first.get(key, mark.rva), mark.rva)
    return sorted(out, key=lambda m: (first[m.unit, m.name.partition(":")[0]],
                                      m.unit, m.name.partition(":")[0], m.rva))


def mention_rows(seen: World) -> list[Mark]:
    return [Mark(MENTION, row.unit, row.rva, row.symbol, behind=row.behind,
                 why=MENTIONED)
            for row in mentions.wanted(seen.requests, seen.copies)]


def rows(seen: World, kinds=table.KINDS) -> tuple[list[Mark], storage.Plan | None]:
    out, plan = [], None
    if THUNK in kinds:
        out += thunk_rows(seen)
    if BSS in kinds:
        found, plan = bss_rows(seen)
        out += found
    if ORDER in kinds:
        out += order_rows(seen)
    if MENTION in kinds:
        out += mention_rows(seen)
    return out, plan


# --- checking them ----------------------------------------------------------------

def findings(seen: World, marks: list[Mark], kinds=table.KINDS) -> dict[str, list[str]]:
    """{kind: each row that is stale, wrong or not needed, and each that is
    missing}, of the kinds with a finding."""
    found = {kind: _findings(seen, marks, kind) for kind in table.KINDS if kind in kinds}
    return {kind: lines for kind, lines in found.items() if lines}


def _findings(seen: World, marks: list[Mark], kind: str) -> list[str]:
    out = []
    if kind == THUNK:
        out += [f"no row can say it: {line}" for line in seen.alone]
        told = {m.name: m for m in marks if m.kind == THUNK}
        have = {slot.name for slot in seen.slots}
        out += [f"stale: thunk {name}: no jump leads to such a function"
                for name in told if name not in have]
        names = [s.name + (told[s.name].told if s.name in told else "")
                 for s in seen.slots]
        wrong = thunks.order_holds(seen.slots, names, seen.buckets)
        out += [f"wrong or missing: thunk {seen.slots[k].name} does not come "
                f"behind {seen.slots[k - 1].name}" for k in wrong]
        out += [f"not needed: thunk {seen.slots[k].name}" for k in
                thunks.needless(seen.slots, names, seen.buckets)]
        return out
    wanted, _plan = rows(seen, [kind])
    old = {m.key: m for m in marks if m.kind == kind}
    new = {m.key: m for m in wanted if m.kind == kind}
    out += [f"not needed or stale: {_said(m)}" for key, m in old.items()
            if key not in new]
    out += [f"missing: {_said(m)}" for key, m in new.items()
            if key not in old]
    out += [f"wrong: {_said(m)}: now {_said(new[key])}"
            for key, m in old.items()
            if key in new and (m.last, m.behind, m.told) != (
                new[key].last, new[key].behind, new[key].told)]
    return out


def listed(found: dict[str, list[str]], limit: int) -> list[str]:
    """Up to `limit` findings of each kind (0: all), and how many more it has."""
    out = []
    for kind, lines in found.items():
        shown = lines[:limit] if limit else lines
        out += shown
        if len(shown) < len(lines):
            out.append(f"... {len(lines) - len(shown)} more of {kind} "
                       f"(`--kinds {kind} --limit 0`)")
    return out


def counted(found: dict[str, list[str]]) -> str:
    return (", ".join(f"{len(lines)} {kind}" for kind, lines in found.items())
            + " finding(s); `gruntz exact marks --write` makes the table again"
            if found else "each one right and needed, none missing")


def _said(mark: Mark) -> str:
    return f"{mark.kind} {mark.unit} {mark.name} " + (
        mark.told if mark.kind == BSS else
        f"through {mark.last} behind {mark.behind}"
        if mark.last != NONE else f"behind {mark.behind}")


def elsewhere(seen: World) -> list[placing.Stray]:
    """The things retail has in another object, without the library members
    that a `mention` row lets arrive at retail's time."""
    asked = {(row.unit, row.symbol)
             for row in mentions.wanted(seen.requests, seen.copies)}
    lines = {(row.unit, row.library) for row in seen.requests
             if (row.unit, row.symbol) in asked}
    told = {row.member for row in seen.requests
            if (row.unit, row.library) in lines}
    return [stray for stray in seen.places.strays if stray.unit not in told]


def source_lines(seen: World, plan: storage.Plan) -> list[str]:
    """What the table cannot say: things retail has in another object, and
    storage that is not as long as ours."""
    out = []
    found = elsewhere(seen)
    groups: dict[tuple, list[placing.Stray]] = defaultdict(list)
    for stray in found:
        groups[stray.unit, stray.home].append(stray)
    here = Counter((s.unit, s.section) for s in found)
    out.append("IN ANOTHER OBJECT  ours <- the object around whose things retail "
               "has them")
    for (unit, home), strays in sorted(groups.items(),
                                       key=lambda item: -len(item[1])):
        kinds = Counter(s.section for s in strays)
        out.append(f"  {unit} <- {home}: " + ", ".join(
            f"{count} {kind}" for kind, count in kinds.most_common()))
        code = len(seen.places.sections.get(unit, {})) + len(
            seen.places.variables.get(unit, {}))
        between = list(dict.fromkeys(
            other for s in strays for other in seen.places.between(s)))
        if not code and len(strays) == sum(
                count for (name, _s), count in here.items() if name == unit):
            out.append("      everything the object has: no object of its own in "
                       "retail, or a library member that")
            out.append("      arrives at another place "
                       "(`python3 -m gruntz.graph.archives`)")
        elif 0 < len(between) <= 3:
            out.append(f"      on both sides of {', '.join(between)}: one object "
                       "in retail, or a thing defined in the wrong one")
        out += [f"      0x{s.rva:06x} {s.section} {s.name}" for s in strays[:4]]
        if len(strays) > 4:
            out.append(f"      ... {len(strays) - 4} more")
    out.append("")
    out.append("VARIABLES  that no order and no room brings into place")
    out += [f"  {t.unit}: {t.name} {t.what}" for t in plan.trouble]
    out.append("")
    out.append("UNREAD STORAGE  that retail has behind a variable of ours (told "
               "as a room)")
    strays = [s for s in seen.places.strays if s.section == ".bss"]
    for spare in sorted(plan.unread, key=lambda s: -s.least):
        if spare.most < 1:
            continue
        have, places = seen.units[spare.unit]
        begin = places[spare.name] + next(v.size for v in have
                                          if v.name == spare.name)
        held = sorted((s.rva, f"{s.name} of {s.unit}") for s in strays
                      if begin <= s.rva < begin + spare.most)
        out.append(f"  {spare.unit}: " + (
            f"{spare.least:,} to {spare.most:,}" if spare.least < spare.most
            else f"{spare.most:,}") + f" bytes behind {spare.name}"
            + (", where retail has " + ", ".join(name for _rva, name in held)
               if held else ""))
    return out


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        prog="gruntz exact marks", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write", action="store_true",
                    help="make config/exact/link-marks.tsv again")
    ap.add_argument("--kinds", metavar="K[,K]", default=",".join(table.KINDS),
                    help="only these kinds: thunk, bss, order, mention")
    ap.add_argument("--limit", type=int, default=40, metavar="N",
                    help="print at most N findings of each kind (0: all)")
    ap.add_argument("--source", action="store_true",
                    help="list what no row can say")
    ap.add_argument("--table", type=Path, default=table.TABLE,
                    help="another table than config/exact/link-marks.tsv")
    a = ap.parse_args(argv)
    kinds = [kind for kind in a.kinds.split(",") if kind]
    if not kinds or set(kinds) - set(table.KINDS):
        ap.error(f"--kinds takes {', '.join(table.KINDS)}")
    try:
        old = table.read(a.table)
        seen = world(old)
        if a.source:
            _rows, plan = rows(seen, [BSS])
            print("\n".join(source_lines(seen, plan)))
            return 0
        if a.write:
            new, plan = rows(seen, kinds)
            marks = [m for m in old if m.kind not in kinds] + new
            wrote = table.write(marks, a.table)
            before, after = table.count(old), table.count(marks)
            print(f"[exact] {a.table.name}: {table.counted(marks)} row(s)"
                  + ("" if wrote else ", as before"))
            for line in seen.alone:
                print(f"[exact]   {line}")
            for kind in kinds:
                if before[kind] != after[kind]:
                    print(f"[exact]   {kind}: {before[kind]:,} -> {after[kind]:,}")
            print(f"[exact] no row can say {len(elsewhere(seen))} thing(s) "
                  "retail has in another object"
                  + (f" and {len(plan.trouble)} length(s) of variables"
                     if plan else "") + ": `gruntz exact marks --source`")
            return 0
        found = findings(seen, old, kinds)
    except (ToolError, OSError, ValueError) as error:
        print(f"[exact] {error}", file=sys.stderr)
        return 1
    told = [m for m in old if m.kind in kinds]
    print("\n".join(f"[exact] {line}" for line in listed(found, a.limit)
                    + [f"{table.counted(told)} row(s): {counted(found)}"]))
    return 1 if found else 0
