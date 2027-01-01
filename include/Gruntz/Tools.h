#ifndef GRUNTZ_TOOLS_H
#define GRUNTZ_TOOLS_H

#include <Enums.h>
#include <Ints.h>

class CDirectDrawSurface;
class CGruntzMgr;
class CRegMgr;

void SaveFrontBufferShot(
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
);
b32 SaveFrontBufferShotImpl(
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
);
b32 SaveBackBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    b32 append
);
b32 SaveOverlayBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    b32 append
);
b32 SaveScreenshot(
    CDirectDrawSurface* src,
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
);

#endif // GRUNTZ_TOOLS_H
