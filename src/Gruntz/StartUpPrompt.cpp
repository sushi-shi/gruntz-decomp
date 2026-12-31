#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/StartUpPrompt.h>

#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PathBuffer.h>
#include <Gruntz/Utils.h>
#include <Gruntz/WinAPICdRom.h>

#include <string.h>

typedef enum StartUpStringId {
    IDS_GAME_TITLE = 0x8003,
    IDS_RUN_IN_SPAWN_MODE = 0x8021,
} StartUpStringId;

DATA(0x00251618)
HINSTANCE g_appResHandle;

DATA(0x002455ec)
b32 g_cdPromptResult = false;

RVA(0x0001f9b0, 0x2d2)
b32 StartUpPrompt(HWND hWnd) {
    if (IsGruntzCDInAnyDrive()) {
        g_cdPromptResult = false;
        return true;
    }

    char szDir[GRUNTZ_PATH_BUFFER_SIZE];
    if (!GetCurrentDirectoryA(GRUNTZ_PATH_BUFFER_MAX_CHARS, szDir)) {
        return false;
    }

    CString strPath;
    CString strRez = "Gruntz.REZ";
    strPath.Format("%s\\%s", szDir, static_cast<LPCTSTR>(strRez));

    char szText[128];
    char szCaption[64];

    if (!FileExists(strPath)) {
        g_cdPromptResult = false;
        for (;;) {
            strcpy(szText, "Please insert the game CD-ROM into the drive.");
            if (!LoadStringA(g_appResHandle, IDS_GAME_TITLE, szCaption, 62)) {
                strcpy(szCaption, "Gruntz");
            }
            if (MessageBoxA(hWnd, szText, szCaption, MB_OKCANCEL | MB_ICONEXCLAMATION) != IDOK) {
                break;
            }
            CWaitCursor wait;
            if (IsGruntzCDInAnyDrive()) {
                return true;
            }
            Sleep(1000);
            if (IsGruntzCDInAnyDrive()) {
                return true;
            }
        }
    } else {
        if (!LoadStringA(g_appResHandle, IDS_RUN_IN_SPAWN_MODE, szText, 124)) {
            strcpy(szText, "Gruntz CD-ROM not found. Run in Spawn Mode?");
        }
        if (!LoadStringA(g_appResHandle, IDS_GAME_TITLE, szCaption, 62)) {
            strcpy(szCaption, "Gruntz");
        }
        if (MessageBoxA(hWnd, szText, szCaption, MB_YESNO | MB_ICONEXCLAMATION) == IDYES) {
            g_cdPromptResult = true;
            return true;
        }
    }
    return false;
}
