"""Replay a proposed VC5 library layout against the objects' external symbols.

Link order gives the arriving members, not the contents of the original .LIBs.
For a single uninterrupted archive search, the oldest satisfied undefined
symbol can only move forward. A backwards step bounds that search. Keep the
chosen groups fixed when recompiling so a new first use remains observable.
"""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import struct

from gruntz.core.coff import Coff
from gruntz.core.paths import REPO, RETAIL
from gruntz.tool import ToolError


@dataclass(frozen=True)
class Pull:
    unit: str
    requester: str
    symbol: str
    position: int


def first_uses(cmdline, arrivals, symbols):
    """Walk a measured arrival sequence. Only strong, unresolved externals pull."""
    provided = set()
    waiting = {}
    serial = 0

    def load(unit):
        nonlocal serial
        for name, value, section, storage in symbols[unit]:
            if storage != 2:
                continue
            if section > 0:
                provided.add(name)
                waiting.pop(name, None)
            elif section == 0 and not value and name not in provided and name not in waiting:
                waiting[name] = serial, unit
                serial += 1

    for unit in cmdline:
        load(unit)
    for unit in arrivals:
        hits = [(waiting[name], name) for name, _, section, storage in symbols[unit]
                if storage == 2 and section > 0 and name in waiting]
        if hits:
            (position, requester), symbol = min(hits)
            yield Pull(unit, requester, symbol, position)
        else:
            yield Pull(unit, "", "", -1)
        load(unit)


def layout(path=RETAIL / "link_order.tsv", groups=REPO / "config/link_archives.tsv"):
    """Read the measured order separately from the provisional archive partition."""
    order = {}
    ranks = set()
    for lineno, line in enumerate(path.read_text().splitlines(), 1):
        if line.startswith("#") or not line.strip():
            continue
        fields = line.split("\t")
        if len(fields) < 5:
            raise ToolError(f"{path}:{lineno}: incomplete link order row")
        seq, unit, _, _, kind = fields[:5]
        if kind == "comdat-owner":
            continue
        if not seq.isdecimal() or not unit or kind not in ("cmdline", "lib"):
            raise ToolError(f"{path}:{lineno}: invalid link order row")
        rank = int(seq)
        if rank in ranks or unit in order:
            raise ToolError(f"{path}:{lineno}: duplicate sequence or unit for {unit}")
        ranks.add(rank)
        order[unit] = (rank, kind)
    members = {}
    number = 0
    for line in groups.read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        number += 1
        for unit in line.split("\t"):
            if unit in members:
                raise ToolError(f"{unit} belongs to two archive groups in {groups}")
            members[unit] = f"band{number:02}.lib"
    expected = {unit for unit, (_, kind) in order.items() if kind == "lib"}
    if members.keys() != expected:
        raise ToolError(f"archive membership differs from {path}: "
                        f"{', '.join(sorted(expected ^ members.keys()))}")
    return order, members


def partition(objs: list[Path], report: Path, *, ordered=False):
    """Prepare stock LIB inputs. Preserve any explicit command-line order."""
    order, members = layout()
    cmdline = [p for p in objs if p.stem not in members]
    if not ordered:
        cmdline.sort(key=lambda p: order.get(p.stem, (float("inf"),))[0])
    libs = sorted((p for p in objs if p.stem in members), key=lambda p: order[p.stem][0])
    groups = {}
    for p in libs:
        groups.setdefault(members[p.stem], []).append(p)
    symbols = {}
    for p in objs:
        try:
            symbols[p.stem] = Coff(p).symbols
        except (ValueError, struct.error, IndexError) as exc:
            raise ToolError(f"cannot read the symbols of {p}: {exc}") from exc
    previous = None
    lines = ["unit\tarchive\trequester\tsymbol\tqueue\tfinding"]
    for pull in first_uses([p.stem for p in cmdline], [p.stem for p in libs], symbols):
        group = members[pull.unit]
        finding = ""
        if pull.position < 0:
            finding = "no unresolved symbol"
        elif previous and pull.position < previous.position:
            if group == members[previous.unit]:
                finding = "earlier request in same archive"
            else:
                finding = "search boundary"
        if finding and finding != "search boundary":
            print(f"[link] {pull.unit}: {finding} in measured pull order")
        lines.append(f"{pull.unit}\t{group}\t{pull.requester}\t{pull.symbol}\t"
                     f"{pull.position}\t{finding}")
        previous = pull
    report.write_text("\n".join(lines) + "\n")
    print(f"[link] archive requests -> {report}")
    return cmdline, [(name, sorted(groups[name])) for name in sorted(groups)]
