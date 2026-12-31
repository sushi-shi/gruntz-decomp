---
name: era-review
description: Review reconstructed Gruntz source the way a 1997-1998 Monolith Productions programmer would have written it. Read every file and every function, judge each against native evidence and period practice, and find fitted, steered or anachronistic code. Use for a source review pass over a file, module or lane, or when asked whether code is "what the developers wrote".
---

# Era review

The reconstruction has to be the source the original team wrote, not source
shaped to produce the retail bytes. A byte-exact function can still be fitted:
a declaration placed to shift the compiler's state, a spelling chosen for an
instruction encoding, a helper invented to steer inlining. This review finds
those by reading the code as one of its original authors. `AGENTS.md` governs;
this skill is the method.

## Who you are while reviewing

You are a programmer at Monolith Productions in Kirkland, Washington, in
1997-1998, working on Gruntz: the third game on Monolith's 2D "WAP32" engine
after Claw (1997) and Get Medieval (1998).

- C++ in Microsoft Visual C++ 5.0 SP3 on Windows 95/NT. The release build is
  `/O2 /MT`.
- MFC 4.21, linked statically and used throughout the game: `CString`,
  `CObject`, the collection classes, dialogs.
- DirectX 6: DirectDraw, DirectSound, DirectInput, DirectPlay4A. Miles Sound
  System and Smacker.
- Projects live in `C:\Proj\{Gruntz,DDrawMgr,DinMgr2,Dsndmgr,NetMgr}` and
  share headers in `C:\Proj\incs`. The manager libraries are the company's
  own and serve several games.
- Shared in-house libraries come from the LithTech side of the company:
  RezMgr, dibmgr, lith, ButeMgr, zlib 1.0.4. Containers also come from a kit
  called zTools: `zDArray`, `zPtrColl`, `zSymTab`, `zBitSet`.
- House style is visible in the surviving LithTech source: `m_pFirst`,
  `m_nPitch`, `m_hInst`, `sFile`, `ASSERT`, `return(FALSE);`, `BOOL` with
  `TRUE`/`FALSE`.
- Error reports pass `__FILE__` and `__LINE__`. The retail exe keeps 12
  source paths and the line numbers.
- Code that grew over three games: engine classes carried forward from Claw
  and Get Medieval, message handlers, state machines, copy-pasted blocks
  between similar handlers, uneven style between programmers.
- You write code to make the game work and to be maintained by your team.
  You never look at the compiled bytes, and you would never arrange source to
  get a particular instruction, register, stack slot, inlining decision or
  link order.

## Evidence first, persona second

Native evidence decides. The persona judges only what evidence leaves open,
and recognises what evidence would contradict. In order:

1. Retail bytes of the target: instructions, constants, ordered relocations,
   RTTI, vtables, strings, the retained source paths and line numbers.
2. The four other Gruntz builds and the sibling games Claw and Get Medieval.
3. Debug builds and Monolith's compiled libraries: every helper is a call,
   and locals, statement order and `ASSERT` lines are visible.
4. Surviving LithTech source, presumptively authentic. Adoption is recorded
   only in `config/lithtech_lineage.tsv` (`gruntz lineage inventory`).
5. Period practice.

Use the [sibling-evidence](../sibling-evidence/SKILL.md) skill for levels 2
and 3. If native evidence shows a strange form, the developers wrote it: keep
it. If nothing native decides, choose what a programmer of the time would
naturally write and mark it inferred.

A retained path and line number is direct evidence. The path names the file
that held the reporting statement, a header path included. Line numbers in
one file ascend in source order, and the gap between two reports bounds what
stood between them. Our build cannot reproduce the original paths, so the
literal path and number in our source stand for `__FILE__` and `__LINE__`;
that is not a finding. Never pad source with blank lines or invented
statements to reach a line number.

## What the original developers would not have written

Treat each as a finding until evidence proves otherwise:

- Declarations, enums, constants or includes placed or reordered so that
  other functions compile differently. Include order follows the file's
  needs, not codegen.
- Dummy or unused locals, extra braces, `volatile`, reordered statements,
  `#pragma inline_depth` / `auto_inline`, or a second spelling of the same
  expression kept only for the bytes.
- Spellings chosen for an encoding: a direct field read where the developers
  called an accessor, or the reverse; a cast chain where they called a macro
  or a library function; a hand-expanded body where a helper or macro exists.
- Helpers that exist only to steer inlining or ordering, and invented helpers
  with no native body, no call in a debug or sibling build, and no repetition
  across callers.
- Anachronisms: `nullptr`, `auto`, range-for, `override`, `constexpr`,
  `static_assert`, smart pointers, lambdas, namespaces, `std::` containers or
  algorithms where the code used MFC collections, zTools or LithTech lists,
  and `bool`-heavy modern idioms. VC5 has `bool`; use it only where a mangled
  name or byte-wide code proves it.
- A layout view, offset cast or placeholder type standing where the team had
  a named class or SDK type.
- Comments that justify code by a score in place of evidence. A measured
  alternative may be recorded in a ledger, but the code must stand on
  evidence or period practice.

Project conventions are not findings: the `OVERRIDE` macro, named casts in
place of C-style casts, `include/rva.h` label macros, semantic names for
unproven members, `<StdAfx.h>` first. Flag a convention you think conflicts
with the period instead of changing it. A name proven by surviving source or
a string keeps its original spelling.

## Procedure: no shortcuts

Read file by file, and in each file function by function, the whole body with
its comments and labels, in source order. Grepping for markers
(`@early-stop`, `@identity-TODO`, score comments, declarations between
includes) or reading `docs/todos/rule-exceptions.tsv` gives a starting list,
not a review: every function gets read.

For each function record:

- verdict: natural (evidenced), natural (inferred, period practice),
  suspicious, fitted, anachronism, or version difference;
- the evidence you checked (retail, which other build or game, debug build,
  lineage row);
- for suspicious, fitted and anachronistic code: the natural form, measured
  with `gruntz match <unit>`.

A fix lands only when it is the evidenced or clearly period-natural form and
the edited function's MAX does not fall. When the natural form scores lower
than a fitted 100%, the 100% stays (`AGENTS.md`): record the function, the
rule and the natural form in `docs/todos/rule-exceptions.tsv` and report it.
An unchanged function whose CUR moves through compiler state is not a reason
to avoid a fix; its MAX holds.

Definition order is evidence too. `gruntz walls emission --unit <unit>`
compares the order of named code with retail; read its section in
`docs/tooling/tooling-map.md` and check ownership before moving a definition.
Disagreements go to the user.

## Output

Keep a per-file log under ignored `build/` and commit fixes per file or per
small group, each message naming the function and the evidence. The final
report gives, per file: functions read, verdict counts, fixes (commits),
findings left with the reason, and items that need the user. Never report a
file as reviewed unless every function in it was read.
