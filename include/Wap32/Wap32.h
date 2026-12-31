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
    virtual BOOL PreDispatchMessage(UINT, WPARAM, LPARAM) {
        return FALSE;
    }
    RVA(0x00094c60, 0x5)
    virtual BOOL HandleWindowCommand(i32, i32, i32) {
        return FALSE;
    }

    virtual BOOL OnCreate(LPARAM lParam);
    virtual BOOL OnClose();
    virtual BOOL OnMove(i32 x, i32 y);
    virtual BOOL OnSize(WPARAM type, i32 cx, i32 cy);
    virtual BOOL OnPaint();
    virtual BOOL OnChar(WPARAM charCode, LPARAM keyData);
    virtual BOOL OnKeyDown(WPARAM virtualKey, LPARAM keyData);
    RVA(0x00094c80, 0x5)
    virtual BOOL OnKeyUp(WPARAM virtualKey, LPARAM keyData) {
        return FALSE;
    }
    virtual BOOL OnSysKeyDown(WPARAM wParam, LPARAM lParam);
    virtual BOOL OnActivateApp(WPARAM wParam, LPARAM lParam);

    virtual BOOL OnDestroy();
    RVA(0x00094ca0, 0x5)
    virtual BOOL OnLButtonDown(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    RVA(0x00094cc0, 0x5)
    virtual BOOL OnRButtonDown(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    RVA(0x00094ce0, 0x5)
    virtual BOOL OnLButtonUp(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    RVA(0x00094d00, 0x5)
    virtual BOOL OnRButtonUp(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    RVA(0x00094d20, 0x5)
    virtual BOOL OnMouseMove(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    RVA(0x00094d40, 0x5)
    virtual BOOL OnLButtonDblClk(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    RVA(0x00094d60, 0x5)
    virtual BOOL OnRButtonDblClk(WPARAM keyFlags, i32 x, i32 y) {
        return FALSE;
    }
    virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);

    const HWND& GetHwnd() const {
        return m_hwnd;
    }

    BOOL CreateAndShow(CREATESTRUCTA* pParams, CGameApp* pOwner);
    void Destroy();

    void DiscardMessages(u32 filterMsg, i32 count);

    void DiscardMessagesInRange(u32 filterMin, u32 filterMax, i32 count);

    HWND m_hwnd;
    CGameApp* m_owner;
    BOOL m_closeGuard;
};

class CGameMgr;
class CGameMgr {
public:
    CGameMgr();

    virtual ~CGameMgr() {
        Close();
    }
    virtual BOOL Run(CGameWnd* pGameWnd, char* szCmdLine);
    virtual void Close();
    virtual BOOL IsActive();

    virtual BOOL PerFrameTick();
    virtual BOOL HandleCommand(i32, GruntzCommandId, i32);

    CGameWnd* const& GetGameWindow() const {
        return m_gameWnd;
    }

    void ResetFpsSampleWindow(BOOL reset);
    void ResetFrameTiming();

    const BOOL& IsSoundEnabled() const {
        return m_soundEnabled;
    }

    BOOL IsMusicEnabled() const {
        return m_musicEnabled;
    }

    BOOL GetFrameGate() const {
        return m_frameGate;
    }

    BOOL ToggleFrameGate() {
        m_frameGate ^= 1;
        return m_frameGate;
    }

    void SpinWaitForMs(i32 ms);
    void SetFrameRate(i32 fps);
    BOOL TrySetFrameRate(i32 fps);

    CGameWnd* m_gameWnd;
    CGameApp* m_owner;
    BOOL m_frameGate;
    BOOL m_soundEnabled;
    BOOL m_musicEnabled;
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

    virtual BOOL
    InitInstance(GameInfo* pGameInfo, WNDCLASSA* pWndClass, CREATESTRUCTA* pCreateStruct);
    virtual BOOL Init(
        HINSTANCE hInstance,
        char* szWindowName,
        char* szGameIdentifier,
        char* szCmdLine,
        i32 windowClassFlags,
        i32 windowWidth,
        i32 windowHeight
    );
    RVA(0x00080d20, 0x24)
    virtual BOOL InitDefault(HINSTANCE hInstance, char* szName) {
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
    virtual BOOL HasWindowAndManager() {
        return m_gameWnd != NULL && m_gameMgr != NULL;
    }
    virtual BOOL RunMessageLoop();
    virtual void ReportError(WPARAM wParam, LPARAM lParam);
    virtual void OnIdle();
    virtual void FreeGameManager();

    RVA(0x00080d90, 0x5)
    virtual BOOL HandleCommand(i32, GruntzCommandId, i32) {
        return FALSE;
    }
    virtual BOOL InitializeAccelerators(LPCSTR lpTable);
    RVA(0x00080db0, 0x1)
    virtual void ShowError() {}
    virtual CGameWnd* InitializeGameWindow();
    virtual CGameMgr* InitializeGameManager();
    virtual void InitializeDefaultWindowClass();
    virtual void InitializeDefaultCreateStruct();

    static LRESULT CALLBACK GameWindowProc(HWND, UINT, WPARAM, LPARAM);

    void SetRunning(BOOL running) {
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
    BOOL m_appActive;
    BOOL m_running;
    BOOL m_errorReported;
    i32 m_errorCode;
    i32 m_errorDetail;
};
#endif // WAP32_H
