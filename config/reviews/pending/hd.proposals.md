# Names missing in front: what the counts say about headers

No source is changed. "N more" is N more names declared in front of everything, as
`gruntz match UNIT --count N` counts them, with nothing told. "Luck" is how often a random shift of every
unit's pattern does as well.

## To decide

| unit | proposal | effect, nothing told |
|---|---|---|
| `shadetablecache` | drop `<Pix16.h>`: the file uses no name of it (43 names) | 24 of 26 exact, 22 today |
| `shadetablecache` | `<afxcmn.h>` in the prelude of the shade tables, besides (tried in this file, behind the prelude) | 25 of 26; only `BrightRampTable` is left |
| `minimap` | one local less in `CMiniMap::DrawBorder`, see below | 24 of 24 at the one number 1,311; today two numbers are told |
| `cimage` | drop `<Gruntz/State.h>` (250 names), `<RezMgr/RezTypeTag.h>`, `<Wwd/WwdFile.h>` and `<stdio.h>` (0 each): no name of them is used | 20 of 28, as today |

With the table on, the first and the last keep every function exact. `<Gruntz/GruntDirStatics.h>` in
`MiniMap.cpp` looks unused and is not: retail has the unit's copies of the nine directions
(`config/retail/data_compgen.tsv`).

## ShadeTableCache

`BrightRampTable` is exact only with first keys from 32,744 to 65,497, scanned over all 65,536. Ours is
30,282, so a header of about 2,460 names or more is missing. Our own enumerators cannot be that many.

- It does not hang on our text alone. Claw holds two versions of the function. Retail's stands in 1997-07,
  1997-08 and 1998-04, the other from 1997-09 to 1998-02. About 40 texts were tried; those that give either
  version exactly do so only above 32,768.
- `BlendTable` has three versions in Claw, and our text gives each at a window of its own (low ten bits
  383-509, 639-766, 767-894). So the library's count did change between Claw's builds.
- Large enough and natural: `<afxcmn.h>` (2,697), `<afxcview.h>` (2,774, it reads `afxcmn.h`),
  `DDSurface.h` (8,440) and `ddrawmgr.h` (8,775), which bring `<ddraw.h>`. Too small: `afxmt.h` 177,
  `afxsock.h` 723, `mmsystem.h` 1,800, `afxdb.h` 2,312.
- Without `Pix16.h` the five other functions are exact together at 2.5% of all numbers, and `afxcmn.h` is one
  of them. `afxcview.h`, `DDSurface.h` and `ddrawmgr.h` are not. About ten headers were tried, so luck gives
  such a hit in about one case of five.
- `CFaderLight::RenderFrame`, in a library with the same inferred prelude, wants 1,826 to 3,873 more.
  `afxcmn.h` fits that too, and ButeMgr's surviving prelude reads it.

So `<afxcmn.h>` is the best reading and not a proof. In favour of `ddrawmgr.h` stands only that the cache
uses `g_dwLeftShiftR` and its five sisters, which `DIRSURF.cpp` defines.

**The text of `BrightRampTable` is not finished.** Today's (`green`, `blue`, `red` as `i32`) gives retail's
code and never Claw's other version. The same with `blue`, `red`, `green` gives Claw's other version exactly,
at 458 of 1,024 counts, and never retail's. With `pal[i].peRed * 0.5859375f + ...` and no locals the low bits
of the count do not matter: retail's code but for two instructions at every count above 32,768 (`fsubp` for
`faddp`, the constants of the last two products negated). One text should give both versions.

## MiniMap

Ten of the eleven count-dependent functions agree at 815, 831 and 847 more; `DrawBorder` does not. The unit has the
same layout in all Gruntz builds, which gives three separate counts to test:

| build | ten agree at | missing |
|---|---|---|
| retail, demo | 815, 831, 847 | `DrawBorder` |
| 1.01 | 816, 832, 848 | `DrawBorder` |
| demo 1999-02, Europe | 941, 957, 973 | `DrawBorder` |

`DrawBorder` wants an even number where the others want an odd one, in each of them. So its own text has an
odd number of names too many or too few. With one name less, the seven functions tested agree in all three:
retail at 1,311 and 1,823, 1.01 at 1,312 and 1,824, demo 1999-02 at 1,085, 1,101 and more. The official
comparison has all 24 exact at 1,311 and at 1,823.

Two texts do that equally, and nothing tells them apart: one `x` for the loops of both rows, or one pointer
for both rows. Refuted: no local for the stride or for the surface. In `DrawRect` alone one name less
does not help; `PixelOffset` in `DrawBorder` changes nothing.

1.01's numbers are retail's plus one: one name more in front, give or take a multiple of 512.

## CImage

Seven of eight agree at 360 (and every 512 further). `BlitShadeInvert`, the last of the eight in the file, wants
361 to 368; `BlitMirror`, the third, wants 355 to 360. So 356 to 360 names are missing in front, and at least one more
between these two: in `BlitMirror`, `BlitInvert`, `BlitShade`, `BlitShadeMirrorInvert` or `BlitShadeMirror`.
One local more in each of the seven blits fits as well (358 or 359 in front). Not tried as text. Claw and Get
Medieval have the functions with other member offsets, so a comparison needs a map of the members first.

No header was found: 298 single ones and 378 pairs, each on two bases, gave four single hits and eight pairs for
356 to 361, none that the file has a use for. Luck gives about seven and nine.

## DDrawShadeBlit

- 277 more does as well as 309 (19 exact), and its real names work wherever they stand. 309 breaks
  `EncodeRle16` when they come behind `<string.h>`. Both repeat every 512. That 277 breaks functions, as lane
  hard3 says, does not reproduce.
- The three converters and `EncodeRle16` agree at some number in 21% of random shifts.
- 312 single headers: no hit, about one expected. 435 natural pairs: three hits, 1.7 expected
  (`d3d.h` + `Globals.h`, `io.h` + `fstream.h`, `ztools.h` + `FileImageRecords.h`).
- The unused `<RezMgr/rezmgr.h>` is gone since `85165bfd8`. These counts are from before that.

## One number for all units

177 functions depend on the count (0 to 1,023, all 261 units).

| | now | average | best | luck |
|---|--:|--:|---|--:|
| engine: 83 functions, 29 units | 38 | 38 | 53 at 346 | 22% |
| game: 94 functions, 44 units | 45 | 41 | 58 at 415 | 36% |

Whole preludes, each with the amount that it really adds in each unit:

- **Engine**, 45 variants in 27 units: best are `afxcmn` + `afxmt` and the wizard's OLE set with 46 functions. The best
  by luck has 44, and 48 in one case of 20. `afxcmn` alone has 36, today's prelude 31.
- **Game**, 34 variants: best is `_MBCS` with 50; the best by luck has 51. `_MBCS` is refuted
  (`docs/vc5/project-settings.md`).
- **`dib`** has its surviving prelude and is exact whole only at 265 to 270 and 393 to 398. So its
  difference lies behind the prelude.

## For the tools

- A header file that is opened for the first time costs one name, even an empty one. Every file that we split
  off counts.
- The palettes of `minimap` hang on the keys of the header's `g_dw*`, `DrawBorder` on its own. A local more in one
  function therefore does not move them together, and a search with one number for both cannot find it.
- `CPageMgr::Init`, `CWwdGrid::Setup` and `RezFile::Open` give wrong results when a trial compiles many copies
  of them in one object. `gruntz match --count` is right.
- A second build is the best test of a text: it has to give that build's code at some count, too.
