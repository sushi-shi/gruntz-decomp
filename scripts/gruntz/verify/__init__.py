"""gruntz.verify - the VERIFY/BANK slice: MAX-ledger banking + the regression
gate + the README score block.

    python3 -m gruntz.verify status        current summary + the regression
                                           report (rva-keyed), bankable
                                           improvements, renames, losses -
                                           exit 0 always (it reports)
    python3 -m gruntz.verify check         same computation; exit nonzero on a
                                           REAL regression (a fresh below-bank
                                           dip, an unbanked loss, or a hard
                                           report failure) - the MAX gate
    python3 -m gruntz.verify bank          preconditions (bankable tree), then
                                           update config/match_baseline.tsv
                                           under the src_hash rules and refresh
                                           the README score block. A MANUAL
                                           act: nothing regenerates the
                                           baseline automatically.
    python3 -m gruntz.verify fingerprints  refresh the per-function source
                                           fingerprint cache (clangd range
                                           hashes; bank runs this itself)
    python3 -m gruntz.verify selftest      NEGATIVE CONTROLS: feed every
                                           ported gate a known violation and
                                           assert it FAILS (a gate nobody has
                                           seen fail is a green light, not a
                                           check), then clean input passes
    python3 -m gruntz.verify merge-lists   row merge of a conflicted review
                                           list or todo table (merge-baseline
                                           does the score ledger)
    python3 -m gruntz.verify apply-verdicts FILE
                                           a lane's pending verdicts into the
                                           review lists (--check: only read)
    python3 -m gruntz.verify <gate>        run one ported gate/audit module
                                           (see the list below); `check
                                           --tier fast|normal|full|link`
                                           runs them in tiers (default
                                           fast,normal - the graph's edge)

Ported doctrine (from the frozen gruntz-old/match/status.py, never imported):
the retail RVA is the BODY's identity (a vanished row whose rva is still
occupied is a rename/move, not a loss; the high-water travels by rva);
best_pct is gated by src_hash (same hash + a different % banks the high mark -
TU composition moved, not the source; a CHANGED hash resets best to cur - the
old peak belonged to source that no longer exists); hist_pct never resets
except when the rva moves under a name.

Input surface: build/objdiff/compare-new/report.json (falling back to
build/objdiff/report.json), config/match_baseline.tsv, the Model
(gruntz.model.resolve) for rva/unit joins, config/units.toml for the module
rollup, and git for the bankable-tree precondition only.

Writes: config/match_baseline.tsv from `bank` ONLY, README.md's marked block
from `bank` and `readme` ONLY, and each gate's committed floor from its own
`--update` bless ONLY - never from a gate run or a build edge. Gates otherwise write nothing but build/gen/ scratch
(the fingerprint cache, the .LIB symbol cache, the layout and data-access
maps), which is derived and regenerated.
"""

from __future__ import annotations

_SUBS = ("status", "check", "bank", "readme", "merge-baseline", "merge-lists",
         "apply-verdicts", "fingerprints", "selftest")

#: the ported gate/audit modules, runnable as `gruntz verify <name>`. MOST are
#: also a tier member of `check --tier` (gruntz.verify.tiers); the ones in
#: _QUERY_ONLY below are read-only oracles no tier runs - they answer a
#: question, they do not return findings.
_GATES = {"board": "gruntz.verify.board", "bans": "gruntz.verify.bans",
          "casts": "gruntz.verify.casts",
          "compiler-artifacts": "gruntz.verify.compiler_artifacts",
          "constants": "gruntz.verify.constants",
          "enum-domains": "gruntz.verify.enum_domains",
          "enum-reuse": "gruntz.verify.enum_reuse",
          "globals": "gruntz.verify.globals_ledger",
          "names": "gruntz.verify.names_ledger",
          "label-style": "gruntz.verify.label_style",
          "include-order": "gruntz.verify.include_order",
          "unique-names": "gruntz.verify.unique_names",
          "unit-names": "gruntz.verify.unit_names",
          "library-overlap": "gruntz.verify.library_overlap",
          "library-labels": "gruntz.verify.library_labels",
          "tu-order": "gruntz.verify.tu_order",
          "data-tu-order": "gruntz.verify.data_tu_order",
          "bss-order": "gruntz.verify.bss_order",
          "thunk-order": "gruntz.verify.thunk_order",
          "dead-code": "gruntz.verify.dead_code",
          "undefined-closure": "gruntz.verify.undefined_closure",
          # the one gate whose module lives OUTSIDE gruntz.verify: the wall
          # ledger's count certifications are re-measured by the same
          # gruntz.walls.recheck the campaign runs by hand. Registering the
          # module rather than a forwarding shim keeps ONE implementation, and
          # keeps the tier label typeable (`gruntz verify review-claims`).
          "review-claims": "gruntz.walls.recheck",
          "vtables": "gruntz.verify.vtables",
          "vtable-scan": "gruntz.verify.vtable_scan",
          "alloc-size": "gruntz.verify.alloc_size",
          "assert-relocs": "gruntz.verify.assert_relocs",
          "data-relocs": "gruntz.verify.data_relocs",
          "caller-callee": "gruntz.verify.caller_callee",
          "data-access": "gruntz.verify.data_access",
          "data-coverage": "gruntz.verify.data_coverage",
          "library-data-refs": "gruntz.verify.library_data_refs",
          "layout": "gruntz.verify.layout",
          "link-tier": "gruntz.verify.link_tier",
          "eh-data": "gruntz.verify.eh_data"}

#: runnable as `gruntz verify <name>` but in NO tier: read-only oracles, not
#: gates. `vtable-scan` enumerates the image's vtables (verify.vtables is the
#: gate over it); `layout` is the field-offset oracle verify.data_access
#: consumes; `unit-names` lists the units called otherwise than their source.
#: None returns findings, so none can fail a build.
_QUERY_ONLY = ("layout", "library-data-refs", "unit-names", "vtable-scan")

#: Audits that are deliberately explicit and not part of a normal build tier:
#: `constants`, `enum-reuse`, `globals` and `names` parse the whole source
#: tree; `bss-order` and `thunk-order` report on the names of .bss globals and
#: of functions, `eh-data` on exception tables, and fail only under their own
#: --gate. `globals`, `names` and
#: `constants --ledger` keep the cleanup review lists of config/reviews in step
#: with source.
_STANDALONE = ("bss-order", "constants", "eh-data", "enum-reuse", "globals",
               "names", "thunk-order")

#: tier label -> verb, where the two spellings differ. gruntz.verify.tiers
#: labels the bans row `vtable-bans` (so do docs/tooling/tooling-map.md and every
#: printed tier line), while the module and the verb are `bans`; without this
#: the label names no runnable command.
_ALIASES = {"vtable-bans": "bans"}


def _usage(stream=None) -> None:
    import sys
    out = stream or sys.stdout
    print(__doc__.strip(), file=out)
    gates = sorted(g for g in _GATES
                   if g not in _QUERY_ONLY and g not in _STANDALONE)
    print("\ngates (each also run by `check --tier`): " + ", ".join(gates),
          file=out)
    print("standalone audits (no tier runs these): "
          + ", ".join(sorted(_STANDALONE)), file=out)
    print("read-only oracles (no tier runs these): "
          + ", ".join(sorted(_QUERY_ONLY)), file=out)


def main(argv=None) -> int:
    import sys
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv and argv[0] in _ALIASES:
        argv[0] = _ALIASES[argv[0]]
    known = _SUBS + tuple(_GATES)
    if not argv:
        _usage(sys.stderr)
        print("\ngruntz verify: pick a verb or a gate from the lists above",
              file=sys.stderr)
        return 2
    if argv[0] in ("-h", "--help"):
        _usage()
        return 0
    if argv[0] not in known:
        _usage(sys.stderr)
        print(f"\ngruntz verify: unknown verb/gate {argv[0]!r} - pick one of "
              f"the names listed above", file=sys.stderr)
        return 2
    sub, rest = argv[0], argv[1:]
    if sub == "fingerprints":
        from gruntz.verify.fingerprints import main as fp_main
        return fp_main(rest)
    if sub == "merge-baseline":
        from gruntz.verify.merge_baseline import main as mb_main
        return mb_main(rest)
    if sub == "merge-lists":
        from gruntz.verify.merge_lists import main as ml_main
        return ml_main(rest)
    if sub == "apply-verdicts":
        from gruntz.verify.pending import main as av_main
        return av_main(rest)
    if sub == "selftest":
        from gruntz.verify.selftest import main as st_main
        return st_main(rest)
    if sub in _GATES:
        import importlib
        mod = importlib.import_module(_GATES[sub])
        sys.argv = [f"gruntz verify {sub}", *rest]
        return mod.main(rest)
    from gruntz.verify import verbs
    sys.argv = [f"gruntz verify {sub}", *rest]
    return {"status": verbs.cmd_status, "check": verbs.cmd_check,
            "bank": verbs.cmd_bank, "readme": verbs.cmd_readme}[sub](rest)
