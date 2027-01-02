# BrightRampTable 0x14e540: one text for retail and for Claw

Landed: the text, `<afxcmn.h>` in `include/ShadeTable/StdAfx.h`, four rows less in `state-drops.tsv`.
All 26 functions of `shadetablecache` and all 8 of `shadetable` are exact with nothing told.

## To decide

1. The told rows of 0x14e540 and 0x14e9f0 are superfluous (`gruntz match shadetablecache --count 0`). I left the table alone.
2. `<afxcmn.h>` in `include/FaderMgr/StdAfx.h`, which has the same inferred text. With nothing told:
   gained `faderflat` 0x17f660 and `fadershape` 0x181b00, which are exact only by told counts today; lost `fadersine` 0x180400
   (99.50) and `faderradial` 0x17fa40 (99.80); `faderlight` 0x180640 rises from 98.31 to 99.73 and stays open. No clear answer, not applied.
3. On main before this lane: `grunt` (`CGrunt::Init`), `minimap` (`SetTileSet1Colors` to `SetTileSet8Colors`) and `multimgr`
   (`CalcSyncCRC`) have told rows and are not exact in a full build.

## What decided it

The two shapes differ in which two channels of the luma are added first: red and green in retail and in Claw
1997-07, 1997-08, 1998-04; green and blue in Claw 1997-09 to 1998-02. Registers and one `fxch` follow.
The two factors of the step stand alike in both. The 15 functions of the unit that are found in all eight Claws are
the same in all of them but for this one and `BlendTable`, so the text did not change.

With the three integer locals the sum is ordered by temporaries, in the order of the statements. No count turns
that: retail's shape came and the other never. Without locals the keys of `i` and `pal` order it. Needed, each measured:

- the distance of the keys of `i` and `pal` is odd (it was 14);
- the shared values of the sum start at number 345 or 346, not at 313 or 314. Claw's `Set` has one argument less and
  falls into the lower block of 32 unless the text makes a few temporaries more;
- with `<afxcmn.h>` and nothing told, the distance is 1 more than a multiple of 4, and the function takes one name more.

## The texts

Shares are of the 1,024 counts above 32,768, in Claw's class. "both" is both shapes exactly, half of the counts each.

| text, without channel locals unless said | predicted | retail | middle |
| --- | --- | ---: | ---: |
| three `i32` locals, as it was | - | 108 | 0 |
| a local for the size in front of `data` | the lowest bits turn | 512 | 0 (7 instructions off) |
| `entry = &pal[i]`, pointer or reference, in all places | four orders | 0 | 0 |
| the same for the luma alone | four orders | 0 | 0 |
| the three locals in all places | three orders | 0 | 0 |
| a cast to `float` in each product | other parity: wrong, the cast makes no node | 0 | 0 |
| the weights as `double` | no negated constant: wrong, and 8-byte constants | 0 | 0 |
| `i`, `j` at the top | both | 512 | 0 (7 off: Claw's lower block) |
| `b32 ok = t->Set(...)`; no `data` local | both | 0 | 0 |
| a local for the size and `static_cast<u8>(baseArg)` | both | 512 | 512, but 24 of 26 with `<afxcmn.h>` |
| `t`, `data`, `i`, `j` at the top, the step in parentheses | both | 512 | 512, but 25 of 26 with `<afxcmn.h>` |
| **the same and `u8 level`, as in `CompareLuma`** | both, and 26 of 26 | **512** | **512** |

Of the last text all 32,768 keys from 32,768 on were compiled: retail at 16,372 even ones, the middle at 16,371 odd
ones, 25 others where a carry runs through.

What is ours: that the odd distance comes from declarations at the top. Dead `TRACE("x")` calls in front of `new`
give both shapes too (two of them, or one beside a local for the size). `BlendTable` gives its three versions with either place of its
declarations, so it does not say which style the file had.
