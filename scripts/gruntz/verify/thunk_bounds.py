"""gruntz.verify.thunk_bounds - what `thunk-order --bounds fitting` reports.

The names nobody here chose leave a slot of retail's jump table about twenty
buckets. Our own names that fit, and that stand in ascending order with all of
those, leave it a fifth of that (`Table.sides` in thunk_order.py). A name of
ours can be wrong and fit by chance, and would then be a wrong bound, so a
verdict under the narrow slot always comes with

* the names on either side of it: `rtti`/`library`, or `ours`;
* the chance an unrelated name has under the narrow slot and under the wide one.

Three verdicts are left:

    fits      between its neighbours
    suspect   between the proven names, but not between ours: this name or a
              neighbour it contradicts is wrong
    OUT       not even between the proven names: certainly wrong

The summary lists the suspects, and the names the review list calls proven that
are out of place all the same, with the type in their signature that is still a
name of ours.
"""

from __future__ import annotations

import re
from typing import NamedTuple

from gruntz.verify import thunk_order as order

ROW_HEAD = (f"  {'':7} {'rva':10}  bucket in interval  chance   wide  "
            f"{'bounded by':13}  name")
COLUMNS = ["bounds", "wide_low", "wide_high", "wide_chance"]
#: the word for a name that fits only between the proven names
SUSPECT = "suspect"

_TYPES = re.compile(r"(?:[VUT]|W4)([A-Za-z_]\w*)@")


def word(table, thunk) -> str:
    """`fits`, `suspect` or `OUT`."""
    if table.fits(thunk):
        return "fits"
    return SUSPECT if table.bounds == order.FITTING and \
        table.fits(thunk, order.PROVEN) else "OUT"


def _side(thunk) -> str:
    return "end" if thunk is None else thunk.proof or "ours"


def resting(table, thunk) -> str:
    """What the verdict on a name rests on: its neighbours, low one first. A
    name outside the wide slot is refuted by the proven names alone."""
    verdict = word(table, thunk)
    sides = table.sides(thunk.index, None, order.PROVEN if verdict == "OUT" else None)
    return "/".join(map(_side, sides))


def chances(table, thunk) -> str:
    """The chance of an unrelated name, and the wide slot's where it differs."""
    text = f"{table.chance(thunk.index):.2%}"
    return text if table.bounds == order.PROVEN else \
        f"{text} ({table.chance(thunk.index, order.PROVEN):.2%} between proven names)"


def row(table, thunk) -> str:
    verdict = word(table, thunk)
    found = table.judge(thunk.index, None,
                        order.PROVEN if verdict == "OUT" else None)
    mark = thunk.proof if thunk.proof and found.fits else verdict
    return (f"  {mark:7} {thunk.target:#010x}  {found.bucket:5} in {found.low:5}.."
            f"{found.high:<5} {table.chance(thunk.index):6.2%} "
            f"{table.chance(thunk.index, order.PROVEN):6.2%}  "
            f"{resting(table, thunk):13}  {thunk.name}"
            + ("   [shares a neighbour's bucket: the order of first mention decides]"
               if found.fits and found.tie else ""))


def cells(table, slot, verdict: str) -> list:
    """The further columns of one row of the table that --tsv writes."""
    if verdict == "not judged":
        return ["", "", "", ""]
    low, high = table.window(slot, None, order.PROVEN)
    return [resting(table, table.thunks[slot]), low, high,
            f"{table.chance(slot, order.PROVEN):.4f}"]


def window_lines(table, thunk) -> list[str]:
    low, high = table.window(thunk.index, None, order.PROVEN)
    before, after = table.sides(thunk.index)
    return [f"  between the proven names {low}..{high}: {high - low + 1} wide, "
            f"{table.chance(thunk.index, order.PROVEN):.2%}",
            *(f"  bounded {text} by {_side(other)} {other.name}"
              for text, other in (("below", before), ("above", after)) if other)]


# --- the two lists of the summary ---------------------------------------------

class Suspect(NamedTuple):
    thunk: object
    verdict: object            # the narrow one
    against: list              # the names in order that it contradicts


def suspects(table) -> list[Suspect]:
    """The names that fit between the proven ones and not between ours."""
    out = []
    for thunk in table.judged:
        if word(table, thunk) != SUSPECT:
            continue
        found = table.judge(thunk.index)
        first, last = table._ends(thunk.index, found.buckets)
        _best, kept = order.certain(table._samples(first, last, found.buckets,
                                                   {thunk.index}))
        out.append(Suspect(thunk, found, [
            table.thunks[slot] for slot, value in kept
            if (slot < thunk.index) == (value > found.bucket) and value != found.bucket]))
    return out


def reviewed() -> dict[str, tuple[str, str]]:
    """`Class::Method`, a free function or a type -> (verdict, provenance) of
    the review list of names; {} without a list."""
    from gruntz.core import tsv
    from gruntz.verify.names_ledger import LEDGER
    if not LEDGER.is_file():
        return {}
    return {row["name"]: (row["verdict"], row["provenance"])
            for row in tsv.read(LEDGER)[2]
            if row["kind"] in ("method", "function", "class", "struct", "enum", "union")}


def known_as(name: str) -> str:
    """The name of the review row for a decorated name."""
    parts, scope = order.split(name), order.owner(name)
    if parts is None or parts.head.startswith("?"):
        return scope                    # a special member is named by its class
    return f"{scope}::{parts.head}" if scope else parts.head


def is_proven(entry: tuple[str, str] | None) -> bool:
    """Is a name certain: a type that the review list does not hold is the
    SDK's or the toolchain's."""
    return entry is None or entry[0] == "proven" or entry[0].startswith("auto:")


def misplaced(table, rows: dict) -> list[tuple[object, str]]:
    """(function, likely reason) of the names reviewed as proven whose slot
    refutes them: the slot tests the types of the signature too, and a review
    row stands for every overload."""
    out = []
    fitting = {known_as(t.name) for t in table.judged if table.fits(t, order.PROVEN)}
    for thunk in table.judged:
        if rows.get(known_as(thunk.name), ("",))[0] != "proven" or \
                table.fits(thunk, order.PROVEN):
            continue
        if known_as(thunk.name) in fitting:
            out.append((thunk, "the review row is shared with an overload that fits"))
            continue
        parts = order.split(thunk.name)
        names = [order.owner(thunk.name), *_TYPES.findall(parts.type)]
        open_ = [name for name in dict.fromkeys(names)
                 if name and not is_proven(rows.get(name))]
        out.append((thunk, "still a name of ours: " + ", ".join(open_) if open_ else
                    "no type of ours in it: access, constness, a plain type, or the "
                    "name"))
    return out


def run_lines(table) -> list[str]:
    length, certain = table.run()
    fitting = sum(1 for t in table.judged if table.fits(t, order.PROVEN))
    return [f"bounds: the {len(table.proven):,} proven names and {len(certain):,} of "
            f"ours. Of the {fitting:,} that fit between proven names, {length:,} "
            f"stand in one ascending order with all of them; {length - len(certain)} "
            f"of these could be exchanged for a neighbour and bound nothing"]


def summary_lines(table, top: int | None) -> list[str]:
    """Who the verdicts rest on, the suspects, and the proven names that are
    out of place."""
    judged = table.judged
    words = {thunk.index: word(table, thunk) for thunk in judged}
    good = [t for t in judged if words[t.index] == "fits"]
    on_ours = sum(1 for t in good if "ours" in resting(table, t))
    wide = sum(table.chance(t.index, order.PROVEN) for t in judged)
    lines = [f"  between the proven names alone a wrong name fits "
             f"{wide / max(1, len(judged)):.2%} of the time",
             f"  {on_ours:,} of the {len(good):,} that fit are bounded by a name of "
             f"ours on at least one side"]
    rows = reviewed()
    found = suspects(table)
    lines += ["", f"names that fit between the proven names and contradict ours: "
              f"{len(found)}"]
    for thunk, verdict, against in found[:top]:
        lines.append(
            f"  {thunk.target:#010x}  {verdict.bucket:5} in {verdict.low:5}.."
            f"{verdict.high:<5} {chances(table, thunk)}  {thunk.name}"
            f"   [{rows.get(known_as(thunk.name), ('no review',))[0]}]")
        lines += [f"      against {table.judge(other.index).bucket:5}  {other.name}"
                  f"   [{rows.get(known_as(other.name), ('no review',))[0]}]"
                  for other in against[:3]]
        if len(against) > 3:
            lines.append(f"      and {len(against) - 3} more that agree with each other: "
                         "this name is the wrong one")
    if top is not None and len(found) > top:
        lines.append(f"  ... {len(found) - top} more (--top 0)")
    wrong = misplaced(table, rows)
    lines += ["", f"names reviewed as proven that are out of place: {len(wrong)}"]
    lines += [f"  {thunk.target:#010x}  {thunk.name}   ({reason})"
              for thunk, reason in wrong]
    return [*lines, ""]
