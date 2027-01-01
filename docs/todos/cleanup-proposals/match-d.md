# Proposals: the libraries (lane match-d)

"Count" is the number of names in front of a unit (`gruntz names-in-front`),
"budget" the inline budget as `gruntz walls inline-trace` prints it.

## Three rules that closed most of the functions

Each explains a difference of registers or of two stores that no change of
statement order reached.

- **A value that passes through an inline setter's parameter is a variable.**
  cl 5.0 gives it EAX and does not move its cursor over the scratch registers; a
  value that is stored directly takes the next of EAX, ECX, EDX in turn. So the
  registers of a run of stores show which fields had a setter
  (`CPlane::ReadObjectRecord`, `CWorldMgr::LoadWwd`). `gruntz walls
  register-trace` prints the cursor. A local works like a setter only where
  the value is not simply copied on, as the size in front of a `new[]`
  (`CDDrawShadeBlit::Build`, `CFaderShape::Init`).
- **A value the compiler shares by itself weighs less than a named local.** Where
  ours and retail differ only in which of two values has which register, write
  the expression at each use instead of the local
  (`CPlane::UpdatePlaneViewRect`, `CPlane::ValidateTiles`), or make the local
  later (`CFecMgr::OpenArchive`). One test less of a local in the source moves its stack
  slot the same way (`LoadWwd`: one cleanup for two failures).
- **`<new>` makes `operator delete` a function that cannot throw.** cl then drops
  the exception-state store in front of a `delete`. Retail has these stores in
  `CPlane::~CPlane` and `LoadObjectRecords`, so `Plane.cpp` no longer includes
  it. 33 files still do. Without it none of them loses a function for a reason
  other than the count; in two of them functions turn exact at today's count
  (`gruntzmgr`: `PlayMovie` and `ScanObjectsInRect`; `menupage`:
  `DrawMultiColumn`). A missing `mov [state],n` in front of a `delete` in a
  game unit is this.

## The table of counts

Every function below has the right statements: some count makes it exact.

A grid of 45 counts for each unit, on the tree of this lane. Each row keeps every
function that is exact today; `gruntz names-in-front --write UNIT` finds the
middle of the run.

| unit | exact now | with a count | functions it turns |
| :-- | --: | --: | :-- |
| `worldmgr` | 93 of 101 | 99 (272) | `CanLandOnPlatform`, `ClimbUp`, `IsOnFloor`, `IsOnGround`, `IsOnPlatform`, `IsSolidAbove` |
| `cimage` | 20 of 28 | 25 (488) | `BlitMirror`, `BlitMirrorInvert`, `BlitShade`, `BlitShadeMirror`, `RenderImage`; the other three with other counts |
| `dib` | 22 of 25 | 25 (416) | `Fill`, `Init`, `InitBmp` |
| `shadetablecache` | 18 of 26 | 21 (440) | `Palette16Table`, `BlendTable`, `Rgb444Table` |
| `dirsurf` | 53 of 57 | 55 (24) | `Blit1624`, `ShadeRect` |
| `dynamicmgr` | 93 of 98 | 94 (105) | `ComputeChecksum` |
| `fileimage` | 15 of 19 | 16 (4) | `InitBmp`; `InitPcx` with another count |
| `fontrenderer` | 10 of 12 | 11 (248) | `DrawWrapped` |
| `fadershape` | 7 of 8 | 8 (36) | `RenderFrame` |
| `dotobject` | 3 of 4 | 4 (102) | `Render` |
| `ddrawshadeblit` | 14 of 22 | 15 (7) | `ConvertRowDoubleMirrored`; `ConvertRowDoubleForward` was exact with a count before `Build` changed |
| `butemgr` | 72 of 73 | 73 (200) | `ScanTok` |

`plane` is best with no count: `Load` turns with one, and another function falls.

## What still differs

- **`CPlane::WorldToViewport` is an inline member, and its cost is known now.**
  `DrawObjectSortKeys` (94.96) expands the first of two calls and refuses the
  second with a budget of 958 in front of them: the body costs 480 to 958 there,
  and 625 to 958 if `DrawObjectDebugGeometry` (97.81) has today's other calls.
  Ours costs 349. Either the body is twice as long as ours for the same code, or
  each of the two functions spends some 300 more in front of the first call
  (members of `CRect` and `CPoint` that cost over 40 would). Found with neither.
- **`CDynamicMgr::LoadObjects`** (99.95): retail stores the first `savedCounter =
  0` and ours drops it as dead; with the store the counter weighs more than `i`
  and the slots are retail's, if the user logic is declared without a value.
  Passing the counter to a helper by reference, a class or an array does not
  keep the store.
- **`CDynamicMgr::CollideBroadcast`** (99.93): one of four `type & mask` loads its
  operands in the other order. Neither the order in the source nor the count
  changes it; one local more in the loop turns the other three instead.
- **`CWorldMgr::LoadWwd`** (99.74): `cmp ecx,edi` in retail, `test ecx,ecx` in ours,
  for a counter that is still zero in the expanded `ReadImageSets`, which is
  exact on its own.
- **`CWorldMgr::InflateMainBlock`** (88.74): retail gives `destLen` EBP and keeps the
  destination in EDX with a second copy in its argument slot; ours the other
  way round. No form with a second variable survives copy propagation.
- **`CPlane::InitGeometry` and `Read`** (97.71, 98.73): `shl; push` of the first
  array's size stands in front of the first store of the scroll scale in retail,
  behind the second product in ours. The same in both, so one helper of both is
  likely.
- **`CPlane::Draw`** (83.24, 87.78 with the best count): the order and the registers
  of the four source rectangles; `DRAW_CELL` adds the right edge before it
  subtracts the left one in retail, which changes nothing alone.
- **`CAniAdvanceCursor`**: `BindSprite` (95.42) gives the constant 1 EAX and the
  sprite EDX, so the parameter is no variable there; `Deserialize` (95.77) does
  not share the address of `m_recordIndex`, and shares the other four;
  `Advance` as in `engine.md`.
- **`CWwdGrid::Setup`** (99.97): the first temporary lies in the rectangle's slot in
  retail. Slots are given by weight over size, where the rectangle ties with the
  two cell sizes (4 of 16 bytes, 1 of 4): one reference more to it decides it.
- **The shade tables**: `BrightenTable` keeps `v * scale` inside the pixel loop and cl
  moves ours out of three loops (one step less with `f` assigned four times);
  `TintTable` extends the blue value in place (`movzx dx,dl`), ours in another
  register; `ColorRampTable` and `FlashTable` differ in one place of the floating
  point order, whatever the operand order of the macro.
- **`CDDrawShadeBlit`**: `EncodeRle16` clears `pos` in front of the `new` and keeps
  the other zeroes in it; `BuildRle` loads the width in front of the test of the
  stride; `ConvertRow` and the two shaded blits follow the count (96.85 at best)
  and then differ in which of the count and the destination has EBP.
- **The polygon code**: `FillPolygon` converts the current vertex first and ours
  the previous one, in either order of the comparison; the texture mask of
  `DrawTexturedPolygon` is `(width + 0x3ffff) << 14` in retail, which is `width -
  1` cut to the bits that remain; `PolyIsConvexCW` negates `dy1`.
- **`CDirectDrawSurface`**: `DecodeBmp` ties `this` with the source depth for a stack slot;
  `SaveBmp16` gives the row cursor EDI; `FlipVertical` recomputes `height - y`.
- **`CFaderFlat::RenderFrame`** (99.27): one load in front of an addition in the
  third of five copies.
- **`CSoundMgr::ConfigurePrimaryFromFirstSound`** was not worked on: its best score is
  100 and nothing new speaks about the callee's cost.

## For others

- The level's region and cell sizes are `SIZE` with an accessor each; `LevelDims`
  is gone. `CGruntzMgr::RecomputeViewScale` still writes the three region sizes
  itself and calls `UpdateActiveRegionSizes` behind each: one setter of `CWorldMgr`
  (`level-map.md`), not tried here.
- `SetStateFlags`, `SetObjectType`, `SetHitTypeFlags`, `CWapObj::SetFlags` and
  `WwdRegion::SetObject` are new setters, all proved by registers or by a store
  order. Their names are ours. Other writers of these fields may use them; a
  swapped pair of registers there is the sign.
