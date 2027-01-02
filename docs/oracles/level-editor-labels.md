# Level-editor labels for WWD level data

Monolith's three WAP level editors name the fixed value domains of the WWD
level format in their dialogs. This page lists every label, the value the
editor's own code gives it, and the name the source tree uses for it. A name
counts as proven only when an editor label, the GruntzEdit help file, a string
in a Monolith binary or surviving Monolith source shows it.

## Sources

| key | program | origin | sha256 (first 16) |
| --- | --- | --- | --- |
| GZ | `GruntzEdit.exe` + `GruntzEdit.HLP` | ftp.lith.com `pub/gruntz/GruntzEd.zip` | `fb20a9c947cd9b5e` |
| CW | Claw `WAPWORLD.EXE` | ftp.lith.com `pub/claw/ClawEdit/ClawEdit.zip` | `61f7d0b52a1403c5` |
| GM | Get Medieval `GMEDIT.EXE` | ftp.lith.com `pub/get_medieval/GmEdit.zip` | `001477dcc0f7a5e9` |

The programs are read, never run. Labels come from the dialog templates
(`RT_DIALOG`) and menus. Values come from the dialog code: each dialog loads
its checkboxes with `CheckDlgButton(id, field & bit)` and stores them back
with `IsDlgButtonChecked(id)` followed by `or field, bit`, so the pairing of
control id and bit is read from the instructions, not from the order of the
controls on screen. Addresses below are GruntzEdit image addresses; the other
two editors contain the same sequences and were compared instruction by
instruction.

The 28 template and sample levels shipped in `GruntzEd.zip` show which values
Gruntz levels use: header flags `3`; plane flags `1` and `12`; object draw
flags `0`, `1`, `2`; add, dynamic and user flags `0`; object type and hit type
`0`; every tile description is a Single; tile attributes `0` to `4` plus user
values `10` to `154`.

## Object flags (dialog "Object Flags", load `0x402020`, store `0x402230`)

The object record carries four flag words. `CPlane::ReadObjectRecord`
skips the add flags, ORs the dynamic flags into the game object's flag word,
stores the draw flags in `m_stateFlags` and the user flags in the logic
record.

### Dynamic Flags

| label | value | editors | name |
| --- | --- | --- | --- |
| No Hit | `0x1` | GZ CW GM | `WWD_GAME_OBJECT_FLAG_NO_HIT` |
| Always Active | `0x2` | GZ CW GM | `WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE` |
| Safe | `0x4` | GZ CW GM | `WWD_GAME_OBJECT_FLAG_SAFE` |
| Auto Hit Damage | `0x8` | GZ CW GM | `WWD_GAME_OBJECT_FLAG_AUTO_HIT_DAMAGE` |

Bits `0x10` and above of `WwdGameObjectFlags` are set only by game code; no
editor labels them.

### Add Flags

| label | value | editors | name |
| --- | --- | --- | --- |
| Difficult | `0x1` | GZ CW GM | none: the game skips the word |
| Eye Candy | `0x2` | GZ CW GM | none |
| High Detail | `0x4` | GZ CW GM | none |
| Multiplayer | `0x8` | GZ CW GM | none |
| Extra Memory | `0x10` | GZ CW GM | none |
| Fast CPU | `0x20` | GZ CW GM | none |

### Draw Flags

| label | value | editors | name |
| --- | --- | --- | --- |
| No Draw | `0x1` | GZ CW GM | `SPRITE_STATE_NO_DRAW` |
| Mirror | `0x2` | GZ CW GM | `SPRITE_STATE_MIRROR` |
| Invert | `0x4` | GZ CW GM | `SPRITE_STATE_INVERT` |
| Flash | `0x8` | GZ CW GM | `SPRITE_STATE_FLASH` |

`SPRITE_STATE_FLASH_VISIBLE` (`0x10000000`) is a runtime bit with no label.

### User Flags

Flag 1 to Flag 12 are bits `0x1` to `0x800` in all three editors. The game
keeps the word in `CLogic::m_userFlags` and names no bit.

## Object type and hit type (dialog "Object Hit Info", `0x402590`)

Object Type is one radio choice; Hit Type Flags is a mask over the same
values, with "All" storing `-1`.

| label | value | editors | name |
| --- | --- | --- | --- |
| Generic | `0x1` | GZ CW GM | `WWD_OBJECT_TYPE_GENERIC` |
| Player | `0x2` | GZ CW GM | `WWD_OBJECT_TYPE_PLAYER` |
| Enemy | `0x4` | GZ CW GM | `WWD_OBJECT_TYPE_ENEMY` |
| Powerup | `0x8` | GZ CW GM | `WWD_OBJECT_TYPE_POWERUP` |
| Shot | `0x10` | GZ CW GM | `WWD_OBJECT_TYPE_SHOT` |
| P-Shot | `0x20` | GZ CW GM | `WWD_OBJECT_TYPE_PSHOT` |
| E-Shot | `0x40` | GZ CW GM | `WWD_OBJECT_TYPE_ESHOT` |
| Special | `0x80` | GZ CW GM | `WWD_OBJECT_TYPE_SPECIAL` |
| User 1 | `0x1000` | GZ CW GM | `WWD_OBJECT_TYPE_USER_1` |
| User 2 | `0x2000` | GZ CW GM | none: unused by the game |
| User 3 | `0x3000` | GZ CW GM | none |
| User 4 | `0x4000` | GZ CW GM | none |

User 3 is `0x3000` in all three editors, so it overlaps User 1 and User 2.
`CGrunt` takes User 1 as its object type, and `CWorldMgr` tests Special to
find objects a mover can land on. `CGrunt`'s hit mask also sets `0x100` and
`0x200`, which no editor labels.

## Plane flags (dialogs "New Plane" and "Plane Properties", `0x40413e`)

| label | value | editors | name |
| --- | --- | --- | --- |
| Main Plane | `0x1` | GZ CW GM | `WWD_PLANE_FLAG_MAIN_PLANE` |
| No Draw | `0x2` | GZ CW GM | `WWD_PLANE_FLAG_NO_DRAW` |
| X Wrapping | `0x4` | GZ CW GM | `WWD_PLANE_FLAG_X_WRAPPING` |
| Y Wrapping | `0x8` | GZ CW GM | `WWD_PLANE_FLAG_Y_WRAPPING` |
| Auto Tile Size | `0x10` | GZ CW GM | `WWD_PLANE_FLAG_AUTO_TILE_SIZE` |

## World flags (dialog "World Properties", `0x40f51e`)

| label | value | editors | name |
| --- | --- | --- | --- |
| Use Z Coords | `0x1` | GZ CW GM | `WWD_FLAG_USE_Z_COORDS` |
| Compress | `0x2` | GZ CW GM | `WWD_FLAG_COMPRESS` |

## Tiles

### Tile description kind (dialog "Tile Properties", dispatch `0x409be0`)

| label | value | editors | name |
| --- | --- | --- | --- |
| Single | `1` | GZ CW GM | `TILE_IMAGESET_SINGLE` |
| Double | `2` | GZ CW GM | `TILE_IMAGESET_DOUBLE` |
| Mask | `3` | GZ CW GM | `TILE_IMAGESET_MASK` |

A Single has one "Attribute"; a Double has "Outside", "Inside" and a "Rect";
a Mask is an image of attributes.

### Tile attribute (`0x409c00` Single, `0x409cb0` Double)

| label | value | editors | name |
| --- | --- | --- | --- |
| Clear | `0` | GZ CW GM | `TILEKIND_CLEAR` |
| Solid | `1` | GZ CW GM | `TILEKIND_SOLID` |
| Ground | `2` | GZ CW GM | `TILEKIND_GROUND` |
| Climb | `3` | GZ CW GM | `TILEKIND_CLIMB` |
| Death | `4` | GZ CW GM | `TILEKIND_DEATH` |
| User (with "User Value") | any | GZ GM | `TILEKIND_WATER` and above ([the tiles](game-texts.md)) |

Claw's editor has no User choice. The Gruntz values from `10` up are user
values; the editors do not name them.

### Tile map values (menu "Tile", dialogs "Fill" `0x401f6b` and "Replace" `0x4079ae`)

| label | value | editors | name |
| --- | --- | --- | --- |
| Invisible | `0xffffffff` | GZ CW GM | `s_tileInvisible` |
| Filled / Default Color | `0xeeeeeeee` | GZ CW GM | `WWD_TILE_FILLED` |

## Record field labels

The editors label every field of the three WWD records. Where the tree's
member name uses other words, the label is the reference.

| record | editor labels, in dialog and help-file order |
| --- | --- |
| world header | Name, Author, Birth, Rez File, Image Dir, Pal Rez, Start X, Start Y, Launch App, Image Set 1 to 4, Prefix 1 to 4 |
| plane header | Name, Width, Height (tile size), Tiles Wide, Tiles High, X Percent, Y Percent (movement), Fill Color, Z Coord |
| object record | ID, Name, Logic, Image Set, Animation, X, Y, Z, I, the four flag words, Score, Points, Powerup, Damage, Smarts, Health, Move Rect, Hit Rect, Attack Rect, Clip Rect, User1 Rect, User2 Rect, User 1 to User 8, xMin, yMin, xMax, yMax, Speed X, Speed Y, xTweak, yTweak, Counter, Speed, Width, Height, Direction, Face Dir, Time Delay, Frame Delay, Object Type, Hit Type Flags, xMoveRes, yMoveRes |

`PlaneObjectRecord` follows these labels. `WwdHeader` keeps `m_birth`
(Birth), `m_imageDir` (Image Dir), `m_palette` (Pal Rez) and
`m_imageSet` (Image Set); `CDynamic` keeps `m_moveRect` (Move Rect),
`m_hitRect` (Hit Rect), `m_attackRect` (Attack Rect), `m_clip` (Clip Rect) and
`m_moveResX`/`m_moveResY` (xMoveRes/yMoveRes).

## Gruntz value domains from the help file

The editors hold no Gruntz game data; these come from `GruntzEdit.HLP` and are
checked against the strings `GRUNTZ.EXE` itself spells.

### Logic names

The help names 31 logics. The game registers every one under the same
spelling, and `LogicTypeId` enumerators are those spellings in upper case:
BehindCandy, BehindCandyAni, Brickz, CheckpointTrigger, CoveredPowerup,
ExitTrigger, EyeCandy, EyeCandyAni, FortressFlag, GiantRock,
GlobalAmbientSound, GruntCreationPoint, GruntPuddle, GruntStartingPoint,
GuardPoint, InGameIcon, KitchenSlime, LevelTime, ObjectDropper, RainCloud,
RollingBall, SecretTeleporterTrigger, SpotLight, StaticHazard, Teleporter,
TileTrigger, TileTriggerSwitch, ToobSpikez, UFO, VoiceTrigger, WayPoint.

The help prints "Logic: N/A" for GiantRock and SpotLight and repeats
"EyeCandy" under EyeCandyAni; the game registers `GiantRock`, `SpotLight` and
`EyeCandyAni`. The game registers 44 further logics the help does not list.
`LogicTypeId` values are save-game class ids; no editor or help text shows
them. GlobalAmbientSound, AmbientSound, AmbientPosSound, SpotAmbientSound,
GruntVoice, DemoMover, DemoSign, LogicBump and LogicHit are registered
without a `LogicTypeId` enumerator.

### Item ID numbers (help appendix B)

Every number agrees with `PickupType`. The enumerators follow the game's own
`GRUNTZ_PICKUPS_*` keys, which differ from the help's display names:

| help name | id | name |
| --- | --- | --- |
| Bombz to Wingz (22 toolz) | 1 to 22 | `PICKUP_BOMB` to `PICKUP_WINGZ` |
| Sponge Gunz | 10 | `PICKUP_NERFGUN` |
| Baby-Walkerz to Yo-yoz (10 toyz) | 23 to 32 | `PICKUP_BABYWALKER` to `PICKUP_YOYO` |
| Monster Wheelz | 25 | `PICKUP_BIGWHEEL` |
| Megaphonez | 50 | `PICKUP_MEGAPHONE` |
| Can, Bottle, Keg of Zap Cola | 51 to 53 | `PICKUP_HEALTH1` to `PICKUP_HEALTH3` |
| Invisibility | 54 | `PICKUP_GHOST` |
| Super Speed, Invulnerability, Conversion, Death Touch, Roidz, Reactive Armor | 55 to 60 | `PICKUP_SUPERSPEED` to `PICKUP_REACTIVEARMOR` |
| Random Colorz, Screen Shake, Black Screen, Mini Cam | 61 to 64 | `PICKUP_RANDOMCOLORZ` to `PICKUP_MINICAM` |
| Stopwatch, Coin, Toy Box | 75, 80, 85 | `PICKUP_STOPWATCH`, `PICKUP_COIN`, `PICKUP_TOYBOX` |
| Secret W, A, R, P | 90 to 93 | `PICKUP_W`, `PICKUP_A`, `PICKUP_R`, `PICKUP_P` |
| Hidden Time-Bomb | 99 | `PICKUP_COVEREDTIMEBOMB` |

The help lists no id for the values `33` to `38` and `94`.

### Spell ID numbers (help appendix B)

Random Spell 0, Freeze 1, Health 2, Resurrection 3, Random Toyz 4, Teleport 5,
Rolling Ballz 6: `SPELL_RANDOM` to `SPELL_ROLLING_BALLZ`, all agreeing.

### Enemy AI types (help appendix C, the "Points" field)

Dumb Chaserz 1, Smart Chaserz 2, Hit and Runnerz 3, Defenderz 4, Post Guardz
5, Object Guardz 6, Bomberz 7, Brick Layerz 8, Gauntletz Gruntz 9, Goo Suckerz
10, Diggerz 11, Time Bomberz 12, Tool Thievez 13, Toyerz 14: `AI_DUMBCHASER`
to `AI_TOYER`, all agreeing but 3: retail's own dialog `DEBUG_GRUNTTYPE` says
"CHEAP CHASER = 3", so it is `AI_CHEAPCHASER`. The help does not list 15 to 17.

### Other fields with fixed values

| field | help values | name |
| --- | --- | --- |
| GruntPuddle "Score" (colour) | Orange 0 to White 16 | `ColorTint`; spelled after the game's `DKBLUETOOL`, `TURQTOY` keys |
| "Smarts" owner on forts, flags, creation points, guard points | Player 1 to 4 = 0 to 3 | `PlayerSlot` |
| Teleporter "Smarts" | 0 always usable, 1 disappears after use | `TELEPORTER_NORMAL`, `TELEPORTER_SINGLE_USE` |
| SpotLight "Direction" | 0 counterclockwise, 1 clockwise | `SPOTLIGHT_COUNTERCLOCKWISE`, `SPOTLIGHT_CLOCKWISE` |
