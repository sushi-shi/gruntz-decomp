#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzApp.h>

#include <Gruntz/ErrorStringId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzWnd.h>
#include <Gruntz/NetLobby.h>
#include <Wap32/Wap32.h>

#include <stdio.h>
#include <string.h>

typedef enum GruntzAppResId {
    IDC_ERROR_TEXT = 0x40d,
} GruntzAppResId;

DATA(0x00244ea0)
char g_errorText[256];

RVA(0x00080850, 0x12)
CGruntzApp::CGruntzApp() {}

RVA_COMPGEN(0x00080880, 0x1e, ??_GCGruntzApp@@UAEPAXI@Z)
RVA(0x000808b0, 0x60)
CGruntzApp::~CGruntzApp() {
    Term();
}

RVA(0x00080930, 0x31)
b32 CGruntzApp::Init(
    HANDLE hInstance,
    const char* szWindowName,
    const char* szGameIdentifier,
    char* szCmdLine,
    i32 windowClassFlags,
    i32 windowWidth,
    i32 windowHeight
) {
    if (!CGameApp::Init(
            hInstance,
            szWindowName,
            szGameIdentifier,
            szCmdLine,
            windowClassFlags,
            windowWidth,
            windowHeight
        )) {
        return false;
    }
    return true;
}

RVA(0x00080980, 0x5)
void CGruntzApp::Term() {
    CGameApp::Term();
}

RVA(0x000809a0, 0x57)
CGameWnd* CGruntzApp::OnCreateGameWindow() {
    return new CGruntzWnd;
}

RVA(0x00080a20, 0x5a)
CGameMgr* CGruntzApp::OnCreateGameManager() {
    return new CGruntzMgr;
}

RVA(0x00080aa0, 0x5)
b32 CGruntzApp::OnCommand(u16 notifyCode, u32 cmdId, long lParam) {
    return false;
}

RVA(0x00080ac0, 0xf3)
void CGruntzApp::ShowError() {
    i32 id = m_errorCode;
    i32 detailVal = m_errorDetail;
    if (id == 0) {
        id = IDX(IDS_DEFAULT_ERROR);
    }

    char detail[32];
    detail[0] = '\0';
    if (detailVal > 0) {
        sprintf(detail, " (%i)", detailVal);
    }

    if (LoadStringA(m_hInstance, id, g_errorText, 250) <= 0
        && LoadStringA(m_hInstance, IDX(IDS_DEFAULT_ERROR), g_errorText, 250) <= 0) {
        strcpy(g_errorText, "Unable to continue game.");
    }

    strcat(g_errorText, detail);

    while (ShowCursor(true) < 0) {
    }

    DialogBoxA(m_hInstance, "ERROR", NULL, ErrorDialogProc);
}

RVA(0x00080c00, 0x48)
void CGruntzApp::DisplayMessage(const char* msg, HWND hParent) {
    strcpy(g_errorText, msg);
    DialogBoxA(m_hInstance, "MESSAGE", hParent, ErrorDialogProc);
}

RVA(0x00080c70, 0x55)
BOOL CALLBACK CGruntzApp::ErrorDialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hWnd;

    switch (message) {
        case WM_INITDIALOG:
            SetDlgItemTextA(hWnd, IDC_ERROR_TEXT, g_errorText);
            return true;

        case WM_COMMAND:
            if (wParam == IDOK || wParam == IDCANCEL) {
                EndDialog(hWnd, 0);
                return true;
            }
            break;
    }

    return false;
}

RVA_COMPGEN(0x00080cf0, 0x12, ??1CGameApp@@UAE@XZ)
RVA_COMPGEN(0x00080dd0, 0x32, ??_GCGameApp@@UAEPAXI@Z)
