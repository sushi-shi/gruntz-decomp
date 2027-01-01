#ifndef GRUNTZ_SAVEFRONTBUFFERSHOT_H
#define GRUNTZ_SAVEFRONTBUFFERSHOT_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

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

#endif // GRUNTZ_SAVEFRONTBUFFERSHOT_H
