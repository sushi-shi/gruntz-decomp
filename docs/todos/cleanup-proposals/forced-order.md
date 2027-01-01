# Proposals: the order rows (lane forced-order)

Replaces in `docs/todos/cleanup-proposals/`: in `link-residue.md` the table "The
`order` rows that name a function" and the sentence that no line count explains a row; in
`prelude.md` the sections on the order of the headers and on the count of names.

## What is left, by unit

20 rows name a function and 3 a mention. Nothing below was forced into the source.

| unit | row | what it waits for |
| :-- | :-- | :-- |
| `battlezdlg` | `CWnd::OnPaint`, `BeginModalState` and `EndModalState`, and the mention of `EnableWindow`, which follows `BeginModalState` | 38.7 KB of inline bodies in front of `CBattlezDlg::DoDataExchange`; the headers that `GruntzMgr.h` reads lack at least 24.7 of them |
| `gruntzmgr` | `CObject::operator delete` with `IsCellClear`; `CRect::SetRect` with `CRgn`; `CGameMgr`'s members | the first two: 24.7 KB in front of `State.h`. `~CGameMgr` has a window of 222 bytes behind `GetRezPath`, 216 KB too late; with `Wap32.h` directly behind MFC it is an estimated 72 KB, but `play` then needs two rows more and `gruntzmgr` one |
| `play` | `CImage`, `CWapObj::Init`, `CPlane::GetValue` | 25 KB of bodies in its headers |
| `gruntmgr` | `CPlane::SetValue` | the same |
| `gruntmgr`, `compconai`, `battlezattackstep` | `Coord::Coord(int, int)`, `GetScreenPos`, `GetScreenTile` | one thing: `Coord` is not in the original's prelude, so a class that is, `CUserLogic`, cannot have inline members that fill one. They stand in a header that the unit reads near its front, `IsAtSavedScreenPos` of `CGrunt` directly behind. `CGrunt` is the likely owner, but `CInGameIcon::Idle` uses one too |
| `gruntmgr` | `IsCellPassable` | `GruntMgrRecords.h` read in front of `GruntzMgr.h` puts it right and `CGrunt::DestinationPx` wrong, so it is not the whole reading |
| `compconai`, `creditsstate` | `CPlane::Align`, `CVirtPage::Copy` behind the template instances of the unit | open. Both are called and never expanded at a cost of 107 and 29, so they are not inline; but a plain function stands in front of the instances. As inline members of `Plane.h` and `VirtPage.h` they vanish into `TrySpawnGrunt` and `OnUpdate` |
| `serialobjectfactory` | `CGruntDirectionData`'s constructor in front of its destructor | written in the class it stands too far in front; its place is between `CGrunt`'s deleting destructor and the implicit destructor |
| `dynamic` | `CLogic`'s deleting destructor | no inline constructor of `CLogic` in front of `~CLogic`, though `EnsureHitLogic` holds one expanded |
| `wwdgrid` | the constructor and destructor of `CLTList<WwdRegion>` | a template header whose bodies stand outside the class |
| `netmgr` | the literal of the file's name | a use in front of the first function |
| `battlezdlg`, `worldmgr` | the mentions of `CObject::GetRuntimeClass` and `CRectTileImageSet::ScanDownForValue` | they follow the order of type records and change with any header |

The type records: 115 rows. They go only with the original text
(`docs/vc5/comdat-order.md`); [per class](../../../docs/todos/logic-class-sizes.md).

## The missing 25 to 34 KB

Two sides bound it. `gruntzmgr` wants at least 24.7 KB more in front of `State.h`, `play` 25.1,
and `grunt` at most 34.4 (`SetAni` behind `PlaySelectionVoice`). All read `GruntzMgr.h`,
so the bodies are inline members of the managers' headers that retail never calls. Nothing
else shows them.

## The type records say

- No header of `SerialObjectFactory.cpp` names `CGruntPuddle` in front of `GruntPuddle.h`. Ours
  does, in `GruntMgr.h`, for `GetNextPuddle` and `GetPuddleAt`; the callers would cast.
- `CWarlord` is named before, as `GruntMgr.h` does.
- Enumerations that are ours stand in six class headers and take space that retail does not
  have: `SortKeyLayer.h` (read by `Particlez.h`), `InGameIconGlitter` and `InGameTextVisibility`,
  `ExplosionScore`, those of `SpotLight.h`, `PathHazard.h` and `CheckpointTrigger.h`. All but the
  first are used by one `.cpp` each and could stand there.

## For the table of counts

Functions that leave 100 with these commits and come back by the count alone. First state: the
framework in the prelude (`72f8db03e`). Second: the last commit here, against `dea96104c`.

| unit | first | second |
| :-- | :-- | :-- |
| `gruntcombat`, `gruntindicatorlogic`, the steps dumbchaser, gauntletz, hitandrunner, scrollz, smartchaser, wandz | 313 to 326 | `gruntindicatorlogic` 34 |
| `grunt`, `gruntzmapmgr` | 326 | - |
| `gruntzmgr`, `sbi_gruntmachine`, `compconai` | 17, 39 | - |
| `minimap` | 2, 18, 34, 50 (22 of 24) | not found in nine counts |
| `gruntmgr` | 326 (69 exact for 62) | 295 (71 exact for 64) |
| `chatmgr`, `savemgr`, `hazardlogic`, `multistartdlg`, `sbi_menuitem`, `tiletriggerswitchlogic` | - | 295 |
| `gruntbehavior` | - | 34 (295 loses another) |
| `play`, `tiletrigger` | - | 435 |

- `dib` is exact whole at 266 to 270 and 394 to 398 behind its surviving prelude. `_MBCS` turns
  the three it lacks without a count and loses two others.
- **Lead**: with one more name in front of Wap and Wwd, on an older tree, `CPlane::InitGeometry`
  and `Read`, `CAniAdvanceCursor::Deserialize` and `CSoundMgr::ConfigurePrimaryFromFirstSound`
  were exact. The files of the lanes have them as source work.
- `gruntz names-in-front` reads the count at 0 to 511. After the preludes that is enough for the
  game's units: they are past 65,536.

## Not tried

- The includes of `BattlezSpyStep.cpp` against its sisters'. `UpdateSpyzGrunt` was at 99.91 in two
  of the states on the way and at 97.44 in the others.
- The prelude of each inferred library against its function order: none of their units has a body
  that would tell.
