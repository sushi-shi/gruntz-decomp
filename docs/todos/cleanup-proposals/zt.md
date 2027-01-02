# Proposals: zt, the surviving ztools.h in front of everything

`include/ZTools/ztools.h` is the text of `LT2/lithshared/incs/ztools.h` (No One Lives Forever, blob
`8f548108`). The decisions are in the ledger, row `nolf-ztools-file` and the rows it names.

## What it did

Whole tree, 7,485 functions, counts of exact ones. "Plain" is without `config/exact/names-in-front.tsv`.

| | plain | with the table |
| --- | --- | --- |
| our twelve classes (main `6dd7808a9`) | 7,363 | 7,420 |
| the original text, unadapted | 7,367 | 7,421 |
| the original text, adapted | 7,372 | 7,424 |
| the same on main `514960b16` | 7,373 | 7,426 |

Of the table's 103 rows, 19 functions that needed one are exact without, and 13 that did not need theirs
now do (both on `6dd7808a9`). The functions that left 100 have the text they had, and `inline-trace`
shows the same calls expanded in their 18 units, so they are taken for the count. They were not tried at
other counts.

## The library of retail is not quite that of 2000

- The subscript of `zDArray` has to cost at least 104 in the inline budget, and `handle_inl` 47. The text
  of 2000 gives 102 and 46. A pair of braces and the type of a cast are the smallest differences
  that do it; that the original had these two and not others of the same cost is not known.
- Retail has start-up code for `zErrHandler::dl`, the library of 2000 has none.
- `CGrunt::Move` keeps the test of `IsAtSavedScreenPos` written out. With the member it is at 98.27
  behind the adapted header and at 97.93 behind the unadapted one.

## min and max

The header undefines both, since its trees have members of these names. Nothing in `butemgr.h`, its
neighbours or the surviving game headers defines them again. `Globals.h` has the templates `Min` and
`Max`, which the game uses beside expanded macros. So the macros came back from somewhere, and
`<minmax.h>` is the SDK's header for that: inferred, no evidence names it.

## The two naked functions

`__ip` and `__caller_ip` do not include the header. cl refuses both behind it with C2202, "not all
control paths return a value". `__ip` passes behind some shortened forms of the header and not behind
others, so this hangs on the state of the compiler and not on what the header says. Retail has three and
four bytes of code there and no data of the two units. That does not tell whether the originals included
the header: it declares only members, so a unit that includes it and uses nothing leaves no trace of it.
Leaving it out is ours, because the units do not compile with it.

## For the refresh

- Rows whose function is exact without them: see `gruntz names-in-front`.
- `zBitSet::realloc` 0x1936e0 and `UpdateBrickz` 0x0ecc90 are exact; their rows in `state-drops.tsv` and
  `syntactic-recovery.tsv` can go.
