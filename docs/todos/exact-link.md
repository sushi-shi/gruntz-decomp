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

- `CBattlezDlg::ShowCustomDlg`, `CMultiStartDlg::InitializeWorldCombo` and
  `CMultiStartDlg::OnCustomWorld` call `CString::MakeUpper`; retail's target
  is the routine the MFC library layout puts at `MakeLower`. The census labels
  three consecutive routines `MakeUpper`.
- `zBitSet::operator=`, `_zdvec::realloc` and `zErrHandler::set_ef` call
  `memcpy`; retail's target is the body other callers identify as `memmove`.
  The census labels both `_memcpy`.
- Five functions reference a direction static whose name in
  `config/retail/data_compgen.tsv` disagrees with the one our code uses.
- `_s_palPcx$S` (`fileimage`) is claimed at the address the code's references
  pair with `_s_palBmp$S`.
- `ImagePolyClipRect` and `BuildColorChannelTables` address past the end of
  one array into its neighbour, and the neighbours differ from retail's.
- 68 public names are claimed at several retail addresses.
