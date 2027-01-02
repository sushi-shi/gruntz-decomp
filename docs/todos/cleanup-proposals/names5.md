# names5: the fifth round of names from retail's jump table

## What gave the names

- **The window is narrower than `--candidates` shows.** Inside a bucket the names
  stand in the reverse of the order in which the linker met them, and that order is
  known for every function whatever it is called. Counting how often the bucket must
  have grown between two slots leaves a slot 3 buckets in the median, 0.07%, where
  the plain bounds leave 4. All names of this round were tested so.
- **Linkage.** Retail's table has 4,041 or 4,042 buckets, so 12,373 to 12,378
  external symbols; ours had 12,352. The 24 variables of `SF.cpp` were the one block
  of file statics named `g_`. As plain globals they bring the count to 12,376. That
  is a count, not a proof for each of the 24.
- **Free functions that are static members.** Of the functions we had as free ones,
  ten fit at once as public static members of the class whose file they stand in:
  `CPlayerSlot` eight, `CMulti::FillSessionList` and `CControlMgr::FillInputListBox`
  one each. `Get<X>String(int)` and `static Fill<X>ListBox(HWND, UINT, int)` are how
  this game names such a pair.
- **A class inside a class.** `CGrunt::CDirectionInfo` fits four slots; as a class at
  file scope 3,400 million names had not.
- **The base's signatures.** `CSBI_FlashingImageSet` is an unused override of
  `CSBI_ImageSetAni`: with the base's four virtuals the class name was the only unknown.
- **Surviving files, word for word**: `libs/dibmgr/dib.h` (`Invert`, `Mirror`,
  `Mirvert`), `Blood2/ClientShellDLL/NetStart.cpp` (`ForceActiveFocus`), Monolith's
  `Launcher/Launcher.cpp` (`CD_GetDriveLetterWithGame`), the dialog `DEBUG_GRUNTTYPE`
  (`UpdateCheapChaser`). Of some 90,000 identifiers of the surviving sources put on
  all open slots, those that also share words with the function gave these and no more;
  5,600 of the sources of 1998 were read through for every open slot.
- **A file.** `InputDeviceConfig.cpp` was the end of `ControlMgr.cpp`: its class read
  one field at 0x14, the device selection of `CControlMgr`.

## How many are wrong

Fifteen names rest on one slot and a clue that is not a second slot. The twenty
pattern lists were put on six other slots for each of 210 functions. Hits that come as
early in their lists:

| expected chance hits up to the name | own slot | other slots | right, by the difference |
| :-- | --: | --: | --: |
| to 0.01 | 7 | 2.0 | 7 in 10 |
| 0.01 to 0.03 | 8 | 4.7 | 4 in 10 |
| 0.03 to 0.05 | 6 | 4.0 | 1 in 3 |

Ten of the fifteen have a place in such a list:

| to 0.01 | 0.01 to 0.03 | 0.03 to 0.05 |
| :-- | :-- | :-- |
| `CheckAllWarpStones`, `FindAltPath`, `AddResourceItem` | `SetItemImage`, `TermLevelResources`, `DeleteSelected`, `SetProjectile`, `IsEnemyInDefendRadius` | `UpdateComboBox`, `SetImages` |

By the slot alone five of these ten would be wrong. Each was taken only with a clue: a
sister of the same words, or what the code does. That should lower the number, but the
clues were not measured, so nobody can say by how much. The other five have no measured
place: `DrawBanner`, `DoMonolithLogoCheat` and `FindFreeColor` were found beside a sister,
`Stopped` was looked for in the one bucket left to it, and `CGruntzMgr::Init` after `Setup`
was refuted. Count on up to eight wrong of the fifteen until a second fact turns up.

`FillColorListBox`, `FillSkillListBox`, `FillInputListBox` and `GetDeviceString` are not
among them: one pattern fits all four slots.

## The order inside the buckets, against the names we had

- The names of `forced-names.md`: 92 rows give an address, and none of them stands on the
  wrong side of a proven name. That is a weak test. It finds about one wrong name in five.
- Three names of the fourth jump-table list (commit `2a209a90b`) are refuted, and nothing
  was found in their place: `CGrunt::TurnToFace` (bucket 2024), `CGruntzStatusBar::ShredChip`
  (302) and `CMulti::SelectNetworkService` (3479). The last contradicts a class of the RTTI,
  and with it goes the one clue for the class name `CNetService`. The source keeps all
  four as names of ours, and their verdicts say so.
- Two names of the second list are refuted and replaced. `CPathHazard::Pause` contradicted
  `InitLevel40`, which leaves one bucket: `Stopped`. `CGruntzMgr::Setup` contradicted two
  names: `Init(CGameWnd*, const char*)` fits.
- `CMulti::DoDropPlayer` and `CGruntzMgr::DoShadowGruntz` exclude each other. One of the
  two is wrong; which one is open.
- `CDroppedObject::ProcessState` and `CWarpStonePad::ProcessState` are both proven: the
  two vtables are mentioned in the other order in `SerialObjectFactory.cpp`, a matter of
  its type records.
- `CGruntzMgr::ToggleBottomPlane` and `CTriggerMgr::StartTimedTrigger` are told only
  because our object of `GruntzMgr.cpp` has `~CGameMgr` at its end. Retail has it behind
  `Setup`, so its body stood nearer to the front of the precompiled header. The `order`
  row of 0x85540 says the same.

## Leads, not applied

| rva | fits | why not |
| :-- | :-- | :-- |
| 0x5b6f0 `CGrunt::TryAttackRememberedTarget` | `AutoAttack(int)` | slot only, 0.03 |
| 0x2ade0 `CCompConAI::Deactivate` | `ShutDown()` | slot only; the 24th verb of 31 |
| 0x25c20 `CCompConAI::AddGruntz` | `InitArmy()` | our name fits the plain slot and contradicts one proven name by one bucket |
| 0x311b0 `FreeNodePool<CPoint>::Push(void*)` | `CFreeList<CPoint>::Free(CPoint*)` | the first natural pair; but `RouteUnitToGoal` gives it a `CPtrList*`, which then needs a cast |
| 0xbac90 `CMulti::DeactivatePlayer` | `RemoveCompCon(int)` | 0.02; it runs for human players as well |
| 0x21140 `CGruntzChatBox::HitTest` | `InChatBox(int, int)` | slot only, 0.04 |
| 0xb8cf0 `CMulti::OnJoinConfirm` | `JoinSessionFromDlg(HWND)` | 0.49 |
| 0xeb740 `CSBI_WarlordHead::SetHeadShading` | `SetDrawMode(int, unsigned short*)` | our second parameter is a structure |

Three functions that we had as free `__stdcall` ones are members now, without a name
from the slot. `LaunchPortal` calls `GetPortalPath` with `this` still in ECX, and the two
stubs 0x2c670 and 0x30b00 stand between members of `CCompConAI` and return with `ret 4`
and `ret 24`. Of 5,580 forms of `Get`, `Find`, `Read` and the like with `Portal`, three fit
where 2.8 are expected by chance.

## Searched without a result

- The type of a save slot: 65,000 natural names and 18 million pairs of words, plain and
  nested in `CSaveMgr`, `CGruntzMgr` and `CPlay`, on 16 functions: none fits more than four.
- `StatusBarResourceSlot`: its constructor (0xc86d0) stands in two buckets and holds
  nothing but the class. 1,886 names of this game's words (Resource, Item, Chip, Belt,
  Slot and the like, also nested in `CGruntzStatusBar`) gave none; one was expected by chance.
- The net frame: 205,000 natural type names, four nestings, on five functions.
- `.bss`: nothing was taken. The narrow windows are 1.7 to 5% and the lists that are sure
  to hold the name hold many that fit: `g_nAttractScreens` is one of two of 176.
- The packets of `CMulti`, by shared affixes; the record of `CUser`; the menu class; the
  two palette classes with a shared stem.
- The text and the screenshot functions of `Tools.cpp`, by Front, Back and a third word:
  25 and 96 million combinations of word, type and owner.
- `Get` and `Set` of the direction bits; the log functions of `Multi.cpp` as one family;
  `ShowError` and the two virtual pairs of `CPlay` and `CMulti`, some 40,000 to 100,000 each.
