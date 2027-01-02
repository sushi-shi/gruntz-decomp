#ifndef GRUNTZ_GRUNTZ_DRAWTEXT_H
#define GRUNTZ_GRUNTZ_DRAWTEXT_H

#include <Ints.h>

class CWap;
class CDirectDrawSurface;
class CString;
struct tagRECT;
typedef tagRECT RECT;

b32 DrawTextToOverlaySurface(
    CWap* surfaceMgr,
    CString* text,
    RECT* bounds,
    i32 fontSelection,
    i32 drawShadow,
    i32 red,
    i32 green,
    i32 blue,
    i32 centerText
);
b32 DrawTextToBackSurface(
    CWap* surfaceMgr,
    CString* text,
    RECT* bounds,
    i32 fontSelection,
    i32 drawShadow,
    i32 red,
    i32 green,
    i32 blue,
    i32 centerText
);

#endif // GRUNTZ_GRUNTZ_DRAWTEXT_H
