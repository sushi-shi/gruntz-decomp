# Proposals: the small objects and the object factory (objects-b)

Changes this lane found and did not make, because they reach files of other
lanes. Scores were measured in a trial and then reverted. "Fits" is the test of
`gruntz verify thunk-order`; the percentage is the chance that an unrelated name
fits the slot. Remove an item when it is done.

## The default constructors of the logics are plain inlines

- **Every `C()` of the logic family is `C() {}` in its class.**
  `SerialObjectFactory.cpp` defines nine default constructors out of line
  (`CSecretLevelTrigger`, `CTileTrigger`, `CGruntHealthSprite`, `CProjectile`,
  `CPathHazard`, `CVoiceTrigger`, `CMotionMgr`, `CUserLogic`, `CMovingLogic`),
  and overloads with `EInlineBase` stand beside them to choose which call
  expands. With one plain inline each and `new C()` at every case, VC5 chooses
  by itself: all nine are kept in this object, exact and in place, and of the
  calls in `GameSerializationCallback` all but four agree with retail, the two
  calls at the end of the list included. 245 of the unit's 246 functions are
  exact, the callback is 99.67.
- **How it was measured.** In 20 headers the `: CUserLogic(INLINE_BASE)` and
  `: CMovingLogic(INLINE_BASE)` of the default constructors go, with the
  overloads `C(EInlineBase)`; the nine bodies go from the `.cpp` to the classes;
  `CMotionMgr::InitializeDefaults` is the body of `CMotionMgr::CMotionMgr()`
  (as a second function the callback calls it instead of the constructor).
  Tree-wide 23 functions go up and about 25 down through compiler state; no
  constructor of a logic loses anything.
- **What is left is a number.** The four calls are decided by the inline budget.
  They all agree when the budget left at `CEyeCandyAni` is 95 to 119 lower than
  ours. A member with a trivial constructor adds 11 to the cost of the class
  that holds it, so nine or ten such members are missing in `CGrunt` (or in
  `CMovingLogic` and `CRollingBall`, which come before). Its four `RECT`
  members as `CRect` give 44. All `Coord` members with a constructor would give
  154, too many.
- This completes the item of the Grunt lane on `CUserLogic(CDynamic*)`: with
  both, `CUserLogic::EInlineBase` and `CMotionMgr::EInlineBase` disappear.

## Helpers, measured

- **`b32 CGruntzMgr::IsEasyMode() const`**: `GetEasyMode() != false &&
  GetGameMode() == GAMEMODE_QUESTZ`. File-local in `InGameIcon.cpp` now. Proof:
  `CInGameText`'s constructor is 80.13 with the two tests written out and 100
  with one call, and the replay of the inline budget asks for exactly two calls
  fewer there. 13 more sites: `HazardLogic.cpp` 4, and one each in
  `GruntCombat.cpp`, `Grunt.cpp`, `TileLogicPump.cpp`, `BrickzLoad.cpp`,
  `GruntBehavior.cpp`, `StaticHazard.cpp`, `FortressLogic.cpp`,
  `DroppedObject.cpp`, `Play.cpp`.
- **`CGruntzMgr::PlayCueInView(x, y, key)`**: file-local in `InGameIcon.cpp`,
  where it replaces three locals (`screenY`, `screenX`, the manager, in the
  order of the arguments of a call) and keeps `CInGameText::Idle` exact.
  `CTileTriggerSwitchLogic::SetDown` and `SetUp` have the same text with the
  manager in a local; not measured there.
- **The tile snaps read through `ScreenPos`** (`TileSnapMacros.h`).
  `SNAP_OBJECT_TO_TILE_CENTER_COPY` with `ScreenPos(object).m_x` and `.m_y`:
  `CRollingBall`'s constructor goes from 92.90 to 99.06, `CPathHazard`,
  `CSpotLight` and `CDroppedObject` keep their scores. `GruntVoice.cpp:106` with
  `CENTER_OBJECT_ON_TILE(m_object)`: `CVoiceTrigger`'s constructor goes from
  92.51 to 98.92. Not for `CStaticHazard` (95.25 to 92.26) and not for the three
  sites of `GruntBehavior.cpp` (`SetDeath` 100 to 99.68).
- **No helper for "the player's shade table, or green".** As an inline
  `CInGameIcon::SetColor` falls from 100 to 95.10. The item in
  `cleanup-statusbar-items.md` can go, at least for this function.
- **`IsAnimationAct` again costs too much.** `CInGameText::Idle` is exact with
  `GetAnimationActName() == "K"` and 87.63 with the helper, as
  `cleanup-grunt.md` says of `GiveItem`.
- **`CAniMgr` has no inline look-up by key.** `MapFind<CAni>(
  ...GetAnimationRegistry()->m_animations, key)` stands 7 times in
  `Projectile.cpp`, 12 times in `FortressLogic.cpp`, in `StaticHazard.cpp` and in
  `SERIAL_READ_ANIMATION`: one member beside `FindAnimation`, which is an
  ordinary function. Not measured.
- **The object of an id.** `FindRegisteredObject` (`GruntBehavior.cpp`) and the
  file-local look-up of the spy code in `GruntMgr.cpp` are one inline of
  `CDynamicMgr`. `CInGameIcon::WaitingToRespawn` does not use it: five forms of
  it give 95.45 to 98.05, the plain condition 99.96.

## Names

- **`CInGameIcon::TryGivePickupToGrunt` is `GiveToGrunt`** (0.22%). Its two
  calls are in `GruntBehavior.cpp`, which the lane `commands-sound` holds.
- **`g_saveBuf` is refuted** by the `.bss` order; `g_saveGameInfo` fits (6.8%).
  It is the game's block in front of the objects of a save, as `CSnapshotHeader`
  is the engine's, and its first number is probably a version.
- **`g_serialCounter` is refuted** as well; `g_syncCount` fits (44%, a wide
  window). The "save/load out of sync" check compares it.
- `SORTKEY_ROLLING_BALL_BASE`, now used for the candies too, has its rename
  verdict already: `SORTKEY_SCREEN_Y_BASE`.
- Not found: `SaveGame` and `RestoreGameFromFile` (pairs with the verbs `Save`
  and `Load`, `Restore`, `Read`, `Open`, `Store`, `Write`, `Dump` and 45 words on
  each side; the search was stopped part way), the callback (54,000 names with eight
  signatures), `CProjectile::ScanTargets`, `CInGameIcon::SetPickupSoundCue`.

## Headers

- **`Io/GameSave.h` goes.** `SaveGame` is declared in `SerialObjectFactory.h`
  beside its counterpart, with `b32`. Of the files that include the header only
  `SaveMgr.cpp` needs it; `SpriteRef.cpp` and `SaveGameDialogs.cpp` use nothing
  of it, and `g_saveBuf` is used by `SerialObjectFactory.cpp` alone.
- **`g_syncErrMsgBuf`** is used by `SerialObjectFactory.cpp` alone too: its
  `extern` in `SerialArchive.h` goes.
- **`HaznColl.h`** is included by `ActionArea.h` and `ActionArea.cpp` only now.
- **`DispatchRegisteredAct` can go** (`ActReg.h`). The five `ProcessState` that
  used it in this lane's files are the same bytes as `if (m_stateMap[id] !=
  NULL) { (this->*m_stateMap[id])(); }`, the form of the candies and of
  `FortressLogic.cpp`.
- **`RECT CGruntzMgr::GetViewRect()`** once more: with it
  `CSingleFrameMessage`'s constructor has retail's frame without the block that
  now bounds the life of the `RECT`, and everything but the order of two shifts
  agrees.
- Open from `cleanup-objects.md`: `InGameTextVisibility` to `InGameText.h`;
  `b32` and parameter names for `Archive` in `InGameText.h`, `ToyPeek.h` and
  `TimeBomb.h`.

## Ledgers

- `docs/todos/syntactic-recovery.tsv`: drop `0x0986b0`, `0x0984b0` and
  `0x0dec60`, all exact. `0x0ab310` still stands.
- `docs/todos/cleanup-proposals/cleanup-objects.md`: the two vectors of
  `CBoomerang`, the warp stone anchors and the name `SetColor` are done.
