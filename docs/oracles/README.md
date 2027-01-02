# Other builds as evidence

Retail `GRUNTZ.EXE` (version 1.0.0.76, linked 1998-12-05 with link 5.10) is the
only target. Everything on this page is evidence for its source: more compiles
of the same or nearly the same code. How to use it is in the
[sibling-evidence](../../.agents/skills/sibling-evidence/SKILL.md) and
[helper-placement](../../.agents/skills/helper-placement/SKILL.md) skills.

The files are not in the repository. They live in a local archive folder,
`monolith-binaries`, with `SOURCES.tsv` (where each file came from) and
`SHA256SUMS`. Every file is data: read it, never run it, and never use a
decompiler on any Gruntz build.

`gruntz sibling` compares retail's functions with the builds listed in
`config/siblings.toml`; see [sibling builds](../tooling/sibling.md).

## Gruntz builds

| Build | Version | Linked | Linker | Notes |
| :-- | :-- | :-- | :-- | :-- |
| retail (target) | 1.0.0.76 | 1998-12-05 00:26 | 5.10 | US and Italian discs |
| demo | 1.0.0.76 | 1998-12-05 00:23 | 5.10 | linked three minutes before retail |
| demo | 1.0.0.77 | 1999-01-26 00:32 | 5.10 | inside the `GrntDIns.EXE` on Monolith's FTP server |
| full game | 1.0.0.77 | 1999-01-26 00:55 | 5.10 | the 1.01 patch level; also the US redump disc |
| demo, German | 1.0.0.76 | 1999-02-03 20:45 | 5.00 | source paths under `H:\proj\gruntz` |
| full game, Europe | 1.0.0.77 | 1999-03-01 12:28 | 5.00 | same build machine as the German demo |
| full game, Poland | 1.0.0.76 | 1999-05-17 09:51 | 5.00 | translated text |

- Builds linked with 5.10 differ from retail in a few dozen functions; those
  linked with 5.00 differ in about 180, nearly the same set in each. Where the
  source is the same, one source has to give every version.
- A later build can contain real source changes. Establish that a function is
  the same source before using its other version as a constraint.
- Global order: `.bss` and `.data` globals keep their relative order across
  the builds, so their order comes from the source, not from the link.

## Sibling games on the same engine

Claw (1997) and Get Medieval (1998) were built on the same 2D engine and
shared libraries. Each contains several hundred Gruntz functions byte for
byte, mostly DirectDraw surfaces, sound, input, network, level planes and
faders, and a few hundred more whose code is the same around another class
layout. `gruntz sibling find` reports both.

| Game | Builds held (link date) |
| :-- | :-- |
| Claw | 1997-07-13, 1997-08-14, 1997-09-09, 1997-09-20, 1998-01-06, 1998-02-19 (Japan), 1998-04-03 |
| Get Medieval | 1998-04-29, 1999-03-17, 1999-03-18; demo 1999-02-24 |
| Editors | `WAPWORLD.EXE` (Claw), `GMEDIT.EXE`, `GruntzEdit.exe` |

A function that is identical in three games is library code: match it as such
and test a fix against all three. The editors label the level format's flags
and fields; see [level editor labels](level-editor-labels.md). Retail's own texts,
pictures and levels name as much: see [the game's own words](game-texts.md).

## Debug builds

No debug build or PDB of a Monolith game has been found. These unoptimized
builds contain Monolith library code with `ASSERT` line numbers
(`push line; push offset THIS_FILE; call AfxAssertFailedLine`), every helper as
a call, and locals in their frame:

| File | Contains |
| :-- | :-- |
| Gruntz launcher `AUTORUN.EXE` (US, Italian, Polish discs) | `DIBMGR\{DibMgr,Dib,DibPal}.cpp`, `midimgr\{Midi,MidiMgr}.cpp`, `GruntzAutoRun\Utils.cpp` |
| Polish `PREVIEW.EXE`, Get Medieval Hungarian `AutoRun.exe` | the same libraries |
| `softsound.dll`, `cdaudio.dll`, `ima.dll` (LithTech dev pack, May 1998) | `DSndMgr` and the sound drivers |
| Shogo and Blood II `Launch.dll` | the launcher DLL only |

They give statement order, locals and line numbers, not function names.

## Monolith's compiled libraries

The AVP2 (2001) and No One Lives Forever (2000) source releases ship
Monolith's own static libraries, debug and release: `dibmgr`, `RezMgr`,
`lith`, `ButeMgr`, `StdLith`, `CryptMgr`, `RegMgr`, `zlib`. The debug ones
carry CodeView records: function, parameter and local names, types and
lines. The 2000 libraries are nearer to Gruntz than the 2001 ones.

The unstripped Linux build of Shogo (1998) names the engine's classes as they
were then, for example `CBaseList` where the 2003 source says `CLTBaseList`.
Where an older binary and a later source disagree on a name, the older wins.

## Surviving source

LithTech sources (revision `845119c` of the 2003 engine, and the AVP2, NOLF,
Shogo and Blood II game trees) are presumptively authentic where a Gruntz
function has the same body. Adoption decisions live only in
[the lineage ledger](../../config/lithtech_lineage.tsv) (`gruntz lineage`).
All surviving source text is in `monolith-sources.tar.zst`, beside the
evidence archive; the archive's `github/` folder holds only compiled files
(libraries and tools shipped with the source releases). The tarball has no
`DinMgr`, `MidiMgr` or `DSndMgr` file, and its `netmgr` is a later, unrelated
packet router; `s_dx8.cpp` is the one descendant of the DirectSound stream
code.

The launcher's line numbers show that the surviving `libs/dibmgr` is the 1998
code almost line for line. The working method for a library with surviving
source: compile the original file as its own translation unit, compare with
retail, and adapt only what differs.

## What is not evidence

- Rebuilt community engines and headers. Their names were chosen by their
  authors unless they cite a symbol or a string.
- Later LithTech games as bodies. They share little beyond `RezMgr`; see
  [Monolith's games](../research/monolith-games.md).
