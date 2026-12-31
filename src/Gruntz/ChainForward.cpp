#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ChainForward.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <Enums.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SaveScreenshot.h>
#include <Ints.h>
#include <RegMgr/RegMgr.h>

#include <stddef.h>

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00114f50, 0x3e)
b32 SaveBackBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    i32 saveFlag
) {
    CRenderBuffer* buffer = owner->World()->GetDisplayBuffers()->GetBackBuffer();
    if (buffer == NULL) {
        return false;
    }
    CDDSurface* surface = buffer->GetSurface();
    if (surface == NULL) {
        return false;
    }
    return SaveScreenshot(surface, reg, owner, width, height, name, saveFlag);
}

RVA(0x00114fa0, 0x3e)
b32 SaveOverlayBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    i32 saveFlag
) {
    CRenderBuffer* buffer = owner->World()->GetDisplayBuffers()->GetOverlayBuffer();
    if (buffer == NULL) {
        return false;
    }
    CDDSurface* surface = buffer->GetSurface();
    if (surface == NULL) {
        return false;
    }
    return SaveScreenshot(surface, reg, owner, width, height, name, saveFlag);
}
