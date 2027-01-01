# Cleanup proposals: shell

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. "Jump table" is the test of
`gruntz verify thunk-order`; a percentage is the chance that an unrelated name
fits the slot.

## Files and ownership

- `GruntzMgrCmd.cpp` and `GruntzMgrTick.cpp` are pieces of `GruntzMgr.cpp`.
  `HandleCommand` (0x862f0 to 0x8a659) and `PerFrameTick` (0x8b740 to 0x8b86d)
  stand inside that object's code (0x826a0 to 0x93ce7), and the nine globals
  of `GruntzMgrTick.cpp` (0x245580 to 0x2455a3) inside its `.bss` (0x2451a4 to
  0x245603), between `NetLobby::g_curDlg` and `g_gruntDestruction`. Join them
  in address order; `GruntzCommandMacros.h` goes with `HandleCommand`,
  `GruntzMgrCmd.h` is deleted.
- These stand in the same `.bss` block and belong to `GruntzMgr.cpp` too, in
  this order among its zero-initialised globals: `NetLobby::g_curDlg`
  (0x24557c), `g_traitorMode` (0x2455b0), `g_cdPromptResult` (0x2455ec, defined
  in `StartUpPrompt.cpp`), `g_levelBias100` (0x2455f0),
  `g_battlezTurnPlayerIndex` (0x2455fc).
- `RestoreGameFromFile` is declared in `SerialObjectFactory.h` and
  `SaveFrontBufferShot` in `SaveFrontBufferShot.h`, the headers of the files
  that define them.
- `ActiveWait` is declared four times. `Utils/DebugTiming.h` owns it; drop the
  copies in `NetMgr.h` and `Play.h` (the one in `WinMain.h` is gone).
- `IDS_GAME_TITLE` (0x8003) and `IDS_RUN_IN_SPAWN_MODE` (0x8021), local to
  `StartUpPrompt.cpp`, join `ErrorStringId.h`, which then holds more than
  errors: `StringId.h`.

## The command manager is `CCommandMgr`

`Init(CGruntzMgr*)`, `Term()` and the destructor fit the jump table as members
of `CCommandMgr` (3 of 3 at 0.3, 0.3 and 0.8 percent), the only one of 530000
class names tried, and none fits as `CGruntzCmdMgr`. Rename the class and its
files (`CommandMgr.cpp`, `CommandMgr.h`), and with it:

| ours | retail | chance |
| :-- | :-- | --: |
| `SetManager` | `int Init(CGruntzMgr*)` | 0.3 |
| `Shutdown` | `void Term()` | 0.3 |
| `RemoveScheduledCommand` | `void RemoveCommand(BYTE, BYTE)` | 0.4 |
| `EnqueueCommand` | `void AddCommand(int, CGruntzCommand*)` | 0.6 |
| `EnqueuePlaceGruntAtScreenPoint` | `void AddCommand(int, BYTE, WORD, WORD, BYTE)` | 1.3 |
| `EnqueueSingle` | `protected: void AddCommand(int, BYTE, BYTE, BYTE, WORD, WORD, BYTE, BYTE)` | 0.3 |
| `EnqueueMulti` | `protected: void AddCommand(int, BYTE, BYTE, BYTE*, BYTE, WORD, WORD, BYTE)` | 0.9 |

The byte and word parameters are in the tree already. The two protected
overloads are called from `CTriggerMgr`, `CPlay` and the status bar, so those
20 calls went through public inline members, one for each kind of command
(`PLAYERCMD_MOVE`, `PLAYERCMD_USE_TOOL_AT_POINT` and so on). Restoring them
removes the `static_cast<char>` arguments at every site.

Still used outside this lane, each 2 of 2 in the jump table:

- `CGruntzSingleCommand::Allocate` and `CGruntzMultiCommand::Allocate` are
  `static ... * GetFreeCommand()` (`NetCmdSlot.cpp`).
- `CPlay::ExecuteCommand` is probably
  `int ProcessGruntzCommand(BYTE, BYTE, BYTE, WORD, WORD, BYTE, BYTE)` (one
  slot); `CGruntzCommand::Process` calls it.
- Lead only: `DecodePacket` and `EncodePacket` fit as `DWORD In(BYTE*, DWORD)`
  and `DWORD Out(BYTE*, DWORD)` in both classes.

## The application and window

- `CGruntzApp` and its base: `CloseResources` is `Term()`, `ShowError` is
  `DisplayError()`, `InitializeGameWindow` is `OnCreateGameWindow()`,
  `InitializeGameManager` is `OnCreateGameManager()`; `CGameApp`'s
  `HasWindowAndManager` is `IsValid()`, the name the other classes have.
  `CGruntzApp::ShowMessage` is `DisplayMessage(const char*, HWND)`. Each fits
  its slot (0.2 to 0.9 percent), none of ours does.
- `CGruntzApp::Init` and `CGameApp::InitDefault` do not fit under `Init`
  either: one of their parameter types is wrong.
- `CGruntzWnd::CreateAndShow` and `Destroy` are `Init(CREATESTRUCT*, CGameApp*)`
  and `Term()`, and so are the `CGameWnd` functions behind them.

## Names the jump table gives `CGruntzMgr`

One slot each, found with lists of 2 to 20 names, so two or three of these rows
can fit by chance; the rows support each other by their words. Check each with
`--candidates` before adopting it. For the lane that owns `GruntzMgr.cpp`:

| ours | retail | chance |
| :-- | :-- | --: |
| `LoadLevel` | `int SetGameLevel(int, int, int)` | 0.2 |
| `GoToNextLevel`, `GoToPrevLevel` | `SetNextGameLevel()`, `SetPreviousGameLevel()` | 0.6, 0.6 |
| `TransitionState` | `int SetGameState(int, int, int, int)` | 0.7 |
| `SwitchToNextState`, `TopState` | `SetPrevGameState()`, `GetPrevState()` | 1.1, 1.2 |
| `PickPlayOrPausedState` | `FindPlayState()` | 1.0 |
| `FindStateById` | `CState* FindState(int)` | 0.4 |
| `CheckPlayState` | `IsPlayState()` | 0.1 |
| `FinishLevel` | `int Pause(int, int)` | 0.8 |
| `CaptureWorldFile`, `OpenBattlezSetup` | `DoExternalLevel()`, `DoBattlezLevel()` | 0.3, 0.4 |
| `RunModalDialog` | `DoDialog`, same types | 0.6 |
| `RunLoadGameDialog`, `RunSaveGameDialog` | `DoLoadDialog()`, `DoSaveDialog()` | 0.6, 0.6 |
| `Quicksave`, `Quickload` | `DoQuickSave()`, `DoQuickLoad()` | 0.3, 0.3 |
| `DebugJumpLevel`, `RegisterSetSkillDebugCmd` | `DoJumpLevelDialog()`, `DoSetSkillDialog()` | 0.2, 0.4 |
| `HandleDebugPosition`, `WarpCheat` | `SetDebugPosition()`, `WarpToPosition()` | 0.7, 0.2 |
| `SetVideoMode` | `int SetVideoResolution(int, int, int)` | 0.4 |
| `TryNextResolution`, `TryPreviousResolution` | `IncVideoResolution()`, `DecVideoResolution()` | 0.7, 0.05 |
| `ApplySavedVideoMode` | `RestoreVideoResolution()` | 0.7 |
| `ToggleObjectLayer`, `ToggleHeightLayer`, `ToggleBaseLayer` | `ToggleTopPlane()`, `ToggleMiddlePlane()`, `ToggleBottomPlane()` | 0.3 each |
| `AppendChatMessage` | `AddChatText(const char*)` | 0.4 |
| `ShowModalMessage` | `DisplayMessage(const char*)` | 0.2 |
| `ShowMessageBox` | `MessageBox(const char*, unsigned)`, which the SDK macro turns into `MessageBoxA` | 0.4 |
| `PlayMovieEntry`, `LaunchWebBrowser` | `PlayMovie(int)`, `BrowseWeb(char*)` | 0.2, 1.1 |
| `CheatRevealTreasures` | `DoDevHeadsCheat()` | 1.1 |
| `MuteMusicIfActive`, `RestoreMusicVolumeIfActive` | `FadeOutMusic(int)`, `FadeInMusic(int)` | 1.0, 0.8 |
| `StopAudioPlayback`, `RefreshGameClock`, `PaintCurrentState`, `DelayedQuit` | `StopAudio()`, `ResetGameTime()`, `OnPaint()`, `Exit()` | 0.7, 0.6, 0.6, 1.2 |
| `ForwardKeyDownToState`, `ForwardKeyUpToState`, `ForwardCharToState` | `OnKeyDown`, `OnKeyUp`, `OnChar`, all `(int, long)` | 0.6, 0.7, 0.4 |
| `ForwardLButtonDownToState`, `ForwardRButtonDownToState`, `ForwardMouseMoveToState`, `ForwardLButtonDblClkToState` | `OnLButtonDown`, `OnRButtonDown`, `OnMouseMove`, `OnLButtonDblClick`, all `(unsigned short, int, int)` | 0.8, 0.1, 1.3, 0.6 |
| `HandleAppActivation` | `void OnActivateApp(int, long)` | 0.3 |

`PostSlotCommandB1` (0x80b1) and `PostSlotCommandB6` (0x80b6) have an
`@identity-TODO`: Get Medieval's menu has "Add Player 1" to "4" on 0x80ad to
0x80b0 and "Menu Player 1" to "4" on 0x80b2 to 0x80b5, so the two ids behind
them are the same commands with the player in `lParam`. No name for the two
functions fits yet.

## Command ids

Claw (1997) and Get Medieval (1998) still carry the engine's development menu
as an `RT_MENU` resource, with the ids Gruntz kept. Its labels, where the
dispatcher of Gruntz has the id or something sends it:

| id | label | id | label | id | label |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 0x8005 | New | 0x8023 | Menu | 0x8042 | External... |
| 0x8007 | Pause | 0x8024 | Play, Single | 0x806b | Reload Level |
| 0x8008 | Exit | 0x8025 | Play, Racing | 0x8070 | Dump Screen |
| 0x8009 | Toggle Sound | 0x8027 | Attract | 0x807e | Play, Saved |
| 0x800a | Toggle Music | 0x802a | Increase Video | 0x80c9 | Set Position |
| 0x800d | First Level | 0x802b | Decrease Video | 0x80ca | Warp Position |
| 0x800e | Next Level | 0x802c | Default Video | 0x80cc | Jump To Level |
| 0x800f | Prev Level | 0x8035 | Help Screen | 0x80ce, 0x80cf | Load..., Save... |
| 0x8021 | Credits | 0x8036 | Previous | 0x80d0 | Set Skill |
| 0x8022 | Demo | 0x8038 | Browse Web | 0x80d8, 0x80d9 | Quick Save, Quick Load |

- `cleanup-shell.tsv` has one verdict for each of the 204 enumerators of
  `GruntzCommandId`, each read against its handler. Rename 0x8075 (now
  `CMD_NEXT_LEVEL`) before 0x800e takes that name. The names of the menus and
  states lanes are confirmed; only `CMD_PLAY_INTRO_MOVIE_KEEP_CURSOR` says it
  differently, after the macro.
- Ids without an enumerator: 0x8025 (`CMD_PLAY_RACING`, posted when a second
  copy starts with LOBBYLAUNCH, no handler left), 0x805c
  (`CGruntzMgr::HandleDebugPosition`), 0x80ca (`WarpCheat`), 0x80b1, 0x80b6.
  The accelerator table of `Gruntz.rc` sends 21 ids the dispatcher has no case
  for, 0x80ca among them.
- The numbers in `LevelPreview.cpp` (0x8027), `MainMenuBuilder.cpp` (13) and
  `StatusBarMgr.cpp` (8) are command ids with an enumerator.

## Helpers

- The sound cue calls are one set of inline members.
  `SoundCueRegistry::Lookup` (0x5b7e0), `SoundCue::PlayIfElapsed` (0x1f940)
  and `SoundCueRegistry::PlayCueIfElapsed` (0x114120) are the retained copies
  of inline members `FindCue`, `PlayIfElapsed` and `PlayCue`; `PLAY_CUE`,
  `PlayRegistryCueIfElapsed` and `PlaySoundCueIfElapsed` are the same calls
  with more or less of them expanded. In `HandleCommand` 74 cues keep both
  calls, the next two expand `FindCue`, the last one expands both: that is the
  compiler's rule of giving a helper's body the caller's budget divided by the
  sites left. With the cheat switch as an inline member of its own, called as
  `World()->SoundRegistry()->PlayCue(...)`, `gruntz walls inline-trace` gives
  every `PlayCue` expanded, `PlayIfElapsed` at the last one (and at the WAWA cue, which is written out)
  and `FindCue` at the last eight or nine instead of three, but only when no
  other inline call follows in `HandleCommand`; `CString::GetLength` of the load command
  does follow. Not kept: the function needs one body of `PlayCue` in
  `SoundCueRegistry.h` and that question answered.
- `HandleCommand` is at 99.78. What is left: the order of `xor 0x100` and
  `and ~0x40` in the alternate timing cheat, two stack words (each expanded
  `FindCue` has its own in retail), and register choices behind them.
- `GIVE_POWERUP` holds a member of `CTriggerMgr`, as `SoleSelectedGrunt` is
  one: give a pickup to the unit of a player if it has entered the level.
- A period counter in `FrameCountdown.h`: start again at zero, then
  `CountDown`. `PerFrameTick` has the two statements five times, `CMulti` the
  same five times written out (`Multi.cpp`, from `g_period50CountdownMs`).

## Names

- `s_gruntDirNorth` to `s_gruntDirNorthWest` (`GruntDirStatics.h`): retail has
  the nine in the order E, N, S, W, NE, NW, SE, centre, SW in the `.bss` of
  every unit. cl orders them by a hash of the name that, for names this short,
  is alphabetical within one length, so the eight end in the plain compass
  letters behind a common prefix, and the centre's name hashes between SE and
  SW. Ours do not fit. The prefix is open.
- `CGameApp`'s and `CGameMgr`'s command handler takes the id as
  `unsigned int` (jump table), so `GruntzCommandId` is a set of constants, not
  a parameter type.
