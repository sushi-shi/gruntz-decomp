#ifndef GRUNTZ_MULTIDIALOGS_H
#define GRUNTZ_MULTIDIALOGS_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(NetDialogCtrlId)
    IDC_NET_TITLE = 0x44b,
    IDC_NETCHAT_LOG = 0x4b6,
    IDC_NETCHAT_INPUT = 0x4b7
GZ_ENUM_CONST_END(NetDialogCtrlId)

GZ_ENUM_CONST_BEGIN(NetDialogTimerId)
    NET_DIALOG_TIMER = 1
GZ_ENUM_CONST_END(NetDialogTimerId)

class CMulti;

BOOL CALLBACK Multi_PauseDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_PauseDlg_Init(HWND hDlg, CMulti* multi);
void Multi_PauseDlg_UpdateButtons(HWND hDlg, CMulti* multi);

BOOL CALLBACK Multi_OptionzDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_OptionzDlg_Init(HWND hDlg, CMulti* multi);
void Multi_OptionzDlg_UpdateButtons(HWND hDlg, CMulti* multi);

BOOL CALLBACK Multi_MenuDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_MenuDlg_Init(HWND hDlg, CMulti* multi);
void Multi_MenuDlg_UpdateButtons(HWND hDlg, CMulti* multi);

BOOL CALLBACK Multi_SyncDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_SyncDlg_Init(HWND hDlg, CMulti* multi);
void Multi_SyncDlg_UpdateButtons(HWND hDlg, CMulti* multi);

BOOL CALLBACK Multi_DropPlayerDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_DropPlayerDlg_Init(HWND hDlg, CMulti* multi);
void Multi_DropPlayerDlg_UpdateButtons(HWND hDlg, CMulti* multi);

BOOL CALLBACK Multi_DropInDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_DropInDlg_Init(HWND hDlg, CMulti* multi);
void Multi_DropInDlg_UpdateButtons(HWND hDlg, CMulti* multi);

void Multi_Dlg_OnSend(HWND hDlg, CMulti* multi);
void Multi_Dlg_OnTimer(HWND hDlg, CMulti* multi);

#endif // GRUNTZ_MULTIDIALOGS_H
