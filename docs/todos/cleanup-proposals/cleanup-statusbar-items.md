# Cleanup proposals: status bar items

Changes the lane found but could not make, because they reach files of other
lanes.

## Helpers and macros

- One set of serialization macros. `include/Gruntz/SerialRefMacros.h` (new) has
  `SERIAL_READ_FRAME_REF`, `SERIAL_WRITE_FRAME_REF`, `SERIAL_READ_IMAGE_SET_REF`
  and `SERIAL_WRITE_IMAGE_SET_REF`: each counts first and then declares its own
  name buffer and index. With this one definition all seven status bar
  serializers are exact, among them `CSBI_WellGoo::SerializeFields`, which was
  not before. The counter has to come first and the index has to be 0 before the
  buffer is cleared: the other orders tried lose one or two of the seven.
  Move `StreamRecordLoaders.cpp`, `SpriteLoaders.cpp`, `Play.cpp` and
  `StatusBarMgr.cpp` from `SerialWorkerRefMacros.h` to them: with the frame and
  image-set macros of that header rewritten this way in a trial, their functions
  kept their scores. `ActionOptionsMenuBar.cpp` lost 0.06 in `Serialize`, which
  is not exact. Then delete the four old frame and image-set macros.
- Delete `GS_IDXREF` and `GS_NAMEREF` from `SerialWorkerRefMacros.h`: nothing
  uses them now.
- Leave `SERIAL_READ_ANIMATION` and `SERIAL_WRITE_ANIMATION` as they are: with a
  buffer of their own `CGrunt::Save`, `CGrunt::LoadStateRecord` and
  `CWarlord::SerializeDispatch` are no longer exact.
- `CImage::SetShadeMode(ShadeMode)` and `CImage::SetShadeTable(CShadeTable*)` as
  inline members, declared in `CImage.h`. The bodies are the two functions of
  `include/Image/CImageShade.h` (new), which the lane had to write as free
  functions. Eight sites in `SBI_WellGoo.cpp` and `SBI_WarlordHead.cpp` are exact
  through them, and the image pointer that retail reloads between the two steps
  is their receiver. `CImageSet::SetAllShadeModes` and `SetAllShadeTables` do the
  same to every frame and may use them; not measured.
- "The player's shade table, or green if there is none" is written out at 14
  sites in 7 files (`FortressLogic.cpp` 4, `InGameIcon.cpp`, `Play.cpp`,
  `SBI_WellGoo.cpp` and `StatusBarMgr.cpp` 2 each, `Grunt.cpp` and
  `SBI_GruntMachine.cpp` 1 each). One helper of `CGruntPaletteTable` fits; not
  measured. At least the bare 1 should be `IDX(TINT_GREEN)`, as in
  `InGameIcon.cpp`.

## `StatusBarTabWidgets.h`

- `b32` for the results of every method of `CSBI_WarlordHead`,
  `CSBI_StatzTabGruntBar`, `CSBI_WellGoo` and `CSBI_GruntMachine` that returns
  `i32`; their definitions already say so. `b32 showSelectionGroup`.
- Parameter names as in the definitions: `world`, `rc`, `key`, `frameIndex`,
  `unused`.
- `WarlordHeadState m_displayState` and `SetDisplayState(WarlordHeadState)`; the
  enum is in `include/Gruntz/WarlordHeadState.h` (new). `StatusBarMgr.cpp` passes
  1 for the player whose gruntz the tab lists and 2 for a player who is not in
  the round. Drop the `IDX()` in `SBI_WarlordHead.cpp` with it.
- `SMALLICON_NONE` for the three icon indices of the `CSBI_StatzTabGruntBar`
  constructor, and `SELECTED_BAR_NONE` for its selection frame; that enum then
  moves from `SBI_StatzTabGruntBar.cpp` to the header.

## `StatusBarMgr.cpp` and its headers

- `SBI_DEFAULT` for the -1 passed as a frame or a delay to `Setup`,
  `SetupImage`, `Init`, `ResolveFrame` and `SetFrameIndex`; `SBI_REDRAW_FRAMES`
  for its own `m_redrawFrames = 2`.
- `true` and `false` for the 0 and 1 passed to `SetEnabled`, to `SetState` and as
  the looping argument of `Init`.
- The last argument of `NEW_STATUS_BAR_ITEM` is called `flags`; no `SetupImage`
  reads it.
- `CStatusBarItem::GetBounds` and `SetBounds` are `GetRect` and `SetRect`: the
  member is `m_rect`, and the class name `CSBI_RectOnly` has the word.
- The four pointer handlers are window messages. `CPlay::OnLButtonDown`,
  `OnLButtonDblClk`, `OnLButtonUp` and `OnMouseMove` call
  `CStatusBarMgr::HandleClick`, `HandleDoubleClick`, `OnPointerRelease` and
  `HandlePointerDrag`, which call the item's `OnClick`, `OnDoubleClick`, nothing
  and `OnPointerDrag`. Give all eight the names of the messages, as `CState`
  does; the last one highlights a button under the pointer, no button is held.

## Names and identity

- `CAniPlayer` (`AniPlayer.h`, `@identity-TODO`) is a status bar item, inferred.
  Its four methods take the parameters of `CSBI_ImageSetAni`'s virtuals and stand
  in the order of the other item files: `Start` is `Init`, `TickToggle` is
  `Refresh(i32)`, `RenderCel` is `Render`, `Serialize` is `SerializeFields`. Its
  code lies directly before that of `CSBI_WellGoo`. No constructor stores the
  `StatusBarItemKind` 10, and `CSBI_SideTab` stores no kind of its own, so 10
  belongs to one of these two. Nothing constructs `CAniPlayer`, so retail has no
  vtable and no RTTI for it, and the name stays unknown. `Start` compares a
  result with `SBICMD_NONE`; it is a plain failure test.
- `Setup`, `SetupImage`, `Init` and `Initialize` are one operation under four
  names, told apart only by their parameters. The original was probably one
  overloaded name; retail cannot tell. `Setup` for all four is the smallest
  change.
- `HealthGlyph.h` is `SmallIconFrame.h`: it holds the frames of the
  `STATZTAB_SMALLICONZ` set and the frame for a health value.

## Rule exception

- `CSBI_StatzTabGruntBar::UpdateIcons` writes the equipped tool out for the icon
  index (active pickup, then the saved tool if it is not a tool) although
  `EQUIPPED_TOOL_TERNARY_LE` stands two lines above. With the macro in both places
  it scores 98.24, with `GetEquippedToolType` 84.47, as written it is exact. For
  `docs/todos/rule-exceptions.tsv`: 0x0ea6c0.
