#ifndef GRUNTZ_GRUNTZ_LOADGAMEMENU_H
#define GRUNTZ_GRUNTZ_LOADGAMEMENU_H

#include <Ints.h>

BOOL CALLBACK GruntzLoadGameDlgProc(HWND, UINT, WPARAM, LPARAM);

struct SaveSlot;
class CSaveGame;

void FillLoadDialog(HWND hDlg, CSaveGame* saveGame);
void LabelLoadSlot(
    HWND hDlg,
    SaveSlot* slot,
    i32 nameControlId,
    i32 loadControlId,
    i32 infoControlId,
    i32 deleteControlId
);
b32 LoadGameCommand(HWND hDlg, i32 command, CSaveGame* saveGame);

#endif // GRUNTZ_GRUNTZ_LOADGAMEMENU_H
