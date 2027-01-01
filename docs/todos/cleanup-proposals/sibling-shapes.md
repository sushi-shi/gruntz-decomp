# Functions below 100 that Claw or Get Medieval hold as well

Written from `gruntz sibling census --unmatched`; the whole table is
[sibling-shapes.tsv](../sibling-shapes.tsv). 111 functions are below MAX 100.
36 of them stand in another game: 28 as a second compiled version of the
source, 8 only with retail's instructions. Another Gruntz build holds a second
version of 30. To read one: `gruntz sibling diff <rva> <build> --context 2`.

## A second compile of the same source

The same instructions apart from operand order, registers or places. One
source has to give both versions, so what differs is no statement of ours to
change; a candidate that gives the other build's version is as right as one
that gives retail's.

| rva | function | MAX | build | what differs |
| --- | --- | --- | --- | --- |
| 0x39a60 | `CCreditsState::SetupTitle` | 99.90 | claw-1998-04-03, gm-1998-04-29 | one sum: `[ebx+eax]` against `[eax+ebx]` |
| 0x180640 | `CFaderLight::RenderFrame` | 99.08 | claw-1998-01-06, gm-demo-1998-04-14 | Claw: three sums `[ebx+ebp]` the other way round, two locals exchanged; the demo: the order of the two subtractions in front of the squared distance |
| 0x143fc0 | `CDirectDrawSurface::DecodeBmp` | 99.83 | claw-1998-04-03, gm-1999-03-18 | two locals exchanged on the frame, one load earlier |
| 0x153b20 | `CImage::BlitMirror` | 99.95 | claw-1998-04-03, gm-1998-04-29 | the order in which the four terms of two sums are loaded |
| 0x159f00 | `CDynamicMgr::CollideBroadcast` | 99.93 | claw-1998-01-06, gm-1998-04-29 | the two operands of one `&` are loaded in the other order |
| 0x167ea0 | `CWorldMgr::BroadPhase` | 99.82 | gm-demo-1998-04-14 | the operands of two `&` and of one sum in the other order |
| 0x17f660 | `CFaderFlat::RenderFrame` | 99.27 | claw-1998-04-03, gm-1999-03-18 | four places add and subtract the same terms in another order; the locals in another order |
| 0x13f460 | `CDirectDrawSurface::ShadeRect` | 94.59 | gm-1998-04-29 | the three table terms of the blended pixel in another order, and the mask that goes with it, in both loops |

## Another revision, close to retail

Statements differ. What both keep is the source; the difference is what
changed between the games.

| rva | function | MAX | build | what differs |
| --- | --- | --- | --- | --- |
| 0x14f310 | `CShadeTableCache::TintTable` | 96.36 | gm-1999-03-18 | one argument: retail passes one more to the call that gets the table's memory; all 205 other instructions are equal |
| 0x14f080 | `CShadeTableCache::BrightenTable` | 94.41 | gm-1998-04-29 | the same one argument |
| 0x14eef0 | `CShadeTableCache::Rgb444Table` | 83.52 | gm-1998-04-29 | the same one argument |
| 0x14e540 | `CShadeTableCache::BrightRampTable` | 87.53 | every Claw build | the same one argument |
| 0x14e9f0 | `CShadeTableCache::BlendTable` | 90.27 | claw-1997-09-09 | the same one argument; claw-1998-04-03 computes the channels in another order as well |
| 0x14d950 | `CDDrawShadeBlit::ConvertRowDoubleMirrored` | 97.59 | claw-1998-04-03, gm-1998-04-29 | one loop: its counter has a register there and lies on the frame in retail |
| 0x14d5e0 | `CDDrawShadeBlit::ConvertRowDoubleForward` | 97.04 | claw-1998-04-03, gm-1998-04-29 | the same loop in two places: two registers exchanged, a `lea` of a sum there an `add` |
| 0x162010 | `CPlane::Draw` | 91.97 | claw-1997-07-13 to claw-1998-02-19 | the coordinates of the tile loops: six sums that are a `lea` in retail are `mov` and `add` there; the members lie at retail's offsets until claw-1998-01-06 |
| 0x15c360 | `CAniAdvanceCursor::Advance` | 98.96 | claw-1998-01-06, gm-1999-03-18 | a block of tests (+0x257: two flags and a handle) is only in retail; the order of two branches; zero in a register there |
| 0x15d280 | `CWorldMgr::LoadWwd` | 99.74 | every Claw and Get Medieval build | retail copies the level's header into the manager first (`rep movs` of 0x17d words); they read it through the argument |
| 0xcf770 | `CPlay::DrawDebugStats` | 99.54 | gm-demo-1998-04-14 | one block of text more in retail |
| 0x144640 | `CDirectDrawSurface::SaveBmp16` | 98.47 | claw-1998-04-03, gm-1999-03-18 | three calls more in retail |
| 0x91250 | `CGruntzMgr::DoSpookyGruntz` | 99.25 | claw-1997-07-13 | the wait for the time of the next one is only in retail |
| 0x14c9f0 | `CDDrawShadeBlit::ConvertRow` | 93.07 | claw-1998-02-19, gm-1998-04-29 | retail handles more cases; the rest is equal |
| 0x14cfc0 | `CDDrawShadeBlit::ConvertRowMirrored` | 95.75 | claw-1998-04-03, gm-1998-04-29 | the same |
| 0x1704c0 | `CButeMgr::ScanTok` | 99.66 | gm-1999-03-18 | retail knows more kinds of tokens |
| 0x14b770 | `CDDrawShadeBlit::BlitShadedMirrored` | 96.98 | claw-1998-04-03, gm-1998-04-29 | about half of it |
| 0x14a200 | `CDDrawShadeBlit::BlitShadedForward` | 97.58 | claw-1998-04-03, gm-1998-04-29 | most of it |
| 0x179e70 | `FontRenderer::DrawGlyphRun` | 91.69 | claw-1998-02-19 | about half of it; the placement is only likely |
| 0xb6890 | `CMulti::OnUpdate` | 99.39 | gm-1998-04-29 | about half of it; the placement is only likely |

## Retail's own instructions

The bytes or the same instructions around another class layout. The other
game adds nothing beyond retail; it confirms that the function is library code
and that its source does not depend on Gruntz.

| rva | function | MAX |
| --- | --- | --- |
| 0x13ebb0 | `CDirectDrawSurface::FlipVertical` | 92.47 |
| 0x1495d0 | `CDDrawShadeBlit::EncodeRle16` | 97.82 |
| 0x15aaf0 | `CDynamicMgr::ComputeChecksum` | 99.93 |
| 0x15fe40 | `CWorldMgr::CanLandOnPlatform` | 99.97 |
| 0x15ff20 | `CWorldMgr::IsOnPlatform` | 99.98 |
| 0x160210 | `CWorldMgr::IsOnFloor` | 99.99 |
| 0x160790 | `CWorldMgr::InflateMainBlock` | 93.90 |
| 0x1915c0 | `CWwdGrid::Setup` | 99.97 |
