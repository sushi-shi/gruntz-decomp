#ifndef GRUNTZ_DDRAWMGR_DDRAWMGR_H
#define GRUNTZ_DDRAWMGR_DDRAWMGR_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/WorldInitError.h>
#include <Ints.h>

struct PidHeader;
struct CDDPalette;
struct IDirectDraw;
struct IDirectDraw2;

class CDDrawOverlaySurface : public CDirectDrawSurface {
public:
    virtual DDSurfacePoolKind GetPoolKind() OVERRIDE;
    virtual b32 CreateOverlay(CDirectDrawMgr* manager, i32 width, i32 height, i32 caps);

    virtual i32 UpdateOverlay(
        RECT* srcRect,
        CDirectDrawSurface* dest,
        RECT* destRect,
        u32 flags,
        DDOVERLAYFX* fx
    );
};

class CDDrawPrimarySurface : public CDirectDrawSurface {
public:
    virtual b32 Init(CDirectDrawMgr*, const DDSURFACEDESC*) OVERRIDE;
    virtual DDSurfacePoolKind GetPoolKind() OVERRIDE;
    virtual b32
    CreatePrimary(CDirectDrawMgr* manager, i32 caps, i32 descFlags, i32 backBufferCount);
    virtual b32 InstallColorFormat();
};

class CDDrawZBufferSurface : public CDirectDrawSurface {
public:
    virtual b32 Init(CDirectDrawMgr*, const DDSURFACEDESC*) OVERRIDE;
    virtual DDSurfacePoolKind GetPoolKind() OVERRIDE;

    virtual b32 CreateZBuffer(
        CDirectDrawMgr* manager,
        i32 width,
        i32 height,
        i32 caps,
        i32 extraCaps,
        i32 unused,
        i32 zBufferBitDepth
    );
};

struct DisplayResolution;

// Makes the DirectDraw object of one enumerated driver, or returns NULL to pass.
typedef IDirectDraw2*(__cdecl*
                          DirectDrawFactoryFn)(GUID* lpGuid, LPSTR driverDesc, LPSTR driverName);

// Retail value of __FILE__ in this header. The library compiled the copy beside
// its sources; every other project included the one in incs.
#ifdef DDRAWMGR_LIBRARY
#define DDRAWMGR_H_FILE "C:\\Proj\\DDrawMgr\\ddrawmgr.h"
#else
#define DDRAWMGR_H_FILE "c:\\proj\\incs\\ddrawmgr.h"
#endif

class CDirectDrawMgr {
public:
    HRESULT SetCooperativeLevel(HWND hwnd, u32 flags) {
        HRESULT hr = m_device->SetCooperativeLevel(hwnd, flags);
        if (hr != DD_OK) {
            ReportError(DDRAWMGR_H_FILE, 288, hr);
        }
        return hr;
    }

    HRESULT FlipToGDISurface() {
        return m_device->FlipToGDISurface();
    }

protected:
    HRESULT UpdateCaps();

public:
    u32 GetTotalVideoMemory() {
        UpdateCaps();
        return m_driverCaps.dwVidMemTotal;
    }

    u32 GetFreeVideoMemory() {
        UpdateCaps();
        return m_driverCaps.dwVidMemFree;
    }

    IDirectDraw2* GetDirectDraw() const {
        return m_device;
    }

    b32 HasPalette() const {
        return m_hasPalette;
    }

    PALETTEENTRY* GetPaletteEntries() {
        return m_palette;
    }

    PALETTEENTRY* GetActivePalette() {
        if (m_hasPalette) {
            return m_palette;
        }
        return NULL;
    }

    ColorDepth GetDisplayColorDepth() const {
        return m_displayColorDepth;
    }

    void SetInitError(DDrawDeviceError err) {
        if (m_lastError == DDRAWERR_NONE) {
            m_lastError = err;
        }
    }

    b32
    CreateDevice(HWND hwnd, GUID* driverGuid, i32 width, i32 height, ColorDepth bpp, u32 coopFlags);

    b32 GetDisplayMode(i32* pWidth, i32* pHeight, i32* pBpp);

    IDirectDrawSurface* GetGDISurface();

    static void SetSurfaceRestoreHandler(b32(__cdecl* handler)());
    static b32 RestoreLostSurfaces();

    i32 GetFreeVidMem();

    static void ReportError(char* file, i32 line, HRESULT hr);

    void EnumerateDisplayModes();

    CDirectDrawSurface* WrapAttachedSurface(CDirectDrawSurface* srcSurface, i32 caps);

    b32 ShouldSwapDisplayModes(DDSURFACEDESC* first, DDSURFACEDESC* second);

    i32 FindResolutionIndex(i32 width, i32 height, ColorDepth colorDepth);
    i32 FindFirstFittingResolutionIndex(u32 minWidth, u32 minHeight, ColorDepth colorDepth);
    DisplayResolution FindNextResolution(i32 width, i32 height, ColorDepth colorDepth);
    DisplayResolution FindPreviousResolution(i32 width, i32 height, ColorDepth colorDepth);
    DDSURFACEDESC* ResetSurfaceDesc();

    DisplayResolution
    FindSmallestFittingResolution(u32 minWidth, u32 minHeight, ColorDepth colorDepth);

    b32
    Init(DirectDrawFactoryFn factory, HWND hwnd, i32 width, i32 height, ColorDepth bpp, u32 coop);

    b32 GetAvailableVidMem(u32 caps, DWORD* total, DWORD* free);

    CDirectDrawMgr();
    ~CDirectDrawMgr();

    void Clear(b32 restoreDisplayMode);
    void ClearSurfaces();
    void ClearPalettes();
    void RegisterSurface(CDirectDrawSurface* item);
    void RegisterPalette(CDDPalette* item);
    void RemoveSurface(CDirectDrawSurface* item);
    void NoOpSurfacePoolHook();
    void RemovePalette(CDDPalette* item);
    CDirectDrawSurface* CreateSurfaceFromDesc(const DDSURFACEDESC* desc);

    CDirectDrawSurface*
    LoadSurfaceFromPid(PidHeader* hdr, FileImageFormat type, u32 size, i32 ctrl, i32 trans);
    CDirectDrawSurface*
    CreateKeyedSurface(i32 width, i32 height, ColorDepth bitDepth, i32 caps, i32 key);
    CDirectDrawSurface* CreateFileSurfaceFromDesc(const DDSURFACEDESC* desc);

    CDirectDrawSurface* LoadFileSurface(char* path, i32 caps, i32 colorKey);
    CDirectDrawSurface* LoadSystemMemorySurface(char* path, i32 caps, i32 colorKey);

    i32 LoadNumberedSurfaces(
        CDirectDrawSurface** out,
        i32 start,
        i32 count,
        char* baseName,
        char* suffix,
        i32 caps,
        i32 colorKey
    );
    CDirectDrawSurface* CreateOverlaySurface(i32 width, i32 height, i32 caps);
    CDirectDrawSurface* CreateOverlaySurfaceFromDesc(const DDSURFACEDESC* desc);
    CDirectDrawSurface* CreatePrimarySurface(i32 caps, i32 descFlags, i32 backBufferCount);
    CDirectDrawSurface* CreatePrimarySurfaceFromDesc(const DDSURFACEDESC* desc);
    CDirectDrawSurface* CreateFlippingPrimarySurface(i32 backBufferCount);
    CDirectDrawSurface* CreateZBufferSurface(
        i32 width,
        i32 height,
        i32 caps,
        i32 extraCaps,
        i32 unused,
        i32 zBufferBitDepth
    );
    CDirectDrawSurface* CreateZBufferSurfaceFromDesc(const DDSURFACEDESC* desc);
    CDirectDrawSurface*
    CreateOffscreenSurface(i32 width, i32 height, ColorDepth bitDepth, i32 caps, i32 key);
    CDDPalette* CreateRgbPalette(u8* rgb, i32 flags);
    CDDPalette* CreatePaletteFromEntries(PALETTEENTRY* entries, i32 flags);

    CDDPalette* LoadPaletteFromFile(char* path, i32 flags);
    CDDPalette* CreatePaletteFromTrailingData(void* data, u32 size, i32 flags);

    CDDPalette* LoadTrailingRgbPalette(const char* path, i32 flags);
    b32 LoadDisplayPaletteFromFile(const char* path, i32 tag);
    b32 SetDisplayPaletteFromRgb(u8* rgb, i32 tag);

    b32 SetDisplayPaletteFromTrailingRgb(u8* data, u32 size, i32 tag);

    b32 SetDisplayPaletteFrom(CDDPalette* pal, i32 tag);
    b32 SetDisplayPaletteDirect(PALETTEENTRY* entries, i32 tag);

    b32 ComputeColorMasks();

    HRESULT SetDisplayMode(i32 width, i32 height, ColorDepth bpp, i32 refreshRate, i32 flags);

    IDirectDraw2* m_device;

    IDirectDraw* m_directDraw1;

    DDCAPS m_driverCaps;
    DDCAPS m_helCaps;
    DDCAPS m_caps;
    CPtrList m_surfaces;
    CPtrList m_palettes;
    CPtrArray m_displayModes;

    DDSURFACEDESC* GetModeDesc(i32 index) {
        return static_cast<DDSURFACEDESC*>(m_displayModes.GetAt(index));
    }
    void FreeDisplayModes() {
        for (i32 i = 0; i < m_displayModes.GetSize(); i++) {
            delete GetModeDesc(i);
        }
        m_displayModes.RemoveAll();
    }
    DDSURFACEDESC m_surfaceDesc;
    i32 m_bankSwitchedCaps;

    ColorDepth m_displayColorDepth;

    PALETTEENTRY m_palette[PALETTE_ENTRY_COUNT];
    b32 m_hasPalette;
    i32 m_paletteTag;
    DDrawDeviceError m_lastError;
};

#endif // GRUNTZ_DDRAWMGR_DDRAWMGR_H
