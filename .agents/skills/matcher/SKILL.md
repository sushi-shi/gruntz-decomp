---
name: matcher
description: Reconstruct and byte-match Gruntz C++ functions, translation units, classes, globals, and referents against retail GRUNTZ.EXE with MSVC 5.0 SP3. Use for function matching, low historical-MAX work, TU reconstruction, class/type recovery, vtable or calling-convention recovery, relocation/referent correction, data modeling, and diagnosing a plateau before declaring it bounded.
---

# Gruntz matcher

Recover the source structure that explains retail bytes. `AGENTS.md` holds the
authority, modeling rules, and validation cadence; this skill is the working
loop. Use `wall-identifier` to classify a plateau. Choose the next edit from
a source or binary observation and predict which instructions it explains.

Do not write per-function plan files or formal matching plans unless the user
asks. A brief note of target, hypothesis, and next compiler control is enough.

## Choose work

- Work the lowest HIST rows first from `gruntz walls inventory --todo`
  (default output is truncated; pass `--limit N`), or recover `HIST > MAX`
  rows (CUR/MAX/HIST are defined in `AGENTS.md`). A bounded `@early-stop`
  stays in that derived queue; there is no hand-kept exclusion ledger.
- Do not revisit a function whose MAX is 100%. Do not investigate an
  unrelated current-score dip; the MAX gate decides regressions at merge
  preparation (`gruntz build verify`).
- Before inventing a spelling, run `gruntz walls priors <rva>`: many rows
  already carry a written verdict in the source comment or review ledger.

## Evidence pass (before editing)

```sh
gruntz walls diagnose <rva> --asm   # first divergence class, counts, both sides
gruntz walls diagnose <rva> --source # verified candidate lines near the first difference
gruntz walls semdiff <rva>          # operands, FP opcodes, constants, ordered referents
gruntz walls register-trace <unit> --root <name> # inspect local register requests
gruntz walls register-trace <unit> --root <name> --blocks # global choices and block contributions
gruntz walls stack-trace <unit> --root <name> # inspect stack slots and argument reuse
gruntz walls inline-trace <unit> --root <name>  # inspect the decisions in a caller
gruntz walls inline-solve --check <unit>        # validate the replay without searching
gruntz walls switchmap <rva>        # switch case -> arm mapping vs retail's tables
gruntz sema disasm <rva>            # retail assembly (never a decompile)
gruntz sema xref <rva>              # callers/callees, identity
gruntz sema class <Class>           # vtable slots, hierarchy
```

Also read the whole source function, declaration, callers, callees, adjacent
family members, class layout, and any lineage candidate
(`gruntz lineage inventory`). Resolve identity or layout doubts before calling
a row codegen residue. Mine history every time:

```sh
git log -S'<function-name>' -- src include config/match_baseline.tsv
git log -G'<mangled-name>.*100\.0000' -- config/match_baseline.tsv
```

For `HIST > MAX`, recover the exact source-hash transition before
inventing new forms.

## Reconstruct, then compare

Prioritize hypotheses by evidence:

1. surviving/source-oracle body and complete family;
2. identity, ABI, ownership, type, layout, referent, or missing-body defects;
3. authentic inline/helper/macro/operator/constructor boundaries;
4. local census, scope, lifetime, initialization, parameter reuse, and
   statement/control-flow shape;
5. expression, loop, library/MFC idiom, and evaluation order.

When reviewing a shared helper, check surviving debug records or a retained
out-of-line copy, then compare the same operation across its callers. A
candidate `/Z7` line locates compiled code in our source. Only independent
evidence can establish the original source structure.

A missing out-of-line copy is not evidence against an inline helper. A
trivial accessor or setter (front-end cost ≤ 40) is exempt from the inline
budget, so cl always expands it and it leaves no out-of-line copy in retail. Retail's
bytes cannot distinguish `World()->SoundRegistry()` from
`m_world->m_soundRegistry`, but the inline sites change the caller's budget
arithmetic. When an inline-budget measurement (`gruntz walls inline-model`,
threshold probes) says sites are missing, adopt the repeated accessor
spellings that supply them, at every site in the tree, instead of waiting for
retail to prove each accessor exists.

[references/levers.md](references/levers.md) catalogs the levers that have
produced exact closures; scan it so the search is not limited to the first
familiar explanation. `docs/vc5/patterns/INDEX.md` lists compiler mechanisms.

For each candidate, name the source change and the expected emitted delta,
run `gruntz match <unit>`, and compare from the first
real divergence: instructions, constants, call/CFG structure, and ordered
relocations. Fuzzy alone is insufficient. A single dip does not reject a
sourced or structurally convergent base, but confirm the
feature you are chasing was absent from the baseline first.

"Checked" means a real-TU A/B was compiled, or retail/source evidence proves
the form inapplicable. Do not mix several independent levers in one
experiment. Do not retain probes, unused declarations, artificial locals, or
distorted source.

## Recover lifetimes — mandatory alongside inline helpers

Before treating stack or register differences as compiler-state residue,
recover the ownership and lifetime of each value around the first divergence.
Read the caller and expanded helpers together: their named locals, parameters,
references, returned aggregates, and unnamed temporaries all contribute to the
caller's allocation.

1. Map stack accesses to real values, accounting for pushes. Distinguish an
   aggregate home from a scalar spill, a reused argument slot, and a hidden
   return buffer. A frame-size difference alone does not identify the cause.
2. Trace each value from creation through its last use, including calls and
   branches. Check declaration versus assignment, sibling versus nested
   scopes, and whether storage belongs to the caller or an inline helper.
3. Check full-expression boundaries. Passing a returned aggregate directly,
   naming a copy, and binding a local const reference can give its temporary
   different lifetimes. Two expansions of the same helper can acquire
   separate homes even when neither returns an aggregate.
4. Check parameter and result boundaries. By-value coordinates are evaluated
   before the helper body; references can defer loads until their uses. A
   returned aggregate, a void output helper, and a helper returning a reference
   to caller-owned output are separate controls: they can preserve different
   temporary homes and load/store sequences after inlining. A
   named callback pointer can change register allocation even when the final
   call and its semantics are unchanged. Test these as separate source A/Bs.
5. Compare the emitted loads, stores, stack slots, and call/branch structure.
   Shorter lexical scope does not guarantee slot reuse in MSVC 5. Reusing one
   caller-owned aggregate may shrink the frame while losing retail's load
   reuse or store sequence; compose the next justified lever instead of
   judging only frame size or fuzzy score.

Use meaningful ownership and natural scopes, never dummy locals or arbitrary
blocks to force allocation. Record which lifetime controls were compiled and
what changed. Stop if the remaining difference has no supported edit. See
[Scopes and stack slots](../../../docs/vc5/patterns/switch-arm-locals-overlay-only-when-scoped.md)
and the local-census section of [the lever catalog](references/levers.md).

## Classify the plateau

Route in this order; do not call a wall class N while class N-1 still diverges:

1. **Referent:** masked bytes identical, relocation targets differ — fix the
   claim or identity (`gruntz verify assert-relocs <rva>`).
2. **Inline/call set:** out-of-line callee multiset or ordered relocations
   differ — incomplete body, inline boundary, or duplicated call tail.
3. **CFG:** block, branch, or return counts differ — structural source work.
4. **Register/schedule:** same calls and skeleton — widths, lifetimes, helper
   boundaries, and compiler evidence from the intended TU.

Details and proven exceptions: the `wall-identifier` skill.

## Model real entities

`AGENTS.md` "Source rules" governs. In practice:

- Casts are symptoms: retype the member or canonical class until placeholder
  casts disappear. Raw offsets, casts of `this`, and `.cpp`-local views are
  defects.
- Recover vtables mechanically from `gruntz sema class`: `inherited` declares
  nothing, `override` uses `OVERRIDE`, `new` is plain `virtual`. Never add
  dummy virtuals (placeholder slots once shipped a live crash by truncating a
  vtable); one class has one real `??_7`. RTTI is module-scoped (`/GR` only
  for the Gruntz project), so missing RTTI does not prove a class
  non-polymorphic.
- Pin `__thiscall`/`__stdcall`/`__cdecl` from the disassembly (callee `ret N`
  versus caller `add esp,N`). A destructible stack local forces the `/GX` EH
  frame; unwind states are evidence of the local census.
- External engine, DirectX, Win32, and COM callees are modeled as declarations
  with no body; their `rel32`/`DIR32` referents must still be the right names.
- A datum is a real definition with `DATA(rva)`. `DATA_COMPGEN` is a last
  resort for payloads the automatic oracles cannot identify; header-inline
  COMMONs live in `config/retail/data_compgen.tsv`. A `$E` helper is pinned
  at its owner with `RVA_DYNINIT`.
- Never model an interior address as independent storage, and never add
  source padding to fit a final-image gap.

## Stop and hand off

- Verify the intended source and TU with an actual compile. Compare raw
  bytes and ordered relocation sites, kinds, names and addends. Avoid
  permutation searches and compiler-state noise.
- Claim a bounded residue only after the applicable lever families have
  evidence-backed dispositions; then mark the complete body `@early-stop`.
  It never excuses missing logic, wrong referents, or an unresolved identity.
- A 100% match is kept even when its source breaks a project rule; record
  it in `docs/todos/rule-exceptions.tsv` (with the gate's allow entry if a
  gate objects).
- A short or user-directed batch may stop sooner: mark remaining hypotheses
  open in the handoff.

Commit the focused source, reusable pattern docs, and baseline rows once
`gruntz build` is clean; `gruntz build verify` runs the gates at merge
preparation. Matching work runs no test suites (`AGENTS.md` "Tests").

Report the MAX change, the structural correction, its evidence and
compiler controls, the referent verdict, and any remaining wall.
