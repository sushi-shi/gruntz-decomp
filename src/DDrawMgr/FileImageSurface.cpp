#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawOffscreenSurface.h>
#include <Ints.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00148840, 0x47)
b32 CDDrawOffscreenSurface::Init(
    CDirectDrawMgr* manager,
    i32 width,
    i32 height,
    ColorDepth bitDepth,
    i32 caps,
    i32 colorKey
) {
    if (!CDirectDrawSurface::Init(
            manager,
            width,
            height,
            bitDepth,
            caps | DDSCAPS_OFFSCREENPLAIN
        )) {
        return false;
    }
    if (colorKey != COLORKEY_NONE) {
        SetSrcColorKey(colorKey);
    }
    return true;
}

RVA(0x00148890, 0xad)
b32 CDDrawOffscreenSurface::Init(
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
            if (!InitPid(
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
            if (!InitPcx(manager, static_cast<PcxHeader*>(data), dataSize, adjustedCaps)) {
                return false;
            }
            break;
        case FMT_BMP:
            if (!InitBmp(manager, static_cast<BmpFileImage*>(data), dataSize, adjustedCaps)) {
                return false;
            }
            break;
        default:
            return false;
    }
    if (colorKey != COLORKEY_NONE && format != FMT_PID) {
        SetSrcColorKey(colorKey);
    }
    return true;
}

RVA(0x00148940, 0x102)
b32 CDDrawOffscreenSurface::Init(
    CDirectDrawMgr* manager,
    char* sFile,
    i32 surfaceCaps,
    i32 colorKey
) {
    surfaceCaps |= DDSCAPS_OFFSCREENPLAIN;
    b32 applyColorKey = true;
    char* pExt = strrchr(sFile, '.');
    if (pExt && stricmp(pExt, ".BMP") == 0) {
        if (!InitBmp(manager, sFile, surfaceCaps)) {
            return false;
        }
    } else if (pExt && stricmp(pExt, ".PCX") == 0) {
        if (!InitPcx(manager, sFile, surfaceCaps)) {
            return false;
        }
    } else if (pExt && stricmp(pExt, ".PID") == 0) {
        if (!InitPid(manager, sFile, surfaceCaps, colorKey)) {
            return false;
        }
        applyColorKey = false;
    } else if (!InitRes(manager, sFile, surfaceCaps)) {
        return false;
    }
    if (colorKey != COLORKEY_NONE && applyColorKey) {
        SetSrcColorKey(colorKey);
    }
    return true;
}
