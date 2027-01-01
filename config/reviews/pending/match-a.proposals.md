# Proposals: lane match-a

## One lookup of an object by its id (other lanes' units)

`CDynamicMgr::FindRegisteredObject(i32 objectId)` in `DynamicMgr.h` is the one
inline behind every lookup in the registered map. Retail has the same shape at
all of them (`test eax,eax; je L; mov eax,[object]; L:`), and only a body that
tests the found pointer a second time compiles to it; each open-coded spelling
gives `neg/sbb`, a store or a jump too many. Three functions of `gruntmgr` are
exact with it. Not applied in the units below, which other lanes own. Each was
measured alone with `gruntz match <unit> --try`:

| function | now | with the member |
| :-- | --: | --: |
| `CExitTrigger::Archive` 0x03f040 | 99.17 | 100 |
| `CExitTrigger::Idle` 0x03f5f0 | 99.51 | 100 |
| `CPlay::ClearPlacedObjects` 0x0da030 | 97.33 | 100 |
| `CPlay::OnUpdate` 0x0c8cf0 | 99.87 | 100 |
| `CInGameIcon::WaitingToRespawn` 0x098a90 | 99.96 | 100 |
| `CGrunt::FinishToobMoveAnimation` 0x065c20 | 98.22 | 100 |
| `CLevelTimer::Update` 0x09bca0 | 98.81 | 99.98 |
| `CGrunt::StepBehavior` 0x05d210 | 94.55 | 94.76 |
| `CGruntzMgr::OnCommand` 0x0862f0 | 99.33 | 99.48 |

The patch, to be formatted after it is applied:

```diff
--- a/src/Gruntz/LevelTimer.cpp
+++ b/src/Gruntz/LevelTimer.cpp
@@ -119,7 +119,3 @@
         if (key != 0) {
-            CDynamic* obj = NULL;
-            CDynamic* hit = NULL;
-            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(key, obj)) {
-                hit = obj;
-            }
+            CDynamic* hit = g_gameReg->World()->ChildGroup()->FindRegisteredObject(key);
             if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
@@ -134,7 +130,3 @@
         if (key != 0) {
-            CDynamic* obj = NULL;
-            CDynamic* hit = NULL;
-            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(key, obj)) {
-                hit = obj;
-            }
+            CDynamic* hit = g_gameReg->World()->ChildGroup()->FindRegisteredObject(key);
             if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
--- a/src/Gruntz/FortressLogic.cpp
+++ b/src/Gruntz/FortressLogic.cpp
@@ -312,3 +312,2 @@
         case SERIAL_LOAD: {
-            CDynamic* found;
             i32 key;
@@ -317,7 +316,3 @@
             if (key != 0) {
-                found = NULL;
-                CDynamic* obj = NULL;
-                if (holder->ChildGroup()->LookupRegisteredObject(key, found)) {
-                    obj = found;
-                }
+                CDynamic* obj = holder->ChildGroup()->FindRegisteredObject(key);
                 m_warlordLogic = static_cast<CWarlord*>(obj->GetLogicRecord()->UserLogic());
@@ -413,4 +408,3 @@
             if (claimed != NULL) {
-                CDynamic* warlordObj = LookupObjectById(
-                    g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById,
+                CDynamic* warlordObj = g_gameReg->World()->ChildGroup()->FindRegisteredObject(
                     claimed->GetWarlordObjectId()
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
+                    CDynamic* warlord = g_gameReg->World()->ChildGroup()->FindRegisteredObject(warlordId);
                     if (warlord != NULL && warlord->m_logicRecord->m_userLogic != NULL) {
@@ -6419,4 +6412,3 @@
                 if (occupantId != 0) {
-                    CDynamic* occupant = LookupObjectById(
-                        g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById,
+                    CDynamic* occupant = g_gameReg->World()->ChildGroup()->FindRegisteredObject(
                         occupantId
--- a/src/Gruntz/GruntzMgr.cpp
+++ b/src/Gruntz/GruntzMgr.cpp
@@ -1194,5 +1194,4 @@
             if (warlordId) {
-                CDynamic* object = NULL;
-                if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(warlordId, object)
-                    && object) {
+                CDynamic* object = g_gameReg->World()->ChildGroup()->FindRegisteredObject(warlordId);
+                if (object) {
                     CWarlord* warlord =
--- a/src/Gruntz/InGameIcon.cpp
+++ b/src/Gruntz/InGameIcon.cpp
@@ -597,5 +597,4 @@
         if (occupantId != 0) {
-            CDynamic* occupant = NULL;
-            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(occupantId, occupant)
-                && occupant != NULL) {
+            CDynamic* occupant = g_gameReg->World()->ChildGroup()->FindRegisteredObject(occupantId);
+            if (occupant != NULL) {
                 occupant->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
--- a/src/Gruntz/GruntBehavior.cpp
+++ b/src/Gruntz/GruntBehavior.cpp
@@ -245,9 +245,2 @@
 
-static inline CDynamic* FindRegisteredObject(CDynamicMgr* group, i32 objectId) {
-    CDynamic* object = NULL;
-    if (!group->LookupRegisteredObject(objectId, object)) {
-        object = NULL;
-    }
-    return object;
-}
 
@@ -312,3 +305,3 @@
         if (objectId != 0) {
-            CDynamic* object = FindRegisteredObject(reg->World()->ChildGroup(), objectId);
+            CDynamic* object = reg->World()->ChildGroup()->FindRegisteredObject(objectId);
             if (object == NULL) {
@@ -2373,3 +2366,3 @@
     if (objectId != 0) {
-        CDynamic* object = FindRegisteredObject(g_gameReg->World()->ChildGroup(), objectId);
+        CDynamic* object = g_gameReg->World()->ChildGroup()->FindRegisteredObject(objectId);
         if (object == NULL) {
```

With them `LookupRegisteredObject` has no user left and goes. Not measured:
`LookupObjectById` and `LookupActiveObject` of `DynamicMgrLookupInline.h`, and
`LookupSpriteObjectById`, which is this member with the type test behind it.
