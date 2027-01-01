# Proposals: the libraries, second pass (lane match-d2)

"Count" is the number of names in front of a unit (`gruntz names-in-front`).

## Rules that closed functions

- **VC5 keeps a pair of parentheses in a float expression as a node.** It fixes
  which operand of a commutative operation is loaded first, and it stops the
  compiler from turning `a + b * C` into `a - b * (-C)`. So redundant
  parentheses of a macro or of a sum of products are source facts: a retail pool
  without the negated constant, or one `fxch` more or less, shows them. This
  alone closed `ColorRampTable`, `FlashTable` and `RotateRasterize` and half of
  `ProjectWallQuad` and `ImageRotateBlit`. In integer expressions parentheses
  changed nothing.
- **A value the compiler shares or moves out of a loop by itself lies in memory
  (`fstp [t]; fld [t]`, or an integer copy of a float); a named local stays on the
  FP stack.** `ProjectWallQuad` and `ImageRotateBlit` are exact with every distance,
  corner, sine and cosine written at its use, the two angles inside the loop.
- **Keys decide the operand order of `a->x & b->y`.** The symbol declared first is
  loaded first; a call result that is passed on without a local has another key
  than a local. A function that does not move with the count may lack such a local
  and become "a count" function with it (`CollideBroadcast`, `DecodeBmp`).
- **An inline wrapper is an inline budget of its own.** A call inside a wrapper sees
  the caller's budget divided by the sites that remain. Where retail expands the
  first of two equal calls and refuses the second, or refuses a body that costs less
  than the budget, look for a wrapper of a line or two (`CPlane::WorldToViewport(RECT*)`,
  `CWorldMgr::WorldToViewport`).

- **Code that reads a flag before the arguments are loaded has the test in the
  caller.** `Advance` tests the mirror state itself and has one inline for each
  direction; with that its budget is the one retail's calls need.

Float expressions outside the libraries were not read for the first two rules.

## The count

Exact at these counts with the source as it stands on `c33bc7243`.

| unit | function | counts |
| :-- | :-- | :-- |
| `dynamicmgr` | `CollideBroadcast` | 7, 8, 15, 16, 39, 40, 47, 48, and 64 later again (source changed here) |
| `fileimage` | `DecodeBmp` | 8 to 46, 72 to 110 (source changed here) |
| `ddrawshadeblit` | `ConvertRowDoubleForward` | 160 to 384 |
| `shadetablecache` | `BlendTable` | 384, 448 |

These move with the count and are exact at none of those tried:

| unit | function | now | best |
| :-- | :-- | --: | :-- |
| `shadetablecache` | `BrightRampTable` | 87.53 | 99.54 at 14, 15, 46, 47, 62, 63: all 221 instructions of retail and one `fxch` more in front of the product of the step |
| `fontrenderer` | `DrawGlyphRun` | 91.65 | 99.96 at 104, 136, 152, 168, 200, 216, 232: the reloads of row, column and width behind the blend stand in another order |
| `faderlight` | `RenderFrame` | 98.53 | 99.44 at 4 to 15: retail reloads one register behind both arms, ours in each |
| `dirsurf` | `ShadeBlt` | 86.34 | 98.67 at 63 to 89, 192, 320, 448: red and green change places in the 555 loop alone |
| `ddrawshadeblit` | `ConvertRow` | 90.41 | 95.27 at 128, 192, 256, 320 |
| `ddrawshadeblit` | `ConvertRowMirrored` | 89.29 | 90.73 at 256 to 480 |
| `ddrawshadeblit` | `BlitShadedForward` | 93.86 | 95.54 at 352 |
| `ddrawshadeblit` | `BlitShadedMirrored` | 94.65 | 95.70 at 192, 224 |
| `plane` | `Draw` | 83.24 | 87.76 at 128, 160, 192 |

## What still differs

No count moves these, or none helps.

- **`CAniAdvanceCursor::Advance`** (98.96): every inline decision is retail's. Ours
  holds the zero of `RestartAnimation(false)` in EDI, retail writes it three times.
  The comparison of `WWDLOOP_AT_FIRST` is written the other way round than its
  two neighbours: with the same order cl does not merge its tail with theirs, as
  retail does, and with this one three instructions of it differ.
- **`CAniAdvanceCursor::BindSprite`** (95.42): retail gives the constant 1 EAX. No
  order and no setter of the six statements does.
- **`CDynamicMgr::LoadObjects`** (99.95): the dead store of the counter. C2 keeps it
  when the address of the counter is taken by an intrinsic (`memset`, or
  `volatile`), and then the slots are not retail's.
- **`CWwdGrid::Setup`** (99.97): a frame under 128 bytes gets its slots in the order
  of the size, then of the references, then of the first use. Retail's order
  needs the second shift in front of the first, or the first in more than four
  bytes.
- **`CDirectDrawSurface::FlipVertical`** (92.47): retail does not turn `height - y`
  into an induction variable. `height + ~y` stops cl too (98.48), which is no
  spelling of the source.
- **`CShadeTableCache::BrightenTable`** (90.01): retail converts `v` and scales it for
  each pixel; cl moves that out of the loops whatever the parentheses.
- **`PolyIsConvexCW`** (98.20): one `lea` of a pointer that nobody uses stands
  behind a subtraction in retail.
- **`FillPolygon`** (97.91): retail converts the current vertex first. The order of
  the declarations, of the comparison and of the two copies changes nothing.
- **`DrawTexturedPolygon`** (99.16): `(width + 0x3ffff) << 14`. cl writes it so for
  `(w - 1) << 16 >> 2` unsigned with 0xffff and 16, so a mask or a narrower
  result stands behind the shift.
- **`CPlane::InitGeometry` and `Read`** (97.71, 98.73): `shl; push` of the first array in
  front of the first store of the scale. Thirteen spellings of the scale and ten of
  the size move nothing.
- **`CPlane::Draw`**: `RECT topSrc = {0, ...}` gives retail's early store of the zero,
  and the order top, right, left the best score (84.19); the cells as an inline
  member fit the budget and score less.
- **`CDDrawShadeBlit::EncodeRle16`** (97.82), **`BuildRle`** (98.58), **`TintTable`**
  (96.36), **`CFaderFlat::RenderFrame`** (99.27), **`CWorldMgr::LoadWwd`** (99.74): as the
  first pass wrote; more spellings of each changed nothing for the better.
- **`CSoundMgr::ConfigurePrimaryFromFirstSound`**: the results in one local, the
  accessor, the tests against `false` and a local for the sound cost 159 and three
  times 6; all four together would pass 175, and nothing speaks for all four.

## For others

- `CPlane::WorldToViewport` is defined in `Plane.h`. Code that has a level calls
  `CWorldMgr::WorldToViewport`; code that has a plane and a rectangle the `RECT`
  form. Their names, and `CPlay::ShowPathPreview`, `CSprite::MoveByMirrored`,
  `CAniAdvanceCursor::SetPendingEventCode` and `PlaceObjectRect`, are ours.
- `CGruntMgr::OnMouseMove` has retail's calls and its 670 instructions now; what
  is left in it is registers.
- `manager->m_hasPalette` in the four other loaders of `FileImage.cpp` is
  `HasPalette()` by the evidence of `DecodeBmp`; left alone because they are exact
  at a count with the text they have.
