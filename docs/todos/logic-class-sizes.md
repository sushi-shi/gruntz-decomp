# The sizes of the logic classes, read from retail's type records

How much text stands between two logic classes of `SerialObjectFactory.cpp`, in bytes
of the front end's arena, against ours. It is read from the order of the type records in
retail and the six other builds ([how](../vc5/comdat-order.md#what-retails-order-tells)).
It says which headers still lack members or have too many, not which ones.

- A row is the stretch from one class's name to the next class's: the rest of
  the first header and the beginning of the next.
- **A member is 52 bytes, and its name once** ([costs](../vc5/comdat-order.md#what-decides-the-address)):
  a method or a data member with a new name some 60 to 70, a parameter with a name 48, an enumeration of
  three 300, a header of its own 80.
- "more" is retail less ours, after the 56 bytes that every stretch of ours has too
  many. One parameter that has a name in our constructor declarations and none in
  the original, with a shorter path, is 52; nothing proves that reading.
- The range holds 80% of the sizes that fit the seven orders. A range that reaches 0 says
  nothing.
- The list of a unit's vtables grows by 30 entries at a time and takes some 470 and 590 bytes when it
  does. Ours does so behind `CBehindCandyAni` and `CCursorSnapSprite`, taken out here; retail has
  to do it in two of the rows with "more" below, 30 classes apart.
- `CWarlord` has no row: a header names it before, so its stretch is part of
  `CGruntCreationPoint`'s. `CGrunt` stands in front of the first one.

## Where retail differs

| from | to | ours | more | range | what ours has there |
| :-- | :-- | --: | --: | :-- | :-- |
| `CMenuSparkle` | `CWayPoint` | 1,928 | +164 | +16 to +312 |  |
| `CSingleAnimation` | `CGruntStartingPoint` | 1,964 | +944 | +860 to +1,016 |  |
| `CFortressFlag` | `CWarpStonePad` | 1,940 | +716 | +648 to +792 |  |
| `CTileTriggerSwitch` | `CTileTrigger` | 1,944 | +672 | +480 to +748 |  |
| `CBrickz` | `CCheckpointTrigger` | 2,180 | -212 | -288 to -16 | the enumeration of one constant in `CheckpointTrigger.h` (236) |
| `CCheckpointTrigger` | `CTileSecretTrigger` | 2,156 | +636 | +444 to +728 | 15 switch keys and their count are in ours |
| `CCoveredPowerup` | `CTileTriggerTransition` | 1,484 | -244 | -340 to -116 | `LogicEventDispatch.h`, which `TileTriggerTransition.h` reads |
| `CTileTriggerTransition` | `CCursorSnapSprite` | 2,148 | +268 | +184 to +372 |  |
| `CCursorSnapSprite` | `CLevelTime` | 1,936 | +188 | +96 to +272 |  |
| `CLevelTime` | `CStatusBarSprite` | 1,568 | +3,328 | +3,228 to +3,412 | more than a class: 3.3 KB of a header that nothing in front has read, or some 50 members in `CLevelTime` |
| `CStatusBarSprite` | `CToyPeek` | 1,932 | +416 | +312 to +536 |  |
| `CToyPeek` | `CInGameIcon` | 2,592 | -616 | -792 to -448 | `InGameIconGlitter` and `InGameTextVisibility` in `InGameIcon.h` (724) |
| `CInGameIcon` | `CInGameText` | 3,032 | -276 | -396 to -132 | four inline members of `CInGameIcon`, the sound cue |
| `CInGameText` | `CGruntSelectedSprite` | 2,440 | +324 | +212 to +412 |  |
| `CGruntSelectedSprite` | `CGruntHealthSprite` | 1,944 | +304 | +232 to +380 |  |
| `CGruntHealthSprite` | `CGruntStaminaSprite` | 2,240 | +360 | +204 to +432 |  |
| `CGruntToyTimeSprite` | `CGruntWingzTimeSprite` | 1,440 | +264 | +144 to +348 |  |
| `CGruntToySprite` | `CGruntPowerupSprite` | 1,984 | +344 | +208 to +436 |  |
| `CGruntPowerupSprite` | `CLightFx` | 2,016 | +384 | +288 to +504 |  |
| `CLightFx` | `CObjectDropper` | 2,672 | +440 | +364 to +544 |  |
| `CDroppedObjectShadow` | `CProjectile` | 1,944 | +212 | +92 to +328 |  |
| `CProjectile` | `CBoomerang` | 4,632 | -156 | -280 to -32 | an enumeration in the class |
| `CTimeBomb` | `CStaticHazard` | 2,108 | +196 | +124 to +292 |  |
| `CStaticHazard` | `CToobSpikez` | 2,268 | +292 | +164 to +424 |  |
| `CToobSpikez` | `CParticlez` | 3,536 | -1,464 | -1,568 to -1,364 | `SortKeyLayer.h`, which `Particlez.h` reads (1,512) |
| `CParticlez` | `CExplosion` | 2,288 | -348 | -484 to -260 | `ExplosionScore` in `Explosion.h` (224); `CreateParticlez` |
| `CExplosion` | `CRollingBall` | 1,932 | +428 | +352 to +504 |  |
| `CRollingBall` | `CSpotLight` | 2,908 | -228 | -332 to -148 | two enumerations in `SpotLight.h` (524) |
| `CKitchenSlime` | `CPathHazard` | 2,824 | -344 | -428 to -216 | two enumerations in `PathHazard.h` (592) |

What a row says for the source: with "more", look for methods and data that the class should declare; with
less, for an enumeration of ours that belongs in the one `.cpp` that uses it. `InGameIconGlitter`,
`ExplosionScore`, the constants of `SpotLight.h`, `PathHazard.h` and `CheckpointTrigger.h` are each used by one file.

## Where ours is right, within what can be seen (32 stretches)

The stretches from these classes to the next: `CAniCycle`, `CSingleFrameMessage`, `CDoNothing`, `CDoNothingNormal`, `CSimpleAnimation`, `CFrontCandy`, `CBehindCandy`, `CEyeCandy`, `CFrontCandyAni`, `CEyeCandyAni`, `CBehindCandyAni`, `CWayPoint`, `CGuardPoint`, `CGruntStartingPoint`, `CGruntCreationPoint`, `CExitTrigger`, `CWormhole`, `CSecretTeleporterTrigger`, `CGruntPuddle`, `CTeleporter`, `CWarpStonePad`, `CTileTrigger`, `CTileSecretTrigger`, `CGiantRock`, `CGruntStaminaSprite`, `CGruntWingzTimeSprite`, `CObjectDropper`, `CDroppedObject`, `CBoomerang`, `CSpotLight`, `CPathHazard`, `CRainCloud`.
