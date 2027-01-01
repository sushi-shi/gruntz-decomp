#ifndef GRUNTZ_GRUNTZ_CSTATE_H
#define GRUNTZ_GRUNTZ_CSTATE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/LevelArea.h>
#include <Ints.h>
#include <RectMacros.h>

class CWap;
class CRezMgr;
class CDDSurface;
class CRezDir;

class CRezDir;
class CArchiver;
class CGruntzMgr;
class CFaderMgr;
class CString;
class CMulti;

class CState {
public:
    CState();

    virtual ~CState() {
        CState::Term();
    }

    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId);

    virtual void Term();
    RVA(0x0008c490, 0x4)
    virtual i32 IsValid() {
        return m_ready;
    }
    RVA(0x0008c4b0, 0x6)
    virtual i32 GetType() {
        return GAMESTATE_BASE;
    }
    RVA(0x0008c4d0, 0x6)
    virtual i32 OnUpdate() {
        return 1;
    }
    RVA(0x0008c4f0, 0x3)
    virtual i32 OnRebuild() {
        return 0;
    }
    virtual i32 OnPaint();

    virtual i32 OnRestore();
    RVA(0x0008c510, 0x8)
    virtual i32 OnEnter(i32 previousState) {
        return 1;
    }
    RVA(0x0008c530, 0x8)
    virtual i32 OnExit(i32 nextState) {
        return 1;
    }

    RVA(0x0008c550, 0x5)
    virtual i32 OnChar(i32 charCode, long keyData) {
        return 0;
    }
    RVA(0x0008c570, 0x5)
    virtual i32 OnKeyDown(i32 virtualKey, long keyData) {
        return 0;
    }
    RVA(0x0008c590, 0x5)
    virtual i32 OnKeyUp(i32 virtualKey, long keyData) {
        return 0;
    }
    RVA(0x0008c5b0, 0x5)
    virtual i32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }
    RVA(0x0008c5d0, 0x5)
    virtual i32 OnLButtonUp(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }
    RVA(0x0008c5f0, 0x5)
    virtual i32 OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }
    RVA(0x0008c610, 0x5)
    virtual i32 OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }
    RVA(0x0008c630, 0x5)
    virtual i32 OnRButtonUp(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }
    RVA(0x0008c650, 0x5)
    virtual i32 OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }

    RVA(0x0008c670, 0x5)
    virtual i32 OnMouseMove(u16 keyFlags, i32 x, i32 y) {
        return 0;
    }

    RVA(0x0008c690, 0x3)
    virtual i32 OnNextLevel() {
        return 0;
    }

    RVA(0x0008c6b0, 0x3)
    virtual i32 UnusedStateAction() {
        return 0;
    }

    virtual i32 DrawStateText(i32 x, i32 y, char* str, i32 color, i32 bkMode);

    RVA(0x0008c6d0, 0x6)
    virtual i32 Pause() {
        return 1;
    }
    RVA(0x0008c6f0, 0x6)
    virtual i32 UnPause() {
        return 1;
    }

    i32 Save(CArchiver* ar);
    i32 Load(CArchiver* ar);

    void ShadeBackBuffer(i32 brightnessPercent);

    i32 LoadScreen(
        const char* titleName,
        i32 unused1,
        i32 unused2,
        i32 unused3,
        i32 unused4,
        b32 useOverlay
    );

    i32 DrawScreenTextImage(const char* name);
    i32
    DisplayScreen(const char* unusedTitleName, i32 unused1, i32 unused2, i32 unused3, i32 unused4);
    i32 LoadAndPresentTitlePage(
        const char* titleName,
        i32 unused1,
        i32 unused2,
        i32 unused3,
        i32 unused4
    );

    i32 FadeSineToBuffer(i32 intensityPercent, i32 durationMs, i32 leadMs, b32 useOverlay);

    i32 CircleFadeOut(i32 centerX, i32 centerY, unsigned long durationMs, unsigned long leadMs);
    i32 CircleFadeIn(i32 centerX, i32 centerY, unsigned long durationMs, unsigned long leadMs);
    i32 FadeSineToBackBuffer(i32 intensityPercent, i32 durationMs, i32 leadMs);
    i32 FadeSineToBlack(i32 intensityPercent, i32 durationMs, i32 leadMs);

    void ShadeAndPresentScreen(i32 brightnessPercent);

    CWap* World() {
        return m_world;
    }
    CRezMgr* ResourceArchive() {
        return static_cast<CRezMgr*>(m_resourceArchive);
    }
    CGruntzMgr* GetGameManager() {
        return m_mgr;
    }
    LevelArea GetLevelArea() const {
        return m_levelArea;
    }
    i32 SetAssetGroupLoaded(
        const CString& resourceGroup,
        i32 loadAssets,
        i32 showLoadingText,
        class CMulti* multiplayerSession
    );

    CGruntzMgr* m_mgr;

    CRezMgr* m_resourceArchive;

    CWap* m_world;
    CFaderMgr* m_faderMgr;

    CDDSurface* m_ownedSurface0;

    CDDSurface* m_ownedSurface1;
    i32 m_levelIndex;
    LevelArea m_levelArea;

    GameStateId m_previousStateId;

    CRezDir* m_levelResources;

    CRezDir* m_stateResources;

    CRezDir* StateResources() {
        return m_stateResources;
    }
    CRezDir* m_gruntResources;
    CRezDir* m_gameResources;
    // @identity-TODO: initialized to zero and round-tripped by HeaderRead/Write;
    // no state operation consumes its value. Keep the individual archive field.
    i32 m_reserved38;
    b32 m_ready;
    b32 m_returningToMenu;

    // @identity-TODO: LoadGameAssetNamespaces initializes both words to -1;
    // HeaderRead/Write preserve them independently, with no other consumer.
    i32 m_reserved44;
    i32 m_reserved48;

    char m_versionString[0x100];
    // @identity-TODO: zeroed by LoadGameAssetNamespaces and round-tripped after
    // the version string; no cursor operation consumes it.
    i32 m_reserved14c;
    i32 m_cursorX;
    i32 m_cursorY;
    i32 m_statusBarDragOffsetX;
    i32 m_statusBarDragOffsetY;

    CDDSurface* m_cursorSavedSurfaces[2];

    RECT m_cursorSavedRects[2];
    RECT m_cursorScreenRects[2];

    i32 m_cursorSavedSurfaceValid[2];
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
    m_reserved38 = 0;
    m_ready = false;
    m_versionString[0] = 0;
    m_previousStateId = GAMESTATE_NONE;
    m_cursorSavedSurfaces[0] = NULL;
    m_cursorSavedSurfaces[1] = NULL;
    SET_RECT_XY_EXTENTS(m_cursorSavedRects[0], 0, 0x40, 0, 0x40);
    SET_RECT_XY_EXTENTS(m_cursorSavedRects[1], 0, 0x40, 0, 0x40);
    SET_RECT_XY_EXTENTS(m_cursorScreenRects[0], 0, 0, 0, 0);
    SET_RECT_XY_EXTENTS(m_cursorScreenRects[1], 0, 0, 0, 0);
    m_cursorX = 0;
    m_cursorY = 0;
}

#endif // GRUNTZ_GRUNTZ_CSTATE_H
