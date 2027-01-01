#ifndef GRUNTZ_CONFIG_DISPLAY_H
#define GRUNTZ_CONFIG_DISPLAY_H

BOOL CALLBACK Config_DisplayDlg(HWND, UINT, WPARAM, LPARAM);

void Display_FillDialog(HWND hDlg);
void Display_ReadDialog(HWND hDlg);

#endif // GRUNTZ_CONFIG_DISPLAY_H
