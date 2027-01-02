# The sizes of the logic classes, read from retail's type records

How much text stands between two logic classes of `SerialObjectFactory.cpp`, in bytes
of the front end's arena, against ours. It is read from the order of the type records in
retail and the six other builds ([how](../vc5/comdat-order.md#what-retails-order-tells)).
It says which headers still lack members or have too many, not which ones.

- A row is the stretch from one class's name to the next class's: the rest of the
  class, and what stands in front of the next one, in the same header or in the next.
- **A member is 52 bytes, and its name once** ([costs](../vc5/comdat-order.md#what-decides-the-address)):
  a method or a data member with a new name some 60 to 70, a parameter with a name 48, an enumeration of
  three 300, a `#define` with a value 12 and its name, a header of its own 80.
- "more" is retail less ours, after the 16 bytes that are common to all stretches. It is the mean of three
  runs of the fit, and the range holds 80% of the sizes in them, 340 bytes wide on average.
- **The fit starts from our sizes and leans on them.** A stretch that agrees is one that nothing contradicts.
  With a header for each class the same three runs find 29 stretches that differ.
- `CWarlord` has no row: a header names it before, so its stretch is part of
  `CGruntCreationPoint`'s. `CGrunt` stands in front of the first one.

## What the headers look like in retail

| reading | how sure |
| :-- | :-- |
| one header for each logic `.cpp`, with its classes and its procedures | the 14 classes that come last in their `.cpp` are the ones that lacked text, by the size of the procedures' declarations |
| the place of the procedures in the header: behind the classes, in front of them, or behind `CCheckpointTrigger` | chosen by the same fit; a wrong place puts two rows out by the size of the group |
| a `#define` of the type id in front of each class | inferred: 28 to 44 bytes that every class lacked. A header of its own without a guard for each class would give the same sizes |
| no enumeration in the class headers but the kinds of a teleporter and the scope of an object dropper | 200 to 1,500 bytes each that had no room |
| the array of the vtable walk grows behind `CTileTriggerSwitch` | inferred, or behind `CCheckpointTrigger`: 740 bytes that have room nowhere else, and not quite there. Read so, 121 (118) classes with a vtable and an inline constructor or destructor stand in front of `CAniCycle`, 89 in ours |

## Where retail differs

| from | to | ours | more | range | |
| :-- | :-- | --: | --: | :-- | :-- |
| `CFrontCandy` | `CBehindCandy` | 1,512 | -196 | -356 to -36 | nothing to take out: its text is that of `CBehindCandy` and `CEyeCandy`, which agree |
| `CTileTriggerSwitch` | `CTileTrigger` | 1,896 | -248 | -452 to -64 | 740 bytes of the vtable array are counted here; without them the row lacks 492 |
| `CGruntStaminaSprite` | `CGruntToyTimeSprite` | 1,376 | +152 | -8 to +484 | the three runs say -36, +120 and +24 at their best |

## Where nothing contradicts ours (58 stretches)

The stretches from these classes to the next: `CAniCycle`, `CSingleFrameMessage`, `CDoNothing`, `CDoNothingNormal`, `CSimpleAnimation`, `CBehindCandy`, `CEyeCandy`, `CFrontCandyAni`, `CEyeCandyAni`, `CBehindCandyAni`, `CMenuSparkle`, `CWayPoint`, `CGuardPoint`, `CSingleAnimation`, `CGruntStartingPoint`, `CGruntCreationPoint`, `CExitTrigger`, `CWormhole`, `CSecretTeleporterTrigger`, `CGruntPuddle`, `CTeleporter`, `CFortressFlag`, `CWarpStonePad`, `CTileTrigger`, `CBrickz`, `CCheckpointTrigger`, `CTileSecretTrigger`, `CGiantRock`, `CCoveredPowerup`, `CTileTriggerTransition`, `CCursorSnapSprite`, `CLevelTime`, `CStatusBarSprite`, `CToyPeek`, `CInGameIcon`, `CInGameText`, `CGruntSelectedSprite`, `CGruntHealthSprite`, `CGruntToyTimeSprite`, `CGruntWingzTimeSprite`, `CGruntToySprite`, `CGruntPowerupSprite`, `CLightFx`, `CObjectDropper`, `CDroppedObject`, `CDroppedObjectShadow`, `CProjectile`, `CBoomerang`, `CTimeBomb`, `CStaticHazard`, `CToobSpikez`, `CParticlez`, `CExplosion`, `CRollingBall`, `CSpotLight`, `CKitchenSlime`, `CPathHazard`, `CRainCloud`.

Five of them are some 90 to 130 bytes short, inside their ranges: `CTileTriggerTransition` 132,
`CGruntToyTimeSprite` 124, `CMenuSparkle` 96, `CSpotLight` 96, `CGruntToySprite` 92.
