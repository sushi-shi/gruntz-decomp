#ifndef GRUNTZ_SAVESCREENSHOT_H
#define GRUNTZ_SAVESCREENSHOT_H

#include <Enums.h>
#include <Ints.h>

class CDDSurface;
class CRegMgr;
class CGruntzMgr;

b32 SaveScreenshot(
    CDDSurface* src,
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
);

#endif // GRUNTZ_SAVESCREENSHOT_H
