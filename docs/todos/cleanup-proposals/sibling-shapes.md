# Functions below 100 and their versions in the other builds

From `gruntz sibling census --unmatched` and `gruntz sibling ours`; the whole
table is [sibling-shapes.tsv](../sibling-shapes.tsv). 111 functions are below
MAX 100. 36 of them stand in Claw or Get Medieval: 28 as a second compiled
version, 8 only with retail's instructions. Another Gruntz build holds a second
version of 30. To read one: `gruntz sibling diff <rva> <build> --context 2`; its
head lists the places in retail that differ, as the addresses below.

## Our source already gives another build's version

`gruntz sibling ours` compares the code we compile with every version. For these
eight it is another build's code, instruction for instruction (addresses and
callees are not compared, and another game's member offsets are its own).

| rva | function | MAX | our code is the version of | instructions off retail |
| --- | --- | --- | --- | --- |
| 0xb1ee0 | `CSpotLight::Stop` | 67.60 | demo-1999-01, v101 | 21 |
| 0xdf050 | `CProjectile::Init` | 99.98 | demo-1999-02, europe, poland | 1 |
| 0x14d5e0 | `CDDrawShadeBlit::ConvertRowDoubleForward` | 97.04 | claw-1998-04-03, all Get Medieval | 38 |
| 0x14d950 | `CDDrawShadeBlit::ConvertRowDoubleMirrored` | 97.59 | claw-1998-04-03, all Get Medieval | 13 |
| 0x180640 | `CFaderLight::RenderFrame` | 99.08 | gm-demo-1998-04-14 | 6 |
| 0x143fc0 | `CDirectDrawSurface::DecodeBmp` | 99.83 | all Claw and Get Medieval | 1 |
| 0x153b20 | `CImage::BlitMirror` | 99.95 | gm-demo-1998-04-14 | 4 |
| 0x167ea0 | `CWorldMgr::BroadPhase` | 99.82 | gm-demo-1998-04-14 | 4 |

Our statements are therefore those of a real build. What is left is either the
count of names in front, or a change Monolith made between that build and
retail; the comparison alone does not say which. Where only operand order, registers
or places differ the count is likelier; the two `ConvertRowDouble` functions
have other instructions in retail (next section), which speaks for a revision.

Nearer to another build than to retail, without being it:

| rva | function | MAX | instructions off that build | off retail |
| --- | --- | --- | --- | --- |
| 0x4b370 | `CGrunt::MoveTo` | 92.75 | 3 (demo-1999-02, europe, poland) | 503 |
| 0x162010 | `CPlane::Draw` | 91.97 | 2 (claw-1998-01-26) | 123 |
| 0x5f310 | `CGrunt::Move` | 97.68 | 2 (demo-1999-02, europe, poland) | 47 |
| 0x14e9f0 | `CShadeTableCache::BlendTable` | 90.27 | 1, the argument below (claw-1998-02-19, claw-1998-04-03) | 31 |
| 0xa3a20 | `CMiniMap::DrawBorderRaw` | 88.89 | 8 (demo-1999-01, v101) | 37 |
| 0x862f0 | `CGruntzMgr::OnCommand` | 99.92 | 23 (europe, poland) | 51 |
| 0x14e540 | `CShadeTableCache::BrightRampTable` | 87.53 | 19 (claw-1997-09-09 to claw-1998-02-19) | 45 |

`CPlane::Draw` dates its own change: every Claw up to 1998-02-19 has one version,
which is ours within a few instructions, and Claw 1.3 of 1998-04-03, every Get
Medieval and retail have the other. What we lack was written between the two.

## A second compile of the same source

Nothing but operand order, registers or places differs between retail and the
other build.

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

## Another revision

Instructions differ. What both keep is the source; the difference is what
changed between the games. The addresses are retail's, with the number of
instructions retail has there and how many the other build has (`16/3`).

### The five shade tables: explained, and no lead

The additional argument is the second one of `CShadeTable::Set(u32 size, i32
key)` (0x1501a0), and its value is 0 in all five. `Set` stores it in the table's
fourth member, `m_key` at +0xc. Claw and Get Medieval have neither: their `Set`
takes the size alone and a `CShadeTable` is 12 bytes there, 16 in retail (the one
number that differs, in the `new` in front). It is no debug `operator new`, no
file and line. Our source has the member and passes the 0 by default argument,
so this moves none of the five.

What the other builds say about the five beyond that:

- `TintTable`, `BrightenTable` and `Rgb444Table` are retail's code in all five
  Get Medieval builds, registers and frame included. The count of names in
  front did not move them in any build we hold, so what separates us is
  probably our spelling.
- `BrightRampTable` and `BlendTable` are count cases. Claw has retail's
  `BrightRampTable` in 1997-07 and again in 1998-04 and another version in
  between, and a revision does not go back. Ours is 19 instructions from that
  other version and 45 from retail's. `BlendTable` has three versions in Claw; ours is the one of
  claw-1998-02-19 and claw-1998-04-03 but for the additional argument.

| rva | function | MAX | build | the argument | other places |
| --- | --- | --- | --- | --- | --- |
| 0x14f310 | `TintTable` | 96.36 | every Get Medieval | 0x14f36e | none |
| 0x14f080 | `BrightenTable` | 94.41 | every Get Medieval | 0x14f0de | none |
| 0x14eef0 | `Rgb444Table` | 83.52 | every Get Medieval | 0x14ef52 | none |
| 0x14e540 | `BrightRampTable` | 87.53 | claw-1997-07-13, claw-1998-04-03 | 0x14e5a2 | none |
| 0x14e9f0 | `BlendTable` | 90.27 | claw-1997-09-09 | 0x14ea4e | 0x14eb45-0x14eb6f: the two factors of the last channel in the other order; claw-1998-04-03 computes one channel whole before the next begins (0x14eabf-0x14eb61), as our code does |

### The others, nearest first

| rva | function | MAX | build | what differs | where |
| --- | --- | --- | --- | --- | --- |
| 0x14d950 | `CDDrawShadeBlit::ConvertRowDoubleMirrored` | 97.59 | claw-1998-04-03, gm-1998-04-29 | one loop: its counter has a register there and lies on the frame in retail | 0x14d9a9-0x14d9ae (2/1), 0x14d9b9-0x14d9c0 (3/2), 0x14d9c8-0x14d9e8 (8/5) |
| 0x14d5e0 | `CDDrawShadeBlit::ConvertRowDoubleForward` | 97.04 | claw-1998-04-03, gm-1998-04-29 | the same loop twice: two registers exchanged, a `lea` of a sum is a load and an `add` there | 0x14d7f9-0x14d854 (18/18), 0x14d8ae-0x14d909 (18/18) |
| 0xcf770 | `CPlay::DrawDebugStats` | 99.54 | gm-demo-1998-04-14 | one block of text more in retail | 0xcfa29-0xcfa72 (17/7), 0xcfa84-0xcfab5 (19/4) |
| 0x91250 | `CGruntzMgr::DoSpookyGruntz` | 99.25 | claw-1997-07-13 | the wait for the time of the next one is only in retail | 0x9130e-0x9134e (16/7) |
| 0x15c360 | `CAniAdvanceCursor::Advance` | 98.96 | claw-1998-01-06, gm-1999-03-18 | a block of tests only in retail: two flags and a handle; a longer branch there; zero in a register there | 0x15c5b7-0x15c5f8 (16/3), 0x15c607-0x15c626 (7/5), 0x15c635-0x15c64e (4/5), 0x15c6b3-0x15c6cb (3/4), 0x15c709-0x15c728 (4/23), 0x15c792-0x15c7a6 (5/0) |
| 0x1704c0 | `CButeMgr::ScanTok` | 99.66 | gm-1999-03-18 | the same block of nine instructions four times, only in retail | 0x17051d-0x17053e (9/0), 0x170556-0x17057d (11/1), 0x1705c9-0x1705ea (9/0), 0x170624-0x170645 (9/0) |
| 0x15d280 | `CWorldMgr::LoadWwd` | 99.74 | every Claw and Get Medieval | retail copies the level's header into the manager first (`rep movs` of 0x17d words); they read it through the argument | 0x15d2ae-0x15d2e3 (12/7), 0x15d320-0x15d3d8 (28/27), 0x15d412-0x15d41c, 0x15d43b-0x15d447, 0x15d4ed-0x15d4f4 (2/2 each) |
| 0x144640 | `CDirectDrawSurface::SaveBmp16` | 98.47 | claw-1998-04-03, gm-1999-03-18 | three calls more in retail, most of it one block at the end | 0x14472b-0x14478c (8/5), 0x1447a3-0x1447fe (15/18), 0x14485d-0x144883 (7/8), 0x1448b6-0x1448fe (20/0) |
| 0x162010 | `CPlane::Draw` | 91.97 | claw-1997-07-13 to claw-1998-02-19 | six sums that are a `lea` in retail are `mov` and `add` there; the first branch over the kinds of tile is laid out another way | 0x16215b-0x16223c (71/8), 0x16229f (0/66), 0x16230b-0x16233d (9/10), 0x1623de-0x16241f (13/15), 0x16256e-0x1625b3 (12/13), 0x16269a-0x1626cc (10/11), 0x16275c-0x162781 (7/7) |
| 0xb6890 | `CMulti::OnUpdate` | 99.39 | gm-1998-04-29 | about half of it; the placement is only likely | 0xb6892-0xb6949 (45/22), 0xb69ab-0xb6a33 (26/21), 0xb6a48-0xb6a7f (17/2) |
| 0x14cfc0 | `CDDrawShadeBlit::ConvertRowMirrored` | 95.75 | claw-1998-04-03, gm-1998-04-29 | retail handles a case more | 0x14d180-0x14d225 (56/0), 0x14d242-0x14d456 (130/43) |
| 0x14c9f0 | `CDDrawShadeBlit::ConvertRow` | 93.07 | claw-1998-04-03, gm-1998-04-29 | retail handles a case more | 0x14cb55-0x14cc84 (57/58), 0x14cc9c-0x14ce2f (133/1) |
| 0x179e70 | `FontRenderer::DrawGlyphRun` | 91.69 | claw-1998-02-19 | 23 places; the placement is only likely | 0x179eb6-0x17a029, 0x17a0c7-0x17a150, 0x17a1b4-0x17a367 |
| 0x14b770 | `CDDrawShadeBlit::BlitShadedMirrored` | 96.98 | claw-1998-04-03, gm-1998-04-29 | the head is equal up to 0x14bb1b | 0x14be10-0x14be68 (27/27), 0x14beaa-0x14c0b9 (155/29), 0x14c68f-0x14c6b7 (12/350) |
| 0x14a200 | `CDDrawShadeBlit::BlitShadedForward` | 97.58 | claw-1998-04-03, gm-1998-04-29 | 24 places | 0x14a988-0x14ab19 (122/2), 0x14ad76-0x14ae61 (66/68), 0x14afa8-0x14b3a3 (342/0), 0x14b4ca-0x14b554 (29/419) |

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
