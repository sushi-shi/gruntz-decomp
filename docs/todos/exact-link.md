# Exact link: open causes

What still separates the linked candidate from retail, by cause. Measure with
`gruntz link && gruntz verify link-tier --segments --tsv build/link-segments`
([candidate-image checks](../tooling/image-diff.md)). Remove an item when the
report no longer shows it.

## Link line

- Objects are linked alphabetically, all on the command line. Retail linked
  the game's objects on the command line and pulled the engine from `.LIB`
  archives, in the order `config/retail/link_order.tsv` records. Consequences:
  whole objects out of place in every segment, incremental-link jump stubs and
  25% padding for library objects that retail did not give them, and COMDAT
  copies chosen from another object (`??_GzPTree@@MAEPAXI@Z` is taken from
  `buteglobals` where retail took `chatboxowner`'s).
- `dxguid.lib` contributes GUIDs retail does not contain.
- Import order differs inside most DLLs, and so do the IAT slots.
- Import jump stubs exist for calls retail makes through the IAT.

## Source

- `CArray<T>` members (`InsertAt`, `SetAtGrow`, `Append`, `Copy`,
  `ConstructElements`) are emitted in `fadermgr`, `gruntzmgr` and
  `shadetablecache` and kept by our link; retail has none of them.
- Startup: more `$E` initializer helpers and a longer CRT initializer table
  than retail (`actionarea` alone has 18 helpers retail lacks).
- Definition order inside an object differs from retail's in `.text`
  (`serialobjectfactory`, `fortresslogic`, `gruntindicatorlogic` worst) and in
  `.data`.
- `.bss` order inside an object: see `gruntz verify bss-order`.
- `buteglobals` compiles `zPTree`'s deleting destructor with the destructor
  expanded inline; the other four units call it.

## Wrong referents behind equal bytes

Byte-equal functions whose masked fields name something else than retail's:

- `__cinit` and `_doexit` address the `.CRT$XIZ` and `.CRT$XPZ` markers four
  bytes later than retail: one more initializer slot precedes them (see
  Startup above).
- `CBattlezDlgCustom::DoDataExchange` and `FillCustomLevelList`: the unwind
  funclet of the `CWaitCursor` local is three bytes shorter than retail's
  (`lea ecx,[ebp-0xc]` against retail's `lea ecx,[ebp-0x520]`), so the frame
  handler behind it sits three bytes earlier.

## Labels

- Seven rows of `config/retail/functions_static_libs.tsv` are still `AMBIG`
  (two `TrailDown3` labels inside `memcpy` and `memmove`, a label inside
  `__nan2`, four per-member `$E` initializers of nafxcw). No game function
  references them; `gruntz verify library-labels` fails if one ever does.
- `config/retail/data_static_libs.tsv` names CRT data with placeholder
  `??_7CrtDataPtr_<rva>@@6B@` labels and a `vtable` census kind
  (`0x216450` is the pointer the candidate links as
  `__pMyUnhandledExceptionFilter`).
