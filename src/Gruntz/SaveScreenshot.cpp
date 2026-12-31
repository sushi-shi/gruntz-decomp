#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <RectMacros.h>
#include <RegMgr/RegMgr.h>

RVA(0x00114ff0, 0x1b3)
b32 SaveScreenshot(
    CDDSurface* src,
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    char nameBuf[0x80];
    RECT dstRect;
    RECT srcRect;

    if (src == NULL) {
        return false;
    }
    if (settings == NULL) {
        return false;
    }
    if (mgr == NULL) {
        return false;
    }
    if (mgr->World() == NULL) {
        return false;
    }
    if (name == NULL) {
        i32 screenshotCount = settings->Get("Screen Dump Count", 0) + 1;
        settings->Set("Screen Dump Count", screenshotCount);
        wsprintfA(nameBuf, "Gruntz%04i.BMP", screenshotCount);
        name = nameBuf;
    }

    CDirectDrawMgr* deviceManager = mgr->World()->GetDeviceManager();
    if (deviceManager == NULL) {
        return false;
    }
    CDDSurface* image = deviceManager->CreateOffscreenSurface(width, height, BPP_RGB_16, 0, -1);
    if (image == NULL) {
        return false;
    }

    SET_RECT_COMPONENTS(srcRect, 0, 0, 0, 0);
    SET_RECT_COMPONENTS(dstRect, 0, 0, 0, 0);
    srcRect.right = g_gameReg->GetModeSize().cx;
    srcRect.bottom = g_gameReg->GetModeSize().cy;
    dstRect.right = width;
    dstRect.bottom = height;
    if (image->BltEx(&dstRect, src, &srcRect, DDBLT_WAIT, NULL)) {
        deviceManager->RemoveSurface(image);
        return false;
    }
    b32 saved = image->SaveFile(name, FMT_BMP, NULL, append);
    deviceManager->RemoveSurface(image);
    return saved;
}
