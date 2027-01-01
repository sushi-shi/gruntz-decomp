#ifndef GRUNTZ_GRUNTZ_TEXTBOUNDS_H
#define GRUNTZ_GRUNTZ_TEXTBOUNDS_H

#include <ButeMgr/ButeMgr.h>

inline void GetTextBounds(RECT* textRect, const RECT* bounds) {
    i32 bottom = bounds->bottom - g_ButeMgr.GetInt("Font", "TextBottomEdge");
    i32 right = bounds->right - g_ButeMgr.GetInt("Font", "TextRightEdge");
    i32 top = bounds->top + g_ButeMgr.GetInt("Font", "TextTopEdge");
    i32 left = bounds->left + g_ButeMgr.GetInt("Font", "TextLeftEdge");
    SetRect(textRect, left, top, right, bottom);
}

#endif // GRUNTZ_GRUNTZ_TEXTBOUNDS_H
