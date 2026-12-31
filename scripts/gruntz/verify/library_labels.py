"""gruntz.verify.library_labels - no game code on an unresolved library label (normal).

functions_static_libs.tsv marks a row `AMBIG` when the routine at that address
was named by bytes that several library routines share (`CString::MakeUpper`,
`MakeLower` and `MakeReverse` differ only in the CRT routine they call). The
Model takes an AMBIG row as a claim, so the comparison accepts its name: a
game function that calls the wrong member of the family still scores 100%.

This gate fails when a claimed game function references a library address
whose winning label is still `AMBIG`. It lists the function, the site, and
the library symbols whose bytes fit the address. Resolve the row: read the
routine (`gruntz sema disasm <rva>`; its callee or constant tells the family
apart), set the name, raise the confidence, and make the source call what
retail calls.

A row that cannot be told apart stays `AMBIG` and is admitted, by address and
name, in config/cleanliness/ambiguous-library-labels.tsv. An entry there that
no longer admits anything is itself a finding, so the list stays exact.

    python3 -m gruntz.verify.library_labels
"""

from __future__ import annotations

import sys
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import REPO

ALLOW = REPO / "config/cleanliness/ambiguous-library-labels.tsv"
LIBRARIES = ("NAFXCW.LIB", "LIBCMT.LIB", "LIBCIMT.LIB")
SCL_EXTERNAL, SCL_STATIC, SCL_LABEL = 2, 3, 6


class Reference(NamedTuple):
    function: str       # the referencing game function
    unit: str
    site: int           # rva of the rel32 or absolute field
    target: int         # rva of the library routine, thunks followed


def read_allow(path: Path | None = None) -> set[tuple[int, str]]:
    """{(rva, name)} of the admitted rows."""
    path = path or ALLOW
    out = set()
    if not path.is_file():
        return out
    for line in path.read_text().splitlines():
        cells = line.split("\t")
        if line.startswith("#") or len(cells) < 2 or cells[0] == "rva":
            continue
        out.add((int(cells[0], 16), cells[1]))
    return out


def ambiguous_rows(claims=None) -> dict[int, str]:
    """{rva: name} of the AMBIG rows of functions_static_libs.tsv."""
    if claims is None:
        from gruntz.retail_labels import providers
        claims = providers.functions_static_libs()
    return {c.rva: c.name for c in claims
            if c.meta.get("confidence", "").upper() == "AMBIG"}


def references(targets: set[int]) -> tuple[list[Reference], int]:
    """Every rel32 call or jump and every relocated address inside a claimed
    game function that reaches one of `targets`, incremental-link thunks and
    jump forwarders followed. Also the number of game functions looked at."""
    from gruntz.sema.image import retail
    from gruntz.sema.index import index
    img, idx = retail(), index()

    def reached(rva: int) -> int | None:
        for _ in range(4):
            if rva in targets:
                return rva
            nxt = img.jmp_target(rva) if img.is_text(rva) else None
            if nxt is None:
                return None
            rva = nxt
        return rva if rva in targets else None

    out = []
    for target, sites in img.call_index.items():
        hit = reached(target)
        if hit is None:
            continue
        for site, _op in sites:
            owner = idx.owner(site)
            if idx.is_src(owner):
                out.append(Reference(owner.name, owner.unit, site + 1, hit))
    for site, target in img.reloc.items():
        if not img.is_text(site):
            continue
        hit = reached(target)
        if hit is None:
            continue
        owner = idx.owner(site)
        if idx.is_src(owner):
            out.append(Reference(owner.name, owner.unit, site, hit))
    n_src = sum(1 for b in idx.model.functions if idx.is_src(b))
    return sorted(out, key=lambda r: (r.target, r.site)), n_src


def candidates(rva: int, limit: int = 6) -> list[str]:
    """The toolchain library symbols whose bytes, relocated fields masked,
    equal retail's at `rva`: the family the label has to be chosen from."""
    try:
        return _candidates(rva)[:limit]
    except (OSError, RuntimeError, ValueError):
        return []


_LIBRARY_INDEX = None


def _library_index():
    """[(library:member, symbol, masked bytes, masked offsets)] of every code
    symbol in the toolchain's static libraries."""
    global _LIBRARY_INDEX
    if _LIBRARY_INDEX is not None:
        return _LIBRARY_INDEX
    from gruntz.core.paths import msvc_dir
    from gruntz.delink.coffx import Obj
    from gruntz.verify.link_layout import (Member, archive_members,
                                           section_mask)
    rows = []
    for lib in LIBRARIES:
        path = msvc_dir() / "lib" / lib
        if not path.is_file():
            continue
        for name, body in archive_members(path.read_bytes()):
            try:
                member = Member(f"{path.stem.lower()}:{name}", Obj(body))
            except (ValueError, IndexError, KeyError):
                continue
            by_section: dict[int, list[tuple[int, str]]] = {}
            for row in member.symbols:
                if not row:
                    continue
                symbol, value, secnum, scl = row
                if secnum <= 0 or scl not in (SCL_EXTERNAL, SCL_STATIC, SCL_LABEL):
                    continue
                section = member.section(secnum)
                if not section["characteristics"] & 0x20 \
                        or symbol == section["name"] or symbol.startswith("$L"):
                    continue
                by_section.setdefault(secnum, []).append((value, symbol))
            for secnum, symbols in by_section.items():
                blob = member.obj.section_payload(secnum)
                mask = [site for site, _n in section_mask(member, secnum)]
                starts = sorted({v for v, _ in symbols}) + [len(blob)]
                for value, symbol in symbols:
                    end = starts[starts.index(value) + 1]
                    body_ = bytearray(blob[value:end])
                    holes = tuple(s - value for s in mask
                                  if value <= s <= end - 4)
                    for hole in holes:
                        body_[hole:hole + 4] = bytes(4)
                    while body_ and body_[-1] in (0xCC, 0x90):
                        body_.pop()
                    if len(body_) - 4 * len(holes) >= 3:
                        rows.append((member.label, symbol, bytes(body_), holes))
    _LIBRARY_INDEX = rows
    return rows


def _candidates(rva: int) -> list[str]:
    from gruntz.sema.image import retail
    img = retail()
    fits = []
    for label, symbol, body, holes in _library_index():
        got = img.read(rva, len(body))
        if got is None:
            continue
        got = bytearray(got)
        for hole in holes:
            got[hole:hole + 4] = bytes(4)
        if bytes(got) == body:
            fits.append((-len(body), symbol, label))
    return [f"{symbol} [{label}]" for _size, symbol, label in sorted(fits)]


def judge(refs: list[Reference], ambiguous: dict[int, str],
          allow: set[tuple[int, str]], describe=candidates) -> list[str]:
    """The findings: one per referenced AMBIG row that is not admitted, and
    one per admitted entry that admits nothing."""
    by_target: dict[int, list[Reference]] = {}
    for ref in refs:
        if ref.target in ambiguous:
            by_target.setdefault(ref.target, []).append(ref)
    out = []
    for rva in sorted(by_target):
        name = ambiguous[rva]
        if (rva, name) in allow:
            continue
        fits = describe(rva)
        out.append(f"0x{rva:06x}  {name} is AMBIG and game code references "
                   f"it; candidates: {'; '.join(fits) if fits else '(none found in the toolchain libraries)'}")
        for ref in by_target[rva]:
            out.append(f"    site 0x{ref.site:06x} in {ref.function} "
                       f"[{ref.unit}]")
    for rva, name in sorted(allow):
        if ambiguous.get(rva) != name:
            out.append(f"0x{rva:06x}  {name} is admitted in {ALLOW.name} but "
                       f"is not an AMBIG row: drop the entry")
        elif rva not in by_target:
            out.append(f"0x{rva:06x}  {name} is admitted in {ALLOW.name} but "
                       f"no game function references it: drop the entry")
    return out


def findings() -> tuple[list[str], int]:
    ambiguous = ambiguous_rows()
    allow = read_allow()
    refs, n_src = references(set(ambiguous) | {rva for rva, _ in allow})
    if n_src == 0:
        return (["library-labels: 0 claimed game functions - extraction "
                 "broke; refusing to pass vacuously"], 0)
    return judge(refs, ambiguous, allow), n_src


def gate_findings() -> list[str]:
    return findings()[0]


def main(argv=None) -> int:
    import argparse
    argparse.ArgumentParser(
        prog="gruntz verify library-labels", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    bad, n = findings()
    for line in bad:
        print(line, file=sys.stderr)
    if bad:
        if n == 0:
            return 1
        print("library-labels: FATAL - game code references a library label "
              "that is still AMBIG (or the admitted list is stale). Name the "
              "routine from its bytes and its library member, raise the "
              "confidence, and make the source call what retail calls.",
              file=sys.stderr)
        return 1
    print(f"library-labels: OK - {n} game functions, none references an "
          f"AMBIG library label ({len(ambiguous_rows())} AMBIG row(s) remain, "
          f"{len(read_allow())} admitted)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
