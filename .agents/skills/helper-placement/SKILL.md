---
name: helper-placement
description: Decide whether a recovered Gruntz helper body belongs in a header or a source file, and whether it was declared inline, from retained out-of-line copies in retail or a sibling build, the unoptimized debug builds, VC5 cross-TU expansion, and surviving LithTech source. Use when restoring, adding or moving a shared helper definition.
---

# Place a recovered helper

Read `AGENTS.md`. This skill answers one question: **where was the single
canonical body of a helper visible to its callers?** The `holista` skill finds
the helper; the `match` skill measures the callers. Keep the routes below
separate, then weigh them together.

## Route 1: an out-of-line copy

A helper that VC5 expanded at every Gruntz site can still exist as a function
elsewhere.

- In retail: `gruntz sema xref <rva>` for callers of a retained body, and
  `llvm-nm build/objdiff/base/*.obj | grep <mangled>` for the units of our
  build that emit a COMDAT copy. A body retained and called from several
  units, with no expansion outside its owner, is compatible with a source-file
  body. `docs/vc5/patterns/inline-budget-emits-ool-comdat.md`: one helper can
  be expanded at some sites and called at others, so inspect each site.
- In a sibling build: the same helper may be retained in Claw, Get Medieval or
  another Gruntz build. Find it with the
  [sibling-evidence](../sibling-evidence/SKILL.md) skill. Its neighbours in
  that image are a lead for its owner, not a record: linker placement shows
  which object a body came from only together with other evidence.

## Route 2: the unoptimized debug builds

In an unoptimized build every helper is a call, so the call graph shows helper
boundaries, receivers and arguments that `/O2` erases:

- the Gruntz launcher `AUTORUN.EXE` for DIBMGR and midimgr;
- the 1998 dev pack's `softsound.dll` for DSndMgr;
- Monolith's debug `.lib` files with CodeView for dibmgr, RezMgr, lith,
  ButeMgr and StdLith. CodeView adds names, types, locals and the source file
  of each body.

A call in a debug build proves the helper existed as a function. It says
nothing about `inline`: an unoptimized build calls inline functions too. The
object or source file that holds the body is the placement evidence.

## Route 3: VC5 cross-TU expansion

VC5 compiles one translation unit at a time. If retail expands a helper's
body into a caller from another TU, the definition was visible there: the
body was in a header. Establish each caller's TU from its source and retail
label first. Expansion only inside the helper's own TU is compatible with a
source-file body. A retained call across TUs proves only that a declaration
was visible.

A retained error report settles it outright: a report whose path is a header
(`c:\proj\incs\ddrawmgr.h`, `c:\proj\incs\netmgr.h`) sits in a body defined in
that header, and its line number orders it among that header's bodies.

`gruntz walls inline-trace <unit> --root <name>` shows the decisions VC5 makes
in a caller of our build; `gruntz walls emission --unit <unit>` compares the
order of named code in our objects with retail, retained inline copies
included.

## Route 4: surviving LithTech source

Where the class or family survives (`gruntz lineage inventory`,
`config/lithtech_lineage.tsv`), the source shows the file, the `inline`
keyword, in-class definition or macro, and the name. Check the revision
against retail before adopting; record the decision only in the lineage
ledger.

## Decide

- Keep **one canonical body** and real calls. Never duplicate a body per
  caller or per TU.
- An unknown original name does not block a helper. Choose a clear name in
  the owner's domain and keep the helper; rename it when evidence improves.
  An uncertain name or placement does not turn a supported helper into an
  open lead.
- Declare `inline`, or define in the class, only when proven: an expansion
  in retail, a header path in a report, surviving source, or CodeView placing
  the body in a header. Under `/O2` on VC5 an unmarked ordinary function stays
  a call, so one proven expansion shows the body was inline-eligible; an
  instantiated template member can expand without the keyword
  (`docs/vc5/patterns/vc5-template-members-inline-without-inline-keyword.md`).
  Eligibility does not place the body: an `inline` function used by one TU
  can live in that source file.
- A missing out-of-line copy in retail does not prove `inline`, and a
  retained copy does not disprove it.
- Do not add `inline`, move a body, or split a header solely to remove a call
  or improve a score. No `#pragma inline_depth`, `auto_inline`, dummy calls or
  forcing devices.
- A member's declaration stays in its class header; a free or file-static
  helper gets only the declaration its callers need. Put the body in a header
  when cross-TU visibility or direct source evidence supports it; otherwise
  in the best-supported owning source file, in source order.
- If an existing nested helper already makes the call, record the operation
  as represented instead of adding a duplicate.
- Replace equivalent direct access or pasted logic with a call to the
  canonical helper at every site, including functions already at MAX 100.
  Keep source-supported structure through an incidental dip while testing its
  callers; a site that must stay raw to keep 100 goes to
  `docs/todos/rule-exceptions.tsv`.

Classify a lead as unresolved only when the helper's operation, or the
corresponding operation in our source, cannot yet be identified, and record
that specific gap. Debug builds and stripped images are incomplete: indirect
calls and missing records leave gaps, and a gap is not proof that a helper is
absent.
