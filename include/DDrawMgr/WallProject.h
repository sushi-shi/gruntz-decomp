#ifndef GRUNTZ_DDRAWMGR_WALLPROJECT_H
#define GRUNTZ_DDRAWMGR_WALLPROJECT_H

#include <Ints.h>

class CDirectDrawSurface;

b32 ProjectWallQuad(
    CDirectDrawSurface* surface,
    i32 x0,
    i32 y0,
    i32 x1,
    i32 y1,
    i32 width,
    i16 color,
    RECT clip
);
#endif // GRUNTZ_DDRAWMGR_WALLPROJECT_H
