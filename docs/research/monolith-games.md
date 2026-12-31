# Monolith's games up to F.E.A.R. and what they share with Gruntz

Which other Monolith programs contain Gruntz code, measured by looking for
each Gruntz function's bytes (addresses masked) in the other program. The
builds themselves are described in [other builds as evidence](../oracles/README.md).

| Year | Game | Engine | What it shares with Gruntz |
| :-- | :-- | :-- | :-- |
| 1997 | Blood | Build (DOS) | nothing; different engine |
| 1997 | Claw | WAP32 | several hundred functions: surfaces, network, levels, sound, input |
| 1998 | Get Medieval | WAP32 | several hundred functions: sound, input, surfaces, network |
| 1998 | Shogo: Mobile Armor Division | LithTech 1 | `RezMgr`, the sound library (`SoftSnd.dll`), the image library in the launcher |
| 1998 | Blood II: The Chosen | LithTech 1 | `RezMgr`, the image library |
| 1999 | **Gruntz** | WAP32 | the target; six other builds of it exist |
| 1999 | TNN Outdoors Pro Hunter 2 | LithTech 1 | the image library, `RezMgr` |
| 2000 | Sanity: Aiken's Artifact | LithTech 2 | `RezMgr` |
| 2000 | The Operative: No One Lives Forever | LithTech 2 | the image library, `RezMgr`; its source release ships the 2000 libraries |
| 2001 | Tex Atomic's Big Bot Battles | LithTech 2 | `RezMgr` |
| 2001 | Aliens versus Predator 2 | LithTech Talon | `RezMgr`; its source release ships the 2001 libraries with debug info |
| 2002 | No One Lives Forever 2 | LithTech Jupiter | a few `RezMgr` functions |
| 2003 | Tron 2.0 | LithTech Jupiter | a few `RezMgr` functions |
| 2003 | Contract J.A.C.K. | LithTech Jupiter | a few `RezMgr` functions |
| 2005 | The Matrix Online | LithTech Jupiter derivative | nothing usable |
| 2005 | F.E.A.R. | Jupiter EX | nothing |

Published or licensed titles of the period (KISS: Psycho Circus, Die Hard:
Nakatomi Plaza, Legends of Might and Magic, Global Operations) use LithTech and
share only `RezMgr` code.

## What follows

- The game code of Gruntz has no relative outside its own builds. Claw and Get
  Medieval share the engine libraries, not the game.
- The shared libraries (`RezMgr`, `dibmgr`, `lith`, `ButeMgr`, the sound
  library) outlived the WAP32 engine by years. Their surviving source and
  Monolith's compiled libraries are the strongest evidence for those modules.
- No PDB or symbol file exists for any WAP32 game. The only program databases
  found are for the 2006 LithTech engine.

## Source releases

Monolith released game source for Shogo, Blood II, No One Lives Forever,
Aliens versus Predator 2, No One Lives Forever 2, Tron 2.0, Contract J.A.C.K.
and F.E.A.R., and the engine's tool sources. What each contributed to Gruntz
is recorded per entity in [the lineage ledger](../../config/lithtech_lineage.tsv).
