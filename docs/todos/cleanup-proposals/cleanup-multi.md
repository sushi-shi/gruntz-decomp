# Cleanup proposals: the multiplayer state, its manager and players, the start dialog

Changes this lane found but could not make, because they reach files of other
lanes. Remove an item when it is done. "Fits" means retail's jump table
(`gruntz verify thunk-order`).

## Files and ownership

- **`FileStream.cpp` is the tail of `Multi.cpp`: a merge, not a split.** It has
  been a file of its own here, and retail gives it no object. Its functions
  (0xbd3e0 to 0xbd4a3) follow `multi`'s last one (0xbd3c9), and no initializer
  stands in front of them, as one does in front of every neighbour (`multi`,
  `netlobbydialogs`, `multihelpdlg`, `multimgr`: `xcu` in `link_order.tsv`).
  Their only global, `g_gruntzLogFile`, lies inside `multi`'s `.bss` block in
  retail's hash order, and one of them is `CMulti::WriteTag`. Move the seven
  functions behind `CMulti::UpdateGameplayInput`, take the `filestream` rows out
  of `units.toml` and `link_order.tsv`, and make `CFileLog`'s functions members
  of `CMulti`. `FileStream.h` is included by files of other lanes. 29 names
  for the open function and 27 for the close were tried on both classes, none
  fits.

## Names

- The struct the two-argument `SendDataToOthers` and `SendDataToPlayer` take was
  searched as `class` and `struct` with 1.4 million names on both slots: nothing
  sensible. The record of `SendDropMessage` has five slots and the same result.

## Types

- `CMiniMap` and `CGruntzChatBox` have destructors that call `Term()`: `CMulti`
  and `CPlay` hold the pointer in a local, call `Term` and delete, which is what
  an inlined destructor leaves. `SAFE_DELETE` without them costs 7 points in
  `CMulti::Term`.
