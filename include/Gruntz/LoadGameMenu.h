#ifndef GRUNTZ_GRUNTZ_LOADGAMEMENU_H
#define GRUNTZ_GRUNTZ_LOADGAMEMENU_H

#include <Ints.h>

BOOL CALLBACK SaveMgr_LoadDlg(HWND, UINT, WPARAM, LPARAM);

struct SaveSlot;
class CSaveMgr;

void Load_InitDialog(HWND hDlg, CSaveMgr* saveGame);
void Load_InitSlot(
    HWND hDlg,
    SaveSlot* slot,
    i32 nameControlId,
    i32 loadControlId,
    i32 infoControlId,
    i32 deleteControlId
);
b32 Load_OnCommand(HWND hDlg, u32 command, CSaveMgr* saveGame);

#endif // GRUNTZ_GRUNTZ_LOADGAMEMENU_H
