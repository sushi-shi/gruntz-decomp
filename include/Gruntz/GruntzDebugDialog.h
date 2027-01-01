#ifndef GRUNTZ_GRUNTZ_GRUNTZDEBUGDIALOG_H
#define GRUNTZ_GRUNTZ_GRUNTZDEBUGDIALOG_H

#include <Ints.h>

BOOL CALLBACK Debug_GruntTypeDlg(HWND, UINT, WPARAM, LPARAM);

extern i32 g_nGPlayer, g_nGTool, g_nGToy;
extern i32 g_nGAIType, g_nGCol, g_nGRow;
extern i32 g_nGColor, g_nGRadius;
extern i32 g_debugGruntMoveLeft, g_debugGruntMoveRight;
extern i32 g_debugGruntMoveTop, g_debugGruntMoveBottom;

#endif // GRUNTZ_GRUNTZ_GRUNTZDEBUGDIALOG_H
