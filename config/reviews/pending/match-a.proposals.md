# Proposals: lane match-a

## The object lookup by id: sites left in other lanes' units

`LookupObjectById` of `DynamicMgrLookupInline.h` is the inline behind every
lookup in the registered map: retail has the same shape at all of them
(`test eax,eax; je L; mov eax,[object]; L:`). All twelve sites of `GruntMgr.cpp`
call it, none resisted, and `Load`, `Save` and `Update` are exact with it. Five
units still open-code it. Each was measured alone with `gruntz match <unit>
--try`, not applied:

| function | now | with the call |
| :-- | --: | --: |
| `CPlay::OnUpdate` 0x0c8cf0 | 99.87 | 100 |
| `CGrunt::FinishToobMoveAnimation` 0x065c20 | 98.22 | 100 |
| `CInGameIcon::WaitingToRespawn` 0x098a90 | 99.96 | 100 |
| `CLevelTimer::Update` 0x09bca0 | 98.81 | 99.98 |
| `CGruntzMgr::OnCommand` 0x0862f0 | 99.33 | 99.47 |
| `CGrunt::StepBehavior` 0x05d210 | 94.55 | 93.99 |

`StepBehavior` has retail's shape at the lookup with it and loses elsewhere.
`RandomizePlayerAssignments` (100 to 99.85) and `RectSegProbe` move without a
statement of their own.

The patch, to be formatted after it is applied:

```diff
--- a/src/Gruntz/LevelTimer.cpp
+++ b/src/Gruntz/LevelTimer.cpp
@@ -32,2 +32,3 @@
 #include <Wap32/TileGeometry.h>
+#include <Wwd/DynamicMgrLookupInline.h>
 #include <Wwd/PageMgr.h>
@@ -119,7 +120,3 @@
         if (key != 0) {
-            CDynamic* obj = NULL;
-            CDynamic* hit = NULL;
-            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(key, obj)) {
-                hit = obj;
-            }
+            CDynamic* hit = LookupObjectById(g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById, key);
             if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
@@ -134,7 +131,3 @@
         if (key != 0) {
-            CDynamic* obj = NULL;
-            CDynamic* hit = NULL;
-            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(key, obj)) {
-                hit = obj;
-            }
+            CDynamic* hit = LookupObjectById(g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById, key);
             if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
--- a/src/Gruntz/Play.cpp
+++ b/src/Gruntz/Play.cpp
@@ -534,10 +534,3 @@
                 if (warlordId != 0) {
-                    CDynamic* found = NULL;
-                    CDynamic* warlord = NULL;
-                    if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(
-                            warlordId,
-                            found
-                        )) {
-                        warlord = found;
-                    }
+                    CDynamic* warlord = LookupObjectById(g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById, warlordId);
                     if (warlord != NULL && warlord->m_logicRecord->m_userLogic != NULL) {
--- a/src/Gruntz/GruntzMgr.cpp
+++ b/src/Gruntz/GruntzMgr.cpp
@@ -113,2 +113,3 @@
 #include <Wap/Dynamic.h>
+#include <Wwd/DynamicMgrLookupInline.h>
 // The state and manager headers stand in retail's class-definition order: cl emits
@@ -1194,5 +1195,4 @@
             if (warlordId) {
-                CDynamic* object = NULL;
-                if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(warlordId, object)
-                    && object) {
+                CDynamic* object = LookupObjectById(g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById, warlordId);
+                if (object) {
                     CWarlord* warlord =
--- a/src/Gruntz/InGameIcon.cpp
+++ b/src/Gruntz/InGameIcon.cpp
@@ -55,2 +55,3 @@
 #include <Wap32/TileGeometry.h>
+#include <Wwd/DynamicMgrLookupInline.h>
 #include <Wwd/Ani.h>
@@ -597,5 +598,4 @@
         if (occupantId != 0) {
-            CDynamic* occupant = NULL;
-            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(occupantId, occupant)
-                && occupant != NULL) {
+            CDynamic* occupant = LookupObjectById(g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById, occupantId);
+            if (occupant != NULL) {
                 occupant->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
--- a/src/Gruntz/GruntBehavior.cpp
+++ b/src/Gruntz/GruntBehavior.cpp
@@ -245,10 +245,2 @@
 
-static inline CDynamic* FindRegisteredObject(CDynamicMgr* group, i32 objectId) {
-    CDynamic* object = NULL;
-    if (!group->LookupRegisteredObject(objectId, object)) {
-        object = NULL;
-    }
-    return object;
-}
-
 static inline void ClipGruntSearch(const RECT* bounds) {
@@ -312,3 +304,3 @@
         if (objectId != 0) {
-            CDynamic* object = FindRegisteredObject(reg->World()->ChildGroup(), objectId);
+            CDynamic* object = LookupObjectById(reg->World()->ChildGroup()->m_registeredGameObjectsById, objectId);
             if (object == NULL) {
@@ -2373,3 +2365,3 @@
     if (objectId != 0) {
-        CDynamic* object = FindRegisteredObject(g_gameReg->World()->ChildGroup(), objectId);
+        CDynamic* object = LookupObjectById(g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById, objectId);
         if (object == NULL) {
```

With them `CDynamicMgr::LookupRegisteredObject` has no user left and goes.

## Inferred: the object getter of `CTileTrigger` and `CBrickz`

`PlacedObject` in `TileTrigger.cpp` returns the sprite it is given behind a NULL
test that cl 5.0 removes. What is proven is the basic block that test ends:
without it both constructors stay at 93.73, with other registers for the three
flag updates and the key added in front of the object load; with it both are
exact. A folded constant condition, a guard on the key and a `do { } while (0)`
were tried and leave no such block. The name, the file and the signature are
ours. It is not `CUserLogic::GetSpriteObject`: with the same guard in that
accessor `CGruntMgr::Save`, `CGrunt::Idle`, `CGrunt::MovingToy`,
`CCompConAI::TrackAssignedEnemy`, `CExitTrigger::Archive` and
`CGruntVoice::Play` are no longer exact.

## What still differs, and what was tried

Costs and budgets are those of `gruntz walls inline-trace`.

- `GruntUsingItem` 0x075e90 (84.46): the share of the budget at the first
  sites is 44 to 46. Retail expands `GetValue` (48) inside `LookupTile`, calls
  `SetValue` (51) at the shovel and expands it from the Gauntletz rocks on, so
  the share is 48 to 50 first and 51 later: about eleven sites fewer, or some
  240 more body cost. The solver finds no single change that fits.
- `FindDetourStep` 0x06f2f0 (99.28): the size limit, not the budget. The
  expansions reach 35013 where the compiler stops at 35000, so one
  `CellFlagsAt` near the end is called that retail expands. Any one of these
  fits: `EntrancePx` 2 to 7 cheaper, the two-argument `Coord` constructor 7 to 19
  cheaper, one default constructed `Coord` fewer, `IsCellPassable` exactly 1
  cheaper. Comparing `m_entrancePx` itself gives the count and 99.55, but loses
  the copy that retail makes in front of the comparison. Five bodies of
  `IsCellPassable` cost 50 to 59, none of them 58.
- `UseTool` 0x06dae0 (90.39): retail keeps `worldX` in EBP and `cellTileX` in
  memory, so both world positions have more references than here. With the
  target tile as `Coord(worldX >> 5, worldY >> 5)` the frame has retail's size
  at 90.34.
- `UseToy` 0x06e120 (99.69): one dead half of the target tile's point is
  stored, four bytes of frame too many. Retail has the tile's row in the home
  of `worldX`: two scalars, computed in the order the point gives.
- `OnAction` 0x079520 (99.85): the registers of the four arguments of
  `OpenActionOptionsMenu`. Nine spellings of the position compile the same or
  worse.
- `AddGrunt` 0x06b6d0 (96.16): `m_world` is loaded in front of the arguments of
  both `CreateSprite` calls. A local for the child group and two forwarding
  inlines are flat.
- `BeginLevelFinish` 0x07c3d0 (94.35): one `xor edi,edi` too many in the first
  arm, where EDI is zero already. The closing assignments in every arm, a
  reversed guard and the sound without its local do not remove it.
- `RessurectGruntzInRadius` 0x07be60 (91.97): retail loads `g_gameReg` twice in
  a row, for the player and for the game mode. A guarded getter on either does
  not separate them here.
- `SelectGruntzInRect` 0x078060 (90.24): retail forms the address of the
  plane's view rectangle and reads the plane again for the second corner. The
  corner accessors of `CRect`, a conversion through pointers and a guarded
  plane getter were tried.
- `UnregisterUnit` 0x079fb0 (99.80): base and index of the row lookup in
  `ReleaseCellOccupancy` the other way round, twice.
- `CObjectDropper::CObjectDropper` 0x0c59f0 (99.91) and `CDroppedObject`
  0x0c68b0 (99.99): the register cursor is one step off behind `SetSortKey`;
  the temporary of the fall height's conversion has another home.
- `CPathList::Init` 0x09e740 and `CClosedList::Init` 0x09e860 (91): retail writes
  both links of a node through the `next` cursor. `PATHNODE* current = node++`
  gives everything up to the loop and loses inside it (89.74).
- `CMapMgr::FindPath` 0x09eca0 (98.13): retail takes the y distance of the first
  estimate in front of the x distance. Operand order, two locals and a shared
  inline are flat or give the old peak of 98.18. `ExpandNeighbor` 0x09f010
  (91.95): retail keeps `closed` in a register and `gCost` in memory; the order
  of the locals only makes it worse.
- `UpdateDiagonals` 0x082030 (90.17): retail leaves `this` in ECX and spills it
  late; ours copies it to EDX at the top. The neighbour macro in place of the
  written out block gives 89.16. `FindPathWithEndpointOverrides` 0x081e10
  (90.28): retail keeps the goal cell in memory and tests the occupied flag
  after it is masked; six other orders of the saved values are worse.
- Read but not worked on: `CMapMgr::Init` 0x09ea60, `CGruntzMapMgr::Init`
  0x0810f0 and `ComputeCellFlags` 0x077790 (the last two differ in the same
  neighbour loop, to be looked at as one), `ExplodeBomb` 0x07b440 and
  `GetClosestFriendlyGrunt` 0x077f80.
- Not worked on: `OnMouseMove` 0x078a50 beyond its object lookup (three later
  builds have a second version, six instructions differ) and
  `WireTileSwitchLogic` 0x06c130.

## Useful elsewhere

- `ScreenPos(object)` returns a named point; `return Coord(x, y)` does not
  compile the same and costs several constructors their match. Constructors
  that read `m_object->m_screenX` directly and are short by a few registers
  are worth one try with it.
- A multiplication `radiusTiles * TILE_SIZE_PX` written in place and a local
  `radiusTiles << TILE_SHIFT_PX` order the operands of a `lea` differently.
- Two boxes that are tested against each other are two rectangles, filled left,
  top, right, bottom.
- A helper whose header the file does not include is compiled as a call and
  never shows in `inline-trace`.
