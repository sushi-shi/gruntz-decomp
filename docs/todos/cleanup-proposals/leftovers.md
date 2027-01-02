# leftovers: proposals

## Classes and types for the names lane

- **`CControlMgr::GetDeviceString(int)`** (0x387c0) fits its narrow slot (1113 to
  1117, 0.12%), one of 16 names tried; the class is proven by the member it reads.
  The source has it. `PopulateInputDeviceCombo` (0x388e0, 1741 to 1746) stands
  behind it in the same file, whose name lies between `ControlMgr` and
  `CreditsState`.
- **`CAniPlayer`** is `CSBI_FlashingImageSet` with four overrides, on the lane `names5`
  (the name from `namesrev-game`). Found here as well: nothing in the six other Gruntz
  builds calls or points to any of the four. `Init` there tests the base's answer with
  `== SBICMD_NONE`, which is a plain `!`.
- **`CMenuTree`**: three narrow slots, of which the destructor's holds nothing but
  the class: `??1X@@QAE@XZ` in 3944 to 3946 (0.07%), `?X@C@@QAEXXZ` for
  `InitializeMembers` in 53 to 54, `?X@@YAHPAVC@@H@Z` for `BuildMainMenu` in 2388 to
  2391. 375,000 classes (18,700 words in twenty patterns with `Menu`, `Mgr`, `List`,
  `Set`, `Wap`, `Game`) gave 545 that fit the first and none that reads right with
  24 verbs and 13 nouns for the second and 200 names for the third.
- **`StatusBarResourceSlot`**: its constructor `??0X@@QAE@XZ` (0xc86d0) stands in
  3203 to 3205 (0.07%) and holds nothing but the class. Not searched.
- **`CGruntPaletteTable`, `CGruntPalette`, `SaveSlot`, `CGruntDirectionData`** read as
  what they are (a table of palettes for the gruntz, a slot of the save file, the
  names and rectangles of one direction), and
  [the third round](../../../docs/todos/cleanup-proposals/jump-table-names-round3.md)
  searched each of them widely. Nothing new found.
- **The log functions of `CMulti`** (0xbd3e0 to 0xbd4e0): 12,300 names made of a verb and
  a word about logs, as members and as free functions, gave nothing that reads as one
  family. `FileLogNoOp` and `FileLogNoOpNext` have a bare `ret`, so a member with a
  variable argument list (`void CMulti::X(char*, ...)`, which is `__cdecl`) is as likely
  as a free function.

## Found and not done

- **The three player records of the network** (`CNetPlayerRegistrationPacket`,
  `CNetPlayerUpdatePacket`, `CNetPlayerRecord`) hold the same seven bytes, number and
  name at multiples of four. The first two are a header and a `CNetPlayerRecord`.
- **`CUserBody` and the head of `SaveGameProgress`** begin alike: a word of flags and the
  version 1. Claw tests bit 0x4 of the first before it uploads a score.
- **`g_sessionFlag`** is no flag: a zero byte is stored in it, as one empties a text, and
  nothing reads it. 0x500 bytes follow to the next variable. The name fits its bucket
  only by a row of the exact link's table.
- **Claw and Get Medieval read members of the engine that Gruntz leaves alone.** A
  script that follows a pointer loaded from one offset through each function and lists
  what is read through it gave a dozen members of `CLogic` and two of `CDynamic`.
  `CState`, `CWapObj`, `CImage`, `CSprite` and the sound classes have not been asked.
  As a verb: `gruntz sibling members BUILD --through 0x6c --range 0x1c:0x180`.
- **`BltToSurface`** (`State.cpp`) is still a file's inline. `cleanup-states.md` calls it a
  member of `CPage`; the arm that its callers drop is a guess, so it keeps its marker.
- **The folder `include/Io`** holds `GameSave.h` only, which the game alone includes.
- **`GAMESTATE_RESERVED_0F`** is a state that no class of Gruntz returns; `CGruntzMgr::OnCommand`
  tests it where the help is asked for. The other number left in a name.

## For the lane that refreshes the told counts

- The moved headers and the removed declarations changed the count in most units. No
  function with its best at 100 has lost it. Below 100 now and exact on main before:
  `dirsurf` `Blit1624`, `fadershape` `RenderPartialRoll`, `fileimage` `DecodePcx` and
  `SaveBmp16`, `grunt` `Init`, `gruntshovelzstep` `UpdateShovelz`, `hazardlogic`
  `CSpotLight::Idle`, `minimap` `SetTileSet1Colors`, `3`, `4` and `8`, `projectile`
  `CBoomerang::Move`, `sbi_gruntmachine` `Draw`. Exact again: `compconai`
  `FindClosestGrunt`, `gruntzstatusbar` `CFlyingWarpStone::Update`, `leveltimer`
  `AddTime`, `mapmgr` `DeleteClosed`, `multistartdlg` `UpdatePlayers`, `sbi_image`
  `Draw`.
