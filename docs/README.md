# Project documentation

Start with the root [README](../README.md) for setup and the build loop.

- [Build system](tooling/build-system.md) and [tooling map](tooling/tooling-map.md): commands and pipeline ownership.
- [Worktrees and lanes](tooling/worktrees.md), [landing lanes](tooling/land.md) and [what the tools cost](tooling/performance.md): several workers at once, and putting their branches on `main`.
- [Standalone source export](tooling/clean-source.md): generate and build the C++ base without matching tools.
- [Branches and `gruntz ripple`](tooling/ripple.md): the decomp, source and monolith roles, where a change starts, and how it is carried downstream.
- [Compiler profiles](vc5/compiler-flags.md), [the settings of retail's projects](vc5/project-settings.md), [linking](vc5/linker-flags.md), [toolchain setup](vc5/toolchain-vc50-sp3.md), and [compiler identification](vc5/compiler-detection.md).
- [Data layout](vc5/data-layout.md): how cl 5.0 orders a unit's globals, and the `.bss` order as a test of their names.
- [The jump table](vc5/thunk-order.md): how link 5.10 orders the incremental jumps by decorated name, and retail's order as a test of function names and signatures.
- [The order of COMDATs](vc5/comdat-order.md): in which order cl writes inline functions, vtables and type records into an object, and what retail's order says.
- [The number of names in front](tooling/names-in-front.md): the counts the compiler is told for a function, and [what follows from them on VC5](vc5/names-in-front.md).
- [Match tracking](matching/match-status.md), [inline trace and solver](tooling/inline-solver.md), [pattern sweeps](tooling/pattern-sweeps.md), and the small [compiler-pattern reference](vc5/patterns/INDEX.md).
- [Level-editor labels](oracles/level-editor-labels.md): the names Monolith's WAP editors and the GruntzEdit help give WWD flags, types and ids.
- [The game's own words](oracles/game-texts.md): what retail's string table, its pictures and the shipped levels name, with the kind of every action tile.
- [Data attribution](matching/data-attribution.md), [linked-image comparison](tooling/image-diff.md), [the exact link](tooling/exact-link.md), [cleanliness](cleanup/cleanliness-metrics.md), and [source markers](matching/comment-markers.md).
- [Cleanup lanes and review lists](cleanup/README.md): the globals, names and bare-number lists, how a worker takes rows and records verdicts; [the brief of one lane](cleanup/lane-brief.md); [constant review](cleanup/constant-review.md).
- [Const-cast contracts](cleanup/const-casts/README.md): every remaining cast, the declarations that require it, provenance, and GitHub comparisons.
- [Reinterpret-cast contracts](cleanup/reinterpret-casts/README.md): pointer, record, callback and SDK boundaries, including repaired sites.
- [Bugs in the original game](bugs.md): the mistakes the source keeps on purpose, as a player or a level maker meets them.
- [clangd](tooling/clangd.md) and [runtime DLLs](vc5/runtime-dlls.md).

- [Other builds as evidence](oracles/README.md) and [Monolith's games and what they share](research/monolith-games.md).
- [Sibling builds](tooling/sibling.md): `gruntz sibling` compares retail's functions, and our compiled ones, with those builds.

## Source of truth and storage

Tool inputs belong in `config/`; generated reports belong in ignored `build/`.
Documentation is neither a runtime input nor a maintained copy of generated state.
The review lists live in [config/reviews](../config/reviews/):
`globals.tsv`, `names.tsv` and `constants.tsv` belong to the
[cleanup lanes](cleanup/README.md); `enum-reuse.tsv` is read by the enum
verifier; `compiler-methods.tsv` by `scripts/audit-template-models.py`.
Their schemas and validation live in those consumers.
Source-lineage decisions remain in [the lineage ledger](../config/lithtech_lineage.tsv).

Format layouts belong beside the implementations: the
[REZ writer](../tools/gruntz-rez/src/write.rs) and
[WWD parser](../tools/gruntz-codec/src/wwd.rs) include ASCII diagrams.
Do not maintain a parallel field-by-field specification here.

Generate the optional layout map with `python3 -m gruntz.sema.exe_map` inside
`nix develop`; output goes to `build/exe-map/`. It is a heuristic view of
current model attribution, not proof of original TU ownership.

## Historical investigations

Old audits, experiment diaries, mirrored community pages, and frozen dashboards
are recoverable from Git at `b27b05deb`, for example:

```sh
git show b27b05deb:docs/experiments/gy-scatter.md
```

Commit-pinned links are historical provenance, not maintained instructions or
endorsement of old conclusions. Use current code, retail evidence, and the
relevant tool's help rather than old commands or score tables.
Keep new docs about ongoing usage and contracts; do not add another PR diary.
