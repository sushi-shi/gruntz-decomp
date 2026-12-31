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
i32 SaveBackBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    i32 saveFlag
) {
    CRenderBuffer* pair = owner->World()->GetDisplayBuffers()->GetBackBuffer();
    if (pair == NULL) {
        return 0;
    }
    CDDSurface* leaf = pair->GetSurface();
    if (leaf == NULL) {
        return 0;
    }
    return SaveScreenshot(leaf, reg, owner, width, height, name, saveFlag);
}

RVA(0x00114fa0, 0x3e)
i32 SaveOverlayBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    i32 saveFlag
) {
    CRenderBuffer* pair = owner->World()->GetDisplayBuffers()->GetOverlayBuffer();
    if (pair == NULL) {
        return 0;
    }
    CDDSurface* leaf = pair->GetSurface();
    if (leaf == NULL) {
        return 0;
    }
    return SaveScreenshot(leaf, reg, owner, width, height, name, saveFlag);
}
