---
name: wall-identifier
description: Classify a Gruntz matching WALL before spending effort on it. When a reconstruction plateaus below 100% and no spelling obviously closes it, name WHICH cl 5.0 decision diverged - inline/call-set, control flow, register/schedule, or masked/referent - and route to the lever for that class. Start with `gruntz walls diagnose <rva>`. Use when a function is stuck, when triaging plateaus, when asked "why won't this match" or "what kind of wall is this". Use with `match` to choose an evidence-backed edit.
---

# wall-identifier — classify the wall before fighting it

The pinned cl 5.0 SP3 is deterministic: `bytes = f(preprocessed TU, flags)`.
Retail came out of the same `f` from real source, so every function is
reducible in principle; the job is finding which *input* differs. The unit of
reproduction is the whole TU: some residue is front-end state no local body
edit can reach. Check the owning translation unit and shared headers before
changing a function whose shape already agrees.

## Start here

- `gruntz walls diagnose <rva> --asm` — classifies the residual from the same
  normalized base/target pair objdiff scores (no recompile): first divergence
  class, call/branch/return counts, and both sides' leading instructions.
- `gruntz walls diagnose <rva> --source` locates the first differing byte or
  relocation beside the candidate's verified VC5 lines. Add `--asm` to
  follow earlier definitions and later branch destinations.
- `gruntz walls semdiff <rva>` — operand, FP-opcode, constant, and ordered
  referent comparison over that pair.
- `gruntz walls switchmap <rva>` — switch jump tables: the cases whose arm
  mapping differs from retail's (a reordered table scores near-exact).
- `gruntz sema match <unit|rva>` — current % vs best-ever (proven headroom?).
- `gruntz sema disasm <rva> --blocks` — retail-only basic-block view.
- `gruntz verify assert-relocs <rva>` — the actual referent set, unmasked.

Per class, once the class is known:

- inline / call-set: `gruntz walls inline-trace <unit> --root <name>`,
  `gruntz walls inline-solve <rva>`, `gruntz walls inline-reach <rva>`
  (`docs/tooling/inline-solver.md`).
- cleanup lifetimes: `gruntz walls eh <rva>` for the decoded tables of one
  function, `gruntz walls eh-frame` for the state stores in the code.
- register / schedule: `gruntz walls register-trace <unit> --root <name>`
  (`--blocks`, `--colors`) and `gruntz walls stack-trace <unit> --root <name>`
  (`docs/tooling/tooling-map.md`).
- image-wide sieves for a mechanism that closed a wall once:
  `gruntz walls aggregate-copies`, `gruntz walls global-refs`,
  `gruntz walls patterns` (`docs/tooling/pattern-sweeps.md`).

`diagnose`, `diff`, `semdiff`, `eh`, `register-trace`, `stack-trace`, `inline-trace`
and `inline-solve` take `--try FILE`: the same answer for another source or
header, with the tree left as it is.

`gruntz walls` and `gruntz sema` exit 1 to answer "differs"; that is a
result, not a failed command.

Percentage is not size. A low score usually has one structural error behind
it, and a large function near 100 can hold more unmatched code than a small
one far below. `AGENTS.md` sets the work order; use size only to choose among
walls of the same class.

## The four classes, in routing order

Do not call a wall class N while class N-1 still diverges.

| class | deciding signal | lever |
|---|---|---|
| **masked / referent** | masked bytes agree, relocation records differ | check the named owner, site, type and offset |
| **inline / call-set** | out-of-line CALL multiset differs | body completeness, inline boundary, or duplicated call tail |
| **control flow** | block, branch, or ret COUNTS differ | source construct — structural `match` work |
| **register / schedule** | counts and branch sequence agree; operand order, spills, coloring differ | inspect live ranges and the source-shape checklist |

### inline / call-set

`/O2` on cl 5.0 is `/Ob1`: unmarked ordinary non-template functions stay calls.
Instantiated template members can expand without `inline`
(`docs/vc5/patterns/vc5-template-members-inline-without-inline-keyword.md`).
Eligible bodies expand under a per-CALLER budget
(`docs/vc5/patterns/inline-budget-emits-ool-comdat.md`; cl 5.0 has no VC6 S=14
cliff).

- The class is **inline / call-set**, not "inline budget". A call-count delta
  can also be a duplicated or merged call-carrying exit tail, and an
  equal-count callee substitution can be a wrong identity. Name the differing
  sites before choosing a lever.
- `REPEATED-SITE DELTA` (a direct callee present on both sides with different
  counts) does not distinguish a per-site inline decision from a cross-jumped
  call tail. Locate the sites and check the retail jumps first.
- A missing expansion usually means the CALLER's body is incomplete — budget
  follows statement mass. Finish the caller before touching the callee.
- `gruntz walls inline-model --gap <rva>` reports candidacy evidence;
  `--measure-cb` titrates the budget with the real compiler.
  `llvm-nm build/objdiff/base/*.obj | grep <mangled>` screens which TUs emit a
  COMDAT.
- Never land a forcing device (PMF ref, dllexport, artificial caller) to
  materialize a COMDAT.

### control flow

A count mismatch is a reconstruction problem. cl 5.0's exit merging has three
source-selected regimes — separate returns, `goto fail` to one exit, and a
total `||`/`&&` collapse — plus loop-form effects (`while` versus
`do/while`, backward gotos). See the `match` lever catalog (`../match/references/levers.md`), sections 6-7.

One narrow exception is proven: when the first real divergence is an earlier
register rotation and every extra edge is confined to the returns of an
inlined value-only accessor, register availability can decide whether global
optimization factors the caller tail. That is a branch- or return-count delta
downstream of coloring with no authored CFG difference. Require the complete
signature — same guards, call set, constants, and ordered referents; only the
accessor-return tail differs; source-shaped result/receiver/scope controls are
byte-flat. It is not permission to relabel an ordinary branch mismatch from
counts alone: follow the first divergence.

### register / schedule

Reached by elimination only. First exhaust the source-shape checklist
(`../match/references/levers.md`): widths, cv/ref boundaries,
local census and lifetimes, helper boundaries, statement grouping. One
misplaced register op can mean the TYPE is wrong (a member array modeled as
scalars, a lost aggregate). Use debug records, other callers and retained
copies to constrain the local or helper in question.

Some of these choices come from in front of the function: its text and types
are right, and it turns with the number of names the compiler has counted
before it. `gruntz names-in-front <unit>` shows which counts make which
function exact; the count is told to the compiler by a table and the source
stays as it is (`docs/tooling/names-in-front.md`). A choice that no count
turns and no evidence distinguishes is bounded: document the residue and
stop. Never add declarations or respell the body to steer the allocator.

`register-trace` and `stack-trace` observe the compiler's own requests,
queue, costs and slots in a verified compile of our source. Compare requests
in compiler order and find the first value whose treatment differs, then look
for its source cause: how a nested call argument is staged, a temporary's
lifetime, a cached pointer versus a direct load, a local's scope. A trace or
a model names a candidate cause; it does not prove a residue unreachable from
source, and it says nothing about retail's source. Confirm every explanation
with `gruntz match`.

### masked / referent

Objdiff relocation scoring is strict (target name/address, pointed-to data,
DIR32 addends), and a masked diff by construction cannot show a wrong callee.
If the masked bodies agree while the score sits below 100, audit with
`gruntz verify assert-relocs` and fix the labeling/identity model; the source
shape is not the question.

## Cleanup lifetimes

The unwind-state stores and the cleanup funclets are clues to object
lifetimes, and they cut across the four classes: a state difference can sit
behind a call-set, CFG or stack difference. Read them before trying
spellings. Inspect construction, destruction, throwing calls, scope and
inlining together; frame presence or a state-store count alone is not an
object census (`docs/vc5/patterns/eh-frame-presence-is-a-source-fact.md`).
The unwind map itself (`gruntz walls eh <rva>`) is stronger than the stores: it
has one state per object or `new`, with what undoes it, whatever the code
looks like.
Never fabricate a destructible local to obtain a frame.

## Doctrine

- **The tools propose, never apply.** A solver, trace or model prints a lead
  for the matching agent to review against retail evidence. Budget-steering
  or state-steering code is never the fix; restore the structure the lead
  points to.
- **A tool's own metric is a proxy.** A call-set, register or branch distance
  can improve while the score falls, or stay flat. Treat a tool's ranking as
  an order of hypotheses: apply the edit, run `gruntz match`, and read the
  bytes and ordered relocations.
- **The VC5 compile of the intended TU is the sole verdict.**
- **A flat result is evidence about the probe, not the function.** A sweep
  that moved nothing did not reach the input that differs
  (`docs/vc5/patterns/tu-state-probe-family-decides-reachability.md`).
- **A heuristic validated on one unit is not validated.** Check it on the
  unit most likely to break it, and check how many rows it actually covered
  before believing a verdict over a whole unit.
- **Do not grind a bounded wall.** A masked/referent row is labeling work.
  A residue with every applicable lever family disposed by evidence is
  recorded and left: it stays visible through the derived inventory, the MAX
  ledger, and a valid `@early-stop` marker; never a hand-kept wall ledger.

Consolidate a reusable lever under `docs/vc5/patterns/README.md` only with
bounded A/B evidence.

## Seen on VC6, unproven on VC5

The HoMM3 ancestor of this doctrine is VC6-specific. Each item is a
hypothesis to test with a compiled A/B on cl 5.0, not a fact about it:

- The VC6 register-allocator model: creation order, the preference table and
  first-fit order as an explanation of an ESI/EDI swap.
- `/Ob2` semantics, its initial budget formula, and the S=14 save-gate cliff.
  cl 5.0's own replay rule is measured in `docs/tooling/inline-solver.md`.
- An EH cleanup chain is emitted only for a region that can throw, so a
  state-count difference names a missing statement or a callee that is
  nothrow on one side (for example `operator delete` declared through
  `<new>`).
- Adding an unused type or changing the include set renumbers front-end
  symbol handles and moves an unrelated function; matching retail's include
  closure is the lever. On cl 5.0 only the effect is recorded (the
  translation-unit pattern above), not this cause.
- Split guards and one joined `||` guard compile alike. On cl 5.0 the lever
  catalog (section 6) records them as separate tail-merging regimes, so test
  before assuming either.

The cl 5.0 IL tap is proven (`/d1il<prefix>` capture, `/d2il<prefix>` feed),
but there is no production IL-diff verb.
