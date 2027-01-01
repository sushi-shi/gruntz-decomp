#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <Ints.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00148a50, 0x6b)
b32 CDDrawOverlaySurface::CreateOverlay(CDirectDrawMgr* manager, i32 width, i32 height, i32 caps) {
    DDSURFACEDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.ddsCaps.dwCaps = caps | DDSCAPS_OVERLAY;
    desc.dwWidth = width;
    desc.dwHeight = height;
    desc.ddckCKSrcBlt.dwColorSpaceLowValue = 1;
    desc.ddckCKSrcBlt.dwColorSpaceHighValue = 1;
    desc.dwSize = sizeof(desc);
    // Retail bug: without DDSD_CKSRCBLT among the flags DirectDraw does not look at the color key
    // set above.
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    return CDirectDrawSurface::Init(manager, &desc) != 0;
}

RVA(0x00148ac0, 0x2b)
i32 CDDrawOverlaySurface::UpdateOverlay(
    RECT* srcRect,
    CDirectDrawSurface* dest,
    RECT* destRect,
    u32 flags,
    DDOVERLAYFX* fx
) {
    return m_ddSurface->UpdateOverlay(srcRect, dest->GetDirectDrawSurface(), destRect, flags, fx);
}
