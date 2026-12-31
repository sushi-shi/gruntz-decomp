#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SaveFrontBufferShot.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SaveScreenshot.h>
#include <Ints.h>

#include <stddef.h>

RVA(0x00114ec0, 0x27)
void SaveFrontBufferShot(
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    SaveFrontBufferShotImpl(settings, mgr, width, height, name, append);
}

RVA(0x00114f00, 0x3e)
b32 SaveFrontBufferShotImpl(
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    CDDrawFrontSurface* front = mgr->World()->GetDisplayBuffers()->GetFrontSurface();
    if (front == NULL) {
        return false;
    }
    if (front->GetSurface() == NULL) {
        return false;
    }

    return SaveScreenshot(front->GetSurface(), settings, mgr, width, height, name, append);
}
