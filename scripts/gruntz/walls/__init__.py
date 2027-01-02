"""gruntz.walls - the wall-breaking slice: the remaining matching campaign.

    gruntz walls inventory        the derived worklist (report x Model x
                                  match_baseline) - ascending historical MAX
    gruntz walls abstractions     classify every sub-100 row by the semantic
                                  level to inspect before source-shape work
    gruntz walls diagnose <fn>    classify one wall from the normalized pair:
                                  referent -> inline/call-set -> cfg -> regalloc
                                  --source adds verified VC5 candidate lines at
                                  the first difference, --asm expands the pair
    gruntz walls diff <fn>        the WHOLE function, ours and retail's aligned,
                                  each differing instruction marked with its
                                  class (register, order, operand, call, ...)
    gruntz walls keys <fn>        the orders of two operands that are not
                                  retail's, their sort keys, and whether a count
                                  of names or other temporaries would turn them
    gruntz walls priorities <fn>  the registers that are not retail's, and which
                                  value's priority is short by how much
    gruntz walls inline-model     the cl 5.0 inline-budget model. `--gap <rva>`
                                  names the call-set delta and reports the base
                                  obj's candidacy evidence. A defined COMDAT
                                  proves inline visibility; an undefined or
                                  absent symbol is ambiguous and needs source,
                                  /Ob0, or call-site-topology evidence.
                                  `--gap <spec.json>` quantifies the deficit
                                  once cb is known; --measure-cb titrates cb
                                  with the real compiler
    gruntz walls inline-trace <u> record the unit's inline decisions through
                                  the traced c2.exe (identity-checked)
    gruntz walls register-trace <u>
                                  inspect VC5 scratch requests, add --colors for global
                                  assignments and --blocks for their priorities
                                  (--root TEXT filters by function)
    gruntz walls stack-trace <u>  inspect VC5 stack slots and the values sharing them
                                  (--root TEXT filters by function)
    gruntz walls inline-solve <fn>
                                  replay the traced root and search the
                                  edits that give retail's call set
    gruntz walls inline-budget <fn>
                                  by how much each call that one side expands
                                  misses, and a function's cost line by line
    gruntz walls inline-price <helper>
                                  which cost of a helper gives every function
                                  that expands it retail's calls
    gruntz walls inline-reach <fn>
                                  force retail's inline decisions and score:
                                  is the wall inline-budget alone?
    gruntz walls semdiff <fn>     OPERAND-LEVEL adjudication of one pair:
                                  exclusive fp/disp/store/imm keys, plus the
                                  ordered referent sequence a masked diff
                                  structurally cannot show
    gruntz walls semsweep <tsv>   the same screen over a worklist range
    gruntz walls emission         check raw object order and linked owners
    gruntz walls initializers     compare startup helpers and storage in
                                  objects or a linked image (--linked EXE)
    gruntz walls switchmap <fn>   switch jump tables: the cases whose arms
                                  reach different constants, referents or
                                  callees (--all: every sub-100 row)
    gruntz walls aggregate-copies rep-movs count sieve; a source/CFG lead,
                                  never proof until block merging is excluded
    gruntz walls aggdecl          aggregate-vs-scalar declaration sieve per
                                  member pair (--control re-proves it)
    gruntz walls aggscan          by-value aggregate argument sieve, keyed on
                                  the callee over the whole image
    gruntz walls valuetemp        by-value struct temp sieve: an inlined
                                  accessor's dead half-store in the frame
    gruntz walls eh <fn>          the exception tables, ours beside retail's:
                                  the objects, temporaries and `new`s the
                                  function has to undo, also below 100
    gruntz walls eh-frame         /GX frame-presence + unwind-state sieve,
                                  cause-tagged (inline/merge/state-flow/object)
    gruntz walls global-refs      global read-COUNT sieve (the cached-global
                                  bug class; --calibrate = detector-bug rate)
    gruntz walls stale-markers    @early-stop markers sitting on 100% bodies
    gruntz walls patterns <sweep> image-wide sweeps for mechanisms that closed
                                  a wall once: cc (calling convention), flags
                                  (x87 profile shape; --try = profile A/B),
                                  inline, loops (rotation), ctors (store order)
    gruntz walls review           source-hash-scoped reviewer ledger
    gruntz walls recheck          re-measure the counts a review certifies
                                  against today's pair
    gruntz walls priors           both prior-verdict stores for a worklist -
                                  the comment above the RVA() pin AND the
                                  review ledger row - screened before any A/B

diagnose, diff, keys, priorities, semdiff, eh, register-trace, stack-trace,
inline-trace, inline-budget, inline-price and inline-solve take `--try [PLACE=]FILE`: the same answer for another source of
the unit, or another header, with the tree and the build left as they are; and
`--count N`: as it compiles with N names more in front.

The worklist is derived from the compare report every time. The review
ledger records reviewer progress and invalidates each row when its source
hash changes; it is not evidence that a reconstruction is correct.

Input surface: the Model, the compare out-dir (report.json + normalized
objs), config/match_baseline.tsv, tool.objdump/tool.cl, delink.coffx (the
shared COFF topology reader). Read-only except inline-model's scratch
harness compiles under build/inline-model/, inline-trace's build/c2-shim/ and
build/inline-trace/, inline-reach's build/inline-reach/, and `patterns flags
--try`'s under build/patterns/.
"""

from __future__ import annotations

_SUBS = {"inventory": "gruntz.walls.inventory",
         "abstractions": "gruntz.walls.abstractions",
         "diagnose": "gruntz.walls.diagnose",
         "inline-model": "gruntz.walls.inline_model",
         "inline-trace": "gruntz.walls.inline_trace",
         "inline-budget": "gruntz.walls.inline_cost",
         "inline-price": "gruntz.walls.inline_price",
         "register-trace": "gruntz.walls.register_trace",
         "stack-trace": "gruntz.walls.stack_trace",
         "inline-solve": "gruntz.walls.inline_solve",
         "inline-reach": "gruntz.walls.inline_reach",
         "aggregate-copies": "gruntz.walls.aggregate_copies",
         "eh": "gruntz.walls.eh",
         "eh-frame": "gruntz.walls.eh_frame",
         "aggscan": "gruntz.walls.aggscan",
         "aggdecl": "gruntz.walls.aggdecl",
         "valuetemp": "gruntz.walls.valuetemp",
         "global-refs": "gruntz.walls.global_refs",
         "diff": "gruntz.walls.wholediff",
         "keys": "gruntz.walls.operand_keys",
         "priorities": "gruntz.walls.priorities",
         "semdiff": "gruntz.walls.semdiff",
         "semsweep": "gruntz.walls.semdiff",
         "emission": "gruntz.walls.emission",
         "initializers": "gruntz.walls.initializers",
         "switchmap": "gruntz.walls.switchmap",
         "stale-markers": "gruntz.walls.stale_markers",
         "patterns": "gruntz.walls.patterns",
         "priors": "gruntz.walls.priors",
         "recheck": "gruntz.walls.recheck",
         "review": "gruntz.walls.reviews"}


def check_unit(unit: str | None) -> str | None:
    """`--unit` filters answer 0/none for a name nobody has - which reads as a
    clean result rather than a typo. Reject an unknown unit here instead."""
    if unit is None:
        return None
    import sys
    from gruntz.manifest import find_unit
    try:
        return find_unit(unit)
    except ValueError as error:
        print(f"[walls] {error}"
              "\n        `gruntz sema map units` lists the units that claim rows",
              file=sys.stderr)
        raise SystemExit(2) from None


def main(argv=None) -> int:
    import importlib
    import sys
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__.strip())
        return 0 if argv else 2
    if argv[0] not in _SUBS:
        print(f"gruntz walls: unknown verb {argv[0]!r} (have: "
              f"{', '.join(_SUBS)})", file=sys.stderr)
        return 2
    mod = importlib.import_module(_SUBS[argv[0]])
    sys.argv = [f"gruntz walls {argv[0]}", *argv[1:]]
    entry = mod.sweep_main if argv[0] == "semsweep" else mod.main
    from gruntz.tool import limits, wine
    try:
        with limits.ended_by_signals():
            return entry(argv[1:])
    except wine.Stopped as error:
        print(f"[{argv[0]}] {error}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print(f"[{argv[0]}] stopped", file=sys.stderr)
        return 130
