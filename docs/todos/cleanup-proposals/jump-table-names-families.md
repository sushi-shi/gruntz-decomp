# Cleanup proposals: type names and families from retail's jump table

A second list beside [jump-table-names.md](jump-table-names.md), found the same
way ([the jump table](../../vc5/thunk-order.md)): what to rename to what, with
the slots that prove it. Types stand first: a decorated name holds its types,
so a function that mentions a wrong one cannot fit whatever it is called.

- All members of a family share the text `?Name@` and so the 32-bit state of
  the hash behind it. Trying all 2^32 states finds the signature without
  knowing the name; the name then only has to lead to that state.
- A class name is tested by its constructor, destructor and its `Init`,
  `Term`, `Update`, `Draw`, `Archive`, `Save` and `Load` together.
- **Joint check.** The names below and the large families of the other file,
  put on their slots beside the proven ones, are 1,258 names in one ascending
  order, without an exception.
  That also leaves only 4,041 or 4,042 buckets for retail's table, which is
  12,373 to 12,378 external symbols.

One slot admits a wrong name about once in two hundred. Rows marked *likely*
rest on one slot, or on a search large enough to find some name by chance; they
are listed because the word and the signature say what the function does.

Check a row with `gruntz verify thunk-order --candidates F=<decorated name>`
and remove it when the source has it.

## Classes

The class and type names of this list are in the source. The four registries
of the engine prove each other: a class `C<X>Mgr` whose function `Get<X>`
returns a `C<X>*`, for the sound, the animation, the logic and the sprite. An
image registry will follow the same scheme, but no jump mentions one.

## The common functions

Nearly every manager and every part of one has the same seven functions. Try
them first on any class that is not listed here.

| retail | ours |
| :-- | :-- |
| `int Init(...)` | `Initialize`, `Init`, `Setup`, `SetupImage`, `SetManager`, `SetWorld`, `Allocate`, `SeedForSlot`, `LoadAssets`, `LoadTimerSprite`, `BindToGrunt`, `CreateAndShow` |
| `void Term()` | `Reset`, `Clear`, `Shutdown`, `Teardown`, `Cleanup`, `Free`, `Destroy`, `CloseResources`, `Deactivate` |
| `int Update(unsigned long)` | `Tick`, `UpdateStatusBar`, `UpdateTimedLogics`, `AdvanceMessageTimer` |
| `int Draw()` | `Render` |
| `int Archive(CArchiver*, int, unsigned int, long)` | `SerializeDispatch`, `SerializeFields`, `Serialize`, `SerializeState`, `SerializeGameState` |
| `int Save(CArchiver*)`, `int Load(CArchiver*)` | `Save`, `SaveState`, `Serialize`, `SerializeFields`, `HeaderWrite`, `SavePlayState`; `Load`, `LoadState`, `Deserialize`, `DeserializeFields`, `HeaderRead`, `LoadPlayState` |

`CMotionMgr`, `CPathList` and `CClosedList` have no more than `Init` and
`Term`.

## Open rows

- The functions of four serialization parameters that are not `Archive`:
  `CTriggerMgr::SerializeSwitchLogic`, `SerializeTriggerLogic` and
  `DeserializeLogic`, `CPlay::SerializeHeader`, `CAniPlayer::Serialize`, and
  the free functions `GameSerializationCallback` and `SerializeScrollState`.
  `CGruntDirectionData::Save` and `Load` do not fit either: its class name is
  not found.
- The tail of `CSBI_ImageSetAni::Init` (a longer mixture of `int` and
  `unsigned long`); `CAniPlayer::Start` has the same parameters.
- `CBattlezDlg::OnPaint` does not exist: the function the message map leads to
  is MFC's inline `CWnd::OnPaint()` (`?OnPaint@CWnd@@IAEXXZ` fits its slot),
  which `ON_WM_PAINT` names when the dialog declares none.
- The warlord's states are `Idle`, `Moving`, `Death`, `Panic`, `Joy` and
  `BattleCry`, each entered by `Set<State>`.

## Not found

What was tried, so that nobody repeats it. A name outside the word lists (the
identifiers of Monolith's sources, MFC and our tree, and an English dictionary,
136,000 words together) cannot be found this way.

| what | tried |
| :-- | :-- |
| the class `CBattlezAiController` | 400 thousand million names of up to four words on `Archive`, `Save`, `Load`, constructor and destructor, and on any four of the five |
| the class `CGruntDirectionData` | the same way on four slots, 90 thousand million names |
| the classes `CGameStats`, `CWarpStoneFly`, `CAniPlayer` | 10 to 20 thousand million names each on two or three slots; what fits makes no sense |
| `CResourceNameEntry`, `CResourceNameList`, `CKeyedNode`, `CKeyedList`, `CMenuTree`, `CMoviePlayer`, `CFecFile`, `CChatBox`, `CInputState`, `CLightFxMgr`, `CGruntPaletteTable`, `CFileLog` | too few slots: many names fit and none stands out (`CFecMgr` fits both slots of `CFecFile`) |
| `CGameLevel`, `CLevelPlane`, `CImageSet` | only functions whose own names are unknown mention them |
| `StepBehavior(char*)`, `FinalizeStep(char*)`, which frame `ProcessState` | 50 million names of two words, 200 million of three, with six parameter types |
| `EncodePacket`, `DecodePacket`, `Allocate` of the commands | 50 million names, two slots each |
| the eight palette builders of `CMiniMap` | numbered names of up to three words, and the area names |
| `CommitLatencySelection`, `CBattlezDlgCustom::OnDblclkCustomMapList`, `CBattlezDlgColors::OnOkCommand`, `GetPlayerColorControl`, `PaintPlayerColorControls` | control words of the resource script and the word lists |
