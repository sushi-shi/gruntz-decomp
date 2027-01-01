#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <Ints.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00148c40, 0x75)
b32 CDDrawZBufferSurface::CreateZBuffer(
    CDirectDrawMgr* manager,
    i32 width,
    i32 height,
    i32 caps,
    i32 extraCaps,
    i32 unused,
    i32 zBufferBitDepth
) {
    DDSURFACEDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.ddsCaps.dwCaps = extraCaps | caps | DDSCAPS_ZBUFFER;
    desc.dwWidth = width;
    desc.dwHeight = height;
    desc.dwZBufferBitDepth = zBufferBitDepth;
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_ZBUFFERBITDEPTH;
    return CDirectDrawSurface::Init(manager, &desc) != 0;
}

RVA(0x00148cc0, 0x18)
b32 CDDrawZBufferSurface::Init(CDirectDrawMgr* manager, const DDSURFACEDESC* desc) {
    return CDirectDrawSurface::Init(manager, desc) != 0;
}
