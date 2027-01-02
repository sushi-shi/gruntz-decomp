"""gruntz.delink.run - the delink step, end to end.

    python3 -m gruntz.delink.run [--target-dir build/objdiff/target-new]

    Model -> build/pdb/gruntz_named.{yaml,pdb}
          -> build/gen/delink_data_manifest.tsv (+ section manifest)
          -> vostok-delinker -> build/delink/named/
          -> collect <unit>.c.obj for every claimed unit into --target-dir

The address-bucketed seg_NNNN.cpp.obj for the un-named .text remainder stay in
the raw delink dir and are not collected.
"""

from __future__ import annotations

import hashlib
from pathlib import Path

from gruntz.core import tsv
from gruntz.core.paths import BUILD, REPO, RETAIL
from gruntz.delink import data_manifest, pdb_synth, shapes
from gruntz.model import BINDINGS, Model, resolve
from gruntz.tool import ToolError

DELINK_DIR = BUILD / "delink/named"
TARGET_DIR = BUILD / "objdiff/target-new"
RELOC_ALIASES = RETAIL / "reloc_referents.tsv"
#: The digest of the labels TARGET_DIR was delinked with. Only a delink that
#: finished writes it, so after a failed one nobody takes the objects for new.
LABELS = BUILD / "objdiff/.target.labels"


def labels_digest() -> str:
    digest = hashlib.sha256()
    for path in (BINDINGS, RELOC_ALIASES):
        digest.update(path.read_bytes() if path.is_file() else b"")
        digest.update(b"\0")
    return digest.hexdigest()


def up_to_date(units=()) -> bool:
    """Whether the target objects carry the labels of bindings.tsv, and were
    made with the constants of these units' objects as they are now."""
    return LABELS.is_file() and LABELS.read_text().strip() == labels_digest() \
        and shapes.taken(units)


_ABSENT = "relocation alias owner is absent: "


def explain(error: str, model: Model, aliases: Path | None = None) -> str | None:
    """The row behind "owner is absent", in one line: a global that was renamed
    in the source and not in the table."""
    aliases = aliases or RELOC_ALIASES
    owner = error.partition(_ABSENT)[2].split("\n")[0].strip()
    if not owner:
        return None
    for number, line in enumerate(aliases.read_text().splitlines(), 1):
        cells = line.split("\t")
        if len(cells) > 4 and cells[3] == owner:
            start = (int(cells[1], 16) - int(cells[4], 16)) & 0xFFFFFFFF
            now = sorted({b.name for b in model.data if b.rva == start and b.name})
            return (f"{aliases.relative_to(REPO) if aliases.is_relative_to(REPO) else aliases}"
                    f":{number}: no label defines {owner} (the reference from function "
                    f"{cells[0]} to {cells[1]}); " + (
                        f"{start:#x} is called {' or '.join(now)} now" if now else
                        f"nothing is labelled at {start:#x}"))
    return None


def units(model: Model) -> list[str]:
    """The unit stems to collect a <unit>.c.obj for: the source unit census
    (extraction's per-TU fragment cache), falling back to the claimed units.
    A unit whose only claims are data still gets a (data-only) object."""
    from gruntz.retail_labels.fragments import FRAGMENTS
    if FRAGMENTS.is_dir():
        stems = sorted(p.stem for p in FRAGMENTS.glob("*.tsv"))
        if stems:
            return stems
    return sorted({b.unit for b in model.functions + model.data
                   if b.channel in (*pdb_synth.UNIT_CHANNELS, "src") and b.unit})


def run(model: Model | None = None, target_dir: Path = TARGET_DIR,
        delink_dir: Path = DELINK_DIR) -> dict:
    """Delink the whole image and collect every unit's target object. An object
    whose bytes did not change keeps its time stamp, so normalize does not redo
    its pair."""
    model = model or resolve()
    labels = labels_digest() if target_dir.resolve() == TARGET_DIR.resolve() else None
    taken = shapes.text(shapes.every()) if labels else ""
    if labels:
        LABELS.unlink(missing_ok=True)

    synth = pdb_synth.synth(model)
    data_manifest.generate(model)

    from gruntz.tool import delinker
    try:
        out = delinker.delink(
            synth["pdb"], pdb_synth.retail().pe.path, delink_dir,
            data_manifest=data_manifest.OUTPUT,
            data_section_manifest=data_manifest.SECTION_OUTPUT,
            reloc_alias_manifest=RELOC_ALIASES)
    except ToolError as error:
        row = explain(str(error), model)
        if row is None:
            raise
        raise ToolError(row) from error
    if out.strip():
        print(out.strip().splitlines()[-1])

    wanted = units(model)
    target_dir.mkdir(parents=True, exist_ok=True)
    collected, missing = [], []
    for unit in wanted:
        src, out = delink_dir / f"{unit}.c.obj", target_dir / f"{unit}.c.obj"
        if src.exists():
            data = src.read_bytes()
            if not out.exists() or out.read_bytes() != data:
                fresh = out.with_name(f".{out.name}.new")
                fresh.write_bytes(data)
                fresh.replace(out)
            collected.append(unit)
        else:
            out.unlink(missing_ok=True)
            missing.append(unit)
    kept = {f"{unit}.c.obj" for unit in collected}
    for path in target_dir.iterdir():
        if path.name not in kept:
            path.unlink()
    print(f"[delink] collected {len(collected)}/{len(wanted)} unit obj(s) "
          f"-> {target_dir}")
    if missing:
        print(f"[delink]   no named functions yet for: {', '.join(missing)}")
    if labels:
        shapes.TAKEN.write_text(taken)
        LABELS.write_text(labels + "\n")
    return {"collected": collected, "missing": missing}


#: vostok-delinker messages whose text names a SYMPTOM, with the operational
#: cause that actually produces them. Keyed on a fragment of the tool's own
#: output; the hint is appended, the tool's words are never replaced.
_DELINKER_HINTS = (
    ("relocation alias owner is absent",
     "this is what a STALE vostok-delinker on $PATH prints: the binary "
     "predates the reloc-alias manifest schema this tree writes. Check "
     "`which vostok-delinker` against the flake's own "
     "`result/bin/vostok-delinker`, or re-enter `nix develop`."),
    ("missing manifest",
     "the manifests are delink's own inputs - run `gruntz build` (or "
     "`python3 -m gruntz.delink.data_manifest`) first."),
    ("No such file or directory",
     "vostok-delinker is not on $PATH - run inside `nix develop`."),
)


def main(argv=None) -> int:
    import argparse
    import sys

    ap = argparse.ArgumentParser(
        prog="gruntz delink", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--target-dir", type=Path, default=TARGET_DIR,
                    help="where the collected <unit>.c.obj land "
                         f"(default: {TARGET_DIR})")
    ap.add_argument("--delink-dir", type=Path, default=DELINK_DIR,
                    help="the delinker's raw output dir "
                         f"(default: {DELINK_DIR})")
    a = ap.parse_args(argv)
    try:
        run(target_dir=a.target_dir, delink_dir=a.delink_dir)
    except (ToolError, OSError) as e:
        sys.stdout.flush()
        print(f"[delink] FAILED: {e}", file=sys.stderr)
        for needle, hint in _DELINKER_HINTS:
            if needle in str(e):
                print(f"[delink] {hint}", file=sys.stderr)
                break
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
