#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/PixelShift.h>
#include <Image/Image.h>
#include <Ints.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00148840, 0x47)
b32 CFileImageSurface::LoadKeyed(
    CDirectDrawMgr* manager,
    i32 width,
    i32 height,
    ColorDepth bitDepth,
    i32 caps,
    i32 colorKey
) {
    if (!CDDSurface::BlitSurf(manager, width, height, bitDepth, caps | DDSCAPS_OFFSCREENPLAIN)) {
        return false;
    }
    if (colorKey != -1) {
        FillPalette(colorKey);
    }
    return true;
}

RVA(0x00148890, 0xad)
b32 CFileImageSurface::ResolveEx(
    CDirectDrawMgr* manager,
    void* data,
    FileImageFormat format,
    u32 dataSize,
    i32 surfaceCaps,
    i32 colorKey
) {
    if (dataSize == 0) {
        return false;
    }
    i32 adjustedCaps = surfaceCaps | DDSCAPS_OFFSCREENPLAIN;
    switch (format) {
        case FMT_PID:
            if (!DecodePcxData(
                    manager,
                    static_cast<PidHeader*>(data),
                    dataSize,
                    adjustedCaps,
                    colorKey
                )) {
                return false;
            }
            break;
        case FMT_PCX:
            if (!CreateFromPcxData(
                    manager,
                    static_cast<PcxHeader*>(data),
                    dataSize,
                    adjustedCaps
                )) {
                return false;
            }
            break;
        case FMT_BMP:
            if (!CreateFromBmpData(
                    manager,
                    static_cast<BmpFileImage*>(data),
                    dataSize,
                    adjustedCaps
                )) {
                return false;
            }
            break;
        default:
            return false;
    }
    if (colorKey != -1 && format != FMT_PID) {
        FillPalette(colorKey);
    }
    return true;
}

RVA(0x00148940, 0x102)
b32 CFileImageSurface::LoadByExt(
    CDirectDrawMgr* manager,
    char* sFile,
    i32 surfaceCaps,
    i32 colorKey
) {
    surfaceCaps |= DDSCAPS_OFFSCREENPLAIN;
    b32 applyColorKey = true;
    char* pExt = strrchr(sFile, '.');
    if (pExt && stricmp(pExt, ".BMP") == 0) {
        if (!CreateFromBmpFile(manager, sFile, surfaceCaps)) {
            return false;
        }
    } else if (pExt && stricmp(pExt, ".PCX") == 0) {
        if (!CreateFromPcxFile(manager, sFile, surfaceCaps)) {
            return false;
        }
    } else if (pExt && stricmp(pExt, ".PID") == 0) {
        if (!DecodePcxEx(manager, sFile, surfaceCaps, colorKey)) {
            return false;
        }
        applyColorKey = false;
    } else if (!Load(manager, sFile, surfaceCaps)) {
        return false;
    }
    if (colorKey != -1 && applyColorKey) {
        FillPalette(colorKey);
    }
    return true;
}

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
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    return CDDSurface::CreateFromDesc(manager, &desc) != 0;
}

RVA(0x00148ac0, 0x2b)
i32 CDDrawOverlaySurface::UpdateOverlay(
    RECT* srcRect,
    CDDSurface* dest,
    RECT* destRect,
    u32 flags,
    DDOVERLAYFX* fx
) {
    return m_ddSurface->UpdateOverlay(srcRect, dest->GetDirectDrawSurface(), destRect, flags, fx);
}

RVA(0x00148af0, 0x58)
b32 CDDrawPrimarySurface::CreatePrimary(
    CDirectDrawMgr* manager,
    i32 caps,
    i32 descFlags,
    i32 backBufferCount
) {
    memset(&m_apiDesc, 0, sizeof(m_apiDesc));
    m_apiDesc.dwSize = sizeof(DDSURFACEDESC);
    m_apiDesc.ddsCaps.dwCaps = caps | DDSCAPS_PRIMARYSURFACE;
    m_apiDesc.dwFlags = descFlags;
    m_apiDesc.dwBackBufferCount = backBufferCount;
    if (!CDDSurface::CreateFromDesc(manager, NULL)) {
        return false;
    }
    InstallColorFormat();
    return true;
}

RVA(0x00148b50, 0x2c)
b32 CDDrawPrimarySurface::CreateFromDesc(CDirectDrawMgr* manager, const DDSURFACEDESC* desc) {
    if (!CDDSurface::CreateFromDesc(manager, desc)) {
        return false;
    }
    InstallColorFormat();
    return true;
}

RVA(0x00148b80, 0xb5)
b32 CDDrawPrimarySurface::InstallColorFormat() {
    u32 mask = m_apiDesc.ddpfPixelFormat.dwRBitMask;
    i32 count = 0;
    i32 firstBit = -1;
    i32 bit;
    for (bit = 0; bit < 32; bit++) {
        if ((mask & 1) == 1) {
            if (firstBit == -1) {
                firstBit = bit;
            }
            count++;
        }
        mask >>= 1;
    }
    g_dwRightShiftR = 8 - count;
    g_dwLeftShiftR = firstBit;

    mask = m_apiDesc.ddpfPixelFormat.dwGBitMask;
    count = 0;
    firstBit = -1;
    for (bit = 0; bit < 32; bit++) {
        if ((mask & 1) == 1) {
            if (firstBit == -1) {
                firstBit = bit;
            }
            count++;
        }
        mask >>= 1;
    }
    g_dwRightShiftG = 8 - count;
    g_dwLeftShiftG = firstBit;

    mask = m_apiDesc.ddpfPixelFormat.dwBBitMask;
    count = 0;
    firstBit = -1;
    for (bit = 0; bit < 32; bit++) {
        if ((mask & 1) == 1) {
            if (firstBit == -1) {
                firstBit = bit;
            }
            count++;
        }
        mask >>= 1;
    }
    g_dwRightShiftB = 8 - count;
    g_dwLeftShiftB = firstBit;

    BuildColorChannelTables();
    return true;
}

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
    static_cast<void>(unused);
    DDSURFACEDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.ddsCaps.dwCaps = extraCaps | caps | DDSCAPS_ZBUFFER;
    desc.dwWidth = width;
    desc.dwHeight = height;
    desc.dwZBufferBitDepth = zBufferBitDepth;
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_ZBUFFERBITDEPTH;
    return CDDSurface::CreateFromDesc(manager, &desc) != 0;
}

RVA(0x00148cc0, 0x18)
b32 CDDrawZBufferSurface::CreateFromDesc(CDirectDrawMgr* manager, const DDSURFACEDESC* desc) {
    return CDDSurface::CreateFromDesc(manager, desc) != 0;
}
