#ifndef WAP32_H
#define WAP32_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GruntzCommandId.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/GameApp.h>

GZ_ENUM_FORWARD(GruntzCommandId);

class CGameApp;

class CGameWnd;
extern CGameWnd* g_activeGameWnd;

class CGameWnd {
public:
    CGameWnd();

    virtual ~CGameWnd() {
        Destroy();
        g_activeGameWnd = NULL;
    }

    RVA(0x00094c40, 0x5)
    virtual b32 PreDispatchMessage(UINT, WPARAM, LPARAM) {
        return false;
    }
    RVA(0x00094c60, 0x5)
    virtual b32 HandleWindowCommand(i32, i32, i32) {
        return false;
    }

    virtual b32 OnCreate(LPARAM lParam);
    virtual b32 OnClose();
    virtual b32 OnMove(i32 x, i32 y);
    virtual b32 OnSize(WPARAM type, i32 cx, i32 cy);
    virtual b32 OnPaint();
    virtual b32 OnChar(WPARAM charCode, LPARAM keyData);
    virtual b32 OnKeyDown(WPARAM virtualKey, LPARAM keyData);
    RVA(0x00094c80, 0x5)
    virtual b32 OnKeyUp(WPARAM virtualKey, LPARAM keyData) {
        return false;
    }
    virtual b32 OnSysKeyDown(WPARAM wParam, LPARAM lParam);
    virtual b32 OnActivateApp(WPARAM wParam, LPARAM lParam);

    virtual b32 OnDestroy();
    RVA(0x00094ca0, 0x5)
    virtual b32 OnLButtonDown(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x00094cc0, 0x5)
    virtual b32 OnRButtonDown(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x00094ce0, 0x5)
    virtual b32 OnLButtonUp(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x00094d00, 0x5)
    virtual b32 OnRButtonUp(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x00094d20, 0x5)
    virtual b32 OnMouseMove(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x00094d40, 0x5)
    virtual b32 OnLButtonDblClk(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    RVA(0x00094d60, 0x5)
    virtual b32 OnRButtonDblClk(WPARAM keyFlags, i32 x, i32 y) {
        return false;
    }
    virtual b32 OnCommand(WPARAM wParam, LPARAM lParam);

    const HWND& GetHwnd() const {
        return m_hwnd;
    }

    b32 CreateAndShow(CREATESTRUCTA* pParams, CGameApp* pOwner);
    void Destroy();

    void DiscardMessages(u32 filterMsg, i32 count);

    void DiscardMessagesInRange(u32 filterMin, u32 filterMax, i32 count);

    HWND m_hwnd;
    CGameApp* m_owner;
    b32 m_closeGuard;
};

class CGameMgr;
class CGameMgr {
public:
    CGameMgr();

    virtual ~CGameMgr() {
        Close();
    }
    virtual b32 Run(CGameWnd* pGameWnd, char* szCmdLine);
    virtual void Close();
    virtual b32 IsActive();

    virtual b32 PerFrameTick();
    virtual b32 HandleCommand(i32, GruntzCommandId, i32);

    CGameWnd* const& GetGameWindow() const {
        return m_gameWnd;
    }

    void ResetFpsSampleWindow(b32 reset);
    void ResetFrameTiming();

    const b32& IsSoundEnabled() const {
        return m_soundEnabled;
    }

    b32 IsMusicEnabled() const {
        return m_musicEnabled;
    }

    b32 GetFrameGate() const {
        return m_frameGate;
    }

    b32 ToggleFrameGate() {
        m_frameGate ^= 1;
        return m_frameGate;
    }

    void SpinWaitForMs(i32 ms);
    void SetFrameRate(i32 fps);
    b32 TrySetFrameRate(i32 fps);

    CGameWnd* m_gameWnd;
    CGameApp* m_owner;
    b32 m_frameGate;
    b32 m_soundEnabled;
    b32 m_musicEnabled;
    i32 m_fps;

    i32 m_targetFps;

    i32 m_fpsSampleFrameCount;

    i32 m_fpsSampleStartMs;
    i32 m_frameBudgetMs;
};

GZ_ENUM_FLAGS_BEGIN(GameWindowFlags, i32)
    GAME_WINDOW_FLAGS_NONE = 0,
    GAME_WINDOW_FLAG_WINDOWED = 0x1,
    GAME_WINDOW_FLAG_FIXED_SIZE = 0x2
GZ_ENUM_FLAGS_END(GameWindowFlags, i32)
GZ_ENUM_FLAGS_OPS(GameWindowFlags)

struct GameInfo {
    i32 m_size;
    GameWindowFlags m_windowClassFlags;
    HINSTANCE m_hInstance;
    char m_szCmdLine[0x80];
    char m_szGameIdentifier[0x40];
    char m_szWindowName[0x40];
    // @identity-TODO: Init copies or clears the complete GameInfo, and the window
    // class name starts after this span. No bounded title copy proves its ownership.
    char m_pad10c[0x40];
    char m_szWindowClassName[0x80];
    i32 m_windowWidth;
    i32 m_windowHeight;
};

extern i32 g_gameAppInstanceCount;

class CGameApp {
public:
    CGameApp();

    virtual ~CGameApp() {
        CloseResources();
        --g_gameAppInstanceCount;
    }

    virtual b32
    InitInstance(GameInfo* pGameInfo, WNDCLASSA* pWndClass, CREATESTRUCTA* pCreateStruct);
    virtual b32 Init(
        HINSTANCE hInstance,
        char* szWindowName,
        char* szGameIdentifier,
        char* szCmdLine,
        i32 windowClassFlags,
        i32 windowWidth,
        i32 windowHeight
    );
    RVA(0x00080d20, 0x24)
    virtual b32 InitDefault(HINSTANCE hInstance, char* szName) {
        return Init(
            hInstance,
            szName,
            szName,
            "",
            IDX(GAME_WINDOW_FLAGS_NONE),
            CW_USEDEFAULT,
            CW_USEDEFAULT
        );
    }
    virtual void CloseResources();

    RVA(0x00080d60, 0x18)
    virtual b32 HasWindowAndManager() {
        return m_gameWnd != NULL && m_gameMgr != NULL;
    }
    virtual b32 RunMessageLoop();
    virtual void ReportError(WPARAM wParam, LPARAM lParam);
    virtual void OnIdle();
    virtual void FreeGameManager();

    RVA(0x00080d90, 0x5)
    virtual b32 HandleCommand(i32, GruntzCommandId, i32) {
        return false;
    }
    virtual b32 InitializeAccelerators(LPCSTR lpTable);
    RVA(0x00080db0, 0x1)
    virtual void ShowError() {}
    virtual CGameWnd* InitializeGameWindow();
    virtual CGameMgr* InitializeGameManager();
    virtual void InitializeDefaultWindowClass();
    virtual void InitializeDefaultCreateStruct();

    static LRESULT CALLBACK GameWindowProc(HWND, UINT, WPARAM, LPARAM);

    void SetRunning(b32 running) {
        m_running = running;
    }

    CGameMgr* GetGameManager() const {
        return m_gameMgr;
    }

    CGameWnd* m_gameWnd;
    CGameMgr* m_gameMgr;
    HINSTANCE m_hInstance;
    HACCEL m_hAccel;
    GameInfo m_gameInfo;
    WNDCLASSA m_wc;
    CREATESTRUCTA m_createStruct;
    b32 m_appActive;
    b32 m_running;
    b32 m_errorReported;
    i32 m_errorCode;
    i32 m_errorDetail;
};
#endif // WAP32_H
