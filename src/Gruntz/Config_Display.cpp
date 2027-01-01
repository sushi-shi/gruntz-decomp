#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Config_Display.h>

#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000377e0, 0x6a)
BOOL CALLBACK Config_DisplayDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            Display_FillDialog(hDlg);
            return true;
        case WM_COMMAND:
            switch (wParam) {
                case IDOK:
                    Display_ReadDialog(hDlg);
                    EndDialog(hDlg, true);
                    return true;
                case IDCANCEL:
                    EndDialog(hDlg, false);
                    return true;
            }
            break;
    }
    return false;
}

RVA(0x00037870, 0x3c)
void Display_FillDialog(HWND hDlg) {
    if (g_gameReg == NULL) {
        return;
    }
    CheckDlgButton(hDlg, 0x46f, g_gameReg->m_isHighDetail);
    CheckDlgButton(hDlg, 0x4d5, g_gameReg->IsEffectsEnabled());
}

RVA(0x000378c0, 0x40)
void Display_ReadDialog(HWND hDlg) {
    if (g_gameReg == NULL) {
        return;
    }
    g_gameReg->m_isHighDetail = IsDlgButtonChecked(hDlg, 0x46f);
    g_gameReg->SetEffectsEnabled(IsDlgButtonChecked(hDlg, 0x4d5));
}
