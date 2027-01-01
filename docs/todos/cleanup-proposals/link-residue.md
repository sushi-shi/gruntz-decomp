# link-residue: source changes the linked image asks for

Measured with `gruntz link --matched`
([as if every function matched](../../../docs/tooling/exact-link.md#as-if-every-function-matched)).
With the source as it is, 230 bytes of the image are in no function below 100;
they move what stands behind them, so 1,274,551 bytes differ at the same place. With changes 1 to 6
one byte of 2,511,872 is left: the count of unsigned objects in the `Rich` block
(change 11). No change below lowers a function: `gruntz verify check` has no
regression and no reset with all of them in the tree. The patches are against
the tree of this commit; `git apply` takes them in the order they stand here.

Units of a matching lane are named with each change.

## 1. Four functions are vcall thunks (`gruntbehavior`, `hazardlogic`, `objectdropper`)

`CGrunt::Attack2` (0x06b260), `CPathHazard::HandleMovementAct` (0x0b5070),
`HandlePauseAct` (0x0b5080) and `CDroppedObject::AdvanceImpactAnimation`
(0x0c7be0) are `mov eax,[ecx]; jmp [eax+n]` and five bytes long with the linker's
`0xCC` behind them. cl pads a function to 16 bytes with `0x90`; it does not pad
the thunk it writes for a pointer to a virtual member. The state maps register
`&CGrunt::Attack`, `&CPathHazard::Moving`, `&CPathHazard::Pause` and
`&CDroppedObject::Hit`, which are virtual.

The jump table says the same: `??_9@$BCE@AE`, `??_9@$BEA@AE`, `??_9@$BEE@AE` and
`??_9@$BBM@AE` all stand in their slots (chances 0.40, 0.52, 0.52 and 0.40%),
none of our four names does. Their thunk rows go (two to four, by what else
fits beside them), and the 44 bytes in which the functions are longer than
retail's.

```diff
diff --git a/include/Gruntz/DroppedObject.h b/include/Gruntz/DroppedObject.h
--- a/include/Gruntz/DroppedObject.h
+++ b/include/Gruntz/DroppedObject.h
@@ -15,7 +15,6 @@ public:
     static CActReg m_stateMap;
     virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
 
-    i32 AdvanceImpactAnimation();
     RVA(0x00012560, 0x6)
     virtual unsigned long GetUserClassType() OVERRIDE {
         return LOGIC_DROPPEDOBJECT;
diff --git a/include/Gruntz/Grunt.h b/include/Gruntz/Grunt.h
--- a/include/Gruntz/Grunt.h
+++ b/include/Gruntz/Grunt.h
@@ -783,7 +783,6 @@ public:
     Coord* EntranceTileOffset(Coord* out);
     void CalcSpeed(double dt);
     i32 SetAttackIdle();
-    i32 Attack2();
 
     void TurnToFace(i32 x, i32 y);
     void SetDirection(i32 unused, CDirection facing);
diff --git a/include/Gruntz/PathHazard.h b/include/Gruntz/PathHazard.h
--- a/include/Gruntz/PathHazard.h
+++ b/include/Gruntz/PathHazard.h
@@ -59,9 +59,6 @@ public:
     inline b32 CheckGruntContact();
     inline void UpdateFlash();
 
-    i32 HandleMovementAct();
-    i32 HandlePauseAct();
-
     double m_speed;
     double m_posX;
     double m_posY;
diff --git a/src/Gruntz/GruntBehavior.cpp b/src/Gruntz/GruntBehavior.cpp
--- a/src/Gruntz/GruntBehavior.cpp
+++ b/src/Gruntz/GruntBehavior.cpp
@@ -156,7 +156,7 @@ void CGrunt::BuildStateMap() {
     REGISTER_ACT(registry, "C", &CGrunt::Death);
     REGISTER_ACT(registry, "D", &CGrunt::Moving);
     REGISTER_ACT(registry, "E", &CGrunt::AttackIdle);
-    REGISTER_ACT(registry, "F", &CGrunt::Attack2);
+    REGISTER_ACT(registry, "F", &CGrunt::Attack);
     REGISTER_ACT(registry, "G", &CGrunt::UsingToy);
     REGISTER_ACT(registry, "H", &CGrunt::Struck);
     REGISTER_ACT(registry, "I", &CGrunt::UsingItem);
@@ -3450,8 +3450,4 @@ b32 CGrunt::FinishActiveAction() {
 #undef FINISH_ENTRANCE_DROP
 #undef COMPLETE_ENTRANCE_COMMIT
 
-RVA(0x0006b260, 0x5)
-i32 CGrunt::Attack2() {
-
-    return Attack();
-}
+RVA_COMPGEN(0x0006b260, 0x5, ??_9@$BCE@AE)
diff --git a/src/Gruntz/HazardLogic.cpp b/src/Gruntz/HazardLogic.cpp
--- a/src/Gruntz/HazardLogic.cpp
+++ b/src/Gruntz/HazardLogic.cpp
@@ -1108,10 +1108,10 @@ void CPathHazard::ProcessState(u32 id) {
 RVA(0x000b3cc0, 0x2ac)
 void CPathHazard::BuildStateMap() {
     ACT_NAME_ID(id, "A")
-    CPathHazard::m_stateMap[id] = static_cast<CActHandler>(&CPathHazard::HandleMovementAct);
+    CPathHazard::m_stateMap[id] = static_cast<CActHandler>(&CPathHazard::Moving);
 
     ACT_NAME_ID(id2, "B")
-    CPathHazard::m_stateMap[id2] = static_cast<CActHandler>(&CPathHazard::HandlePauseAct);
+    CPathHazard::m_stateMap[id2] = static_cast<CActHandler>(&CPathHazard::Pause);
 }
 
 inline b32 CPathHazard::CheckGruntContact() {
@@ -1396,12 +1396,5 @@ b32 CPathHazard::Archive(CArchiver* stream, i32 mode, u32 typeId, long object) {
     return true;
 }
 
-RVA(0x000b5070, 0x5)
-i32 CPathHazard::HandleMovementAct() {
-    return Moving();
-}
-
-RVA(0x000b5080, 0x5)
-i32 CPathHazard::HandlePauseAct() {
-    return Pause();
-}
+RVA_COMPGEN(0x000b5070, 0x5, ??_9@$BEA@AE)
+RVA_COMPGEN(0x000b5080, 0x5, ??_9@$BEE@AE)
diff --git a/src/Gruntz/ObjectDropper.cpp b/src/Gruntz/ObjectDropper.cpp
--- a/src/Gruntz/ObjectDropper.cpp
+++ b/src/Gruntz/ObjectDropper.cpp
@@ -289,8 +289,7 @@ void CDroppedObject::BuildStateMap() {
     CDroppedObject::m_stateMap[id] = static_cast<CActHandler>(&CDroppedObject::Dropping);
 
     ACT_NAME_ID(id2, "B")
-    CDroppedObject::m_stateMap[id2] =
-        static_cast<CActHandler>(&CDroppedObject::AdvanceImpactAnimation);
+    CDroppedObject::m_stateMap[id2] = static_cast<CActHandler>(&CDroppedObject::Hit);
 }
 
 RVA(0x000c7090, 0x230)
@@ -436,7 +435,4 @@ b32 CDroppedObjectShadow::Archive(CArchiver* ar, i32 mode, u32 typeId, long obje
     return true;
 }
 
-RVA(0x000c7be0, 0x5)
-i32 CDroppedObject::AdvanceImpactAnimation() {
-    return Hit();
-}
+RVA_COMPGEN(0x000c7be0, 0x5, ??_9@$BBM@AE)
```

## 2. `"out of memory"` is a literal (`zdvecrealloc`, `zvecctdt`)

A `char[14]` of its own stands at a multiple of 8; retail has the text at
0x21adf4. Written as a literal it is pooled and aligned to 4. 8 bytes, and every
address behind it in `.data`. The declaration leaves `ZVec.h`, so some game
functions below 100 change their current score in either direction; no MAX falls.

```diff
diff --git a/include/ZTools/ZVec.h b/include/ZTools/ZVec.h
--- a/include/ZTools/ZVec.h
+++ b/include/ZTools/ZVec.h
@@ -19,7 +19,6 @@ inline char* ZVecNoScratch() {
     return reinterpret_cast<char*>(ZVEC_NO_SCRATCH_ADDRESS);
 }
 
-extern char g_out_of_memory[];
 
 class _zvec : public zErrHandling {
 public:
diff --git a/src/ZTools/ZDVecRealloc.cpp b/src/ZTools/ZDVecRealloc.cpp
--- a/src/ZTools/ZDVecRealloc.cpp
+++ b/src/ZTools/ZDVecRealloc.cpp
@@ -10,9 +10,6 @@
 // @identity-TODO: the original zTools file name is unknown; no surviving library carries this
 // object. The retail contribution band proves only that it is its own translation unit.
 
-DATA(0x0021adf4)
-char g_out_of_memory[] = "out of memory";
-
 RVA(0x0016da80, 0x10b)
 i32 _zdvec::realloc(i32 idx, i32 at) {
     char* p;
@@ -20,7 +17,7 @@ i32 _zdvec::realloc(i32 idx, i32 at) {
         idx -= at;
         p = static_cast<char*>(::realloc(vec, (hi - idx + 1) * size));
         if (!p) {
-            handle(g_out_of_memory, 0x22);
+            handle("out of memory", 0x22);
             return 0;
         }
         i32 oldbytes = (hi - lo + 1) * size;
@@ -34,7 +31,7 @@ i32 _zdvec::realloc(i32 idx, i32 at) {
         idx += at;
         p = static_cast<char*>(::realloc(vec, (idx - lo + 1) * size));
         if (!p) {
-            handle(g_out_of_memory, 0x22);
+            handle("out of memory", 0x22);
             return 0;
         }
         init = p + (hi - lo + 1) * size;
diff --git a/src/ZTools/ZVecCtDt.cpp b/src/ZTools/ZVecCtDt.cpp
--- a/src/ZTools/ZVecCtDt.cpp
+++ b/src/ZTools/ZVecCtDt.cpp
@@ -35,7 +35,7 @@ _zvec::_zvec(size_t s, i32 l, i32 h, void* overflow)
             return;
         }
     }
-    handle(g_out_of_memory, 0xc);
+    handle("out of memory", 0xc);
 }
 
 RVA_COMPGEN(0x0016df20, 0x1e, ??_G_zvec@@MAEPAXI@Z)
```

## 3. Three functions of `CRegMgr` are missing (`regmgr`)

Retail has them behind `CreateKey`, at 0x139690, 0x1396b0 and 0x1396d0. Nobody
calls them, so the census has no row, and `config/lithtech_lineage.tsv` declined
them for that (`reg-delete-app`, `reg-delete-subkey`, `reg-delete-under-subkey`:
"no retail body"). They are the surviving `DeleteApp`, `DeleteSubKey` and
`DeleteUnderSubKey` in the same order, in an older form that does not look at the
result. All three are exact. 96 bytes. The three lineage rows become `take-adapted`
with these addresses.

```diff
diff --git a/config/retail/functions.tsv b/config/retail/functions.tsv
--- a/config/retail/functions.tsv
+++ b/config/retail/functions.tsv
@@ -5529,6 +5529,9 @@ rva	kind
 0x1395d0	
 0x139620	
 0x139650	
+0x139690	
+0x1396b0	
+0x1396d0	
 0x1396f0	
 0x139710	
 0x1397a0	
diff --git a/include/RegMgr/RegMgr.h b/include/RegMgr/RegMgr.h
--- a/include/RegMgr/RegMgr.h
+++ b/include/RegMgr/RegMgr.h
@@ -33,6 +33,9 @@ public:
         void* defaultValue = NULL,
         DWORD defaultSize = 0);
     BOOL Delete(const char* key);
+    BOOL DeleteApp();
+    BOOL DeleteSubKey();
+    BOOL DeleteUnderSubKey(const char* subKey);
     BOOL IsValid() {
         return this != NULL;
     }
diff --git a/src/RegMgr/RegMgr.cpp b/src/RegMgr/RegMgr.cpp
--- a/src/RegMgr/RegMgr.cpp
+++ b/src/RegMgr/RegMgr.cpp
@@ -315,3 +315,27 @@ BOOL CRegMgr::CreateKey(HKEY key, const char* subKey, HKEY& newKey) {
         return FALSE;
     }
 }
+
+// @dead-code
+// Zero-ref: retail has no caller or address-taking reference.
+RVA(0x00139690, 0x14)
+BOOL CRegMgr::DeleteApp() {
+    RegDeleteKeyA(m_hCompanyKey, m_sApp);
+    return TRUE;
+}
+
+// @dead-code
+// Zero-ref: retail has no caller or address-taking reference.
+RVA(0x001396b0, 0x17)
+BOOL CRegMgr::DeleteSubKey() {
+    RegDeleteKeyA(m_hCompanyKey, m_sSubKey);
+    return TRUE;
+}
+
+// @dead-code
+// Zero-ref: retail has no caller or address-taking reference.
+RVA(0x001396d0, 0x17)
+BOOL CRegMgr::DeleteUnderSubKey(const char* subKey) {
+    RegDeleteKeyA(m_hSubKey, subKey);
+    return TRUE;
+}
```

## 4. `g_dropPlayerName` is defined in front of `g_gruntzLogFile` (`multi`)

The initialisers of the two stand in that order in `.text` and in the startup
table (slots 849 and 850). One `order` row goes.

```diff
diff --git a/src/Gruntz/Multi.cpp b/src/Gruntz/Multi.cpp
--- a/src/Gruntz/Multi.cpp
+++ b/src/Gruntz/Multi.cpp
@@ -88,6 +88,13 @@ i32 g_serviceId = NET_SERVICE_NONE;
 DATA(0x00246378)
 CNetOptionsStatePacket g_optionsClosedMsg;
 
+RVA_DYNINIT(0x000b5360, 0xa, g_dropPlayerName)
+RVA_DYNINIT(0x000b5380, 0xa, g_dropPlayerName)
+RVA_DYNINIT(0x000b53a0, 0xe, g_dropPlayerName)
+RVA_DYNINIT(0x000b53c0, 0xa, g_dropPlayerName)
+DATA(0x002473d8)
+CString g_dropPlayerName;
+
 RVA_DYNINIT(0x000b53e0, 0xa, g_gruntzLogFile)
 RVA_DYNINIT(0x000b5400, 0xa, g_gruntzLogFile)
 RVA_DYNINIT(0x000b5420, 0xe, g_gruntzLogFile)
@@ -100,13 +107,6 @@ char g_receiveBuffer[NET_RECEIVE_BUFFER_BYTES];
 DATA(0x00246fd8)
 CNetOptionsStatePacket g_optionsOpenMsg;
 
-RVA_DYNINIT(0x000b5360, 0xa, g_dropPlayerName)
-RVA_DYNINIT(0x000b5380, 0xa, g_dropPlayerName)
-RVA_DYNINIT(0x000b53a0, 0xe, g_dropPlayerName)
-RVA_DYNINIT(0x000b53c0, 0xa, g_dropPlayerName)
-DATA(0x002473d8)
-CString g_dropPlayerName;
-
 DATA(0x002473e0)
 CNetChatPacket g_chatMessage;
 
```

## 5. `CConMgr::AddCon` checks an inline `Init` (`conmgr`)

The function is exact and its exception table is not: retail has a third state
`{-1, no action}` behind the two of `new CConInfo`. An inline `Init` that
returns `true` gives it. The `delete node` of the branch cl removes leaves its
state behind. Without the branch no form tried has three states. The name
`Init` is ours.

```diff
diff --git a/include/Gruntz/ConMgr.h b/include/Gruntz/ConMgr.h
--- a/include/Gruntz/ConMgr.h
+++ b/include/Gruntz/ConMgr.h
@@ -30,6 +30,13 @@ public:
         m_resendDelay = 0;
     }
 
+    b32 Init(const char* name, unsigned long cmdDelay, unsigned long resendDelay) {
+        m_name = name;
+        m_cmdDelay = cmdDelay;
+        m_resendDelay = resendDelay;
+        return true;
+    }
+
     RVA(0x00038120, 0x1d)
     CString GetName() {
         return m_name;
diff --git a/src/Gruntz/ConMgr.cpp b/src/Gruntz/ConMgr.cpp
--- a/src/Gruntz/ConMgr.cpp
+++ b/src/Gruntz/ConMgr.cpp
@@ -58,9 +58,10 @@ void CConMgr::Term() {
 RVA(0x00037a70, 0x9a)
 CConInfo* CConMgr::AddCon(const char* name, unsigned long cmdDelay, unsigned long resendDelay) {
     CConInfo* node = new CConInfo;
-    node->m_name = name;
-    node->m_cmdDelay = cmdDelay;
-    node->m_resendDelay = resendDelay;
+    if (!node->Init(name, cmdDelay, resendDelay)) {
+        delete node;
+        return NULL;
+    }
     m_list.AddTail(node);
     return node;
 }
```

## 6. Two more locals in `StartUpPrompt` (`startupprompt`)

Exact too, but the unwind funclet of the wait cursor addresses `[ebp-1d4h]` in
retail and `[ebp-1cch]` in ours. The object has no data, so it keeps its
provisional home, behind all locals in front of it
([rule](../../../docs/vc5/patterns/untouched-object-home-shows-local-name-order.md)).
Retail has eight bytes more in front: two more locals of four bytes in the
loop or outside it. `result` (bucket 0) and `bFound` (bucket 1) with the cursor
named `cursor` (bucket 3, as in the two functions that prove it) give retail's
byte. Which two locals they were is not proven.

```diff
diff --git a/src/Gruntz/StartUpPrompt.cpp b/src/Gruntz/StartUpPrompt.cpp
--- a/src/Gruntz/StartUpPrompt.cpp
+++ b/src/Gruntz/StartUpPrompt.cpp
@@ -43,11 +43,13 @@ b32 StartUpPrompt(HWND hWnd) {
             if (!LoadStringA(g_appResHandle, IDS_GAME_TITLE, szCaption, 62)) {
                 strcpy(szCaption, "Gruntz");
             }
-            if (MessageBoxA(hWnd, szText, szCaption, MB_OKCANCEL | MB_ICONEXCLAMATION) != IDOK) {
+            i32 result = MessageBoxA(hWnd, szText, szCaption, MB_OKCANCEL | MB_ICONEXCLAMATION);
+            if (result != IDOK) {
                 break;
             }
-            CWaitCursor wait;
-            if (CD_ExistGame()) {
+            CWaitCursor cursor;
+            b32 bFound = CD_ExistGame();
+            if (bFound) {
                 return true;
             }
             Sleep(1000);
```

## 7. Members defined in another place: eight `order` rows fewer

Each `order` row of `link-marks.tsv` that names a function says where its body
stood. Read with `gruntz walls inline-trace <unit> --order`, a few were turned
into source edits to try the reading. Each edit took its rows away, 55 rows
became 47, and no MAX fell. (The rows of type records change by a few with any
header edit and say nothing.)

- `CGruntzApp::OnCommand` is an ordinary function of `GruntzApp.cpp` between
  `OnCreateGameManager` and `ShowError`, not a member defined in the class.
- `Term`, `GetType` and `Free` of `CGruntzSingleCommand` and
  `CGruntzMultiCommand` and `CGruntzCommand::Term` are defined in the class
  bodies: retail has them in front of the deleting destructors.
- The constructors of `CGruntHealthSprite` and `CProjectile` stand in front of
  `GetUserClassType` in their classes.
- `CGameMgr::IsValid` and `OnCommand` are defined in the class, in `Wap32.h`, and
  not in `GruntzMgr.cpp`. They stand between the destructor and the deleting
  destructor. Two rows become two others: see below.
- `CInitLevel`'s constructor is defined in the class: retail writes it behind the
  first initialiser that calls it.

```diff
diff --git a/include/Gruntz/GruntHealthSprite.h b/include/Gruntz/GruntHealthSprite.h
--- a/include/Gruntz/GruntHealthSprite.h
+++ b/include/Gruntz/GruntHealthSprite.h
@@ -16,6 +16,8 @@ class CGruntHealthSprite : public CUserLogic, public CWapX {
 public:
     static CActReg m_stateMap;
     virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
+    RVA(0x00011ef0, 0x4b)
+    CGruntHealthSprite() {}
     RVA(0x00011f60, 0x6)
     virtual unsigned long GetUserClassType() OVERRIDE {
         return LOGIC_GRUNTHEALTHSPRITE;
@@ -30,8 +32,6 @@ protected:
     virtual i32 GetValue(CGrunt* grunt);
 
 public:
-    RVA(0x00011ef0, 0x4b)
-    CGruntHealthSprite() {}
     CGruntHealthSprite(CDynamic* obj);
 
     GruntIdentity m_gruntIdentity;
diff --git a/include/Gruntz/GruntzApp.h b/include/Gruntz/GruntzApp.h
--- a/include/Gruntz/GruntzApp.h
+++ b/include/Gruntz/GruntzApp.h
@@ -25,10 +25,7 @@ public:
     ) OVERRIDE;
     virtual void ShowError() OVERRIDE;
 
-    RVA(0x00080aa0, 0x5)
-    virtual b32 OnCommand(u16 notifyCode, u32 cmdId, long lParam) OVERRIDE {
-        return false;
-    }
+    virtual b32 OnCommand(u16 notifyCode, u32 cmdId, long lParam) OVERRIDE;
 
     void DisplayMessage(const char* msg, HWND hParent);
     virtual CGameMgr* OnCreateGameManager() OVERRIDE;
diff --git a/include/Gruntz/GruntzCommand.h b/include/Gruntz/GruntzCommand.h
--- a/include/Gruntz/GruntzCommand.h
+++ b/include/Gruntz/GruntzCommand.h
@@ -55,7 +55,10 @@ public:
         u16 targetXOrPlayerIndex,
         u16 targetYOrUnitIndex
     );
-    virtual b32 Term();
+    RVA(0x00024310, 0x6)
+    virtual b32 Term() {
+        return true;
+    }
 
     virtual u8 GetType() = 0;
 
@@ -86,12 +89,21 @@ public:
     virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
     virtual b32 Save(CArchiver* s) OVERRIDE;
     virtual b32 Load(CArchiver* s) OVERRIDE;
-    virtual b32 Term() OVERRIDE;
-    virtual u8 GetType() OVERRIDE;
+    RVA(0x00024260, 0x6)
+    virtual b32 Term() OVERRIDE {
+        return true;
+    }
+    RVA(0x00024280, 0x3)
+    virtual u8 GetType() OVERRIDE {
+        return IDX(COMMAND_RECORD_SINGLE);
+    }
     virtual unsigned long In(u8* data, unsigned long length) OVERRIDE;
     virtual unsigned long Out(u8* data, unsigned long capacity) OVERRIDE;
     virtual b32 Process(CPlay* play) OVERRIDE;
-    virtual void Free() OVERRIDE;
+    RVA(0x000242a0, 0xc)
+    virtual void Free() OVERRIDE {
+        s_freeList.AddHead(this);
+    }
     static CGruntzSingleCommand* GetFreeCommand();
     static void FreeAll();
 
@@ -115,12 +127,21 @@ public:
     virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
     virtual b32 Save(CArchiver* s) OVERRIDE;
     virtual b32 Load(CArchiver* s) OVERRIDE;
-    virtual b32 Term() OVERRIDE;
-    virtual u8 GetType() OVERRIDE;
+    RVA(0x000243a0, 0x6)
+    virtual b32 Term() OVERRIDE {
+        return true;
+    }
+    RVA(0x000243c0, 0x3)
+    virtual u8 GetType() OVERRIDE {
+        return IDX(COMMAND_RECORD_MULTI);
+    }
     virtual unsigned long In(u8* data, unsigned long length) OVERRIDE;
     virtual unsigned long Out(u8* data, unsigned long capacity) OVERRIDE;
     virtual b32 Process(CPlay* play) OVERRIDE;
-    virtual void Free() OVERRIDE;
+    RVA(0x000243e0, 0xc)
+    virtual void Free() OVERRIDE {
+        s_freeList.AddHead(this);
+    }
     static CGruntzMultiCommand* GetFreeCommand();
     static void FreeAll();
 
diff --git a/include/Gruntz/InitLevel.h b/include/Gruntz/InitLevel.h
--- a/include/Gruntz/InitLevel.h
+++ b/include/Gruntz/InitLevel.h
@@ -16,7 +16,10 @@ GZ_ENUM_CONST_END(ObjectKeyPrefix)
 
 class CInitLevel {
 public:
-    CInitLevel();
+    RVA(0x00099ba0, 0x29)
+    CInitLevel() {
+        m_currentLevelIndex = 0;
+    }
     ~CInitLevel();
 
     b32 Init(i32 index);
diff --git a/include/Gruntz/Projectile.h b/include/Gruntz/Projectile.h
--- a/include/Gruntz/Projectile.h
+++ b/include/Gruntz/Projectile.h
@@ -16,12 +16,12 @@ class CProjectile : public CMovingLogic, public CWapX {
 public:
     static CActReg m_stateMap;
     virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
+    RVA(0x000126e0, 0x1fc)
+    CProjectile() {}
     RVA(0x00012960, 0x6)
     virtual unsigned long GetUserClassType() OVERRIDE {
         return LOGIC_PROJECTILE;
     }
-    RVA(0x000126e0, 0x1fc)
-    CProjectile() {}
     CProjectile(CDynamic* owner);
     virtual ~CProjectile() OVERRIDE;
 
diff --git a/include/Wap32/Wap32.h b/include/Wap32/Wap32.h
--- a/include/Wap32/Wap32.h
+++ b/include/Wap32/Wap32.h
@@ -105,10 +105,16 @@ public:
     }
     virtual b32 Setup(CGameWnd* pGameWnd, char* szCmdLine);
     virtual void Term();
-    virtual b32 IsValid();
+    RVA(0x00085560, 0xb)
+    virtual b32 IsValid() {
+        return m_gameWnd != NULL;
+    }
 
     virtual b32 OnUpdate();
-    virtual b32 OnCommand(u16, u32, long);
+    RVA(0x00085580, 0x5)
+    virtual b32 OnCommand(u16, u32, long) {
+        return false;
+    }
 
     CGameWnd* const& GetGameWindow() const {
         return m_gameWnd;
diff --git a/src/Gruntz/CommandMgr.cpp b/src/Gruntz/CommandMgr.cpp
--- a/src/Gruntz/CommandMgr.cpp
+++ b/src/Gruntz/CommandMgr.cpp
@@ -429,29 +429,9 @@ CGruntzSingleCommand* CGruntzSingleCommand::GetFreeCommand() {
     return new CGruntzSingleCommand;
 }
 
-RVA(0x00024260, 0x6)
-b32 CGruntzSingleCommand::Term() {
-    return true;
-}
-
-RVA(0x00024280, 0x3)
-u8 CGruntzSingleCommand::GetType() {
-    return IDX(COMMAND_RECORD_SINGLE);
-}
-
-RVA(0x000242a0, 0xc)
-void CGruntzSingleCommand::Free() {
-    s_freeList.AddHead(this);
-}
-
 RVA_COMPGEN(0x000242c0, 0x1e, ??_GCGruntzSingleCommand@@UAEPAXI@Z)
 RVA_COMPGEN(0x000242f0, 0x7, ??1CGruntzSingleCommand@@UAE@XZ)
 
-RVA(0x00024310, 0x6)
-b32 CGruntzCommand::Term() {
-    return true;
-}
-
 RVA_COMPGEN(0x00024330, 0x20, ??_GCGruntzCommand@@UAEPAXI@Z)
 
 RVA(0x00024360, 0x2b)
@@ -462,21 +442,6 @@ CGruntzMultiCommand* CGruntzMultiCommand::GetFreeCommand() {
     return new CGruntzMultiCommand;
 }
 
-RVA(0x000243a0, 0x6)
-b32 CGruntzMultiCommand::Term() {
-    return true;
-}
-
-RVA(0x000243c0, 0x3)
-u8 CGruntzMultiCommand::GetType() {
-    return IDX(COMMAND_RECORD_MULTI);
-}
-
-RVA(0x000243e0, 0xc)
-void CGruntzMultiCommand::Free() {
-    s_freeList.AddHead(this);
-}
-
 RVA_COMPGEN(0x00024400, 0x1e, ??_GCGruntzMultiCommand@@UAEPAXI@Z)
 RVA_COMPGEN(0x00024430, 0x7, ??1CGruntzMultiCommand@@UAE@XZ)
 
diff --git a/src/Gruntz/GruntzApp.cpp b/src/Gruntz/GruntzApp.cpp
--- a/src/Gruntz/GruntzApp.cpp
+++ b/src/Gruntz/GruntzApp.cpp
@@ -69,6 +69,11 @@ CGameMgr* CGruntzApp::OnCreateGameManager() {
     return new CGruntzMgr;
 }
 
+RVA(0x00080aa0, 0x5)
+b32 CGruntzApp::OnCommand(u16 notifyCode, u32 cmdId, long lParam) {
+    return false;
+}
+
 RVA(0x00080ac0, 0xf3)
 void CGruntzApp::ShowError() {
     i32 id = m_errorCode;
diff --git a/src/Gruntz/GruntzMgr.cpp b/src/Gruntz/GruntzMgr.cpp
--- a/src/Gruntz/GruntzMgr.cpp
+++ b/src/Gruntz/GruntzMgr.cpp
@@ -887,16 +887,6 @@ CString CGruntzMgr::GetRezPath() {
 
 RVA_COMPGEN(0x00085540, 0xb, ??1CGameMgr@@UAE@XZ)
 
-RVA(0x00085560, 0xb)
-b32 CGameMgr::IsValid() {
-    return m_gameWnd != NULL;
-}
-
-RVA(0x00085580, 0x5)
-b32 CGameMgr::OnCommand(u16, u32, long) {
-    return false;
-}
-
 RVA_COMPGEN(0x000855a0, 0x24, ??_GCGameMgr@@UAEPAXI@Z)
 
 RVA(0x000855e0, 0x448)
diff --git a/src/Gruntz/InitLevel.cpp b/src/Gruntz/InitLevel.cpp
--- a/src/Gruntz/InitLevel.cpp
+++ b/src/Gruntz/InitLevel.cpp
@@ -34,11 +34,6 @@ RVA_DYNINIT(0x00099c00, 0xa, g_initLevel)
 DATA(0x002459b0)
 CInitLevel g_initLevel;
 
-RVA(0x00099ba0, 0x29)
-CInitLevel::CInitLevel() {
-    m_currentLevelIndex = 0;
-}
-
 RVA(0x00099c20, 0x5f)
 CInitLevel::~CInitLevel() {
     Clear();
```

## 8. The other `order` rows that name a function

What each says, by the rule of
[comdat-order.md](../../../docs/vc5/comdat-order.md#functions-the-first-one-needed-in-the-order-of-the-bodies):
of the functions that are needed the one whose body comes first is written
next. Nothing here was edited.

| unit | function | what retail's place says |
| :-- | :-- | :-- |
| `serialobjectfactory` | `CGruntDirectionData` constructor | defined in front of the destructor |
| | `CTileTrigger`, all members | the class is not in the prelude: its bodies stand between `CTileTriggerSwitch`'s and `CBrickz`'s, so it is defined in a header between the two, constructor first |
| | `CMotionMgr`, `CUserLogic` constructors | `MotionMgr.h` stands in front of `UserLogic.h` in the prelude |
| | `CMovingLogic` | constructor, `GetUserClassType` and a written destructor in the class body, in this order; `FinalizeStep` behind the class |
| `battlezdlg` | `CWnd::OnPaint`, `BeginModalState`, `EndModalState` | the next section |
| `chatmgr` | `CPen::~CPen` | the next section |
| `compconai` | `CUserLogic::GetScreenPos`, `CGrunt::IsAtSavedScreenPos` | inline members from a header near the front of the unit: bodies between 16 and 55 KB, neither in the prelude nor in `CompConAI.cpp` |
| | `CMapMgr::Clip` | `HandleUnitContact` (below 100) is the first function that calls it out of line; in ours only `RouteToNearbyPickup` does. Goes with that function |
| | `CPlane::Align`, `CDynamicMgr::NextSpriteChild` | behind the template instances of the unit, in front of `_zdvec::get`: inline members of the prelude's headers |
| `creditsstate` | `CArray<PLAYLISTINFOSTRUCT *>` | instantiated in front of `CVirtPage::Copy`, which is therefore an inline member from the prelude and not a function of `CreditsState.cpp` |
| `grunt` | `PlaySelectionVoice` | in front of `CSprite::SetAni`, which the prelude has 1,889 bytes too early for it |
| | `CMotionMgr` members | as above: `MotionMgr.h` in front of `UserLogic.h` |
| | `CTimer::Archive` | behind the prelude's functions: defined in the prelude, behind `CUserLogic`, and not in a header of the unit |
| `gruntbehavior` | `SetExit`, `Exit` ... | `CGrunt::Exit` to `FinishActiveAction` is one block that the vcall thunk moves; goes with change 1 or stays as the thunk's row |
| | `PtInRect` | behind `CWapX::SetAni`: a function of the prelude's last headers, not of `Globals.h` read by the unit |
| `gruntmgr` | `Coord::Coord(int, int)` | not in the prelude: in front of `CMapMgr::CellFlagsAt` |
| | `IsCellPassable` | in front of `CGruntzMgr::GetMapMgr`: its header is read in front of `GruntzMgr.h` |
| | `CMapMgr::ComputeCellFlags` | in front of `CPlane::SetValue`: `MapMgr`'s header in front of `Plane.h` |
| `gruntzmapmgr` | the block to `Archive` | `CWorldMgr::LookupTile` stands behind it: inline in the prelude, not in a header of the unit |
| `gruntzmgr` | the default constructor closure of `CPtrList` | an inline body between `CMapMgr::IsCellClear` and `CGruntzMapMgr::Term` is the first to make an array of lists |
| | `CSaveMgr`, `CCommandMgr`, `CGruntMgr` destructors | in front of `CGruntzMapMgr`'s: `GruntzMapMgr.h` is read behind `GruntMgr.h` and in front of `VoiceMgr.h` |
| | `CMidiMgr::~CMidiMgr` | behind `CDirectInputMgr`'s: `MidiMgr.h` is read behind `DinMgr2.h` |
| | `CRect::SetRect`, `CRgn` | the next section |
| | `CPlay` | destructor, `GetType`, `UnusedPlayQuery`, `GetGameFrameNumber`, `OnMouseMove` in the class body in this order |
| `multi` | `CNetMgr` destructors | `~CNetMgr` is inline in `NetMgr.h` and not a function of `Multi.cpp` |
| | `GetSessionName` | inline in `Multi.h`, in front of `GetPlayerName` |
| `play` | `CTriggerMgr::~CTriggerMgr` | `TriggerMgr.h` in front of `GruntzStatusBar.h` |
| | `CImage` | `IsValid`, `GetType`, `FlipHorizontal` and `FlipBoth` are defined in the class body (the deleting destructor follows them) |
| `dynamic` | `CLogic` deleting destructor | the header has no inline constructor of the class: the first body that stores the vtable is `~CLogic` in `Dynamic.cpp`, and the deleting destructor stands with it |
| `wap` | 50 members from `CWapObj` to `CAniMgr` | `CArchiver` stands behind them in the unit's headers, in ours in front |
| `dynamicmgr`, `aniadvancecursor` | | `AniFrameRecord.h` and the inline half of `CAniAdvanceCursor` behind `RenderState.h` and `Dynamic.h`; `CAniFrameRecord` in front of `CImageSet` |
| `worldmgr` | `CWorldMgr`'s inline members | in front of the tile image sets': `WorldMgr.h` in front of `ImageSets.h` |
| `plane` | `CWwdGridIter`, `CPlane` | `~CWwdGridIter` in the class body; `CPlane`'s three members behind `CWwdSpatialMgr` |
| `wwdgrid` | `CLTList<WwdRegion>` | constructor and destructor behind everything else: instantiated at the end of the file, from a header of templates whose bodies stand outside the class |
| `zbitsetctdt`, `netmgr` | one literal each | the literal is used in front of the first thing defined: `" ,-"` by the constructor in front of `defcap`, the file's name by a macro in front of the first function |

## 9. How long were the original files?

Retail's place of a function from the precompiled header says how many bytes
of bodies stood in front of it in the unit, not how many lines
([measured](../../../docs/vc5/comdat-order.md#behind-a-precompiled-header-two-streams-one-comparison)):
a line number costs 4 bytes more from line 128 on, and blank lines on top of a
unit move its functions by 278 bytes in the median and 750 at most.

The rows that name a function of MFC's own headers bound the bytes firmly, for
those headers stand first in any prelude:

| unit | retail has | in front of | ours has in front | retail at least | missing | all lines can give |
| :-- | :-- | :-- | --: | --: | --: | --: |
| `battlezdlg` | `CWnd::OnPaint` (129,815) | the constructor | 83,840 | 129,815 | 45,975 | 322 |
| `battlezdlg` | `CWnd::EndModalState` (139,002) | the deleting destructor | 84,205 | 139,002 | 54,797 | 322 |
| `chatmgr` | `CPen::~CPen` (67,712) | `RenderInputText` | 17,646 | 67,712 | 50,066 | 240 |
| `gruntzmgr` | `CRgn::~CRgn` (77,172) | `CState::~CState`, in a header | 36,958 | 77,172 | 40,214 | 242 |

So no row is evidence about the length of a file: no number of comment and
blank lines comes near. Of all rows that name a function of the prelude the
nearest is `PlaySelectionVoice` in `grunt`, 1,889 bytes away with 242 that lines
can give, and there ours has too much in front. What is missing is 40 to 55 KB of inline bodies in the
headers these three units read behind the prelude, some thousand one-line
members' worth, and it is the same amount in all of them. Two things can be:
headers that we keep in the prelude were read by the units (what stands behind
MFC's headers in our prelude takes some 115 KB), or a header they all read had
more inline code. The rows of change 8 that take `CTileTrigger`, `Coord` and the grunt accessors out of the
prelude speak for the first.

The rows of the other units compare with functions of our own headers in the
prelude, whose offsets depend on what the prelude holds. They say order, not
bytes.

## 10. Zero initialisers (`imagepolyclip`, a matching lane's unit)

`s_leftEdge`, `s_clipOdd`, `s_clipEven` and `s_rightEdge` stand among the
initialised scalars in the order of the definitions, which an uninitialised
variable never does. With `= {0}` their four `bss` rows go.

```diff
diff --git a/src/DDrawMgr/ImagePolyClip.cpp b/src/DDrawMgr/ImagePolyClip.cpp
--- a/src/DDrawMgr/ImagePolyClip.cpp
+++ b/src/DDrawMgr/ImagePolyClip.cpp
@@ -20,7 +20,7 @@ static i32 s_texU = 0;
 DATA(0x002856f4)
 static i32 s_texV = 0;
 DATA(0x002856f8)
-static ClipVtx s_leftEdge[RASTER_ROW_COUNT];
+static ClipVtx s_leftEdge[RASTER_ROW_COUNT] = {0};
 DATA(0x002a16f8)
 static i16* s_texBase = NULL;
 DATA(0x002a16fc)
@@ -28,13 +28,13 @@ static i32 s_texUStep = 0;
 DATA(0x002a1700)
 static i32 s_texVStep = 0;
 DATA(0x002a1708)
-static ClipVtx s_clipOdd[CLIP_VERTEX_CAPACITY];
+static ClipVtx s_clipOdd[CLIP_VERTEX_CAPACITY] = {0};
 DATA(0x002a21f8)
-static ClipVtx s_clipEven[CLIP_VERTEX_CAPACITY];
+static ClipVtx s_clipEven[CLIP_VERTEX_CAPACITY] = {0};
 DATA(0x002a2ce8)
 static u8* s_destRow = NULL;
 DATA(0x002a2cf0)
-static ClipVtx s_rightEdge[RASTER_ROW_COUNT];
+static ClipVtx s_rightEdge[RASTER_ROW_COUNT] = {0};
 DATA(0x002becf0)
 static i32 s_texVMask = 0;
 DATA(0x002becf4)
```

## 11. Ten objects that leave nothing (the last byte)

Retail's link had 1,057 objects without a compiler's signature, ours 1,047.

- Three are aliases of `OLDNAMES.LIB`, one each for `getcwd`, `filelength` and
  `stat`, if the sources spell them so; ours have `_getcwd`
  (`battlezdlgcustom`, `customworlddialog`, `fecmgr`), `_filelength` (`dsndmgr`) and
  `_stat` (`rezmgr`). No other underscored name of ours has an alias, and the order
  in which members arrive allows either spelling. One of the files is enough for
  each name.
- Seven are not explained. They leave no byte and ask no library for anything:
  source files of the game whose functions are all inline or unused, or a
  library's `stdafx.obj`.

## 12. Storage nobody reads

The 43 `room` rows are of two kinds.

- **Behind the last variable of 25 objects: a second uninitialised section.**
  What retail has there fits no length of a longer last variable (an object's
  free fifth would grow with it). It fits, to the byte, a piece of its own behind
  the object's `.bss` and its free fifth, 8-aligned: 128 bytes in `attract`, `battlezswitchstep`, `checkpointdlg`, `edit_rects`,
  `gruntbehavior`, `gruntcombat`, `gruntzmapmgr`, `hazardlogic`, `multi`,
  `multihelpdlg`, `multiplayer`, `objectdropper`, `play`, `playerslot` and
  `winapicdrom`; 24 or 32 bytes in `battlezdlg`, `chatbox`, `commandmgr`,
  `config_audio`, `fortresslogic`, `gruntbehavior`, `gruntmgr`, `gruntzmgr`, `multi`,
  `multidialogs`, `multiplayer`, `multistartdlg`, `play`, `playassetload` and
  `playerslot`. Of the 14 units that include `Multi.h` ten are in the second
  list, so that one comes from a header of the network game. cl writes such a
  section for an uninitialised thing that is a COMDAT: a `static` with a zero
  initialiser in an inline function. But the linker keeps one copy of a COMDAT,
  and retail has one in every object. None of sixteen forms tried gives a second
  section that is not a COMDAT, so what it was is open. With a free fifth of its
  own the contents would be 104, 24 and 20 bytes.
- **Inside the walk: unused statics.** 4,096 bytes behind `g_chatMessage`
  (four more packets of its size), 1,279 behind `NetLobby::g_sessionFlag`, 1,028
  and 1,161 in `multimgr`, 1,088 in `multiplayer`, 68 behind
  `g_staticSampleBytes`, and the single words behind `g_cfgWord`,
  `g_disableAudio`, `g_connectMulti`, `g_backView`, `g_sfDevice`, `g_pApp`,
  `s_minScrollSpeed` and `zMinErr::ef`. The word-sized ones can be a variable of
  eight bytes that only its first half is read of. No row shows a length of ours
  that is wrong: nothing of ours is longer than retail's, and no array with a
  known element size gets a whole number of elements.

## 13. Names of uninitialised variables

Of the 133 `bss` rows 58 are names, 43 rooms, 28 guard bytes (the number of
declarations in front) and 4 the initialisers of change 10. The names were searched
before ([bss-order-names.md](../../../docs/todos/cleanup-proposals/bss-order-names.md));
new here, all leads:

| ours | fits | window | chance | tries |
| :-- | :-- | :-- | --: | --: |
| `g_battlezWandUseChanceDenominator` | `g_nWandUseChance` (985) | 915..1023 | 11% | 11 in that style |
| `g_battlezClaimTargetCol`, `...Row` | `g_nClaimTileCol` (741), `g_nClaimTileRow` (1016); `g_nTileCol` (641), `g_nTileRow` (902) | 424..1023, rising, in front of the wand's | 17% | 15 |
| `g_battlezClaimSearchActive` | `g_bSearching` (270), `g_bClaimActive` (137) | 87..385 | 29% | 15 |
| `g_curPlayer` | `s_nCurPlayer` (149); `g_nCurPlayer` does not fit | 87..385 | 29% | 2 |
| `g_screenShakeEndTime` | `s_nScreenShakeEnd` (641), `s_dwScreenShakeEndTime` (631) | 424..661 | 23% | 12 |
| `g_serialCounter` | `s_nSyncCount` (810), `s_nSerialCounter` (851) | 575..1023 | 44% | 11 |

`g_nClaimTileRow` (1016) and `g_nWandUseChance` (985) exclude each other:
the wand's variable stands behind the row's.
