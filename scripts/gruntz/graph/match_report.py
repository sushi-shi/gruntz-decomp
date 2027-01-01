"""gruntz.graph.match_report - what `gruntz match` says about a unit.

Three questions, each with its own section:

    below 100 now         where the unit stands: every function below 100 with
                          its score, the banked MAX and the all-time peak
                          (every function with --scores)
    moved in this run     what this compile did: the score of the report it
                          replaced and the score now
    MAX changes           what a bank would do: an edited function against the
                          MAX it replaces, an unchanged one that beats its MAX

A function is the same one after a rename: the bank and the earlier report are
joined by name first and by retail address second.

`trial_lines` prints the first two for alternative sources (`--try`), one
score column for each.
"""

from __future__ import annotations

from pathlib import Path
from typing import NamedTuple

from gruntz.verify.baseline import EPS

EXACT = 100.0
#: Below this the line of a function also says how many of its instructions
#: stand beside retail's: objdiff gives every version of a hard function 0.00.
HARD = 50.0
#: So many notes of a trial are printed; a renamed class can have a hundred.
NOTES = 12

Key = tuple[str, str]                      # (unit, decorated name)


class Function(NamedTuple):
    name: str
    rva: int | None
    now: float
    before: float | None                   # None: the earlier report lacks it
    best: float | None                     # the banked MAX; None: no row
    hist: float | None
    kind: str                              # the MAX change, "" for none
    at_max: bool                           # MAX is 100 with this source

    @property
    def moved(self) -> bool:
        return self.before is not None and abs(self.now - self.before) > EPS


class Previous:
    """The scores of the report a run replaces."""

    def __init__(self, scores: dict[Key, float], rvas: dict[Key, int]):
        self.scores = scores
        self.by_rva = {rvas[key]: pct for key, pct in scores.items() if key in rvas}

    def get(self, key: Key, rva: int | None) -> float | None:
        if key in self.scores:
            return self.scores[key]
        return self.by_rva.get(rva) if rva is not None else None

    @classmethod
    def load(cls, report: Path, bindings: Path) -> "Previous":
        """Empty when there is no earlier report."""
        from gruntz.core import tsv
        from gruntz.verify import scores
        if not report.is_file():
            return cls({}, {})
        rvas = {}
        if bindings.is_file():
            rvas = {(row["unit"], row["name"]): tsv.rint(row["rva"])
                    for row in tsv.read(bindings)[2] if row["name"] and row["unit"]}
        return cls(scores.functions(scores.load(report)), rvas)


def judge(now: float, row: dict | None, edited: bool) -> tuple[str, bool]:
    """(the MAX change, whether MAX is 100 with this source).

    An unchanged function keeps its banked MAX, so a lower score changes
    nothing; it is a change only above MAX. An edited function's MAX becomes
    its new score: `drop` when the edit moved its score down, `reset` when the
    score held and only the new source hash lowers MAX (the peak stays)."""
    if row is None:
        return "new", now >= EXACT
    if not edited:
        return ("up" if now > row["best"] + EPS else ""), \
            max(row["best"], now) >= EXACT
    if now > row["best"] + EPS:
        kind = "up"
    elif row["best"] - now > EPS:
        # the score held against the BANK, as the MAX gate classifies it: the
        # earlier report may already contain the edit
        kind = "reset" if abs(now - row["cur"]) <= EPS else "drop"
    else:
        kind = "edited" if now < EXACT else ""
    return kind, now >= EXACT


def functions(unit: str, after: dict[Key, float], previous: Previous, bank: dict,
              rvas: dict[Key, int], fp) -> list[Function]:
    """The unit's functions, lowest score first."""
    from gruntz.verify.classify import index_by_rva, rebound
    from gruntz.verify.fingerprints import real_edit
    by_rva = index_by_rva(bank)
    out = []
    for key, now in after.items():
        if key[0] != unit:
            continue
        rva = rvas.get(key)
        row = bank.get(key)
        if row is None:
            row = bank.get(by_rva.get(rva))
        elif rebound(row.get("addr"), rva):
            row = None                     # the name labels another body now
        edited = row is not None and real_edit(row["fp"], fp(*key))
        kind, at_max = judge(now, row, edited)
        out.append(Function(key[1], rva, now, previous.get(key, rva),
                            row and row["best"], row and row["hist"], kind, at_max))
    return sorted(out, key=lambda f: (f.now, f.name))


def _pct(value: float | None) -> str:
    return f"{'-':>7}" if value is None else f"{value:7.2f}"


def _rva(value: int | None) -> str:
    return f"{'':8}" if value is None else f"0x{value:06x}"


def unit_lines(unit: str, rows: list[Function], *, told: list[str] = (),
               every: bool = False, table: bool = True, tallies: dict = {}
               ) -> list[str]:
    """The report of one unit. `every` lists exact functions too; without
    `table` the standing is counted, not listed. `tallies` holds the aligned
    instructions of the hard functions (gruntz.walls.wholediff)."""
    if not rows:
        return [f"{unit}: no paired functions in the report"]
    below = [f for f in rows if f.now < EXACT]
    moved = [f for f in rows if f.moved]
    changes = [f for f in rows if f.kind]
    lines = [f"{unit}: {sum(f.at_max for f in rows)}/{len(rows)} at MAX 100, "
             f"{len(below)} below 100 now, {len(moved)} moved in this run"]
    lines += [f"  {line}" for line in told]
    shown = rows if every else below
    if shown and (table or every):
        lines.append(f"  {'every function' if every else 'below 100 now'}:")
        lines.append(f"    {'now':>7} {'max':>7} {'peak':>7}  {'rva':<8}  function")
        lines += [f"    {_pct(f.now)} {_pct(f.best)} {_pct(f.hist)}  {_rva(f.rva)}  {f.name}"
                  + (f"  [{tallies[f.name]}]" if f.name in tallies else "")
                  for f in shown]
    if moved:
        lines.append("  moved in this run:")
        lines.append(f"    {'before':>7} {'now':>7}  {'rva':<8}  function")
        lines += [f"    {_pct(f.before)} {_pct(f.now)}  {_rva(f.rva)}  {f.name}"
                  for f in sorted(moved, key=lambda f: (f.now - f.before, f.name))]
    if changes:
        lines.append("  MAX changes:")
        lines.append(f"    {'max':>7} {'now':>7}  {'rva':<8}  function  [kind]")
        lines += [f"    {_pct(f.best)} {_pct(f.now)}  {_rva(f.rva)}  {f.name}  [{f.kind}]"
                  for f in changes]
    else:
        lines.append("  no MAX change")
    return lines


def hard(scores: dict[str, float]) -> list[str]:
    """The functions of some scores whose aligned instructions are worth a look."""
    return [name for name, pct in scores.items() if pct < HARD]


def trial_lines(unit: str, trials: list[tuple[str, str, dict[str, float]]],
                tree: dict[str, float], bank: dict, rvas: dict[Key, int], *,
                every: bool = False, tallies: dict[str, dict] = {},
                notes: dict[str, list[str]] = {}) -> list[str]:
    """Alternative sources, each (column head, file, scores), against the
    tree's last scores: every function that
    is below 100 in some column or differs between two (all with `every`).
    The names are those of the build's labels, for a function the trial renames
    too; one it no longer emits scores 0. `tallies` holds {column head:
    {function: its aligned instructions}} of the hard ones, `notes` lines to
    print below a column's own."""
    lines = [f"{unit}: {len(tree)} function(s) in the tree, "
             f"{sum(pct >= EXACT for pct in tree.values())} exact"]
    columns = [scores for _head, _path, scores in trials]
    heads = [head for head, _path, _scores in trials]
    for head, path, scores in trials:
        deltas = [scores.get(name, 0.0) - pct for name, pct in tree.items()]
        lines.append(f"  {head}: {path}: {sum(pct >= EXACT for pct in scores.values())} exact, "
                     f"{sum(d > EPS for d in deltas)} up, {sum(d < -EPS for d in deltas)} down")
        said = notes.get(head, [])
        lines += [f"    {line}" for line in said[:NOTES]]
        if len(said) > NOTES:
            lines.append(f"    ... and {len(said) - NOTES} more")
    shown = []
    for name in sorted({*tree, *(name for scores in columns for name in scores)}):
        values = [scores.get(name) for scores in columns] + [tree.get(name)]
        known = [value for value in values if value is not None]
        if every or len(known) < len(values) or min(known) < EXACT \
                or max(known) - min(known) > EPS:
            shown.append((values, name))
    if not shown:
        return [*lines, "  every function is exact in every column"]
    lines.append("    " + " ".join(f"{head:>7}" for head in [*heads, "tree", "max", "peak"])
                 + f"  {'rva':<8}  function")
    for values, name in sorted(shown, key=lambda r: ([v if v is not None else -1.0
                                                      for v in r[0]], r[1])):
        row = bank.get((unit, name)) or {}
        differs = len({None if v is None else round(v, 2) for v in values}) > 1
        lines.append(f"  {'*' if differs else ' '} "
                     + " ".join(_pct(v) for v in [*values, row.get("best"), row.get("hist")])
                     + f"  {_rva(rvas.get((unit, name)))}  {name}")
        lines += [f"        {head:>7}: {tallies[head][name]}" for head in [*heads, "tree"]
                  if name in tallies.get(head, ())]
    return lines
