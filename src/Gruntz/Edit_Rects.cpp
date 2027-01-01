#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/EditTextDlg.h>
#include <Ints.h>

#include <fstream.h>
#include <string.h>

DATA(0x0023f790)
char g_dwRectsText[0x4000];
DATA(0x00243790)
i32 g_dwRectsLength;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003cdd0, 0x19f)
BOOL CALLBACK Edit_RectsDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static_cast<void>(lParam);
    switch (msg) {
        case WM_INITDIALOG: {
            ifstream in("dwrects.txt", ios::nocreate | ios::binary);
            if (in.fail()) {
                EndDialog(hDlg, 1);
            } else {
                // Retail bug: a file that fills the buffer gets its closing zero behind it. The
                // dialog for the attributes reads one byte less.
                in.read(g_dwRectsText, sizeof(g_dwRectsText));
                g_dwRectsLength = in.gcount();
                g_dwRectsText[g_dwRectsLength] = 0;
                SetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_dwRectsText);
                in.close();
            }
            return true;
        }
        case WM_COMMAND:
            switch (wParam) {
                case IDOK: {
                    GetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_dwRectsText, sizeof(g_dwRectsText));
                    ofstream out("dwrects.txt", ios::binary);
                    g_dwRectsLength = strlen(g_dwRectsText);
                    out.write(g_dwRectsText, g_dwRectsLength);
                    out.close();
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
