#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CustomWorldDialog.h>

#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/PortalPath.h>
#include <Gruntz/Utils.h>
#include <Gruntz/WorldMgr.h>
#include <Ints.h>
#include <Wwd/WwdFile.h>

#include <direct.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windowsx.h>

DATA(0x0022c010)
char g_mapNameBuf[512];
RVA_DYNINIT(0x0003ac10, 0xa, g_customLevelPath)
RVA_DYNINIT(0x0003ac30, 0xa, g_customLevelPath)
RVA_DYNINIT(0x0003ac50, 0xe, g_customLevelPath)
RVA_DYNINIT(0x0003ac70, 0xa, g_customLevelPath)
DATA(0x0022c25c)
CString g_customLevelPath;
RVA_DYNINIT(0x0003ac90, 0xa, g_selectedLevelName)
RVA_DYNINIT(0x0003acb0, 0xa, g_selectedLevelName)
RVA_DYNINIT(0x0003acd0, 0xe, g_selectedLevelName)
RVA_DYNINIT(0x0003acf0, 0xa, g_selectedLevelName)
DATA(0x0022c264)
CString g_selectedLevelName;
RVA_DYNINIT(0x0003ad10, 0xa, g_infoLevelName)
RVA_DYNINIT(0x0003ad30, 0xa, g_infoLevelName)
RVA_DYNINIT(0x0003ad50, 0xe, g_infoLevelName)
RVA_DYNINIT(0x0003ad70, 0xa, g_infoLevelName)
DATA(0x0022c260)
CString g_infoLevelName;
DATA(0x0022c268)
CWap* g_customWorldGameWorld = NULL;
DATA(0x0022c26c)
HWND g_customWorldParent = NULL;
DATA(0x0022c270)
HINSTANCE g_customWorldInst = NULL;
DATA(0x0022c274)
HWND g_customLevelList = NULL;

RVA(0x0003ad90, 0x97)
CString Custom_GetWorldFile(HWND parent, CString* outSource) {
    g_customLevelPath.Empty();
    if (parent == NULL) {
        parent = g_gameReg->GetGameWindow()->GetHwnd();
    }
    g_customWorldGameWorld = g_gameReg->World();
    g_customWorldParent = parent;

    g_customWorldInst = g_gameReg->m_owner->m_hInstance;
    b32 accepted = g_gameReg->DoDialog("CUSTOM_WORLD", Custom_WorldDlg, false);
    if (!accepted) {
        g_customLevelPath.Empty();
    }
    g_customWorldGameWorld = NULL;
    g_customWorldParent = NULL;
    g_customWorldInst = NULL;
    if (outSource != NULL) {
        *outSource = g_selectedLevelName;
    }
    return g_customLevelPath;
}

RVA(0x0003ae60, 0xec)
BOOL CALLBACK Custom_WorldDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    switch (msg) {
        case WM_INITDIALOG:
            g_customLevelList = GetDlgItem(hDlg, IDC_CUSTOM_WORLD_LIST);
            if (g_customLevelList) {
                InitDialog(hDlg);
            }
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDC_CUSTOM_WORLD_INFO) {
                DoInfoDialog(hDlg);
                return true;
            }
            if (wParam == IDOK) {
                ReadDialog(hDlg);
                EndDialog(hDlg, 1);
                return true;
            }
            if (g_customLevelList != NULL && reinterpret_cast<HWND>(lParam) == g_customLevelList) {
                if (HIWORD(wParam) == LBN_SELCHANGE) {
                    InitInfo(hDlg);
                    return true;
                }
                if (HIWORD(wParam) == LBN_DBLCLK) {
                    PostMessageA(hDlg, WM_COMMAND, IDOK, 0);
                    return true;
                }
            }
            break;
    }
    return false;
}

RVA(0x0003af90, 0x194)
b32 InitDialog(HWND hDlg) {
    HWND hList = GetDlgItem(hDlg, IDC_CUSTOM_WORLD_LIST);
    if (!hList) {
        return false;
    }
    ListBox_ResetContent(hList);
    if (chdir("Custom")) {
        return false;
    }
    char pattern[256];
    strcpy(pattern, "*.WWD");
    _finddata_t fd;
    i32 hFile = _findfirst(pattern, &fd);
    b32 bContinue = (hFile != -1);
    CWaitCursor cursor;
    while (bContinue) {
        char levelName[256];
        sprintf(levelName, "%s", fd.name);
        if (!g_gameReg->IsCustomBattlezLevel(levelName)) {
            i32 len = strlen(levelName);
            if (len > 4) {
                levelName[len - 4] = 0;
            }
            ListBox_AddString(hList, levelName);
        }
        if (_findnext(hFile, &fd) == -1) {
            bContinue = false;
        }
    }
    // Retail bug: the search is never closed with _findclose. Every time the dialog opens one more
    // handle stays open.
    chdir("..");
    return true;
}

static inline i32 LevelNumber(const char* levelName) {
    while (*levelName && (*levelName < '0' || *levelName > '9')) {
        levelName++;
    }
    return atoi(levelName);
}

RVA(0x0003b1a0, 0x118)
b32 InitInfo(HWND hDlg) {
    if (!GetDlgItem(hDlg, IDC_CUSTOM_WORLD_LIST)) {
        return false;
    }
    if (!ReadDialog(hDlg)) {
        return false;
    }
    char baseLevel[32];
    WwdHeader info;
    if (g_gameReg->World()->GetLevel()->IsValidWwd(g_customLevelPath, &info)) {
        sprintf(baseLevel, "%i", LevelNumber(info.m_name));
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_NAME, g_selectedLevelName);
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_AUTHOR, info.m_author);
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_BASE_LEVEL, baseLevel);
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_CREATION, info.m_birth);
    } else {
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_NAME, "Bad Level File");
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_AUTHOR, "Bad Level File");
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_BASE_LEVEL, "Bad Level File");
        SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_CREATION, "Bad Level File");
    }
    return true;
}

RVA(0x0003b310, 0x10d)
b32 ReadDialog(HWND hDlg) {
    char levelName[256];
    char directory[256];
    HWND hList = GetDlgItem(hDlg, IDC_CUSTOM_WORLD_LIST);
    if (!hList) {
        return false;
    }
    i32 sel = ListBox_GetCurSel(hList);
    if (sel == LB_ERR) {
        return false;
    }
    if (ListBox_GetText(hList, sel, levelName) == LB_ERR) {
        return false;
    }
    if (!_getcwd(directory, 254)) {
        return false;
    }
    g_customLevelPath = directory;
    g_customLevelPath += "\\Custom\\";
    g_customLevelPath += levelName;
    g_customLevelPath += ".WWD";
    if (!ExistFile(g_customLevelPath)) {
        g_customLevelPath.Empty();
        return false;
    }
    g_selectedLevelName = levelName;
    return true;
}

RVA(0x0003b470, 0x13a)
i32 Custom_GetWorldLevel(CString name) {
    char levelName[256];

    if (name.IsEmpty()) {
        return -1;
    }

    CWorldMgr* level = g_gameReg->World()->GetLevel();
    if (level == NULL) {
        return -1;
    }

    if (!level->ReadWwdHeaderName(name, levelName)) {
        return -1;
    }

    return LevelNumber(levelName);
}

RVA(0x0003b600, 0x15f)
BOOL CALLBACK Custom_WorldInfoDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG: {
            WwdHeader info;
            char baseLevel[32];
            b32 bad = true;
            if (g_customWorldGameWorld != NULL && ExistFile(g_customLevelPath)
                && g_customWorldGameWorld->GetLevel()->IsValidWwd(g_customLevelPath, &info)) {
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_NAME, g_infoLevelName);
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_AUTHOR, info.m_author);
                sprintf(baseLevel, "%i", LevelNumber(info.m_name));
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_BASE_LEVEL, baseLevel);
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_CREATION, info.m_birth);
                bad = false;
            }
            if (bad) {
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_NAME, "Bad Level File");
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_AUTHOR, "Bad Level File");
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_BASE_LEVEL, "Bad Level File");
                SetDlgItemTextA(hDlg, IDC_CUSTOM_WORLD_CREATION, "Bad Level File");
            }
            return true;
        }
        case WM_COMMAND:
            if (wParam == IDOK) {
                EndDialog(hDlg, 1);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x0003b7c0, 0x12c)
b32 DoInfoDialog(HWND hDlg) {
    char levelName[256];
    char directory[256];

    HWND hList = GetDlgItem(hDlg, IDC_CUSTOM_WORLD_LIST);
    if (!hList) {
        return false;
    }
    i32 sel = ListBox_GetCurSel(hList);
    if (sel == LB_ERR) {
        return false;
    }
    if (ListBox_GetText(hList, sel, levelName) == LB_ERR) {
        return false;
    }
    g_infoLevelName = levelName;
    if (!_getcwd(directory, 254)) {
        return false;
    }
    g_customLevelPath = directory;
    g_customLevelPath += "\\Custom\\";
    g_customLevelPath += levelName;
    g_customLevelPath += ".WWD";
    if (!ExistFile(g_customLevelPath)) {
        g_customLevelPath.Empty();
        return false;
    }
    DialogBoxA(g_customWorldInst, "CUSTOM_WORLDINFO", g_customWorldParent, Custom_WorldInfoDlg);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003b940, 0x19d)
CString BuildCustomWwdPath(CString name) {
    if (name.IsEmpty()) {
        return name;
    }
    if (strstr(name, "\\") != NULL) {
        return name;
    }
    char cwd[254];
    if (_getcwd(cwd, 254) == NULL) {
        return name;
    }
    CString orig = name;
    name = cwd;
    name += "\\CUSTOM\\";
    name += orig;
    name.MakeUpper();
    if (strstr(name, ".WWD") == NULL) {
        name += ".WWD";
    }
    return name;
}

RVA(0x0003bb50, 0x128)
CString GetMapBaseName(CString path) {
    CString result = path;
    i32 pathLength = path.GetLength();
    if (pathLength == 0) {
        return result;
    }
    if (pathLength <= 4) {
        return result;
    }
    strcpy(g_mapNameBuf, path);
    i32 length = strlen(g_mapNameBuf);
    if (length < 5) {
        return result;
    }
    g_mapNameBuf[length - 4] = 0;
    length = strlen(g_mapNameBuf);
    if (length < 1) {
        return result;
    }
    i32 i = length - 1;
    while (i >= 0) {
        if (g_mapNameBuf[i] == '\\') {
            break;
        }
        i--;
    }
    result = &g_mapNameBuf[i + 1];
    return result;
}
