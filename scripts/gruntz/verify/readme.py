"""gruntz.verify.readme - the README score block + the one-time reconciliation.

The block between the markers is generated; nothing outside them is touched.
The first overwrite of an OLD-pipeline block (recognized by its generator
signature) emits a RECONCILIATION - the old block's numbers against the newly
computed ones, delta attributed per class - printed loudly, never written into
the README. The new numbers are the truth; they are not bent to match the old
block.
"""

from __future__ import annotations

import re

from gruntz.core.paths import REPO
from gruntz.core.score import percent

README = REPO / "README.md"
RM_START = "<!-- match-score:start -->"
RM_END = "<!-- match-score:end -->"
OLD_SIGNATURE = "gruntz.match.status"     # the frozen pipeline's generator tag
NEW_SIGNATURE = "python3 -m gruntz.verify bank"


def _pct(num: float, den: float) -> float:
    return 100.0 * num / den if den else 0.0


def module_of(source: str) -> str:
    """Group units for the rollup by the meaningful path component."""
    from pathlib import PurePosixPath
    parts = PurePosixPath(source).parts
    if not parts:
        return "?"
    if parts[0] in ("src", "vendor") and len(parts) > 1:
        return parts[1]
    return parts[0]


def unit_modules() -> dict[str, str]:
    from gruntz import manifest
    return {u["unit"]: module_of(u.get("source", ""))
            for u in manifest.units()}


def _md_table(headers: list[str], aligns: str, rows: list[list[str]]) -> list[str]:
    widths = [len(h) for h in headers]
    for r in rows:
        for i, c in enumerate(r):
            widths[i] = max(widths[i], len(c))

    def cell(text: str, i: int) -> str:
        return text.rjust(widths[i]) if aligns[i] == "r" else text.ljust(widths[i])

    def row(cells: list[str]) -> str:
        return "| " + " | ".join(cell(c, i) for i, c in enumerate(cells)) + " |"

    sep = ["-" * (w - 1) + ":" if a == "r" else ":" + "-" * (w - 1)
           for w, a in zip(widths, aligns)]
    return [row(headers), "| " + " | ".join(sep) + " |", *(row(r) for r in rows)]


def collect_modules(umeas: dict[str, dict]):
    """Per-module aggregates from the (EH-carved) unit measures, plus the
    started-unit fuzzy-weighted sum + code."""
    modules = unit_modules()
    mods: dict[str, dict] = {}
    started_fzw = 0.0
    started_code = 0
    for unit, m in umeas.items():
        mod = modules.get(unit, "?")
        tc = int(m.get("total_code") or 0)
        fz = float(m.get("fuzzy_match_percent") or 0.0)
        a = mods.setdefault(mod, {"tc": 0, "mc": 0, "fzw": 0.0, "tf": 0,
                                  "mf": 0, "units": 0, "cw": 0.0})
        a["tc"] += tc
        a["mc"] += int(m.get("matched_code") or 0)
        a["fzw"] += fz * tc
        a["tf"] += int(m.get("total_functions") or 0)
        a["mf"] += int(m.get("matched_functions") or 0)
        a["units"] += 1
        started_fzw += fz * tc
        started_code += tc
    return mods, started_fzw, started_code


def score_weights(cur: dict, ledger: dict, sizes: dict,
                  mods: dict, modules: dict, targets: set) -> dict:
    """Fill each module's MAX exact count (`mx`) and MAX churn weight (`cw`,
    sum (MAX - CUR) * bytes), and return the whole-tree CUR/MAX/HIST exact
    counts and churn weights. `ledger` is the would-be banked ledger, so an
    edited function's MAX is its new CUR.

    `targets` are the RVAs of the denominator (`universe.target_rvas`). A
    scored row outside it, a compiler-made `$E` helper, is counted on neither
    side, so that the denominator less the exact count is what is left."""
    for a in mods.values():
        a["cw"], a["mx"] = 0.0, 0
    tot = {"cur": 0, "max": 0, "hist": 0, "cw": 0.0, "hw": 0.0}
    for key, pct in cur.items():
        row = ledger.get(key) or {}
        if row.get("addr") is not None and row["addr"] not in targets:
            mod = modules.get(key[0], "?")
            if mod in mods:
                mods[mod]["tf"] -= 1
            continue
        mx = max(row.get("best", pct), pct)
        hs = max(row.get("hist", mx), mx)
        size = sizes.get(key, 0)
        tot["cur"] += pct >= 100.0
        tot["max"] += mx >= 100.0
        tot["hist"] += hs >= 100.0
        tot["cw"] += (mx - pct) * size
        tot["hw"] += (hs - pct) * size
        mod = modules.get(key[0], "?")
        if mod in mods:
            mods[mod]["mx"] += mx >= 100.0
            mods[mod]["cw"] += (mx - pct) * size
    return tot


def render_block(mods: dict, started_fzw: float, started_code: int,
                 eng: dict, tot: dict, told: tuple[int, int] = (0, 0)) -> str:
    """The README score block (between the markers): everything at MAX, plus
    one CUR/MAX/HIST line. Every weight is the report's own size of a function
    (`scores.function_sizes`), and so is the total, to which only what has no
    unit yet adds its size in the Model. `told` says how many functions are
    exact only because the compiler is told counts of names, and by how many
    numbers."""
    tot_fn = eng["real_fn"]
    tot_code = started_code + eng["unmatched_code"]

    rows = []
    for mod in sorted(mods, key=lambda k: -mods[k]["tf"]):
        a = mods[mod]
        fz = (a["fzw"] + a["cw"]) / a["tc"] if a["tc"] else 0.0
        rows.append([f"`{mod}`", f"{a['units']}",
                     f"{a['mx']:,} / {a['tf']:,} ({percent(_pct(a['mx'], a['tf']), 1)}%)",
                     f"{percent(fz, 1)}%"])
    if eng["unmatched_fn"]:
        rows.append(["`(unmatched)`", "—",
                     f"0 / {eng['unmatched_fn']:,} (0.0%)", "0.0%"])
    table = _md_table(["Module", "Units", "Functions exact", "Fuzzy"],
                      "lrrr", rows)

    def fuzzy(extra: float) -> float:
        return (started_fzw + extra) / tot_code if tot_code else 0.0

    block = [
        RM_START,
        "## Match status",
        "",
        f"_Auto-generated by `{NEW_SIGNATURE}`; do not hand-edit. Scores are "
        "MAX (the best of each function's current source)._",
        "",
        f"**{tot['max']:,} / {tot_fn:,} functions exact "
        f"({percent(_pct(tot['max'], tot_fn))}%) &middot; "
        f"{percent(fuzzy(tot['cw']))}% fuzzy.**",
        "",
        *([f"{told[0]:,} of them are exact only because the compiler is told how many "
           f"names stand in front of them, by {told[1]:,} numbers "
           "([names in front](docs/tooling/names-in-front.md)).", ""] if told[0] else []),
        f"{tot_fn - tot['max']:,} functions are below 100 at MAX.",
        "",
        *table,
        "",
        f"_CUR / MAX / HIST: {tot['cur']:,} / {tot['max']:,} / "
        f"{tot['hist']:,} exact &middot; {percent(fuzzy(0.0))}% / "
        f"{percent(fuzzy(tot['cw']))}% / {percent(fuzzy(tot['hw']))}% fuzzy "
        "(defined in AGENTS.md). Totals cover every in-`.text` "
        "reconstruction target; generated and library code is excluded._",
        RM_END,
    ]
    return "\n".join(block)


def current_block() -> str | None:
    text = README.read_text()
    if RM_START in text and RM_END in text:
        return text[text.index(RM_START): text.index(RM_END) + len(RM_END)]
    return None


def write_block(block: str) -> bool:
    """Replace the marked block; True when the README actually changed."""
    text = README.read_text()
    if RM_START in text and RM_END in text:
        pre = text[: text.index(RM_START)]
        post = text[text.index(RM_END) + len(RM_END):]
        new = pre + block + post
    else:
        i = text.index("\n## ")
        new = text[:i] + "\n" + block + "\n" + text[i:]
    if new == text:
        return False
    README.write_text(new)
    return True


def old_block_numbers(block: str) -> dict | None:
    """Pull the headline numbers out of an OLD-pipeline block for the
    reconciliation. None when the block is not the old pipeline's."""
    if OLD_SIGNATURE not in block:
        return None
    out: dict = {}
    m = re.search(r"\*\*Overall \(vs ([^)]+)\): ([\d,]+) / ([\d,]+) functions "
                  r"exact \(([\d.]+)%\) &middot; ([\d.]+)% fuzzy "
                  r"&middot; ([\d.]+)% fuzzy max", block)
    if m:
        out.update(scope=m.group(1),
                   exact=int(m.group(2).replace(",", "")),
                   engine_fn=int(m.group(3).replace(",", "")),
                   exact_pct=float(m.group(4)), fuzzy=float(m.group(5)),
                   fuzzy_max=float(m.group(6)))
    m = re.search(r"Started units alone: ([\d,]+)/([\d,]+) fns exact, "
                  r"([\d.]+)% fuzzy over ([\d,]+) of ([\d,]+)", block)
    if m:
        out.update(started_fn=int(m.group(2).replace(",", "")),
                   started_fuzzy=float(m.group(3)),
                   started_code=int(m.group(4).replace(",", "")),
                   engine_code=int(m.group(5).replace(",", "")))
    m = re.search(r"`matched_data` \(([\d.]+)%\)", block)
    if m:
        out["matched_data_pct"] = float(m.group(1))
    for cat in ("EH unwind funclets", "private lifecycle/cleanup helpers",
                "CRT/MFC library", "jump thunks"):
        m = re.search(re.escape(f"`{cat}`") + r"\s*\|\s*([\d,]+)\s*\|\s*([\d,]+)",
                      block)
        if m:
            out[f"cat:{cat}"] = (int(m.group(1).replace(",", "")),
                                 int(m.group(2).replace(",", "")))
    return out
