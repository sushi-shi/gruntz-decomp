#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/WinMain.h>

#include <ComOutRef.h>
#include <Enums.h>
#include <Gruntz/AdvancedOptions.h>
#include <Gruntz/GruntzApp.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/StartUpPrompt.h>
#include <Gruntz/Utils.h>
#include <Utils/AsyncKeyState.h>
#include <Utils/DebugTiming.h>
#include <Wap32/Wap32.h>

#include <stdio.h>
#include <string.h>

DATA(0x00251600)
CGruntzApp* g_pApp = NULL;
DATA(0x00251608)
i32 g_versionMajor = 0;
DATA(0x0025160c)
i32 g_versionMid = 0;
DATA(0x00251610)
i32 g_versionMinor = 0;
DATA(0x00251614)
i32 g_buildNumber = 0;
DATA(0x00251618)
HINSTANCE g_appResHandle = NULL;

RVA(0x0011c860, 0x327)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    char szModulePath[256];

    if (GetModuleFileNameA(NULL, szModulePath, 254) > 0 && ExistProcess(szModulePath, 2)) {
        HWND hPrev = FindWindowA("GruntzClass", "Gruntz");
        if (hPrev != NULL) {
            if (IsIconic(hPrev)) {
                SendMessageA(hPrev, WM_SYSCOMMAND, SC_RESTORE, 0);
            }
            if (lpCmdLine != NULL && strstr(lpCmdLine, "LOBBYLAUNCH") != NULL) {
                PostMessageA(hPrev, WM_COMMAND, IDX(CMD_LOBBY_RESET), 0);
            }
        }
        return 0;
    }

    DWORD dwSize = GetFileVersionInfoSizeA(szModulePath, NULL);
    u8* pInfo = new u8[dwSize];
    GetFileVersionInfoA(szModulePath, 0, dwSize, pInfo);
    char* pValue;
    UINT uLen;
    VerQueryValueA(pInfo, "\\StringFileInfo\\040904B0\\FileVersion", PtrOut(&pValue), &uLen);
    sscanf(
        pValue,
        "%d, %d, %d, %d",
        &g_versionMajor,
        &g_versionMid,
        &g_versionMinor,
        &g_buildNumber
    );
    delete[] pInfo;

    if (!StartUpPrompt(NULL)) {
        return 0;
    }

    g_pApp = new CGruntzApp;
    if (g_pApp == NULL) {
        return 0;
    }

    g_appResHandle = hInstance;
    b32 bAdvanced = false;
    ActiveWait(100);
    if (GetAsyncKeyState(VK_CONTROL) & ASYNC_KEYSTATE_DOWN) {
        bAdvanced = true;
    }
    if (GetAsyncKeyState(VK_SHIFT) & ASYNC_KEYSTATE_DOWN) {
        bAdvanced = true;
    }
    if (GetAsyncKeyState(VK_HOME) & ASYNC_KEYSTATE_DOWN) {
        bAdvanced = true;
    }

    if (lpCmdLine != NULL) {
        if (strstr(lpCmdLine, "advanced") != NULL) {
            bAdvanced = true;
        }
        if (strstr(lpCmdLine, "optionz") != NULL) {
            bAdvanced = true;
        }
        if (strstr(lpCmdLine, "ADVANCED") != NULL) {
            bAdvanced = true;
        }
        if (strstr(lpCmdLine, "OPTIONZ") != NULL) {
            bAdvanced = true;
        }
        if (strstr(lpCmdLine, "ADV") != NULL) {
            bAdvanced = true;
        }
        if (strstr(lpCmdLine, "adv") != NULL) {
            bAdvanced = true;
        }
    }

    if (bAdvanced) {
        int nDlgResult =
            DialogBoxA(g_appResHandle, "CONFIG_ADVANCED", NULL, AdvancedOptionsDialogProc);
        if (nDlgResult == 0) {
            if (g_pApp != NULL) {
                delete g_pApp;
            }
            g_pApp = NULL;
            return 0;
        }
    }

    if (!g_pApp->Init(
            hInstance,
            "Gruntz",
            "Gruntz",
            lpCmdLine,
            IDX(GAME_WINDOW_FLAGS_NONE),
            CW_USEDEFAULT,
            CW_USEDEFAULT
        )) {
        if (g_pApp != NULL) {
            delete g_pApp;
        }
        g_pApp = NULL;
        return 0;
    }

    int rc = g_pApp->RunMessageLoop();
    if (g_pApp != NULL) {
        delete g_pApp;
    }
    g_pApp = NULL;
    return rc;
}
