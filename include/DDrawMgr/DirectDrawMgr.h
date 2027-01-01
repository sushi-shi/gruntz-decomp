#ifndef GRUNTZ_CDIRECTDRAWMGR_H
#define GRUNTZ_CDIRECTDRAWMGR_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>

struct IDirectDraw;
struct IDirectDraw2;
struct IDirectDrawPalette;

void __cdecl DDrawLogLine(char* fmt, ...);

struct DisplayResolution {
    i32 m_width;
    i32 m_height;
};

struct CDDPalette {
public:
    CDDPalette() {
        m_palette = NULL;
        m_pos = NULL;
        m_reserved = 0;
        m_entries = NULL;
        m_readbackEntries = NULL;
        m_active = false;
        m_sourcePalette = NULL;
        m_targetPalette = NULL;
        m_firstColorIndex = 0;
        m_colorCount = 0;
    }

    ~CDDPalette() {
        Destroy();
    }

    b32 LoadFromFile(IDirectDraw2* dd, char* sFile, u32 flags);

    b32 Create(IDirectDraw2* dd, PALETTEENTRY* entries, u32 flags);
    b32 LoadBmp(IDirectDraw2* dd, char* filename, u32 flags);
    b32 LoadPcx(IDirectDraw2* dd, char* filename, u32 flags);
    b32 CreateRGB(IDirectDraw2* dd, u8* rgb, u32 flags);
    b32 CreateFromTrailing(IDirectDraw2* dd, void* data, u32 size, u32 flags);
    b32 LoadPal(IDirectDraw2* dd, char* filename, u32 flags);
    b32 LoadRes(IDirectDraw2* dd, char* filename, u32 flags);
    void Destroy();
    void GetEntries();

    HRESULT SetEntries(u32 start, u32 count, PALETTEENTRY* entries, i32 flags);
    HRESULT SetEntries(i32 start, i32 count, RGBQUAD* quads, i32 flags);
    HRESULT SetEntries(i32 start, i32 count, u8* rgb, i32 flags);

    void FadeRange(i32 start, i32 count, u8 r, u8 g, u8 b, i32 durationMs);

    void StartFadeToColor(i32 start, i32 count, u8 r, u8 g, u8 b, i32 durationMs);
    void StartFadeToPalette(i32 start, i32 count, PALETTEENTRY* target, i32 durationMs);
    b32 Tick();
    void Flush();

    void BlendRange(i32 pct, i32 start, i32 count, u8 r, u8 g, u8 b);
    void FadeToPalette(i32 start, i32 count, PALETTEENTRY* target, i32 durationMs);
    void Apply(i32 flags);
    HRESULT SetRange(i32 start, i32 count, u8 r, u8 g, u8 b, u32 flags);
    b32 CaptureSystemPalette();
    void DumpEntries();

    POSITION m_pos;

    IDirectDrawPalette* m_palette;
    // @identity-TODO: constructor and Destroy zero this word; no consumer identifies it.
    i32 m_reserved;

    PALETTEENTRY* m_entries;
    PALETTEENTRY* m_readbackEntries;
    PALETTEENTRY* m_targetPalette;
    PALETTEENTRY* m_sourcePalette;

    PALETTEENTRY m_fixedColor;
    i32 m_durationMs;
    i32 m_startTimeMs;
    i32 m_lastElapsedMs;
    i32 m_firstColorIndex;
    i32 m_colorCount;
    b32 m_active;
};

struct DDModeInfo {
    i32 m_width;
    i32 m_height;
    ColorDepth m_bpp;
};

class CSmackMgr;

extern i32 RestoreLostSurfaces();

HRESULT WINAPI DdEnumModesCallback(DDSURFACEDESC* mode, LPVOID context);

#include <ddraw.h>
#include <stdio.h>

extern i32 (*g_restoreHandler)();
class CDirectDrawMgr;

extern CDirectDrawMgr* g_directDrawMgr;

void BuildColorChannelTables();
BOOL WINAPI CreateDirectDrawVia(GUID* lpGuid, LPSTR driverDesc, LPSTR driverName, LPVOID context);

#endif // GRUNTZ_CDIRECTDRAWMGR_H
