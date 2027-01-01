# Proposals: commands-sound

Changes this lane found but could not make, because they reach files of other
lanes. "Fits" means retail's jump table (`gruntz verify thunk-order`). Remove an
item when it is done.

## The command manager: one inline member for each kind of command

- **`EnqueueSingle`, `EnqueueMulti` and `EnqueuePlaceGruntAtScreenPoint` are old
  names kept for callers.** In retail the three functions are `AddCommand`: two
  protected overloads and one public. All five overloads fit. In `CommandMgr.h`
  the old names are inline members that only pass their arguments on.
- **What belongs there is one public inline for each kind of command**
  (`PLAYERCMD_PLACE_GRUNT`, `_MOVE`, `_USE_TOOL_AT_POINT` and so on), for one unit
  and for several, which fills in the kind, the item and slot 0. Evidence: a
  protected function needs a public way in, 20 call sites cast the same constant,
  and the lane `play-state` found two of them on its own: with
  `EnqueuePlaceGrunt` and `EnqueueGiveTool` as static inlines of `Play.cpp`,
  `OnLButtonDblClick` became exact. Those two move into the class.
- Callers: `GruntMgr.cpp` (ten), `GruntMgrGrid.cpp` (two), `Play.cpp` (five, and
  one `EnqueuePlaceGruntAtScreenPoint`, which becomes `AddCommand`). The casts to
  `char` and `i16` in front of the arguments go.
- `CGruntMgr::HandleTargetSelection` compiles to 90.75 now, its best stays 99.85:
  compiler state. Five ways to write its two calls, inline and direct, give the
  same code.

## Ambient sounds

- **`CAmbientSoundMgr::Resume()` is `Restart()`**: fits at 0.99%, and the same
  name fits `CAmbientSound` at 0.35%. Callers: `GruntzMgr.cpp` four, `Play.cpp`
  three, `AmbientSoundMgr.h` one. A verdict says so.

## Voices

- **Default arguments.** Every call of the three `Play...Voice` members (55, some
  in macros) ends with the priority and the chance from the attributes file, and
  all but three ask for any variant. The declarations in `VoiceMgr.h` probably
  were `i32 variantIndex = -1, b32 unpositioned = false, i32 priority = -1,
  i32 percent = -1`. A default argument changes neither names nor code; the calls
  get shorter in about ten files. Until then the callers can use
  `VOICE_ANY_VARIANT`, `VOICE_DEFAULT_PRIORITY` and `VOICE_DEFAULT_PERCENT`.
- **Bare voice groups** in `Play.cpp`, `GruntMgr.cpp`, `GruntMgrGrid.cpp`,
  `BootyStateActivate.cpp` and `BattlezMapConfig.cpp` have names in
  `VoiceGroupId.h`: 0x323 to 0x325 are `VOICE_ACKNOWLEDGE_GOODCOMMAND`,
  `_BADCOMMAND` and `_ATTACKCOMMAND`, 0x33e is `VOICE_CURSOR_SCARED`, 0x340
  `VOICE_CURSOR_BAD`.
- `CGruntVoice::BeginPlayback` (`GruntVoice.h`) returns `b32`, and its
  `positionMode` is an enum with the two `VOICE_INDICATOR_AT_` values.

## For the lane that restructures the random number

- `CVoiceMgr::SelectVoiceVariant` writes out `RandRange(g_gameReg, 0, count - 1)`.
  The arm for an empty range expands the free function where the other arm calls
  the member, so the member itself has two forms there.
- The chance of a voice is `GetRandomNumber() % 101 > percent` three times:
  `PlayGruntVoice` calls the member, `PlayVoice` and `PlayWarlordVoice` expand the
  free function.
- `CGruntzMgr::GetRandomNumber()` with its unused local still stands in
  `AmbientSoundMgr.cpp`, unchanged.

## The command packets

- `CMultiPlayer::ProcessPacket` takes `char*`; the packet is bytes:
  `CNetWireMsg::m_bytes`, `ProcessPacket` and `QueueRecord` become `u8*`, which
  removes the cast in front of `CGruntzCommand::In`. `ProcessPacket` does not fit
  with either type.

## Names: leads, not applied

- `struct QuestLevelStats` (`QuestLevelStats.h`, `SaveMgr.h`): the only function
  that names it is `CStatsMgr::Init`. `int Init(struct STATS*)` fits (0.10%), one
  hit of 2500 spellings, where two or three are expected by chance.
- `CStatsMgr::SumElapsedTimeForCurrentArea`: `int GetCompletionTimeArea()` fits
  (0.79%). `CurrentAreaCoinRatio`: `float GetAreaCoinPercentage()` fits (0.30%).
- `CVoiceMgr::BuildVoiceGroups()` fits as a protected member (0.92%).
- Not found: the four members of the captured flags (130 nouns with 25 verbs),
  `StopVoice`, `IsVoiceEnabled`, `SelectVoiceVariant`, `ResolveGruntVoiceGroup`,
  `BuildVoiceGroup` and the first `PlayVoice` of `CVoiceMgr`, and
  `CCommandMgr::RecycleQueuedCommands`.

## Ledger

- The row of 0x23d90 in `docs/todos/syntactic-recovery.tsv` is done: the function
  is exact (now `AddCommand`).
