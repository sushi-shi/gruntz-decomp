#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/AdvancedOptions.h>

#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/WinMain.h>
#include <RegMgr/RegMgr.h>

typedef enum AdvancedDlgId {
    IDC_DISABLE_VIDEO = 0x46c,
    IDC_DISABLE_AUDIO = 0x46d,
    IDC_DISABLE_SOUND = 0x46e,
    IDC_DISABLE_MUSIC = 0x46f,
    IDC_DISABLE_MOVIE = 0x470,
    IDC_DEFAULTS = 0x426,
} AdvancedDlgId;

RVA_DYNINIT(0x0000af30, 0xa, s_registryHelper)
RVA_DYNINIT(0x0000af50, 0xb, s_registryHelper)
RVA_DYNINIT(0x0000af70, 0xe, s_registryHelper)
RVA_DYNINIT(0x0000af90, 0xa, s_registryHelper)
DATA(0x002295d8)
static CRegMgr s_registryHelper;

RVA(0x0000afb0, 0x108)
BOOL CALLBACK Mgr_AdvancedDlg(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG:
            s_registryHelper.Term();
            s_registryHelper
                .Init("Monolith Productions", "Gruntz", "1.0", NULL, HKEY_LOCAL_MACHINE, NULL);
            InitDialog(hWnd, &s_registryHelper);

            {
                HICON hIcon = LoadIconA(g_hInstance, "GRUNTZ");
                if (hIcon) {
                    SendMessageA(hWnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIcon));
                }
            }
            if (IsIconic(hWnd)) {
                ShowWindow(hWnd, SW_RESTORE);
            }
            SetForegroundWindow(hWnd);
            BringWindowToTop(hWnd);
            return true;

        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hWnd, 0);
                return true;
            }
            if (wParam == IDOK) {
                ReadDialog(hWnd, &s_registryHelper);
                EndDialog(hWnd, 1);
                return true;
            }
            if (wParam == IDC_DEFAULTS) {
                ResetDialog(hWnd);
                return true;
            }
            break;
    }

    return false;
}

RVA(0x0000b110, 0x32)
void SetRegBool(HWND hWnd, CRegMgr* reg, const char* szValueName, u32 controlId) {
    if (hWnd && szValueName && reg) {
        reg->Set(szValueName, IsDlgButtonChecked(hWnd, controlId));
    }
}

RVA(0x0000b160, 0x37)
void ResetDialog(HWND hWnd) {
    CheckDlgButton(hWnd, IDC_DISABLE_VIDEO, BST_UNCHECKED);
    CheckDlgButton(hWnd, IDC_DISABLE_AUDIO, BST_UNCHECKED);
    CheckDlgButton(hWnd, IDC_DISABLE_SOUND, BST_UNCHECKED);
    // Retail bug: IDC_DISABLE_MOVIE is left out, so the default settings keep that box as it is.
    CheckDlgButton(hWnd, IDC_DISABLE_MUSIC, BST_UNCHECKED);
}

RVA(0x0000b1b0, 0x90)
void InitDialog(HWND hWnd, CRegMgr* reg) {
    if (reg) {
        CheckDlgButton(hWnd, IDC_DISABLE_VIDEO, reg->Get("Disable Direct Video Access", 0));
        CheckDlgButton(hWnd, IDC_DISABLE_AUDIO, reg->Get("Disable Audio", 0));
        CheckDlgButton(hWnd, IDC_DISABLE_SOUND, reg->Get("Disable Sound", 0));
        CheckDlgButton(hWnd, IDC_DISABLE_MUSIC, reg->Get("Disable Music", 0));
        CheckDlgButton(hWnd, IDC_DISABLE_MOVIE, reg->Get("Disable High Quality Movie", 0));
    }
}

RVA(0x0000b270, 0x75)
void ReadDialog(HWND hWnd, CRegMgr* reg) {
    if (reg) {
        SetRegBool(hWnd, reg, "Disable Direct Video Access", IDC_DISABLE_VIDEO);
        SetRegBool(hWnd, reg, "Disable Audio", IDC_DISABLE_AUDIO);
        SetRegBool(hWnd, reg, "Disable Sound", IDC_DISABLE_SOUND);
        SetRegBool(hWnd, reg, "Disable Music", IDC_DISABLE_MUSIC);
        SetRegBool(hWnd, reg, "Disable High Quality Movie", IDC_DISABLE_MOVIE);
    }
}
