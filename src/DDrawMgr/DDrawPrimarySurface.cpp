#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/PixelShift.h>
#include <Ints.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00148af0, 0x58)
b32 CDDrawPrimarySurface::CreatePrimary(
    CDirectDrawMgr* manager,
    i32 caps,
    i32 descFlags,
    i32 backBufferCount
) {
    memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_ddsd.dwSize = sizeof(DDSURFACEDESC);
    m_ddsd.ddsCaps.dwCaps = caps | DDSCAPS_PRIMARYSURFACE;
    m_ddsd.dwFlags = descFlags;
    m_ddsd.dwBackBufferCount = backBufferCount;
    if (!CDirectDrawSurface::Init(manager, NULL)) {
        return false;
    }
    InstallColorFormat();
    return true;
}

RVA(0x00148b50, 0x2c)
b32 CDDrawPrimarySurface::Init(CDirectDrawMgr* manager, const DDSURFACEDESC* desc) {
    if (!CDirectDrawSurface::Init(manager, desc)) {
        return false;
    }
    InstallColorFormat();
    return true;
}

RVA(0x00148b80, 0xb5)
b32 CDDrawPrimarySurface::InstallColorFormat() {
    u32 mask = m_ddsd.ddpfPixelFormat.dwRBitMask;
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

    mask = m_ddsd.ddpfPixelFormat.dwGBitMask;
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

    mask = m_ddsd.ddpfPixelFormat.dwBBitMask;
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
