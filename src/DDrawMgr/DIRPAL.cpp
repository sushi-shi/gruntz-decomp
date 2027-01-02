#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDPalette.h>
#include <DDrawMgr/DirPal.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/PixelShift.h>
#include <Image/FileImageRecords.h>
#include <SafeDelete.h>

#include <ddraw.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define DIRPAL_FILE "C:\\Proj\\DDrawMgr\\DIRPAL.CPP"

// One byte of a colour that has gone `position` of `length` from one value to another.
#define FADE_CHANNEL(from, to, position, length)                                                   \
    static_cast<u8>(((to) - (from)) * (position) / (length) + (from))

DATA(0x002bed00)
CDirectDrawMgr* g_directDrawMgr = NULL;

RVA(0x00147390, 0x78)
b32 CDDPalette::Create(IDirectDraw2* dd, PALETTEENTRY* entries, u32 flags) {
    m_entries = new PALETTEENTRY[PALETTE_ENTRY_COUNT];

    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_entries[i] = entries[i];
    }
    m_readbackEntries = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
    HRESULT hr = dd->CreatePalette(flags, entries, &m_palette, NULL);
    if (hr == DD_OK) {
        return true;
    }
    CDirectDrawMgr::ReportError(DIRPAL_FILE, 75, hr);
    return false;
}

RVA(0x00147410, 0xbc)
b32 CDDPalette::LoadFromFile(IDirectDraw2* dd, char* sFile, u32 flags) {
    char* pExt = strrchr(sFile, '.');
    if (pExt && stricmp(pExt, ".BMP") == 0) {
        return LoadBmp(dd, sFile, flags);
    } else if (pExt && stricmp(pExt, ".PCX") == 0) {
        return LoadPcx(dd, sFile, flags);
    } else if (pExt && stricmp(pExt, ".PAL") == 0) {
        return LoadPal(dd, sFile, flags);
    }
    return LoadRes(dd, sFile, flags);
}

RVA(0x001474d0, 0x60)
b32 CDDPalette::CreateRGB(IDirectDraw2* dd, u8* rgb, u32 flags) {
    PALETTEENTRY entries[PALETTE_ENTRY_COUNT];

    COPY_RGB_PALETTE(entries, rgb, i, PALETTE_ENTRY_COUNT)
    return Create(dd, entries, flags);
}

RVA(0x00147530, 0x54)
void CDDPalette::Term() {
    m_pos = NULL;
    m_unused = 0;
    if (m_palette != NULL) {
        // Retail bug: the DirectDraw palette is forgotten without a Release, so every palette the
        // game drops is leaked.
        m_palette = NULL;
    }
    SAFE_DELETE_ARRAY(m_entries);
    SAFE_DELETE_ARRAY(m_readbackEntries);
    SAFE_DELETE_ARRAY(m_sourcePalette);
    m_active = false;
}

RVA(0x00147590, 0x17e)
b32 CDDPalette::LoadBmp(IDirectDraw2* dd, char* filename, u32 flags) {
    BITMAPFILEHEADER hdr;
    PALETTEENTRY pe[PALETTE_ENTRY_COUNT];
    Bmp256Info info;
    CFile file;
    if (!file.Open(filename, CFile::modeRead, NULL)) {
        return false;
    }
    if (file.Read(&hdr, sizeof(hdr)) != sizeof(hdr)) {
        return false;
    }
    if (file.Read(&info, sizeof(info)) != sizeof(info)) {
        return false;
    }

    // Retail bug: the colors have come in with info already. This second read puts the first 1024
    // bytes of the picture over them.
    if (file.Read(info.colors, sizeof(info.colors)) != sizeof(info.colors)) {
        return false;
    }
    COPY_BGRX_PALETTE(pe, info.colors, i, PALETTE_ENTRY_COUNT)
    return Create(dd, pe, flags);
}

RVA(0x00147710, 0x122)
b32 CDDPalette::LoadPcx(IDirectDraw2* dd, char* filename, u32 flags) {
    PALETTEENTRY pe[PALETTE_ENTRY_COUNT];
    u8 rgb[PALETTE_RGB_BYTE_COUNT];
    CFile file;
    if (!file.Open(filename, CFile::modeRead, NULL)) {
        return false;
    }
    file.Seek(-PALETTE_RGB_BYTE_COUNT, CFile::end);
    if (file.Read(rgb, PALETTE_RGB_BYTE_COUNT) != PALETTE_RGB_BYTE_COUNT) {
        return false;
    }
    u8* src = rgb;
    COPY_RGB_PALETTE(pe, src, i, PALETTE_ENTRY_COUNT)
    return Create(dd, pe, flags);
}

RVA(0x00147840, 0x7e)
b32 CDDPalette::CreateFromTrailing(IDirectDraw2* dd, void* data, u32 size, u32 flags) {
    if (size < PALETTE_RGB_BYTE_COUNT) {
        return false;
    }
    PALETTEENTRY entries[PALETTE_ENTRY_COUNT];
    u8* src = static_cast<u8*>(data) + size - PALETTE_RGB_BYTE_COUNT;

    COPY_RGB_PALETTE(entries, src, i, PALETTE_ENTRY_COUNT)
    return Create(dd, entries, flags);
}

RVA(0x001478c0, 0x112)
b32 CDDPalette::LoadPal(IDirectDraw2* dd, char* filename, u32 flags) {
    PALETTEENTRY pe[PALETTE_ENTRY_COUNT];
    u8 rgb[PALETTE_RGB_BYTE_COUNT];
    CFile file;
    if (!file.Open(filename, CFile::modeRead, NULL)) {
        return false;
    }
    if (file.Read(rgb, PALETTE_RGB_BYTE_COUNT) != PALETTE_RGB_BYTE_COUNT) {
        return false;
    }
    u8* src = rgb;
    COPY_RGB_PALETTE(pe, src, i, PALETTE_ENTRY_COUNT)
    return Create(dd, pe, flags);
}

RVA(0x001479e0, 0xbb)
b32 CDDPalette::LoadRes(IDirectDraw2* dd, char* filename, u32 flags) {
    PALETTEENTRY pal[PALETTE_ENTRY_COUNT];
    HRSRC resource = FindResourceA(g_resModule, filename, "PALETTE");
    if (!resource) {
        return false;
    }
    HGLOBAL hg = LoadResource(g_resModule, resource);
    if (!hg) {
        return false;
    }
    u8* src = static_cast<u8*>(LockResource(hg));
    if (!src) {
        return false;
    }
    COPY_RGB_PALETTE(pal, src, i, PALETTE_ENTRY_COUNT)
    return Create(dd, pal, flags);
}

RVA(0x00147aa0, 0x6a)
HRESULT CDDPalette::SetEntries(u32 start, u32 count, PALETTEENTRY* entries, i32 flags) {
    for (u32 i = start; i < start + count; i++) {
        m_entries[i] = entries[i - start];
    }
    if (g_directDrawMgr != NULL) {
        IDirectDraw2* dd = g_directDrawMgr->GetDirectDraw();
        dd->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
    }
    return m_palette->SetEntries(0, start, count, entries);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147b10, 0x8b)
HRESULT CDDPalette::SetEntries(i32 start, i32 count, RGBQUAD* quads, i32 flags) {
    PALETTEENTRY* buf = new PALETTEENTRY[count];
    if (buf == NULL) {
        return DDERR_INVALIDPARAMS;
    }

    COPY_BGRX_PALETTE(buf, quads, i, count)
    HRESULT hr = SetEntries(start, count, buf, flags);
    delete[] buf;
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147ba0, 0x82)
HRESULT CDDPalette::SetEntries(i32 start, i32 count, u8* rgb, i32 flags) {
    PALETTEENTRY* buf = new PALETTEENTRY[count];
    if (buf == NULL) {
        return DDERR_INVALIDPARAMS;
    }

    COPY_RGB_PALETTE(buf, rgb, i, count)
    HRESULT hr = SetEntries(start, count, buf, flags);
    delete[] buf;
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147c30, 0x4d)
void CDDPalette::GetEntries() {
    if (m_readbackEntries == NULL) {
        m_readbackEntries = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
        if (m_readbackEntries == NULL) {
            return;
        }
    }
    HRESULT hr = m_palette->GetEntries(0, 0, PALETTE_ENTRY_COUNT, m_readbackEntries);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 613, hr);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147c80, 0x4d)
void CDDPalette::Apply(i32 flags) {
    PALETTEENTRY* readback = m_readbackEntries;
    if (readback == NULL) {
        return;
    }
    for (u32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_entries[i] = readback[i];
    }
    if (g_directDrawMgr != NULL) {
        IDirectDraw2* dd = g_directDrawMgr->GetDirectDraw();
        dd->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
    }
    m_palette->SetEntries(0, 0, PALETTE_ENTRY_COUNT, readback);
}

RVA(0x00147cd0, 0x78)
HRESULT CDDPalette::SetRange(i32 start, i32 count, u8 r, u8 g, u8 b, u32 flags) {
    for (i32 i = start; i < start + count; i++) {
        m_entries[i].peRed = r;
        m_entries[i].peGreen = g;
        m_entries[i].peBlue = b;
    }
    HRESULT hr = m_palette->SetEntries(flags, start, count, m_entries + start);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 675, hr);
    }
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147d50, 0x1d2)
void CDDPalette::FadeRange(i32 start, i32 count, u8 r, u8 g, u8 b, i32 durationMs) {
    HRESULT hr = m_palette->GetEntries(0, 0, PALETTE_ENTRY_COUNT, m_entries);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 704, hr);
    }
    PALETTEENTRY* snapshot = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        snapshot[i] = m_entries[i];
    }
    u32 t0 = timeGetTime();
    i32 prev = 9;

    for (i32 t = 10; t < static_cast<u32>(durationMs); t = timeGetTime() - t0) {
        if (t != prev) {
            for (i32 j = start; j < start + count; j++) {
                m_entries[j].peRed = FADE_CHANNEL(snapshot[j].peRed, r, t, durationMs);
                m_entries[j].peGreen = FADE_CHANNEL(snapshot[j].peGreen, g, t, durationMs);
                m_entries[j].peBlue = FADE_CHANNEL(snapshot[j].peBlue, b, t, durationMs);
            }
            m_palette->SetEntries(0, start, count, m_entries + start);
        }
        prev = t;
    }
    SetRange(start, count, r, g, b, 0);
    delete[] snapshot;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147f30, 0xbe)
void CDDPalette::StartFadeToColor(i32 start, i32 count, u8 r, u8 g, u8 b, i32 durationMs) {
    if (m_active) {
        Flush();
    }
    HRESULT hr = m_palette->GetEntries(0, 0, PALETTE_ENTRY_COUNT, m_entries);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 785, hr);
    }
    m_firstColorIndex = start;
    m_colorCount = count;
    m_durationMs = durationMs;
    m_startTimeMs = timeGetTime();
    m_lastElapsedMs = PALETTE_FADE_NOT_TICKED;
    m_targetPalette = NULL;
    m_fixedColor.peRed = r;
    m_fixedColor.peGreen = g;
    m_fixedColor.peBlue = b;
    if (!m_sourcePalette) {
        m_sourcePalette = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
    }
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_sourcePalette[i] = m_entries[i];
    }
    m_active = true;
    Tick();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00147ff0, 0xa9)
void CDDPalette::StartFadeToPalette(i32 start, i32 count, PALETTEENTRY* target, i32 durationMs) {
    if (m_active) {
        Flush();
    }
    HRESULT hr = m_palette->GetEntries(0, 0, PALETTE_ENTRY_COUNT, m_entries);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 843, hr);
    }
    m_firstColorIndex = start;
    m_colorCount = count;
    m_durationMs = durationMs;
    m_startTimeMs = timeGetTime();
    m_targetPalette = target;
    m_lastElapsedMs = PALETTE_FADE_NOT_TICKED;
    if (!m_sourcePalette) {
        m_sourcePalette = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
    }
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_sourcePalette[i] = m_entries[i];
    }
    m_active = true;
    Tick();
}

RVA(0x001480a0, 0x1a7)
b32 CDDPalette::Tick() {
    if (!m_active) {
        return false;
    }
    i32 elapsed = timeGetTime() - m_startTimeMs;
    if (elapsed >= static_cast<u32>(m_durationMs)) {
        Flush();
        return false;
    }
    if (m_targetPalette != NULL) {
        if (elapsed != m_lastElapsedMs) {
            for (i32 i = m_firstColorIndex; i < m_firstColorIndex + m_colorCount; i++) {
                m_entries[i].peRed = FADE_CHANNEL(
                    m_sourcePalette[i].peRed,
                    m_targetPalette[i].peRed,
                    elapsed,
                    m_durationMs
                );
                m_entries[i].peGreen = FADE_CHANNEL(
                    m_sourcePalette[i].peGreen,
                    m_targetPalette[i].peGreen,
                    elapsed,
                    m_durationMs
                );
                m_entries[i].peBlue = FADE_CHANNEL(
                    m_sourcePalette[i].peBlue,
                    m_targetPalette[i].peBlue,
                    elapsed,
                    m_durationMs
                );
            }
            m_palette
                ->SetEntries(0, m_firstColorIndex, m_colorCount, m_entries + m_firstColorIndex);
        }
    } else {
        if (elapsed != m_lastElapsedMs) {
            for (i32 i = m_firstColorIndex; i < m_firstColorIndex + m_colorCount; i++) {
                m_entries[i].peRed = FADE_CHANNEL(
                    m_sourcePalette[i].peRed,
                    m_fixedColor.peRed,
                    elapsed,
                    m_durationMs
                );
                m_entries[i].peGreen = FADE_CHANNEL(
                    m_sourcePalette[i].peGreen,
                    m_fixedColor.peGreen,
                    elapsed,
                    m_durationMs
                );
                m_entries[i].peBlue = FADE_CHANNEL(
                    m_sourcePalette[i].peBlue,
                    m_fixedColor.peBlue,
                    elapsed,
                    m_durationMs
                );
            }
            m_palette
                ->SetEntries(0, m_firstColorIndex, m_colorCount, m_entries + m_firstColorIndex);
        }
    }
    m_lastElapsedMs = elapsed;
    return true;
}

RVA(0x00148250, 0x61)
void CDDPalette::Flush() {
    if (!m_active) {
        return;
    }
    m_active = false;
    if (m_targetPalette != NULL) {
        // Retail bug: Tick takes the colors from m_targetPalette + m_firstColorIndex, but this ends
        // the fade with the first ones of the palette.
        SetEntries(m_firstColorIndex, m_colorCount, m_targetPalette, 0);
        m_targetPalette = NULL;
    } else {
        PALETTEENTRY pe = m_fixedColor;
        SetRange(m_firstColorIndex, m_colorCount, pe.peRed, pe.peGreen, pe.peBlue, 0);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001482c0, 0x11f)
void CDDPalette::BlendRange(i32 pct, i32 start, i32 count, u8 r, u8 g, u8 b) {
    for (i32 i = start; i < start + count; i++) {
        m_entries[i].peRed = FADE_CHANNEL(m_entries[i].peRed, r, pct, 100);
        m_entries[i].peGreen = FADE_CHANNEL(m_entries[i].peGreen, g, pct, 100);
        m_entries[i].peBlue = FADE_CHANNEL(m_entries[i].peBlue, b, pct, 100);
    }
    HRESULT hr = m_palette->SetEntries(0, start, count, m_entries + start);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 1030, hr);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001483e0, 0x1c9)
void CDDPalette::FadeToPalette(i32 start, i32 count, PALETTEENTRY* target, i32 durationMs) {
    HRESULT hr = m_palette->GetEntries(0, 0, PALETTE_ENTRY_COUNT, m_entries);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 1055, hr);
    }
    PALETTEENTRY* snapshot = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        snapshot[i] = m_entries[i];
    }
    u32 t0 = timeGetTime();
    i32 prev = 9;

    for (i32 t = 10; t < static_cast<u32>(durationMs); t = timeGetTime() - t0) {
        if (t != prev) {
            for (i32 i = start; i < start + count; i++) {
                m_entries[i].peRed =
                    FADE_CHANNEL(snapshot[i].peRed, target[i].peRed, t, durationMs);
                m_entries[i].peGreen =
                    FADE_CHANNEL(snapshot[i].peGreen, target[i].peGreen, t, durationMs);
                m_entries[i].peBlue =
                    FADE_CHANNEL(snapshot[i].peBlue, target[i].peBlue, t, durationMs);
            }
            m_palette->SetEntries(0, start, count, m_entries + start);
        }
        prev = t;
    }
    // Retail bug: the loop takes the colors from target + start, but this ends the fade with the
    // first ones of the palette.
    SetEntries(start, count, target, 0);
    delete[] snapshot;
}

RVA(0x001485b0, 0x162)
b32 CDDPalette::MakeIdentity() {
    HDC hDC = CreateDCA("DISPLAY", NULL, NULL, NULL);
    if (hDC) {
        i32 nNumPalColors = GetDeviceCaps(hDC, SIZEPALETTE);
        i32 nNumSysColors = GetDeviceCaps(hDC, NUMRESERVED);
        LogPal256 lp;
        lp.version = LOGICAL_PALETTE_VERSION;
        lp.numEntries = PALETTE_ENTRY_COUNT;
        // Retail bug: where one of the two calls fails the device context is not deleted.
        if (GetSystemPaletteEntries(hDC, 0, nNumSysColors / 2, lp.pes)
            && GetSystemPaletteEntries(
                hDC,
                nNumPalColors - nNumSysColors / 2,
                nNumSysColors / 2,
                &lp.pes[lp.numEntries - nNumSysColors / 2]
            )) {
            DeleteDC(hDC);
            PALETTEENTRY* dest = m_entries;
            if (dest) {
                i32 i;
                for (i = 0; i < nNumSysColors / 2; i++) {
                    dest[i].peRed = lp.pes[i].peRed;
                    dest[i].peGreen = lp.pes[i].peGreen;
                    dest[i].peBlue = lp.pes[i].peBlue;
                }
                for (i = nNumPalColors - nNumSysColors / 2; i < nNumPalColors; i++) {
                    dest[i].peRed = lp.pes[i].peRed;
                    dest[i].peGreen = lp.pes[i].peGreen;
                    dest[i].peBlue = lp.pes[i].peBlue;
                }
                HRESULT hr = SetEntries(0, PALETTE_ENTRY_COUNT, dest, 0);
                if (hr == DD_OK) {
                    return true;
                }
                CDirectDrawMgr::ReportError(DIRPAL_FILE, 1173, hr);
            }
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00148720, 0x9f)
b32 CDDPalette::ClearSystemPalette() {
    HDC hScreenDC = GetDC(NULL);
    if (hScreenDC != NULL) {
        LogPal256 sysPal;
        sysPal.version = LOGICAL_PALETTE_VERSION;
        sysPal.numEntries = PALETTE_ENTRY_COUNT;
        for (i32 iPal = 0; iPal < PALETTE_ENTRY_COUNT; iPal++) {
            sysPal.pes[iPal].peRed = 0;
            sysPal.pes[iPal].peGreen = 0;
            sysPal.pes[iPal].peBlue = 0;
            sysPal.pes[iPal].peFlags = PC_NOCOLLAPSE;
        }
        // API-forced: a LOGPALETTE declares room for one entry only.
        HPALETTE hScreenPal = CreatePalette(reinterpret_cast<LOGPALETTE*>(&sysPal));
        if (hScreenPal != NULL) {
            hScreenPal = SelectPalette(hScreenDC, hScreenPal, FALSE);
            RealizePalette(hScreenDC);
            hScreenPal = SelectPalette(hScreenDC, hScreenPal, FALSE);
            DeleteObject(hScreenPal);
            ReleaseDC(NULL, hScreenDC);
            return true;
        }
        ReleaseDC(NULL, hScreenDC);
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001487c0, 0x77)
void CDDPalette::DumpEntries() {
    PALETTEENTRY entries[PALETTE_ENTRY_COUNT];
    HRESULT hr = m_palette->GetEntries(0, 0, PALETTE_ENTRY_COUNT, entries);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRPAL_FILE, 1252, hr);
        return;
    }
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        DDrawLogLine(
            "I:%03i R:%03i G:%03i B:%03i\n",
            i,
            entries[i].peRed,
            entries[i].peGreen,
            entries[i].peBlue
        );
    }
}
