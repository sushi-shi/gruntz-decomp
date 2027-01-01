# export-check: what the exported tree still shows, and two decisions

The exporter's own faults are fixed. What follows is the source's, found by
reading the first hundred lines or so of some thirty exported files and by
counting over all of them.

## For the source lanes

- **Names made of offsets.** 140 members `m_reserved<hex>` in 33 headers; 39 in
  `include/DDrawMgr/Logic.h`, 20 in `CompConAI.h`, 12 in `Grunt.h`, 9 in
  `include/Wap/Dynamic.h`. Without the matching tools the number says nothing,
  and it is wrong as soon as a member is added in front.
- **A header nobody includes**: `include/Gruntz/BattlezUnitKind.h`.
- **Macros nobody uses**, 23 of them ours. `UserLogic.h`: `APPLY_NAME_INLINE`,
  `HIDE_OBJECT_INLINE`, `SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM`.
  `SortKeyMacros.h`: `SET_SORT_KEY_IF_CHANGED`. `SerialWorkerRefMacros.h`:
  `GS_IDXREF`, `GS_NAMEREF`. `GruntActionInline.h`: `COMPLETE_ACTIVE_PICKUP`,
  `SETTLE_ACTIVE_TUBE_MOVE`, `TERMINATE_ACTIVE_BOMB_RUN`.
  `GruntRandomPointMacros.h`: all three `SELECT_RANDOM_EXTENT_POINT*`.
  `GruntMovementMacros.h`: `GRUNT_SCREEN_Y_AT_SAVED_POS`,
  `GRUNT_SCREEN_X_NOT_AT_SAVED_POS`, `GRUNT_SCREEN_Y_NOT_AT_SAVED_POS`,
  `GRUNT_OBJECT_NOT_AT_SELF_SAVED_SCREEN_POS`, `GRUNT_X_AT_SAVED_POS`,
  `COPY_LAST_TILE_TO_DEFENDER`, `SET_GRUNT_ARRIVAL_TARGET`.
  `GruntCoordRecycleMacros.h`: `RECYCLE_GRUNT_COORDS_VIA_NEXTDATA`.
  `TileCoordMacros.h`: `DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST`. `ImageSet.h`:
  `IMAGE_SET_CONTAINS_FRAME`. `DirPal.h`: `COPY_RGB_PALETTE_DO`. (The unused ones
  of `blowfishinternals.h` and `Dib.h` are Monolith's text.)
- **Macro names that say how the code compiles**, not what it does:
  `..._SEPARATE_BASE`, `..._UNSIGNED_CAST`, `..._PAIR_Y_FIRST`,
  `..._VIA_NEXTDATA`, `..._DO`, `..._INLINE`.
- **Headers away from their sources.** The library sources stand in folders of
  their own now and 27 of their headers do not: `src/Menu` has its three in
  `include/Gruntz`, `src/Wap` six in `include/Gruntz` and `include/Image`,
  `src/Wwd` eight in `include/Gruntz`, `include/DDrawMgr` and `include/Io`, and
  `ShadeTable`, `ShadeBlit`, `SmackMgr`, `FaderMgr`, `Motion`, `Logic` and
  `Wap32` one or two each. A path is in front of every class, so moving one
  turns the order of some type records.
- **Integer types twice.** 197 files include `<rva.h>` and `<Ints.h>`; the first
  brings the second. In the export both stand there.
- **Forward declarations of what the prelude defines**: `CString`, `CWnd`,
  `tagRECT`, `HWND__`, `tagMEASUREITEMSTRUCT` and the like in 12 headers, `CString`
  as `struct` in some and `class` in others; `CPageMgr` is declared both ways too.
- **Blank lines at the braces of a block**: 129 places in the source itself.

## The export's own image (an owner decision, nothing waits for it)

The check proves that the export's `GRUNTZ.EXE` is the candidate but for the
order of things whose order cl takes from its own memory, and of what the linker
orders by them ([clean-source.md](../../../docs/tooling/clean-source.md#the-image)).
Equal bytes can be had in two ways.

**(a) A table, as for the exact link.** Rows made from the export's objects and
ours, applied to copies before the export links. What it takes:

- `order` rows are not enough. With every section moved back (100 rows, 99 of
  them in `serialobjectfactory`) 19 bytes still differed: two pairs of jumps whose
  names share a bucket, which the linker orders by the object's symbol table. The
  arrival of library members follows that table too. So a second kind of row
  that orders the symbol table and renumbers each relocation.
- Two passes. The rows need compiled objects, so `gruntz clean` is no function of
  the commit any more: generate, build, compare, write the table, commit.
- `exact/copy.py`, most of `exact/sections.py` and the new kind, some 400 lines,
  in a project that is to have no matching tools.
- The rows fit one text. The first changed header on `monolith` makes them stale.

**(b) Leave the label header in.** An export that keeps `include/rva.h` under its
name with its seven definitions, and the three `#ifdef __clang__` blocks, has the
candidate for its image, byte for byte, without one label or comment in any file.
Measured twice: 264 of 264 objects equal on `a83943672`, 263 on `ebf3c252f`. A
label in front of a function costs the compiler nothing; what the preprocessor
reads in front of a class counts. Nothing less was found: 40 other forms of
`ProjectInts.h` (0 to 39 plain macros) left at least 5 of 11 such units in another
order. It takes some ten lines in the exporter, no table and no tool. The price
is a header of seven macros that nobody uses, and three conditions no build of
the project takes. And it is no promise: the one object is `worldmgr`, where the
missing comment lines move an inline function of the precompiled header. Another
object supplies that function, so the image did not show it. Where it does, only
blank lines in place of the comments would help.

Recommended: leave it as it is. The order says nothing about the original either
way, for our own labels' definitions stand in front of the same classes. If equal
bytes are wanted, (b), with the check as it is for the case it does not cover.

## Comments (an owner decision)

The export has none but license notices. 947 comments stand in the 30 files of
`config/cleanliness/verbatim-sources.tsv`, and most are Monolith's: `rezmgr.h`
documents its interface in them. Keeping them takes a rule that tells theirs from
ours. Our 50 markers in those files can be told, our plain sentences cannot.

## For docs/vc5/comdat-order.md

"No path, macro or count moves this order" holds for a unit without a precompiled
header. With one (`/Yu` and `/YX`) the number of lines in the `.cpp` does: the
header's bodies are merged by their offset in another stream, and the offsets of
the unit's own bodies grow with its line numbers. In the exported `WorldMgr.cpp`
`CObject::operator delete` stands behind `CheckFooting`; ten blank lines on top of
the file, or one more between its paragraphs, put it in front, as in ours. A macro
in front, a typedef and 100 blank lines in a header changed nothing. Two uses:

- An `order` row that names an inline function of the precompiled header can come
  from the length of our file, comments included, and not from a declaration.
- Retail's place for such a function bounds the number of lines the original file
  had in front of the function beside it.

The table of what a declaration costs lacks one row: a condition whose branch is
skipped is not free. With the two `#ifdef __clang__` of `StdAfx.h` gone and the
macro they define kept, `animgr` and `logiceventdispatch` have another order.
