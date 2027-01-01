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
