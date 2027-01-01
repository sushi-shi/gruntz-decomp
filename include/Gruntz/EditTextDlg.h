#ifndef GRUNTZ_EDITTEXTDLG_H
#define GRUNTZ_EDITTEXTDLG_H

#include <Enums.h>

GZ_ENUM_CONST_BEGIN(EditTextDialogControl)
    IDC_EDIT_TEXT = 1077
GZ_ENUM_CONST_END(EditTextDialogControl)

BOOL CALLBACK Edit_AttribsDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK Edit_RectsDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

#endif // GRUNTZ_EDITTEXTDLG_H
