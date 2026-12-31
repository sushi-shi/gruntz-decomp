#include <StdAfx.h>

#include <rva.h>

#include <Wap32/GameApp.h>

#include <SafeDelete.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Wap32.h>

#include <stdio.h>
#include <string.h>

DATA(0x00253c6c)
i32 g_gameAppInstanceCount = 0;
DATA(0x00253c70)
i32 g_gameAppNowMs = 0;
DATA(0x00253c74)
i32 g_gameAppFrameDeltaMs = 0;
DATA(0x00253c78)
i32 g_framePacingEpochMs = 0;
DATA(0x00253c7c)
i32 g_gameAppTimerRemainingMs = 0;
DATA(0x00253c80)
i32 g_gameAppTimerPeriodMs = 0;

RVA(0x0013d590, 0x3c)
CGameApp::CGameApp() {
    m_gameWnd = NULL;
    m_gameMgr = NULL;
    m_hAccel = NULL;
    m_hInstance = NULL;
    m_appActive = FALSE;
    m_errorReported = FALSE;
    m_errorCode = 0;
    m_errorDetail = 0;
    g_gameAppInstanceCount++;
}

RVA(0x0013d5d0, 0x1d3)
BOOL CGameApp::InitInstance(
    GameInfo* pGameInfo,
    WNDCLASSA* pWndClass,
    CREATESTRUCTA* pCreateStruct
) {
    HINSTANCE hInst;

    if (g_gameAppInstanceCount > 1) {
        return FALSE;
    }
    if (!pGameInfo || pGameInfo->m_size != sizeof(GameInfo)) {
        return FALSE;
    }
    if (pWndClass && (!pWndClass->lpszClassName || !*pWndClass->lpszClassName)) {
        return FALSE;
    }

    m_running = TRUE;
    m_errorReported = FALSE;
    m_errorCode = 0;
    m_errorDetail = 0;
    m_gameInfo = *pGameInfo;

    if (m_gameInfo.m_hInstance) {
        hInst = m_gameInfo.m_hInstance;
    } else if (pWndClass && pWndClass->hInstance) {
        hInst = pWndClass->hInstance;
    } else if (pCreateStruct && pCreateStruct->hInstance) {
        hInst = pCreateStruct->hInstance;
    } else {
        return FALSE;
    }
    m_hInstance = hInst;

    if (!m_gameInfo.m_szWindowClassName[0]) {
        sprintf(m_gameInfo.m_szWindowClassName, "%sClass", m_gameInfo.m_szGameIdentifier);
    }
    if (!m_gameInfo.m_szWindowName[0]) {
        sprintf(m_gameInfo.m_szWindowName, "%s", m_gameInfo.m_szGameIdentifier);
    }

    if (pWndClass) {
        m_wc = *pWndClass;
    } else {
        InitializeDefaultWindowClass();
    }

    if (pCreateStruct) {
        m_createStruct = *pCreateStruct;
    } else {
        InitializeDefaultCreateStruct();
    }

    if (!RegisterClassA(&m_wc)) {
        return FALSE;
    }

    InitializeAccelerators(m_gameInfo.m_szGameIdentifier);

    m_gameWnd = InitializeGameWindow();
    if (!m_gameWnd) {
        return FALSE;
    }

    if (!m_gameWnd->CreateAndShow(&m_createStruct, this)) {
        delete m_gameWnd;
        m_gameWnd = NULL;
        return FALSE;
    }

    m_gameMgr = InitializeGameManager();
    if (!m_gameMgr) {
        return FALSE;
    }

    if (!m_gameMgr->Run(m_gameWnd, m_gameInfo.m_szCmdLine)) {
        delete m_gameMgr;
        m_gameMgr = NULL;
        return FALSE;
    }
    return TRUE;
}

RVA(0x0013d7b0, 0x105)
BOOL CGameApp::Init(
    HINSTANCE hInstance,
    char* szWindowName,
    char* szGameIdentifier,
    char* szCmdLine,
    i32 windowClassFlags,
    i32 windowWidth,
    i32 windowHeight
) {
    GameInfo gi;

    if (!hInstance) {
        return FALSE;
    }

    memset(&gi, 0, sizeof(gi));
    gi.m_hInstance = hInstance;
    gi.m_size = sizeof(GameInfo);
    gi.m_windowClassFlags = static_cast<GameWindowFlags>(windowClassFlags);
    gi.m_windowWidth = windowWidth;
    gi.m_windowHeight = windowHeight;
    if (szWindowName) {
        strcpy(gi.m_szWindowName, szWindowName);
    }
    if (szGameIdentifier) {
        strcpy(gi.m_szGameIdentifier, szGameIdentifier);
    }
    if (szCmdLine) {
        strcpy(gi.m_szCmdLine, szCmdLine);
    }

    return InitInstance(&gi, NULL, NULL);
}

RVA(0x0013d8c0, 0x42)
void CGameApp::CloseResources() {
    if (m_hAccel) {
        DestroyAcceleratorTable(m_hAccel);
        m_hAccel = NULL;
    }
    SAFE_DELETE(m_gameMgr);
    SAFE_DELETE(m_gameWnd);
}

RVA(0x0013d910, 0x9f)
BOOL CGameApp::RunMessageLoop() {
    MSG msg;

    HWND hwnd = m_gameWnd->GetHwnd();
    if (!hwnd) {
        return FALSE;
    }

    for (;;) {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            do {
                if (msg.message == WM_QUIT) {
                    return TRUE;
                }
                if (m_hAccel && msg.hwnd == hwnd) {
                    TranslateAcceleratorA(hwnd, m_hAccel, &msg);
                }
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            } while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE));
        }
        OnIdle();
    }
}

RVA(0x0013d9b0, 0xa0)
void CGameApp::InitializeDefaultWindowClass() {

    memset(&m_wc, 0, sizeof(m_wc));

    HCURSOR hCursor = LoadCursorA(m_hInstance, m_gameInfo.m_szGameIdentifier);
    if (HAS(m_gameInfo.m_windowClassFlags, GAME_WINDOW_FLAG_WINDOWED)) {
        hCursor = LoadCursorA(NULL, IDC_ARROW);
    }

    m_wc.style = CS_DBLCLKS;
    m_wc.lpfnWndProc = GameWindowProc;
    m_wc.cbClsExtra = 0;
    m_wc.cbWndExtra = 0;
    m_wc.hInstance = m_hInstance;
    m_wc.hIcon = LoadIconA(m_hInstance, m_gameInfo.m_szGameIdentifier);
    m_wc.hCursor = hCursor;
    m_wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    m_wc.lpszMenuName = NULL;
    m_wc.lpszClassName = m_gameInfo.m_szWindowClassName;
}

RVA(0x0013da50, 0x10b)
void CGameApp::InitializeDefaultCreateStruct() {

    memset(&m_createStruct, 0, sizeof(m_createStruct));

    HMENU hMenu = NULL;
    if (HAS(m_gameInfo.m_windowClassFlags, GAME_WINDOW_FLAG_WINDOWED)) {
        hMenu = LoadMenuA(m_hInstance, m_gameInfo.m_szGameIdentifier);
    }

    i32 x, y;
    if (HAS(m_gameInfo.m_windowClassFlags, GAME_WINDOW_FLAG_WINDOWED)) {
        x = COORD_UNSET;
        y = COORD_UNSET;
    } else {
        x = 0;
        y = 0;
    }

    i32 cx, cy;
    if (HAS(m_gameInfo.m_windowClassFlags, GAME_WINDOW_FLAG_WINDOWED)) {
        cx = m_gameInfo.m_windowWidth;
        cy = m_gameInfo.m_windowHeight;
    } else {
        cx = GetSystemMetrics(SM_CXSCREEN);
        cy = GetSystemMetrics(SM_CYSCREEN);
    }

    i32 style;
    DWORD exStyle;
    if (HAS(m_gameInfo.m_windowClassFlags, GAME_WINDOW_FLAG_WINDOWED)) {
        style = WS_OVERLAPPEDWINDOW;
        exStyle = WS_EX_APPWINDOW;
        if (HAS(m_gameInfo.m_windowClassFlags, GAME_WINDOW_FLAG_FIXED_SIZE)) {
            style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        }
    } else {
        style = WS_POPUP | WS_SYSMENU;
        exStyle = WS_EX_APPWINDOW | WS_EX_TOPMOST;
    }

    m_createStruct.lpCreateParams = NULL;
    m_createStruct.hInstance = m_hInstance;
    m_createStruct.hMenu = hMenu;
    m_createStruct.hwndParent = NULL;
    m_createStruct.x = x;
    m_createStruct.y = y;
    m_createStruct.cx = cx;
    m_createStruct.cy = cy;
    m_createStruct.style = style;
    m_createStruct.lpszName = m_gameInfo.m_szWindowName;
    m_createStruct.lpszClass = m_gameInfo.m_szWindowClassName;
    m_createStruct.dwExStyle = exStyle;
}

RVA(0x0013db60, 0x57)
CGameWnd* CGameApp::InitializeGameWindow() {
    return new CGameWnd;
}

RVA(0x0013dbc0, 0x57)
CGameMgr* CGameApp::InitializeGameManager() {
    return new CGameMgr;
}

RVA(0x0013dc20, 0x49)
BOOL CGameApp::InitializeAccelerators(LPCSTR lpTable) {
    if (lpTable && *lpTable) {
        if (m_hAccel) {
            DestroyAcceleratorTable(m_hAccel);
            m_hAccel = NULL;
        }
        m_hAccel = LoadAcceleratorsA(m_hInstance, lpTable);
        return m_hAccel != NULL;
    }
    return FALSE;
}

RVA(0x0013dc70, 0x1d)
void CGameApp::OnIdle() {
    if (m_appActive && m_running) {
        m_gameMgr->PerFrameTick();
    }
}

RVA(0x0013dc90, 0x19)
void CGameApp::FreeGameManager() {
    SAFE_DELETE(m_gameMgr);
}

RVA(0x0013dcb0, 0x57)
void CGameApp::ReportError(WPARAM wParam, LPARAM lParam) {
    if (m_errorReported != FALSE) {
        return;
    }
    CGameWnd* wnd = m_gameWnd;
    m_errorReported = TRUE;
    if (wnd != NULL && wnd->m_closeGuard == FALSE) {
        PostMessageA(wnd->GetHwnd(), WM_CLOSE, 0, 0);
    }
    m_running = FALSE;
    m_errorCode = wParam;
    m_errorDetail = lParam;
}

RVA(0x0013dd10, 0x35)
CGameMgr::CGameMgr() {
    m_soundEnabled = TRUE;
    m_musicEnabled = TRUE;
    m_gameWnd = NULL;
    m_owner = NULL;
    m_frameGate = FALSE;
    m_targetFps = 0;
    ResetFpsSampleWindow(TRUE);
    ResetFrameTiming();
}

RVA(0x0013dd50, 0x54)
BOOL CGameMgr::Run(CGameWnd* pGameWnd, char* szCmdLine) {
    if (!pGameWnd) {
        return FALSE;
    }
    if (!pGameWnd->GetHwnd()) {
        return FALSE;
    }

    m_gameWnd = pGameWnd;
    m_owner = pGameWnd->m_owner;
    m_targetFps = 0;
    ResetFpsSampleWindow(TRUE);
    ResetFrameTiming();
    g_gameAppTimerPeriodMs = GAMEAPP_PERIODIC_TIMER_MS;
    g_gameAppTimerRemainingMs = GAMEAPP_PERIODIC_TIMER_MS;
    return TRUE;
}

RVA(0x0013ddb0, 0x9)
void CGameMgr::Close() {
    m_gameWnd = NULL;
    m_owner = NULL;
}

RVA(0x0013ddc0, 0xaa)
BOOL CGameMgr::PerFrameTick() {
    u32 now = timeGetTime();
    u32 delta = now - static_cast<u32>(g_gameAppNowMs);
    g_gameAppNowMs = now;
    g_gameAppFrameDeltaMs = delta;
    u32 timerRemainingMs = static_cast<u32>(g_gameAppTimerRemainingMs);
    if (timerRemainingMs == 0) {
        g_gameAppTimerRemainingMs = g_gameAppTimerPeriodMs;
    } else if (delta >= timerRemainingMs) {
        g_gameAppTimerRemainingMs = 0;
    } else {
        g_gameAppTimerRemainingMs = timerRemainingMs - delta;
    }

    if (m_targetFps > 0) {
        if (static_cast<u32>(g_framePacingEpochMs) > 0) {
            u32 elapsed = timeGetTime() - static_cast<u32>(g_framePacingEpochMs);
            if (elapsed < static_cast<u32>(m_frameBudgetMs)) {
                SpinWaitForMs(m_frameBudgetMs - elapsed);
            }
        }
        g_framePacingEpochMs = timeGetTime();
    }

    u32 count = m_fpsSampleFrameCount + 1;
    m_fpsSampleFrameCount = count;
    if (static_cast<u32>(g_gameAppNowMs) - static_cast<u32>(m_fpsSampleStartMs)
        >= GAMEAPP_FPS_SAMPLE_INTERVAL_MS) {
        m_fps = count / GAMEAPP_FPS_SAMPLE_SECONDS;
        ResetFpsSampleWindow(FALSE);
    }
    return TRUE;
}

RVA(0x0013de70, 0x26)
void CGameMgr::ResetFpsSampleWindow(BOOL reset) {
    m_fpsSampleFrameCount = 0;
    m_fpsSampleStartMs = timeGetTime();
    if (reset) {
        m_fps = GAMEAPP_FPS_UNAVAILABLE;
    }
}

RVA(0x0013dea0, 0x18)
void CGameMgr::ResetFrameTiming() {
    g_gameAppNowMs = timeGetTime();
    g_gameAppFrameDeltaMs = 0;
    g_framePacingEpochMs = 0;
}

RVA(0x0013dec0, 0x20)
void CGameMgr::SpinWaitForMs(i32 ms) {
    u32 now = timeGetTime();
    u32 end = now + static_cast<u32>(ms);
    if (now <= end) {
        do {
            now = timeGetTime();
        } while (now <= end);
    }
}

RVA(0x0013dee0, 0x1b)
void CGameMgr::SetFrameRate(i32 fps) {
    m_targetFps = fps;
    if (fps > 0) {
        m_frameBudgetMs = MILLIS_PER_SECOND / fps;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013df00, 0x25)
BOOL CGameMgr::TrySetFrameRate(i32 fps) {
    if (m_targetFps > 0) {
        SetFrameRate(0);
        return FALSE;
    }
    SetFrameRate(fps);
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013df30, 0xaf)
void WaitKeyEdge(int vk, int timeoutMs) {
    if (timeoutMs == 0) {
        while (!(GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN))
            ;
        while (GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN)
            ;
    } else {
        u32 deadline = timeGetTime() + timeoutMs;
        while (!(GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN)) {
            if (timeGetTime() > deadline) {
                return;
            }
        }
        while (GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN) {
            if (timeGetTime() > deadline) {
                return;
            }
        }
    }
}
