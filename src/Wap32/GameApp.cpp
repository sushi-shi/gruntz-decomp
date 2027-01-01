#include <StdAfx.h>

#include <rva.h>

#include <Wap32/GameApp.h>

#include <SafeDelete.h>
#include <Wap32/Wap32.h>

#include <stdio.h>
#include <string.h>

DATA(0x00253c6c)
i32 g_gameAppInstanceCount = 0;

RVA(0x0013d590, 0x3c)
CGameApp::CGameApp() {
    m_gameWnd = NULL;
    m_gameMgr = NULL;
    m_hAccel = NULL;
    m_hInstance = NULL;
    m_appActive = false;
    m_errorReported = false;
    m_errorCode = 0;
    m_errorDetail = 0;
    g_gameAppInstanceCount++;
}

RVA(0x0013d5d0, 0x1d3)
b32 CGameApp::Init(GameInfo* pGameInfo, WNDCLASSA* pWndClass, CREATESTRUCTA* pCreateStruct) {
    HINSTANCE hInst;

    if (g_gameAppInstanceCount > 1) {
        return false;
    }
    if (!pGameInfo || pGameInfo->m_size != sizeof(GameInfo)) {
        return false;
    }
    if (pWndClass && (!pWndClass->lpszClassName || !*pWndClass->lpszClassName)) {
        return false;
    }

    m_running = true;
    m_errorReported = false;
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
        return false;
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
        return false;
    }

    InitializeAccelerators(m_gameInfo.m_szGameIdentifier);

    m_gameWnd = OnCreateGameWindow();
    if (!m_gameWnd) {
        return false;
    }

    if (!m_gameWnd->Init(&m_createStruct, this)) {
        delete m_gameWnd;
        m_gameWnd = NULL;
        return false;
    }

    m_gameMgr = OnCreateGameManager();
    if (!m_gameMgr) {
        return false;
    }

    if (!m_gameMgr->Setup(m_gameWnd, m_gameInfo.m_szCmdLine)) {
        delete m_gameMgr;
        m_gameMgr = NULL;
        return false;
    }
    return true;
}

RVA(0x0013d7b0, 0x105)
b32 CGameApp::Init(
    HANDLE hInstance,
    const char* szWindowName,
    const char* szGameIdentifier,
    char* szCmdLine,
    i32 windowClassFlags,
    i32 windowWidth,
    i32 windowHeight
) {
    GameInfo gi;

    if (!hInstance) {
        return false;
    }

    memset(&gi, 0, sizeof(gi));
    gi.m_hInstance = static_cast<HINSTANCE>(hInstance);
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
        // Retail bug: m_szCmdLine holds 128 characters and the length is not tested, so a long
        // command line runs over the rest of the block.
        strcpy(gi.m_szCmdLine, szCmdLine);
    }

    return Init(&gi, NULL, NULL);
}

RVA(0x0013d8c0, 0x42)
void CGameApp::Term() {
    if (m_hAccel) {
        DestroyAcceleratorTable(m_hAccel);
        m_hAccel = NULL;
    }
    SAFE_DELETE(m_gameMgr);
    SAFE_DELETE(m_gameWnd);
}

RVA(0x0013d910, 0x9f)
b32 CGameApp::RunMessageLoop() {
    MSG msg;

    HWND hwnd = m_gameWnd->GetHwnd();
    if (!hwnd) {
        return false;
    }

    for (;;) {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            do {
                if (msg.message == WM_QUIT) {
                    return true;
                }
                if (m_hAccel && msg.hwnd == hwnd) {
                    // Retail bug: the answer is not asked for, so a key that was an accelerator
                    // goes on to the window as well and works twice.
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
        x = CW_USEDEFAULT;
        y = CW_USEDEFAULT;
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
CGameWnd* CGameApp::OnCreateGameWindow() {
    return new CGameWnd;
}

RVA(0x0013dbc0, 0x57)
CGameMgr* CGameApp::OnCreateGameManager() {
    return new CGameMgr;
}

RVA(0x0013dc20, 0x49)
b32 CGameApp::InitializeAccelerators(LPCSTR lpTable) {
    if (lpTable && *lpTable) {
        if (m_hAccel) {
            DestroyAcceleratorTable(m_hAccel);
            m_hAccel = NULL;
        }
        m_hAccel = LoadAcceleratorsA(m_hInstance, lpTable);
        return m_hAccel != NULL;
    }
    return false;
}

RVA(0x0013dc70, 0x1d)
void CGameApp::OnIdle() {
    if (m_appActive && m_running) {
        m_gameMgr->OnUpdate();
    }
}

RVA(0x0013dc90, 0x19)
void CGameApp::FreeGameManager() {
    SAFE_DELETE(m_gameMgr);
}

RVA(0x0013dcb0, 0x57)
void CGameApp::ReportError(WPARAM errorCode, LPARAM errorDetail) {
    if (m_errorReported) {
        return;
    }
    CGameWnd* wnd = m_gameWnd;
    m_errorReported = true;
    if (wnd != NULL && !wnd->m_closeGuard) {
        PostMessageA(wnd->GetHwnd(), WM_CLOSE, 0, 0);
    }
    m_running = false;
    m_errorCode = errorCode;
    m_errorDetail = errorDetail;
}
