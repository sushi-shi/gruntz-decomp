#define DDRAWMGR_LIBRARY
// The library's DirectDraw and Direct3D GUIDs are defined by this file:
// <ddraw.h> then <d3d.h> under INITGUID, ahead of the first include of <objbase.h>.
#define INITGUID

#include <StdAfx.h>

#include <rva.h>

#include <ComOutRef.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/DirPal.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/PixelShift.h>
#include <Gruntz/FileStream.h>
#include <Image/Image.h>
#include <SafeDelete.h>

#include <d3d.h>
#include <ddraw.h>
#include <stdio.h>
#include <string.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define DDRAWMGR_FILE "C:\\Proj\\DDrawMgr\\DDRAWMGR.CPP"

DATA(0x002bed00)
CDirectDrawMgr* g_directDrawMgr = NULL;

DATA(0x00283edc)
i32 (*g_restoreHandler)() = NULL;
DATA(0x00283ee0)
HINSTANCE g_resModule;

DATA(0x00283ee8)
IDirectDraw2* g_directDraw = NULL;
RVA_DYNINIT(0x00141c70, 0xa, g_modeArray)
RVA_DYNINIT(0x00141c80, 0xa, g_modeArray)
RVA_DYNINIT(0x00141c90, 0xe, g_modeArray)
RVA_DYNINIT(0x00141ca0, 0xa, g_modeArray)
DATA(0x00283ec8)
CPtrArray g_modeArray;
DATA(0x00283ee4)
GUID* g_ddCreateCtx = NULL;

RVA(0x00141cb0, 0x1)
void __cdecl DDrawLogLine(char*, ...) {}

RVA(0x00141cc0, 0x84)
CDirectDrawMgr::CDirectDrawMgr() : m_surfaces(0xa), m_palettes(0xa), m_displayModes() {
    m_device = NULL;
    m_directDraw1 = NULL;
    m_bankSwitchedCaps = 0;
    m_displayColorDepth = BPP_UNSET;
    m_hasPalette = false;
    m_paletteTag = 0;
    m_lastError = DDRAWERR_NONE;
}

RVA(0x00141d50, 0x6f)
CDirectDrawMgr::~CDirectDrawMgr() {
    Clear(1);
}

RVA(0x00141dc0, 0x224)
i32 CDirectDrawMgr::CreateDevice(
    HWND hwnd,
    GUID* driverGuid,
    i32 width,
    i32 height,
    ColorDepth bpp,
    u32 coopFlags
) {
    m_hasPalette = false;
    m_paletteTag = 0;
    IDirectDraw2* dd = g_directDraw;
    if (dd != NULL) {
        m_device = dd;
    } else {
        i32 chr = DirectDrawCreate(driverGuid, &m_directDraw1, NULL);
        if (chr != 0) {
            CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 136, chr);
            if (m_lastError == DDRAWERR_NONE) {
                m_lastError = DDRAWERR_CREATE;
            }
            return 0;
        }
        ComOutRef<IDirectDraw2> devOut;
        devOut.m_asTyped = &m_device;
        chr = m_directDraw1->QueryInterface(IID_IDirectDraw2, devOut.m_asVoid);
        if (chr != 0) {
            CDirectDrawMgr::ReportError(NULL, 0, chr);
            if (m_lastError == DDRAWERR_NONE) {
                m_lastError = DDRAWERR_QUERY_INTERFACE;
            }
            return 0;
        }
    }

    i32 hr = SetCooperativeLevel(hwnd, coopFlags);
    if (hr != 0) {
        if (m_lastError == DDRAWERR_NONE) {
            m_lastError = DDRAWERR_COOPERATIVE_LEVEL;
        }
        return 0;
    }

    memset(&m_driverCaps, 0, sizeof(m_driverCaps));
    memset(&m_helCaps, 0, sizeof(m_helCaps));
    m_driverCaps.dwSize = sizeof(DDCAPS);
    m_helCaps.dwSize = sizeof(DDCAPS);
    hr = m_device->GetCaps(&m_driverCaps, &m_helCaps);
    if (hr != 0) {
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 173, hr);
    }
    m_bankSwitchedCaps = m_driverCaps.dwCaps & DDCAPS_BANKSWITCHED;
    EnumerateDisplayModes();

    if (width > 0 && height > 0) {
        hr = ConfigureSurface(width, height, bpp, 0, 0);
        if (hr != 0) {
            CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 194, hr);
            if (m_lastError == DDRAWERR_NONE) {
                m_lastError = DDRAWERR_DISPLAY_MODE;
            }
            return 0;
        }
        m_displayColorDepth = bpp;
    }

    if (bpp == BPP_UNSET) {
        DDSURFACEDESC desc;
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        hr = m_device->GetDisplayMode(&desc);
        if (hr == 0) {
            m_displayColorDepth = static_cast<ColorDepth>(desc.ddpfPixelFormat.dwRGBBitCount);
        }
    }

    g_directDrawMgr = this;
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00141ff0, 0x6c)
i32 CDirectDrawMgr::Init(
    void* factory,
    HWND hwnd,
    i32 width,
    i32 height,
    ColorDepth bpp,
    u32 coop
) {
    if (factory == NULL) {
        return 0;
    }
    g_ddCreateCtx = NULL;
    DdDriverEnumFn cb;
    cb.m_body = CreateDirectDrawVia;
    i32 hr = DirectDrawEnumerateA(cb.m_sdk, factory);
    if (hr != 0) {
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 244, hr);
        return 0;
    }
    return CreateDevice(hwnd, g_ddCreateCtx, width, height, bpp, coop);
}

RVA(0x00142060, 0x9d)
void CDirectDrawMgr::Clear(i32 restoreDisplayMode) {
    if (restoreDisplayMode && m_device) {
        m_device->RestoreDisplayMode();
    }
    FreeDisplayModes();
    ClearSurfaces();
    ClearPalettes();
    g_directDrawMgr = NULL;
    SAFE_RELEASE(m_device);
    SAFE_RELEASE(m_directDraw1);
    m_bankSwitchedCaps = 0;
}

RVA(0x00142100, 0x18)
void CDirectDrawMgr::RegisterSurface(CDDSurface* item) {
    item->m_pos = m_surfaces.AddTail(item);
}

RVA(0x00142120, 0x31)
void CDirectDrawMgr::ClearSurfaces() {
    POSITION pos = m_surfaces.GetHeadPosition();
    while (pos) {
        CDDSurface* item = static_cast<CDDSurface*>(m_surfaces.GetNext(pos));
        delete item;
    }
    m_surfaces.RemoveAll();
}

RVA(0x00142160, 0x24)
void CDirectDrawMgr::RemoveSurface(CDDSurface* item) {
    m_surfaces.RemoveAt(item->m_pos);
    delete item;
}

// @identity-TODO: owner and no-op behavior are proven; the method identity is not.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142190, 0x1)
void CDirectDrawMgr::NoOpSurfacePoolHook() {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001421a0, 0xbe)
CDDSurface* CDirectDrawMgr::CreateSurfaceFromDesc(const DDSURFACEDESC* desc) {
    CDDSurface* item = new CDDSurface;
    if (!item->CreateFromDesc(this, desc)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

RVA(0x00142260, 0xd2)
CDDSurface* CDirectDrawMgr::LoadSurfaceFromPid(
    PidHeader* hdr,
    FileImageFormat type,
    u32 size,
    i32 ctrl,
    i32 trans
) {
    CFileImageSurface* item = new CFileImageSurface;
    if (!item->ResolveEx(this, hdr, type, size, ctrl, trans)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

RVA_COMPGEN(0x00142340, 0x1e, ??_GCFileImageSurface@@UAEPAXI@Z)

RVA_COMPGEN(0x00142360, 0x53, ??1CFileImageSurface@@UAE@XZ)

RVA(0x001423c0, 0xd2)
CDDSurface*
CDirectDrawMgr::CreateKeyedSurface(i32 width, i32 height, ColorDepth bitDepth, i32 caps, i32 key) {
    CFileImageSurface* item = new CFileImageSurface;
    if (!item->LoadKeyed(this, width, height, bitDepth, caps, key)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001424a0, 0xbe)
CDDSurface* CDirectDrawMgr::CreateFileSurfaceFromDesc(const DDSURFACEDESC* desc) {
    CFileImageSurface* item = new CFileImageSurface;
    if (!item->CreateFromDesc(this, desc)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

RVA(0x00142560, 0xc8)
CDDSurface* CDirectDrawMgr::LoadFileSurface(char* path, i32 caps, i32 colorKey) {
    CFileImageSurface* item = new CFileImageSurface;
    if (!item->LoadByExt(this, path, caps, colorKey)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142630, 0xfe)
i32 CDirectDrawMgr::LoadNumberedSurfaces(
    CDDSurface** out,
    i32 start,
    i32 count,
    char* baseName,
    char* suffix,
    i32 caps,
    i32 colorKey
) {
    i32 n = 0;
    i32 end = start + count;
    for (i32 i = start; i < end; i++) {
        char buf[32];
        sprintf(buf, "%s%i", baseName, i);
        if (suffix != NULL) {
            if (suffix[0] != '.') {
                strcat(buf, ".");
            }
            strcat(buf, suffix);
        }
        CDDSurface* item = LoadFileSurface(buf, caps, colorKey);
        if (item == NULL) {
            break;
        }
        out[n] = item;
        n++;
    }
    return n;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142730, 0xc8)
CDDSurface* CDirectDrawMgr::CreateOverlaySurface(i32 width, i32 height, i32 caps) {
    CDDrawOverlaySurface* item = new CDDrawOverlaySurface;
    if (!item->CreateOverlay(this, width, height, caps)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

RVA_COMPGEN(0x00142800, 0x1e, ??_GCDDrawOverlaySurface@@UAEPAXI@Z)
RVA_COMPGEN(0x00142820, 0x53, ??1CDDrawOverlaySurface@@UAE@XZ)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142880, 0xbe)
CDDSurface* CDirectDrawMgr::CreateOverlaySurfaceFromDesc(const DDSURFACEDESC* desc) {
    CDDrawOverlaySurface* item = new CDDrawOverlaySurface;
    if (!item->CreateFromDesc(this, desc)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142940, 0xd4)
CDDSurface* CDirectDrawMgr::CreatePrimarySurface(i32 caps, i32 descFlags, i32 backBufferCount) {
    CDDrawPrimarySurface* item = new CDDrawPrimarySurface;
    if (!item->CreatePrimary(this, caps, descFlags, backBufferCount)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    m_displayColorDepth = item->GetBitDepth();
    return item;
}

RVA_COMPGEN(0x00142a20, 0x1e, ??_GCDDrawPrimarySurface@@UAEPAXI@Z)
RVA_COMPGEN(0x00142a40, 0x53, ??1CDDrawPrimarySurface@@UAE@XZ)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142aa0, 0xca)
CDDSurface* CDirectDrawMgr::CreatePrimarySurfaceFromDesc(const DDSURFACEDESC* desc) {
    CDDrawPrimarySurface* item = new CDDrawPrimarySurface;
    if (!item->CreateFromDesc(this, desc)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    m_displayColorDepth = item->GetBitDepth();
    return item;
}

RVA(0x00142b70, 0xce)
CDDSurface* CDirectDrawMgr::Create24BitPrimarySurface(i32 backBufferCount) {
    CDDrawPrimarySurface* item = new CDDrawPrimarySurface;
    if (!item->CreatePrimary(
            this,
            DDSCAPS_COMPLEX | DDSCAPS_FLIP,
            DDSD_CAPS | DDSD_BACKBUFFERCOUNT,
            backBufferCount
        )) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    m_displayColorDepth = item->GetBitDepth();
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142c40, 0xd7)
CDDSurface* CDirectDrawMgr::CreateZBufferSurface(
    i32 width,
    i32 height,
    i32 caps,
    i32 extraCaps,
    i32 unused,
    i32 zBufferBitDepth
) {
    CDDrawZBufferSurface* item = new CDDrawZBufferSurface;
    if (!item->CreateZBuffer(this, width, height, caps, extraCaps, unused, zBufferBitDepth)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

RVA_COMPGEN(0x00142d20, 0x1e, ??_GCDDrawZBufferSurface@@UAEPAXI@Z)
RVA_COMPGEN(0x00142d40, 0x53, ??1CDDrawZBufferSurface@@UAE@XZ)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142da0, 0xbe)
CDDSurface* CDirectDrawMgr::CreateZBufferSurfaceFromDesc(const DDSURFACEDESC* desc) {
    CDDrawZBufferSurface* item = new CDDrawZBufferSurface;
    if (!item->CreateFromDesc(this, desc)) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

RVA(0x00142e60, 0x27)
CDDSurface* CDirectDrawMgr::CreateOffscreenSurface(
    i32 width,
    i32 height,
    ColorDepth bitDepth,
    i32 caps,
    i32 key
) {
    return CreateKeyedSurface(
        width,
        height,
        bitDepth,
        caps | DDSCAPS_SYSTEMMEMORY | DDSCAPS_OFFSCREENPLAIN,
        key
    );
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00142e90, 0x1d)
CDDSurface* CDirectDrawMgr::LoadSystemMemorySurface(char* path, i32 caps, i32 colorKey) {
    return LoadFileSurface(path, caps | DDSCAPS_SYSTEMMEMORY | DDSCAPS_OFFSCREENPLAIN, colorKey);
}

RVA(0x00142eb0, 0x17)
void CDirectDrawMgr::RegisterPalette(CDDPalette* item) {
    item->m_pos = m_palettes.AddTail(item);
}

RVA(0x00142ed0, 0x3d)
void CDirectDrawMgr::ClearPalettes() {
    POSITION pos = m_palettes.GetHeadPosition();
    while (pos) {
        CDDPalette* item = static_cast<CDDPalette*>(m_palettes.GetNext(pos));
        if (item) {
            item->Destroy();
            delete item;
        }
    }
    m_palettes.RemoveAll();
}

RVA(0x00142f10, 0x2b)
void CDirectDrawMgr::RemovePalette(CDDPalette* item) {
    m_palettes.RemoveAt(item->m_pos);
    if (item) {
        item->Destroy();
        delete item;
    }
}

RVA(0x00142f40, 0x7c)
CDDPalette* CDirectDrawMgr::LoadPaletteFromFile(char* path, i32 flags) {
    CDDPalette* item = new CDDPalette;
    if (!item->LoadFromFile(m_device, path, flags)) {
        if (item) {
            item->Destroy();
            delete item;
        }
        return NULL;
    }
    RegisterPalette(item);
    return item;
}

RVA(0x00142fc0, 0x7c)
CDDPalette* CDirectDrawMgr::CreateRgbPalette(u8* rgb, i32 flags) {
    CDDPalette* item = new CDDPalette;
    if (!item->CreateRGB(m_device, rgb, flags)) {
        if (item) {
            item->Destroy();
            delete item;
        }
        return NULL;
    }
    RegisterPalette(item);
    return item;
}

RVA(0x00143040, 0x7c)
CDDPalette* CDirectDrawMgr::CreatePaletteFromEntries(PALETTEENTRY* entries, i32 flags) {
    CDDPalette* item = new CDDPalette;

    if (!item->Create(m_device, entries, flags)) {
        if (item) {
            item->Destroy();
            delete item;
        }
        return NULL;
    }
    RegisterPalette(item);
    return item;
}

RVA(0x001430c0, 0x81)
CDDPalette* CDirectDrawMgr::CreatePaletteFromTrailingData(void* data, u32 size, i32 flags) {
    CDDPalette* item = new CDDPalette;
    if (!item->CreateFromTrailing(m_device, data, size, flags)) {
        if (item) {
            item->Destroy();
            delete item;
        }
        return NULL;
    }
    RegisterPalette(item);
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143150, 0xe9)
CDDPalette* CDirectDrawMgr::LoadTrailingRgbPalette(const char* path, i32 z) {
    CFile file;
    if (!file.Open(path, CFile::modeRead, NULL)) {
        return NULL;
    }
    file.Seek(-PALETTE_RGB_BYTE_COUNT, CFile::end);
    u8 buf[PALETTE_RGB_BYTE_COUNT];
    if (file.Read(buf, PALETTE_RGB_BYTE_COUNT) != PALETTE_RGB_BYTE_COUNT) {
        return NULL;
    }
    return CreateRgbPalette(buf, z);
}

RVA(0x00143240, 0x143)
void CDirectDrawMgr::EnumerateDisplayModes() {
    FreeDisplayModes();
    g_modeArray.RemoveAll();
    DdModeEnumFn modeCb;
    modeCb.m_body = DdEnumModesCallback;
    i32 hr = m_device->EnumDisplayModes(0, NULL, NULL, modeCb.m_sdk);
    if (hr != 0) {
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 1287, hr);
    }

    for (i32 j = 0; j < g_modeArray.GetSize(); j++) {
        m_displayModes.Add(g_modeArray.GetAt(j));
    }
    g_modeArray.RemoveAll();
    i32 modeCount = m_displayModes.GetSize();
    if (modeCount > 1) {
        for (i32 firstIndex = 0; firstIndex < modeCount - 1; firstIndex++) {
            for (i32 secondIndex = firstIndex + 1; secondIndex < modeCount; secondIndex++) {

                DDSURFACEDESC* first = GetModeDesc(firstIndex);
                DDSURFACEDESC* second = GetModeDesc(secondIndex);
                if (ShouldSwapDisplayModes(first, second)) {
                    m_displayModes.SetAt(firstIndex, second);
                    m_displayModes.SetAt(secondIndex, first);
                }
            }
        }
    }
}

RVA(0x00143390, 0x35)
i32 __stdcall DdEnumModesCallback(DDSURFACEDESC* mode, i32 unused) {
    DDSURFACEDESC* copy = new DDSURFACEDESC;
    memcpy(copy, mode, sizeof(DDSURFACEDESC));
    g_modeArray.Add(copy);
    return DDENUMRET_OK;
}

RVA(0x001433d0, 0x4f)
i32 CDirectDrawMgr::ShouldSwapDisplayModes(DDSURFACEDESC* first, DDSURFACEDESC* second) {
    if (first->dwWidth > second->dwWidth) {
        return 1;
    }
    if (first->dwWidth < second->dwWidth) {
        return 0;
    }
    if (first->dwHeight > second->dwHeight) {
        return 1;
    }
    if (first->dwHeight < second->dwHeight) {
        return 0;
    }
    return first->ddpfPixelFormat.dwRGBBitCount > second->ddpfPixelFormat.dwRGBBitCount;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143420, 0x4b)
DisplayResolution
CDirectDrawMgr::FindSmallestFittingResolution(u32 minWidth, u32 minHeight, i32 colorDepth) {
    i32 idx = FindFirstFittingResolutionIndex(minWidth, minHeight, colorDepth);
    if (idx == -1) {
        DisplayResolution none;
        none.m_width = -1;
        none.m_height = -1;
        return none;
    }
    DDSURFACEDESC* mode = GetModeDesc(idx);
    DisplayResolution resolution;
    resolution.m_width = mode->dwWidth;
    resolution.m_height = mode->dwHeight;
    return resolution;
}

RVA(0x00143470, 0x47)
i32 CDirectDrawMgr::FindFirstFittingResolutionIndex(u32 minWidth, u32 minHeight, i32 colorDepth) {
    i32 result = -1;
    for (i32 i = m_displayModes.GetUpperBound(); i >= 0; i--) {
        DDSURFACEDESC* mode = GetModeDesc(i);
        if (mode->dwWidth >= minWidth && mode->dwHeight >= minHeight
            && mode->ddpfPixelFormat.dwRGBBitCount == colorDepth) {
            result = i;
        }
    }
    return result;
}

RVA(0x001434c0, 0x45)
i32 CDirectDrawMgr::FindResolutionIndex(i32 width, i32 height, ColorDepth colorDepth) {
    for (i32 i = 0; i < m_displayModes.GetSize(); i++) {
        DDSURFACEDESC* mode = GetModeDesc(i);
        if (mode->dwWidth == static_cast<u32>(width) && mode->dwHeight == static_cast<u32>(height)
            && mode->ddpfPixelFormat.dwRGBBitCount == IDX(colorDepth)) {
            return i;
        }
    }
    return -1;
}

RVA(0x00143510, 0x71)
DisplayResolution CDirectDrawMgr::FindNextResolution(i32 width, i32 height, ColorDepth colorDepth) {
    DisplayResolution resolution;
    i32 idx = FindResolutionIndex(width, height, colorDepth);
    if (idx != -1 && idx < m_displayModes.GetSize()) {
        idx++;
        if (idx < m_displayModes.GetSize()) {
            for (; idx < m_displayModes.GetSize(); idx++) {
                DDSURFACEDESC* mode = GetModeDesc(idx);
                if (mode->ddpfPixelFormat.dwRGBBitCount == IDX(colorDepth)) {
                    resolution.m_width = mode->dwWidth;
                    resolution.m_height = mode->dwHeight;
                    return resolution;
                }
            }
        }
    }
    resolution.m_width = -1;
    resolution.m_height = -1;
    return resolution;
}

RVA(0x00143590, 0x7e)
DisplayResolution
CDirectDrawMgr::FindPreviousResolution(i32 width, i32 height, ColorDepth colorDepth) {
    DisplayResolution resolution;
    i32 idx = FindResolutionIndex(width, height, colorDepth);
    if (idx != -1 && idx < m_displayModes.GetSize()) {
        idx--;
        if (idx >= 0) {
            for (; idx >= 0; idx--) {
                DDSURFACEDESC* mode = GetModeDesc(idx);
                if (mode->ddpfPixelFormat.dwRGBBitCount == IDX(colorDepth)) {
                    resolution.m_width = mode->dwWidth;
                    resolution.m_height = mode->dwHeight;
                    return resolution;
                }
            }
        }
    }
    resolution.m_width = -1;
    resolution.m_height = -1;
    return resolution;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143610, 0x1c)
DDSURFACEDESC* CDirectDrawMgr::ResetSurfaceDesc() {
    memset(&m_surfaceDesc, 0, sizeof(m_surfaceDesc));
    m_surfaceDesc.dwSize = sizeof(m_surfaceDesc);
    return &m_surfaceDesc;
}

RVA(0x00143630, 0x10d)
CDDSurface* CDirectDrawMgr::WrapAttachedSurface(CDDSurface* srcSurface, i32 caps) {
    IDirectDrawSurface* attached = NULL;
    DDSCAPS want;
    want.dwCaps = caps;
    i32 hr = srcSurface->GetDirectDrawSurface()->GetAttachedSurface(&want, &attached);
    if (hr != 0) {
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 1710, hr);
        return NULL;
    }

    CDDSurface* item = new CDDSurface;
    if (item->Refresh(attached) == 0) {
        delete item;
        return NULL;
    }
    RegisterSurface(item);
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143740, 0x93)
i32 CDirectDrawMgr::GetDisplayMode(i32* pWidth, i32* pHeight, i32* pBpp) {
    DDSURFACEDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    i32 hr = m_device->GetDisplayMode(&desc);
    if (hr != 0) {
        *pWidth = 0;
        *pHeight = 0;
        *pBpp = 0;
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 1765, hr);
        return 0;
    }
    *pWidth = desc.dwWidth;
    *pHeight = desc.dwHeight;
    *pBpp = desc.ddpfPixelFormat.dwRGBBitCount;
    return 1;
}

RVA(0x001437e0, 0xa)
void SetSurfaceRestoreHandler(SurfaceRestoreFn handler) {
    g_restoreHandler = handler;
}

RVA(0x001437f0, 0x1b)
i32 RestoreLostSurfaces() {
    if (g_restoreHandler) {
        return g_restoreHandler();
    }
    DDrawLogLine("WARNING - Surface(s) lost but no restore handler is available\n");
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143810, 0x2b)
i32 CDirectDrawMgr::GetAvailableVidMem(u32 caps, DWORD* total, DWORD* free) {
    DDSCAPS ddsCaps;
    ddsCaps.dwCaps = caps;
    HRESULT hr = m_device->GetAvailableVidMem(&ddsCaps, total, free);
    return hr == 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143840, 0x32)
i32 CDirectDrawMgr::GetFreeVidMem() {
    DDSCAPS caps;
    DWORD total;
    DWORD freeMem;
    caps.dwCaps = DDSCAPS_TEXTURE;
    i32 hr = m_device->GetAvailableVidMem(&caps, &total, &freeMem);
    return hr == 0 ? freeMem : 0;
}

RVA(0x00143880, 0x3b)
i32 __stdcall

CreateDirectDrawVia(
    GUID* lpGuid,
    i32 driverDesc,
    i32 driverName,
    IDirectDraw2*(__cdecl* factory)(void*, i32, i32)
) {
    if (factory != NULL) {
        IDirectDraw2* dd = factory(lpGuid, driverDesc, driverName);
        if (dd != NULL) {
            g_directDraw = dd;
            g_ddCreateCtx = lpGuid;
            return DDENUMRET_CANCEL;
        }
    }
    return DDENUMRET_OK;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001438c0, 0x31)
IDirectDrawSurface* CDirectDrawMgr::GetGDISurface() {
    IDirectDrawSurface* surf = NULL;
    i32 hr = m_device->GetGDISurface(&surf);
    if (hr != 0) {
        DDrawLogLine("CDirectDrawMgr::GetGDISurface() - Cannot get the GDI surface!\r\n");
        return NULL;
    }
    return surf;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143900, 0x4d)
i32 CDirectDrawMgr::SetDisplayPaletteFrom(CDDPalette* pal, i32 tag) {

    if (pal == NULL) {
        return 0;
    }
    PALETTEENTRY* src = pal->m_entries;
    if (src == NULL) {
        return 0;
    }
    PALETTEENTRY* dst = m_palette;
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        *dst++ = *src++;
    }
    m_hasPalette = true;
    m_paletteTag = tag;
    return 1;
}

RVA(0x00143950, 0x56)
i32 CDirectDrawMgr::SetDisplayPaletteFromRgb(u8* buf, i32 z) {
    if (buf == NULL) {
        return 0;
    }
    const u8* src = buf;
    COPY_RGB_PALETTE(m_palette, src, i, PALETTE_ENTRY_COUNT)
    m_hasPalette = true;
    m_paletteTag = z;
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001439b0, 0x3f)
i32 CDirectDrawMgr::SetDisplayPaletteDirect(PALETTEENTRY* entries, i32 tag) {
    if (entries == NULL) {
        return 0;
    }
    PALETTEENTRY* src = entries;
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_palette[i] = *src++;
    }
    m_hasPalette = true;
    m_paletteTag = tag;
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001439f0, 0x35)
i32 CDirectDrawMgr::SetDisplayPaletteFromTrailingRgb(u8* buf, i32 size, i32 tag) {
    if (buf == NULL) {
        return 0;
    }
    if (static_cast<u32>(size) < 0x3e8) {
        return 0;
    }
    return SetDisplayPaletteFromRgb(buf + size - PALETTE_RGB_BYTE_COUNT, tag);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00143a30, 0xe9)
i32 CDirectDrawMgr::LoadDisplayPaletteFromFile(const char* path, i32 z) {
    CFile file;
    if (!file.Open(path, CFile::modeRead, NULL)) {
        return 0;
    }
    file.Seek(-PALETTE_RGB_BYTE_COUNT, CFile::end);
    u8 buf[PALETTE_RGB_BYTE_COUNT];
    if (file.Read(buf, PALETTE_RGB_BYTE_COUNT) != PALETTE_RGB_BYTE_COUNT) {
        return 0;
    }
    return SetDisplayPaletteFromRgb(buf, z);
}

RVA(0x00143b20, 0xfc)
i32 CDirectDrawMgr::ComputeColorMasks() {
    DDSURFACEDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    i32 hr = m_device->GetDisplayMode(&desc);
    if (hr != 0) {
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 2092, hr);
        return 0;
    }

    u32 m = desc.ddpfPixelFormat.dwRBitMask;
    i32 count = 0;
    i32 shift = -1;
    for (i32 redBit = 0; redBit < 0x20; redBit++) {
        if ((m & 1) == 1) {
            if (shift == -1) {
                shift = redBit;
            }
            count++;
        }
        m >>= 1;
    }
    g_rUp = shift;
    g_rDown = 8 - count;

    m = desc.ddpfPixelFormat.dwGBitMask;
    count = 0;
    shift = -1;
    for (i32 greenBit = 0; greenBit < 0x20; greenBit++) {
        if ((m & 1) == 1) {
            if (shift == -1) {
                shift = greenBit;
            }
            count++;
        }
        m >>= 1;
    }
    g_gUp = shift;
    g_gDown = 8 - count;

    m = desc.ddpfPixelFormat.dwBBitMask;
    count = 0;
    shift = -1;
    for (i32 blueBit = 0; blueBit < 0x20; blueBit++) {
        if ((m & 1) == 1) {
            if (shift == -1) {
                shift = blueBit;
            }
            count++;
        }
        m >>= 1;
    }
    g_bUp = shift;
    g_bDown = 8 - count;

    BuildColorChannelTables();
    return 1;
}

RVA(0x00143c20, 0x84)
i32 CDirectDrawMgr::ConfigureSurface(
    i32 width,
    i32 height,
    ColorDepth bpp,
    i32 refreshRate,
    i32 flags
) {
    i32 hr = m_device->SetDisplayMode(width, height, IDX(bpp), refreshRate, flags);
    if (hr != 0) {
        CDirectDrawMgr::ReportError(DDRAWMGR_FILE, 2210, hr);
        if (m_lastError == DDRAWERR_NONE) {
            m_lastError = DDRAWERR_DISPLAY_MODE;
        }
        return hr;
    }
    if (ComputeColorMasks() == 0) {
        hr = DDERR_GENERIC;
        if (m_lastError == DDRAWERR_NONE) {
            m_lastError = DDRAWERR_COLOR_MASKS;
        }
    }
    return hr;
}

RVA(0x00143cb0, 0x6)
DDSurfacePoolKind CDDrawOverlaySurface::GetPoolKind() {
    return POOLKIND_OVERLAY;
}

RVA(0x00143cc0, 0x6)
DDSurfacePoolKind CFileImageSurface::GetPoolKind() {
    return POOLKIND_FILEIMAGE;
}

RVA(0x00143cd0, 0x6)
DDSurfacePoolKind CDDrawPrimarySurface::GetPoolKind() {
    return POOLKIND_MODE;
}

RVA(0x00143ce0, 0x6)
DDSurfacePoolKind CDDrawZBufferSurface::GetPoolKind() {
    return POOLKIND_ZBUFFER;
}
