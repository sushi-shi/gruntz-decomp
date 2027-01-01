#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/EditTextDlg.h>

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/ActReg.h>
#include <Ints.h>

#include <fstream.h>
#include <string.h>

DATA(0x0022c450)
i32 g_attribsLength;
DATA(0x0022c458)
char g_attribsText[0x10000];

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c990, 0x1bc)
BOOL CALLBACK Edit_AttribsDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static_cast<void>(lParam);

    switch (msg) {
        case WM_INITDIALOG: {
            ifstream in("attributez.txt", ios::nocreate | ios::binary);
            if (in.fail()) {
                EndDialog(hDlg, 1);
            } else {
                in.read(g_attribsText, sizeof(g_attribsText) - 1);
                g_attribsLength = in.gcount();
                g_attribsText[g_attribsLength] = 0;
                SetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_attribsText);
                in.close();
            }
            return true;
        }
        case WM_COMMAND:
            switch (wParam) {
                case IDOK: {
                    GetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_attribsText, sizeof(g_attribsText) - 1);
                    ofstream out("Attributez.txt", ios::binary);
                    g_attribsLength = strlen(g_attribsText);
                    out.write(g_attribsText, g_attribsLength);
                    out.close();
                    g_buteMgr.Parse("Attributez.txt");
                    EndDialog(hDlg, 1);
                    return true;
                }
                case IDCANCEL:
                    EndDialog(hDlg, 0);
                    return true;
            }
            break;
    }
    return false;
}

RVA_COMPGEN(0x0003cbc0, 0x14, ??_Difstream@@QAEXXZ)
RVA_COMPGEN(0x0003cbf0, 0x14, ??_Dofstream@@QAEXXZ)
