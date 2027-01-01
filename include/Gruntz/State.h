#ifndef GRUNTZ_GRUNTZ_CSTATE_H
#define GRUNTZ_GRUNTZ_CSTATE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/LevelArea.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap/Wap.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

class CWap;
class CRezMgr;
class CDirectDrawSurface;
class CRezDir;
class CArchiver;
class CGruntzMgr;
class CFaderMgr;
class CString;
class CMulti;

GZ_ENUM_CONST_BEGIN(CursorSaveSize)
    CURSOR_SAVE_SIZE = 64
GZ_ENUM_CONST_END(CursorSaveSize)

class CState {
public:
    CState();

    virtual ~CState() {
        CState::Term();
    }

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId);

    virtual void Term();
    RVA(0x0008c490, 0x4)
    virtual b32 IsValid() {
        return m_ready;
    }
    RVA(0x0008c4b0, 0x6)
    virtual i32 GetType() {
        return GAMESTATE_BASE;
    }
    RVA(0x0008c4d0, 0x6)
    virtual b32 OnUpdate() {
        return true;
    }
    RVA(0x0008c4f0, 0x3)
    virtual b32 OnRebuild() {
        return false;
    }
    virtual b32 OnPaint();

    virtual b32 OnRestore();
    RVA(0x0008c510, 0x8)
    virtual b32 OnEnter(i32 previousState) {
        return true;
    }
    RVA(0x0008c530, 0x8)
    virtual b32 OnExit(i32 nextState) {
        return true;
    }

    RVA(0x0008c550, 0x5)
    virtual b32 OnChar(i32 charCode, long keyData) {
        return false;
    }
    RVA(0x0008c570, 0x5)
    virtual b32 OnKeyDown(i32 virtualKey, long keyData) {
        return false;
    }
    RVA(0x0008c590, 0x5)
    virtual b32 OnKeyUp(i32 virtualKey, long keyData) {
        return false;
    }
    RVA(0x0008c5b0, 0x5)
    virtual b32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x0008c5d0, 0x5)
    virtual b32 OnLButtonUp(u16 keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x0008c5f0, 0x5)
    virtual b32 OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x0008c610, 0x5)
    virtual b32 OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x0008c630, 0x5)
    virtual b32 OnRButtonUp(u16 keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x0008c650, 0x5)
    virtual b32 OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) {
        return false;
    }

    RVA(0x0008c670, 0x5)
    virtual b32 OnMouseMove(u16 keyFlags, i32 x, i32 y) {
        return false;
    }

    RVA(0x0008c690, 0x3)
    virtual b32 OnNextLevel() {
        return false;
    }

    RVA(0x0008c6b0, 0x3)
    virtual b32 UpdateMenu() {
        return false;
    }

    virtual b32 DrawStateText(i32 x, i32 y, char* str, i32 color, i32 bkMode);

    RVA(0x0008c6d0, 0x6)
    virtual b32 Pause() {
        return true;
    }
    RVA(0x0008c6f0, 0x6)
    virtual b32 UnPause() {
        return true;
    }

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    b32 Save(CArchiver* ar);
    b32 Load(CArchiver* ar);

    void ShadeBackBuffer(i32 brightnessPercent);

    b32 LoadScreen(
        const char* titleName,
        i32 unused1,
        i32 unused2,
        i32 unused3,
        i32 unused4,
        b32 useOverlay
    );

    b32 DrawScreenTextImage(const char* name);
    b32
    DisplayScreen(const char* unusedTitleName, i32 unused1, i32 unused2, i32 unused3, i32 unused4);
    b32
    LoadAndDisplayScreen(const char* titleName, i32 unused1, i32 unused2, i32 unused3, i32 unused4);

    b32 DissolveFadeIn(
        i32 intensityPercent,
        unsigned long durationMs,
        unsigned long leadMs,
        b32 useOverlay
    );

    b32 CircleFadeOut(i32 centerX, i32 centerY, unsigned long durationMs, unsigned long leadMs);
    b32 CircleFadeIn(i32 centerX, i32 centerY, unsigned long durationMs, unsigned long leadMs);
    b32 DissolveFade(i32 intensityPercent, unsigned long durationMs, unsigned long leadMs);
    b32 DissolveFadeOut(i32 intensityPercent, unsigned long durationMs, unsigned long leadMs);

    b32 LoadPreviewImage(char* imageName, b32 present, i32 unused3, i32 unused4);

    void ShadeAndPresentScreen(i32 brightnessPercent);

    CWap* World() {
        return m_world;
    }
    CRezMgr* GetRezMgr() {
        return m_resourceArchive;
    }
    CRezDir* StateResources() {
        return m_stateResources;
    }
    CGruntzMgr* GetGameManager() {
        return m_mgr;
    }
    i32 GetLevelIndex() const {
        return m_levelIndex;
    }
    CRezDir* GetLevelResources() const {
        return m_levelResources;
    }
    void SetReturningToMenu(b32 returningToMenu) {
        m_returningToMenu = returningToMenu;
    }

    b32 IsFrontPageLost() {
        IDirectDrawSurface* surface =
            m_world->GetPageMgr()->GetFrontPage()->GetSurface()->GetDirectDrawSurface();
        return surface == NULL || surface->IsLost() != DD_OK;
    }
    LevelArea GetLevelArea() const {
        return m_levelArea;
    }
    b32 SetAssetGroupLoaded(
        const CString& resourceGroup,
        b32 loadAssets,
        b32 showLoadingText,
        class CMulti* multiplayerSession
    );

    CGruntzMgr* m_mgr;

    CRezMgr* m_resourceArchive;

    CWap* m_world;
    CFaderMgr* m_faderMgr;

    CDirectDrawSurface* m_ownedSurface0;

    CDirectDrawSurface* m_ownedSurface1;
    i32 m_levelIndex;
    LevelArea m_levelArea;

    GameStateId m_previousStateId;

    CRezDir* m_levelResources;

    CRezDir* m_stateResources;

    CRezDir* m_gruntResources;
    CRezDir* m_gameResources;
    i32 m_unusedFlag;
    b32 m_ready;
    b32 m_returningToMenu;

    i32 m_unusedIndex1;
    i32 m_unusedIndex2;

    char m_versionString[0x100];
    i32 m_unusedZero;
    i32 m_cursorX;
    i32 m_cursorY;
    i32 m_statusBarDragOffsetX;
    i32 m_statusBarDragOffsetY;

    CDirectDrawSurface* m_cursorSavedSurfaces[2];

    RECT m_cursorSavedRects[2];
    RECT m_cursorScreenRects[2];

    b32 m_cursorSavedSurfaceValid[2];
    i32 m_cursorBufferIndex;
};

inline CState::CState() {
    m_mgr = NULL;
    m_resourceArchive = NULL;
    m_world = NULL;
    m_levelResources = NULL;
    m_stateResources = NULL;
    m_ownedSurface0 = NULL;
    m_ownedSurface1 = NULL;
    m_unusedFlag = 0;
    m_ready = false;
    m_versionString[0] = 0;
    m_previousStateId = GAMESTATE_NONE;
    m_cursorSavedSurfaces[0] = NULL;
    m_cursorSavedSurfaces[1] = NULL;
    SET_RECT_XY_EXTENTS(m_cursorSavedRects[0], 0, CURSOR_SAVE_SIZE, 0, CURSOR_SAVE_SIZE);
    SET_RECT_XY_EXTENTS(m_cursorSavedRects[1], 0, CURSOR_SAVE_SIZE, 0, CURSOR_SAVE_SIZE);
    SET_RECT_XY_EXTENTS(m_cursorScreenRects[0], 0, 0, 0, 0);
    SET_RECT_XY_EXTENTS(m_cursorScreenRects[1], 0, 0, 0, 0);
    m_cursorX = 0;
    m_cursorY = 0;
}

extern b32 g_skipNextRestoreMessage;

#endif // GRUNTZ_GRUNTZ_CSTATE_H
