# Enum names: what the review proved and what it leaves

## Where the proofs came from

- **Retail's string table** (255 `RT_STRING` texts, now described in
  [the game's own words](../../oracles/game-texts.md)). The help books of the
  levels are the game's glossary: toggle, hold, once-only, up-down and timer
  switch, two-directional arrowz, brick padz, dirt moundz, holez, spikez,
  toggle bridgez, warpstone piece, grunt ovenz. The error texts name the
  initialisation errors of `CWap` and its pages.
- **The 28 levels shipped with GruntzEdit**: every action tile carries its kind,
  the same in all of them. They show that our kinds of switches, pyramids and
  bridges had up and down exchanged. `Toggle`, which plays `GAME_PYRAMIDUP` as
  it puts the raised tile down, agrees.
- **The demo's pictures** (`GRUNTDEM.REZ`): the six frames of the dialog's
  REASON image are the six `FinishLevelReason` values in words; the tiles and
  the frames of the grunt machine confirm or refute names of ours.
- **Image keys in retail** beside the command of each status-bar item
  (`SBICMD_HELP` was `SBICMD_BOOTY_STATE`).
- **`DEBUG_GRUNTTYPE` in the resources** lists six AI types with their numbers.
- **The leftover menus of Claw and Get Medieval** name `CMD_PLAY_RACING`,
  `CMD_WARP_POSITION`, `CMD_ADD_PLAYER` and `CMD_MENU_PLAYER`.
- **Surviving source**: `ztools.h` of No One Lives Forever spells the
  enumerators of `cleanup_behaviour`, `marker_validity` and `error_mode` in
  lower case, `ButeMgr.h` of 2001 spells `SymTypes` as `IntType` and so on.
  `verify enum-domains` accepts these four enums now.

## For the lanes of the other kinds

- "Warpstone piece" is the game's word, "fragment" is ours:
  `CGruntMgr::AddWarpStoneFragment`, `m_collectedWarpStoneFragments`,
  `CFlyingWarpStone::m_fragment` and the locals `fragment` should say piece.
  The enum and its header (`WarpStonePiece.h`) do now.
- The red pyramids, which every red switch moves at once: `m_pyramidLatchTrigger`
  of `CTriggerMgr` is their trigger. "Latch" came from an enumerator that was a
  second name of the red pyramid and is gone.
- The pages: the error texts call the front page the view page, the back page
  the work page and the overlay page the background page. `WORLDERR_` and `IDS_`
  names follow the texts; the members `m_backPage` and `m_overlayPage` of
  `CPageMgr`, `DDRAW_PAGE_BACK` and `DDRAW_PAGE_OVERLAY` do not yet.
- `CGrunt::m_colorIndex` was typed `PickupType` and compared with a tool's
  number. It is a `ColorTint` now; `m_savedColorIndex` of `CGrunt` and the
  colour parameters are still `i32`.
- `MapCellFlags` has no enumerator for `0x8000000` (set by a static hazard on
  its tiles while it is active) and `0x10000000` (set on the cell a rolling
  ball goes to). The masks `0x18000000` in `Grunt.h` and `0x1bf40000` in
  `Brickz.h` hold them.

## Not settled

- `GAMESTATE_RESERVED_0F`: only `CMD_HELP` tests for state 15; neither the switch
  of `SetGameState` nor a command makes one. Claw and Get Medieval have the same
  switch with other states and were not read for it.
- `MOVE_GROUNDED_2`, `MOVE_GROUNDED_5`, `UNINIT_FILL`, `CMD_NO_OP80_8`,
  `DDSurfacePoolKind` and `CWapObj::ENoSeed` keep their earlier `todo`.
- `ErrorStringId`, `PlayStringId`, `StartUpStringId` and the few `IDS_` of single
  files are one domain, retail's string table. The original had one
  `resource.h`. They stay apart because each is used by one group of files and
  a common header would put 250 names in front of all of them.
- `config/reviews/enum-reuse.tsv` is far behind the tree, and was before this
  lane: some fifty of its rows name headers or enums that were renamed or are
  gone (`SbiBeltPhase`, `NetMsgId.h` under `NetMgr`, `BOOTYSEQ_WARP_CUE`), and no
  landing regenerates it. The rows of the enums that this lane changed are up to
  date. All its `reuse` and `replace` decisions were already carried out in the
  source; the two that name `s_savePreviewBytes` and `s_savePreviewBitmapOffset`
  point at constants that no longer exist.
