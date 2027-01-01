#ifndef GRUNTZ_GRUNTZ_ADVANCEDOPTIONS_H
#define GRUNTZ_GRUNTZ_ADVANCEDOPTIONS_H

#include <Ints.h>
#include <RegMgr/RegMgr.h>

BOOL CALLBACK Mgr_AdvancedDlg(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

void InitDialog(HWND hWnd, CRegMgr* reg);
void ReadDialog(HWND hWnd, CRegMgr* reg);
void ResetDialog(HWND hWnd);
void SetRegBool(HWND hWnd, CRegMgr* reg, const char* szValueName, u32 controlId);

#endif // GRUNTZ_GRUNTZ_ADVANCEDOPTIONS_H
