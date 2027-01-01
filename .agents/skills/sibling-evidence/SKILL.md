---
name: sibling-evidence
description: Use the other Gruntz builds, the sibling games Claw and Get Medieval, and Monolith's debug builds as evidence for Gruntz source structure - a second compiled version of a function, a helper kept out of line, statement order, locals and ASSERT lines. Use when a function is stuck, when choosing between spellings retail cannot tell apart, when identifying a library function, or when a helper's boundary or owner is in doubt.
---

# Sibling evidence

Retail `GRUNTZ.EXE` remains the verdict (`AGENTS.md`). Other builds are useful
because they are more compiles of the same or nearly the same source: a
different link, a different compiler build, a different game around the same
library, or no optimization at all. Read a sibling as a hypothesis about the
original source, test it against retail with the `match` skill, and use
[helper-placement](../helper-placement/SKILL.md) for where a helper lives.

The binaries are a local archive outside the repository; nothing from it is
committed. Where the files are and how to compare them:
[docs/oracles/README.md](../../../docs/oracles/README.md).

## What exists

Measured on 2026-12-31.

**Gruntz builds.** The target is Gruntz 1.0.0.76, linked 1998-12-05 with
link 5.10. Four other builds exist:

- the demo, linked the same day: 39 of our tracked functions differ from
  retail;
- build 1.0.0.77, linked 1999-01-26: 39 differ;
- a European build, linked 1999-03-01 with link 5.00: about 180 differ;
- a Polish build, linked 1999-05-17 with link 5.00: about 180 differ.

178 of the European and Polish differences are the same in both, so those two
probably came from another compiler build. `gruntz sibling census` counts the
functions with a second version in one of these builds.

**Sibling games.** Claw (eight builds, 1997-07 to 1998-04) holds 520 to 670
Gruntz functions byte for byte and 180 to 330 more with the same instructions
around another class layout; Get Medieval (five builds, 1998-04 to 1999-03)
about 690 and 340. Each holds another version of some 200 further functions.
`docs/todos/sibling-shapes.tsv` lists, for the functions below 100, which
build has which version, and `docs/todos/cleanup-proposals/sibling-shapes.md`
the most valuable ones first.

`gruntz sibling find <rva>` says of each build whether the function is `same`,
`same-shape` (only numbers differ: the same source, another layout),
`same-mix` or `changed`, with what differs in words; `gruntz sibling diff <rva>
<build> --context 2` shows it.

**Debug builds.** The Gruntz launcher `AUTORUN.EXE` (DIBMGR, midimgr), the
1998 dev pack's `softsound.dll` (DSndMgr), and Monolith's debug `.lib` files
with CodeView (dibmgr, RezMgr, lith, ButeMgr, StdLith).

## One source, several compiles

Where the source is the same, one source must produce every version. A
candidate that reproduces two builds' codegen is far stronger than one that
reproduces a score, and a spelling that explains retail but contradicts the
other build's version of the same function is suspect.

- For a function with a second version, read both versions before editing.
  What both keep (calls, guards, loop form, statement and store order,
  locals with a home) is a lead for source structure. Each difference is
  either a source change or a compiler choice; decide which before using it.
- The European and Polish builds show how what is probably another compiler
  build treats the same source. Use them to tell a source fact from a
  register or scheduling choice; do not expect our compiler to reproduce
  their bytes.
- Identify and explain each real source change between builds. Never import a
  later build's change into the retail source.

## Library code shared with Claw and Get Medieval

A function that is byte-identical in three games is library code: it was
written once, for no game in particular.

- Match it as library code. Its owner is the manager or engine file, its
  types are the library's own, and it does not depend on anything that exists
  only in Gruntz.
- Test the candidate against all three games. Byte differences between them
  must be relocations, member offsets or a revision of the library, each
  accounted for.
- A version that differs only in operand order, or in which local has which
  slot, is a second compile of the same source. The source has to allow both,
  and what differs is not a statement to change.
- Ask whose version your candidate is: `gruntz sibling ours <rva>`. Code that is
  another build's, instruction for instruction, has that build's source; do not
  rewrite it for retail's operand order. Whether the rest is the count of names
  in front or a later change of the source, only a scan of the counts tells.
- Of several revisions take the one nearest to retail in date and in the
  number of differing instructions; what an older one lacks was added later
  and stands together in the source.
- A helper that VC5 expanded in Gruntz may be retained out of line in Claw,
  Get Medieval or another Gruntz build.
- `docs/vc5/patterns/cross-game-binary-oracle-proves-shared-source-family.md`
  states what such agreement does and does not establish.

## Debug builds

An unoptimized build keeps what `/O2` erases: every helper is a call, each
local has a home, and statements appear in source order.

- `ASSERT` sites are `push line; push offset THIS_FILE; call
  AfxAssertFailedLine`. The line numbers order the statements of a file and
  mark where an assertion stood that the release build compiled out.
- The stripped debug executables give no function names. Identify a function
  from its strings, callees, constants and its counterpart in retail. The
  debug `.lib` files carry CodeView: names, types, locals, lexical blocks and
  source paths.
- Debug stack offsets and register choices are not predictions for retail.
  A missing record limits what can be concluded; it proves no absence.
  `docs/vc5/patterns/surviving-source-lineage-restores-typed-layers-and-order.md`
  covers paired debug and release objects.

## Rules

- A sibling is a lead for identity and structure, never copied blindly.
  Verify the complete decoded extent and control flow, and account for every
  differing byte. A short byte signature is not identity.
- Check that the function really is the same source. A demo or a later build
  may hold a real source change, and a library can differ by revision between
  games.
- Agreement between binaries does not recover a macro versus an inline, a
  local's name or a unique expression. An absent call in an optimized sibling
  does not prove that no helper existed.
- Names from rebuilt community engines are their authors' names unless they
  cite a symbol or a string. Do not adopt them as original.
- Surviving LithTech source outranks an inference from a sibling binary;
  adoption is recorded only in `config/lithtech_lineage.tsv`.
- Record a sibling's version and address with the evidence. Keep extracted
  files and comparisons under ignored `build/` or in the archive, never in
  `src/`, `include/` or `docs/`.
- Treat every build as `AGENTS.md` treats `GRUNTZ.EXE`: do not run it and do
  not decompile it; read assembly, xrefs, strings and debug records.
