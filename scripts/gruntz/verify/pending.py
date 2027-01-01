"""gruntz.verify.pending - the verdicts a lane wrote, put into the lists.

    gruntz verify apply-verdicts FILE...           write them into config/reviews
    gruntz verify apply-verdicts --check FILE...   only say what is wrong

A cleanup lane does not edit the review lists: thirty lanes would conflict in
them. It writes `config/reviews/pending/<lane>.tsv` with the columns

    list    globals | names | constants
    key     the row's key, as the list spells it
    verdict the list's own vocabulary (docs/cleanup/README.md)
    note    the evidence, in one line

and the landing applies the file. A few spellings that lanes use for a
verdict of another list mean one thing only and are translated (`rename:<new>`
on a global, `move` on a name, `bool` on a number; see ALIASES). Anything
else outside the vocabulary is an error with its line number: a verdict that
was guessed would certify what nobody decided.

A lane that renames a thing writes its verdict under the old key. A landing
therefore applies the file before it regenerates the lists, so that the renamed
row takes the verdict along, and once more after it. In the bare-number list,
whose keys end with the name of a local variable, a verdict under the old key
then finds the row by its new one (the changes file of the last
`--extend-ledger` says which). A key that is in no list is reported and
skipped.
"""

from __future__ import annotations

import sys
from collections import Counter
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import REPO
from gruntz.verify import ledger

COLUMNS = ("list", "key", "verdict", "note")


class Verdict(NamedTuple):
    where: str       # file:line
    name: str        # the list
    key: str
    verdict: str
    note: str


def specs() -> dict[str, ledger.Spec]:
    from gruntz.verify import constants_ledger, globals_ledger, names_ledger
    return {"globals": globals_ledger.SPEC, "names": names_ledger.SPEC,
            "constants": constants_ledger.SPEC}


def _joined(*parts: str) -> str:
    return "; ".join(part for part in parts if part)


def translate(name: str, verdict: str, note: str) -> tuple[str, str]:
    """A verdict in the list's own vocabulary, where the meaning is plain."""
    if name == "globals":
        if verdict.startswith("rename:"):
            return "rename", _joined(f"to {verdict.partition(':')[2]}", note)
        if verdict in ("keep", "proven"):
            return "ok", _joined(verdict, note)
    elif name == "names":
        if verdict in ("move", "retype", "delete", "rename"):
            return "todo", f"{verdict}: {note}"
        if verdict == "ok":
            return "keep", note
    elif name == "constants":
        if verdict in ("sdk:BOOL", "bool", "boolean"):
            return "keep", _joined("boolean, b32 true/false", note)
        if verdict == "ok":
            return "keep", note
    return verdict, note


def parse(path: Path, known: dict[str, ledger.Spec] | None = None
          ) -> tuple[list[Verdict], list[str]]:
    """(verdicts, errors) of one pending file."""
    known = known or specs()
    out, errors = [], []
    for number, line in enumerate(Path(path).read_text().splitlines(), 1):
        where = f"{Path(path).name}:{number}"
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        if cells[0] == "list":
            continue
        if len(cells) not in (3, 4):
            errors.append(f"{where}: {len(cells)} column(s), not "
                          f"{' '.join(COLUMNS)} separated by tabs")
            continue
        name, key, verdict = (cell.strip() for cell in cells[:3])
        note = ledger.clean(cells[3]) if len(cells) == 4 else ""
        if name not in known:
            errors.append(f"{where}: no list {name!r} ({', '.join(known)})")
            continue
        verdict, note = translate(name, verdict, note)
        if ledger.is_machine(verdict):
            errors.append(f"{where}: {verdict!r} is the tool's own verdict")
        elif not ledger.valid_verdict(known[name], verdict):
            errors.append(f"{where}: {verdict!r} is no verdict of {name} "
                          f"({' | '.join(known[name].verdicts)})")
        else:
            out.append(Verdict(where, name, key, verdict, note))
    return out, errors


def _places(spec: ledger.Spec, verdicts: dict[str, Verdict], rows: list[dict]
            ) -> dict[str, Verdict]:
    """{key in the list: verdict}. A verdict can stand under the key its row
    had before a local variable was renamed. The other lists do not follow it:
    there a rename is what the verdict asked for, and carries it out."""
    keys = {row[spec.key] for row in rows}
    now = ledger.renamed_keys(spec, rows) if spec.holds_locals else {}
    out = {now[key]: verdict for key, verdict in verdicts.items() if key in now}
    for key, verdict in verdicts.items():
        if key in keys and key not in now:
            out[key] = verdict
    return out


def apply(verdicts: list[Verdict], known: dict[str, ledger.Spec] | None = None
          ) -> tuple[Counter, list[Verdict]]:
    """Write the verdicts into the lists: (rows written per list, verdicts
    whose key is in no list). Only the verdict and the note of a row change."""
    known = known or specs()
    applied: Counter = Counter()
    missing: list[Verdict] = []
    for name, spec in known.items():
        wanted = {v.key: v for v in verdicts if v.name == name}
        if not wanted:
            continue
        rows = ledger.load(spec)
        places = _places(spec, wanted, rows)
        for row in rows:
            verdict = places.get(row[spec.key])
            if verdict is None:
                continue
            wanted.pop(verdict.key, None)
            applied[name] += 1
            if verdict.key == row[spec.key]:
                row[ledger.VERDICT], row[ledger.NOTE] = verdict.verdict, verdict.note
            elif row[ledger.VERDICT] != verdict.verdict \
                    or not row[ledger.NOTE].endswith(verdict.note):
                # else the row took it along, with its own word on the rename
                row[ledger.VERDICT] = verdict.verdict
                row[ledger.NOTE] = f"renamed from {verdict.key}. {verdict.note}".strip()
        missing += wanted.values()
        ledger.save(spec, rows)
    return applied, missing


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser(prog="gruntz verify apply-verdicts",
                                 description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="+", type=Path)
    ap.add_argument("--check", action="store_true",
                    help="read the files and the lists, write nothing")
    args = ap.parse_args(argv)
    known = specs()
    verdicts, errors = [], []
    for path in args.files:
        found, wrong = parse(path, known)
        verdicts += found
        errors += wrong
    for error in errors:
        print(f"[verdicts] {error}", file=sys.stderr)
    if errors:
        print(f"[verdicts] {len(errors)} bad row(s); nothing applied",
              file=sys.stderr)
        return 1
    if args.check:
        found = {name: _places(spec, {v.key: v for v in verdicts if v.name == name},
                               ledger.load(spec)) for name, spec in known.items()}
        keys = {name: {v.key for v in placed.values()} for name, placed in found.items()}
        missing = [v for v in verdicts if v.key not in keys[v.name]]
        counts = Counter(v.name for v in verdicts)
    else:
        counts, missing = apply(verdicts, known)
    for v in missing[:20]:
        print(f"[verdicts] {v.where}: {v.name} has no row {v.key!r} "
              f"({v.verdict}); skipped")
    print("[verdicts] " + (", ".join(f"{name} {count}" for name, count in
                                     sorted(counts.items())) or "none")
          + (f"; {len(missing)} without a row" if missing else "")
          + (" (checked, not written)" if args.check else ""))
    return 0
