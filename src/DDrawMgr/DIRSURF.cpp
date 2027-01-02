#include <StdAfx.h>

#include <rva.h>

#include <ComOutRef.h>
#include <DDrawMgr/BlendTable.h>
#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDPalette.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawOffscreenSurface.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/PaletteColorInline.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/PixelFormatMacros.h>
#include <DDrawMgr/PixelShift.h>
#include <DDrawMgr/WallProject.h>
#include <Enums.h>
#include <Image/ByteRunEncoding.h>
#include <Image/ImageRotate.h>
#include <Image/PcxFormat.h>
#include <Image/RasterVtx.h>
#include <Lith/BDefs.h>
#include <Pix16.h>
#include <RectMacros.h>

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define DIRSURF_FILE "C:\\Proj\\DDrawMgr\\DIRSURF.CPP"

RVA_DYNINIT(0x0013e060, 0xa, g_enumSurfaceArray)
RVA_DYNINIT(0x0013e070, 0xa, g_enumSurfaceArray)
RVA_DYNINIT(0x0013e080, 0xe, g_enumSurfaceArray)
RVA_DYNINIT(0x0013e090, 0xa, g_enumSurfaceArray)
DATA(0x00253c88)
CPtrArray g_enumSurfaceArray;

DATA(0x00253ca0)
u16 g_BlendGreen[BLEND_LEVEL_COUNT][BLEND_CHANNEL_VALUE_COUNT][BLEND_CHANNEL_VALUE_COUNT];
DATA(0x00263ca0)
u16 g_BlendBlue[BLEND_LEVEL_COUNT][BLEND_CHANNEL_VALUE_COUNT][BLEND_CHANNEL_VALUE_COUNT];
DATA(0x00273ca0)
u16 g_BlendRed[BLEND_LEVEL_COUNT][BLEND_CHANNEL_VALUE_COUNT][BLEND_CHANNEL_VALUE_COUNT];

DATA(0x00283ca0)
u16 g_pal16[256];
DATA(0x00283ea0)
i32 g_dwLeftShiftR;
DATA(0x00283ea4)
i32 g_dwLeftShiftG;
DATA(0x00283ea8)
i32 g_dwLeftShiftB;

DATA(0x00283eac)
i32 g_dwRightShiftR;
DATA(0x00283eb0)
i32 g_dwRightShiftG;
DATA(0x00283eb4)
i32 g_dwRightShiftB;

RVA(0x0013e0a0, 0x27)
b32 CDirectDrawSurface::Init(CDirectDrawMgr* manager, const DDSURFACEDESC* desc) {
    if (desc != NULL) {
        memcpy(&m_ddsd, desc, sizeof(m_ddsd));
    }
    return CreateSurface(manager);
}

RVA(0x0013e0d0, 0x66)
b32 CDirectDrawSurface::Init(
    CDirectDrawMgr* manager,
    i32 width,
    i32 height,
    ColorDepth bitDepth,
    i32 caps
) {
    memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_ddsd.ddsCaps.dwCaps = caps;
    m_ddsd.dwWidth = width;
    m_ddsd.dwHeight = height;
    m_ddsd.dwSize = sizeof(DDSURFACEDESC);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    if (bitDepth != BPP_UNSET && bitDepth != manager->m_displayColorDepth) {
        m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
        m_ddsd.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        m_ddsd.ddpfPixelFormat.dwRGBBitCount = bitDepth;
    }
    return CreateSurface(manager);
}

RVA(0x0013e140, 0x1a0)
b32 CDirectDrawSurface::Init(IDirectDrawSurface* surface) {
    m_ddSurface = surface;
    memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_ddsd.dwSize = sizeof(DDSURFACEDESC);
    HRESULT hr = m_ddSurface->GetSurfaceDesc(&m_ddsd);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 126, hr);
    }

    ColorDepth bits = static_cast<ColorDepth>(m_ddsd.ddpfPixelFormat.dwRGBBitCount);
    m_hasColorKey = false;
    m_bitDepth = bits;

    switch (bits) {
        case BPP_PALETTED_8:
            m_bytesPerRow = m_ddsd.dwWidth;
            break;
        case BPP_RGB_16:
            m_bytesPerRow = m_ddsd.dwWidth * PIXEL16_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_24:
            m_bytesPerRow = m_ddsd.dwWidth * PIXEL24_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_32:
            m_bytesPerRow = m_ddsd.dwWidth * PIXEL32_BYTES_PER_PIXEL;
            break;
        default:
            m_bytesPerRow = m_ddsd.dwWidth;
            break;
    }

    switch (bits) {
        case BPP_PALETTED_8:
            m_bytesPerPixel = PIXEL8_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_16:
            m_bytesPerPixel = PIXEL16_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_24:
            m_bytesPerPixel = PIXEL24_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_32:
            m_bytesPerPixel = PIXEL32_BYTES_PER_PIXEL;
            break;
        default:
            m_bytesPerPixel = PIXEL8_BYTES_PER_PIXEL;
            break;
    }

    m_pixelsPerRow = static_cast<u32>(m_ddsd.lPitch) / static_cast<u32>(m_bytesPerPixel);
    m_fullRect.left = 0;
    m_fullRect.top = 0;
    m_fullRect.right = m_ddsd.dwWidth;
    m_fullRect.bottom = m_ddsd.dwHeight;
    m_imageBytes = m_ddsd.dwHeight * m_bytesPerRow;
    m_flags |= SURFACE_FLAG_BORROWED;
    return true;
}

RVA(0x0013e2e0, 0x1f0)
b32 CDirectDrawSurface::CreateSurface(CDirectDrawMgr* manager) {
    if (manager->GetDirectDraw() == NULL) {
        return false;
    }

    HRESULT hr = manager->GetDirectDraw()->CreateSurface(&m_ddsd, &m_ddSurface1, NULL);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 213, hr);
        return false;
    }

    hr = m_ddSurface1->QueryInterface(IID_IDirectDrawSurface3, PtrOut(&m_ddSurface));
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(NULL, 0, hr);
        return false;
    }

    memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_ddsd.dwSize = sizeof(DDSURFACEDESC);
    hr = m_ddSurface->GetSurfaceDesc(&m_ddsd);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 235, hr);
    }

    ColorDepth bits = static_cast<ColorDepth>(m_ddsd.ddpfPixelFormat.dwRGBBitCount);
    m_hasColorKey = false;
    m_bitDepth = bits;
    switch (bits) {
        case BPP_PALETTED_8:
            m_bytesPerRow = m_ddsd.dwWidth;
            break;
        case BPP_RGB_16:
            m_bytesPerRow = m_ddsd.dwWidth * PIXEL16_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_24:
            m_bytesPerRow = m_ddsd.dwWidth * PIXEL24_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_32:
            m_bytesPerRow = m_ddsd.dwWidth * PIXEL32_BYTES_PER_PIXEL;
            break;
        default:
            m_bytesPerRow = m_ddsd.dwWidth;
            break;
    }

    switch (bits) {
        case BPP_PALETTED_8:
            m_bytesPerPixel = PIXEL8_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_16:
            m_bytesPerPixel = PIXEL16_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_24:
            m_bytesPerPixel = PIXEL24_BYTES_PER_PIXEL;
            break;
        case BPP_RGB_32:
            m_bytesPerPixel = PIXEL32_BYTES_PER_PIXEL;
            break;
        default:
            m_bytesPerPixel = PIXEL8_BYTES_PER_PIXEL;
            break;
    }

    m_pixelsPerRow = static_cast<u32>(m_ddsd.lPitch) / static_cast<u32>(m_bytesPerPixel);
    m_fullRect.left = 0;
    m_fullRect.top = 0;
    m_fullRect.right = m_ddsd.dwWidth;
    m_fullRect.bottom = m_ddsd.dwHeight;
    m_imageBytes = m_ddsd.dwHeight * m_bytesPerRow;
    return true;
}

RVA(0x0013e4d0, 0x7e)
void CDirectDrawSurface::Term() {
    for (u32 i = 0; i < static_cast<u32>(m_attachedSurfaces.GetSize()); i++) {
        CDirectDrawSurface* e = static_cast<CDirectDrawSurface*>(m_attachedSurfaces[i]);
        delete e;
    }
    m_attachedSurfaces.RemoveAll();
    if (m_ddSurface != NULL) {
        if ((m_flags & SURFACE_FLAG_BORROWED) == 0) {
            m_ddSurface->Release();
        }
        m_ddSurface = NULL;
    }
    if (m_ddSurface1 != NULL) {
        if ((m_flags & SURFACE_FLAG_BORROWED) == 0) {
            m_ddSurface1->Release();
        }
        m_ddSurface1 = NULL;
    }
    m_restoreCallback = NULL;
}

RVA(0x0013e550, 0x71)
b32 CDirectDrawSurface::LoadFromMemory(
    CDirectDrawMgr* manager,
    void* data,
    FileImageFormat format,
    u32 dataSize,
    u32 colorKey
) {
    if (dataSize == 0) {
        return false;
    }
    switch (format) {
        case FMT_PID:
            if (!DecodePid(manager, static_cast<PidHeader*>(data), dataSize, colorKey)) {
                return false;
            }
            break;
        case FMT_PCX:
            if (!DecodePcx(manager, static_cast<PcxHeader*>(data), dataSize)) {
                return false;
            }
            break;
        case FMT_BMP:
            if (!DecodeBmp(manager, static_cast<BmpFileImage*>(data), dataSize)) {
                return false;
            }
            break;
        default:
            return false;
    }
    return true;
}

RVA(0x0013e5d0, 0xb1)
b32 CDirectDrawSurface::LoadFromFile(CDirectDrawMgr* manager, char* sFile, u32 colorKey) {
    char* pExt = strrchr(sFile, '.');
    if (pExt && stricmp(pExt, ".BMP") == 0) {
        if (!LoadBmp(manager, sFile)) {
            return false;
        }
    } else if (pExt && stricmp(pExt, ".PCX") == 0) {
        if (!LoadPcx(manager, sFile)) {
            return false;
        }
    } else if (pExt && stricmp(pExt, ".PID") == 0) {
        if (!LoadPid(manager, sFile, colorKey)) {
            return false;
        }
    }
    // Retail bug: a file with any other extension is not loaded at all, and the answer is that it
    // was.
    return true;
}

RVA(0x0013e690, 0x35)
b32 CDirectDrawSurface::SetPalette(CDDPalette* palette, i32 unused) {
    HRESULT hr = m_ddSurface->SetPalette(palette->m_palette);
    if (hr == DD_OK) {
        return true;
    }
    CDirectDrawMgr::ReportError(DIRSURF_FILE, 466, hr);
    return false;
}

RVA(0x0013e6d0, 0x88)
void* CDirectDrawSurface::Lock(RECT* rect) {
    HRESULT hr = m_ddSurface->Lock(rect, &m_ddsd, DDLOCK_WAIT, NULL);
    if (hr == DD_OK) {
        return m_ddsd.lpSurface;
    }
    if (hr == DDERR_SURFACELOST) {
        if (!RestoreSurface()) {
            return NULL;
        }
        // Retail bug: the second attempt locks the whole surface and not rect, so the caller gets
        // the address of another pixel.
        hr = m_ddSurface->Lock(NULL, &m_ddsd, DDLOCK_WAIT, NULL);
        if (hr == DD_OK) {
            return m_ddsd.lpSurface;
        }
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 515, hr);
        return NULL;
    }
    CDirectDrawMgr::ReportError(DIRSURF_FILE, 521, hr);
    return NULL;
}

RVA(0x0013e760, 0x63)
b32 CDirectDrawSurface::Fill(u32 color) {
    DDBLTFX fx;
    memset(&fx, 0, sizeof(fx));
    fx.dwSize = sizeof(fx);
    fx.dwFillColor = color;
    HRESULT hr = BltEx(NULL, NULL, NULL, DDBLT_WAIT | DDBLT_COLORFILL, &fx);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 556, hr);
    }
    return hr == DD_OK;
}

RVA(0x0013e7d0, 0x73)
b32 CDirectDrawSurface::FillRect(RECT* dstRect, i32 fillColor) {
    if (dstRect == NULL) {
        return false;
    }
    DDBLTFX fx;
    memset(&fx, 0, sizeof(fx));
    fx.dwSize = sizeof(DDBLTFX);
    fx.dwFillColor = fillColor;
    HRESULT hr = BltEx(dstRect, NULL, NULL, DDBLT_WAIT | DDBLT_COLORFILL, &fx);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 621, hr);
    }
    return hr == DD_OK;
}

RVA(0x0013e850, 0x93)
i32 CDirectDrawSurface::Flip(CDirectDrawSurface* target) {
    IDirectDrawSurface* tsurf = NULL;
    if (target != NULL) {
        tsurf = target->GetDirectDrawSurface();
    }
    HRESULT hr = m_ddSurface->Flip(tsurf, DDFLIP_WAIT);
    if (hr == DD_OK) {
        return DD_OK;
    }
    if (hr == DDERR_SURFACELOST) {
        if (!RestoreSurface()) {
            return hr;
        }
        hr = m_ddSurface->Flip(tsurf, DDFLIP_WAIT);
        if (hr == DD_OK) {
            return DD_OK;
        }
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 686, hr);
        return hr;
    }
    CDirectDrawMgr::ReportError(DIRSURF_FILE, 692, hr);
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013e8f0, 0xb0)
void CDirectDrawSurface::EnumAttachedSurfaces() {
    for (u32 i = 0; i < static_cast<u32>(m_attachedSurfaces.GetSize()); i++) {
        // Retail bug: the surfaces of the last call are in m_attachedSurfaces. The global array is
        // empty here, and what is deleted is read from behind it.
        CDirectDrawSurface* item = static_cast<CDirectDrawSurface*>(g_enumSurfaceArray[i]);
        delete item;
    }
    m_attachedSurfaces.RemoveAll();
    g_enumSurfaceArray.RemoveAll();
    HRESULT hr = m_ddSurface->EnumAttachedSurfaces(NULL, &EnumAttachedSurfacesCallback);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 733, hr);
    }
    for (u32 j = 0; j < static_cast<u32>(g_enumSurfaceArray.GetSize()); j++) {
        m_attachedSurfaces.Add(g_enumSurfaceArray[j]);
    }
    g_enumSurfaceArray.RemoveAll();
}

RVA(0x0013e9a0, 0xcc)
HRESULT __stdcall
EnumAttachedSurfacesCallback(IDirectDrawSurface* surf, DDSURFACEDESC* desc, void* ctx) {
    IDirectDrawSurface* payload = NULL;
    HRESULT hr = surf->QueryInterface(IID_IDirectDrawSurface3, PtrOut(&payload));
    if (hr == DD_OK) {
        CDirectDrawSurface* item = new CDirectDrawSurface;

        // Retail bug: Term does not release a surface that was handed to Init, so the reference
        // QueryInterface took is never given back.
        if (!item->Init(payload)) {
            delete item;
        } else {
            g_enumSurfaceArray.Add(item);
        }
    }
    return DDENUMRET_OK;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013ea70, 0x21)
CDirectDrawSurface* CDirectDrawSurface::GetAttachedSurface(i32 i) {
    if (i >= 0 && i < m_attachedSurfaces.GetSize()) {
        return static_cast<CDirectDrawSurface*>(m_attachedSurfaces.GetAt(i));
    }
    return NULL;
}

RVA(0x0013eaa0, 0x39)
i32 CDirectDrawSurface::SetColorKey(u32 flags, DDCOLORKEY* key) {
    HRESULT hr = m_ddSurface->SetColorKey(flags, key);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 851, hr);
        return hr;
    }
    return DD_OK;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013eae0, 0x24)
i32 CDirectDrawSurface::SetColorKeyVal(u32 flags, u32 key) {
    DDCOLORKEY ck;
    ck.dwColorSpaceLowValue = key;
    ck.dwColorSpaceHighValue = key;
    return SetColorKey(flags, &ck);
}
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013eb10, 0x28)
i32 CDirectDrawSurface::SetColorKeyRange(u32 flags, u32 lo, u32 hi) {
    DDCOLORKEY ck;
    ck.dwColorSpaceLowValue = lo;
    ck.dwColorSpaceHighValue = hi;
    return SetColorKey(flags, &ck);
}

RVA(0x0013eb40, 0x3c)
void CDirectDrawSurface::SetSrcColorKey(u32 key) {
    DDCOLORKEY ck;
    ck.dwColorSpaceLowValue = key;
    ck.dwColorSpaceHighValue = key;
    if (static_cast<i32>(key) != COLORKEY_NONE) {
        m_hasColorKey = true;
    } else {
        m_hasColorKey = false;
    }
    SetColorKey(DDCKEY_SRCBLT, &ck);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013eb80, 0x21)
i32 CDirectDrawSurface::SetDestColorKey(u32 key) {
    DDCOLORKEY ck;
    ck.dwColorSpaceLowValue = key;
    ck.dwColorSpaceHighValue = key;
    return SetColorKey(DDCKEY_DESTBLT, &ck);
}

RVA(0x0013ebb0, 0x126)
void CDirectDrawSurface::Invert() {
    if (GetHeight() <= 1) {
        return;
    }
    u8* bits = static_cast<u8*>(Lock(NULL));
    if (bits == NULL) {
        return;
    }
    // Retail bug: the rows are counted in pixels and moved in bytes, so on a 16-bit surface only
    // the left half of the picture is turned over. m_bytesPerRow is the length.
    u8* line = new u8[GetWidth()];
    if (line == NULL) {
        Unlock();
        return;
    }

    // The locals and the loops of the surviving CDib::Invert.
    u32 k, s, d;
    i32 j;
    i32 width = GetWidth();
    i32 height = GetHeight();

    for (i32 i = 0; i < height / 2; i++) {
        k = GetRowOffset(i);
        for (j = 0; j < width; j++) {
            line[j] = bits[k++];
        }

        s = GetRowOffset(height - 1 - i);
        d = GetRowOffset(i);
        for (j = 0; j < width; j++) {
            bits[d++] = bits[s++];
        }

        d = GetRowOffset(height - 1 - i);
        for (j = 0; j < width; j++) {
            bits[d++] = line[j];
        }
    }

    Unlock();
    delete[] line;
}

RVA(0x0013ece0, 0xc7)
b32 CDirectDrawSurface::BlitDirect(u8* src, RasterRowOrder rowOrder) {
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            u8* dst = locked + row * m_ddsd.lPitch;
            u8* sp = src;
            i32 i = m_bytesPerRow;
            while (i-- > 0) {
                *dst++ = *sp++;
            }
            src += m_bytesPerRow;
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            u8* dst = locked + row * m_ddsd.lPitch;
            u8* sp = src;
            i32 i = m_bytesPerRow;
            while (i-- > 0) {
                *dst++ = *sp++;
            }
            src += m_bytesPerRow;
        }
    }
    Unlock();
    return true;
}

RVA(0x0013edb0, 0x78)
void CDirectDrawSurface::Clear(b32 white) {
    DDBLTFX fx;
    memset(&fx, 0, sizeof(fx));
    fx.dwSize = sizeof(fx);

    fx.dwROP = white ? WHITENESS : BLACKNESS;
    HRESULT hr = m_ddSurface->Blt(NULL, NULL, NULL, DDBLT_WAIT | DDBLT_ROP, &fx);
    if (hr != DD_OK) {
        if (white) {
            Fill(0xff);
        } else {
            Fill(0);
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013ee30, 0x29)
void CDirectDrawSurface::WaitForFlip() {
    while (m_ddSurface->GetFlipStatus(DDGFS_ISFLIPDONE) == DDERR_WASSTILLDRAWING) {
    }
}

RVA(0x0013ee60, 0x8d)
i32 CDirectDrawSurface::Blt(CDirectDrawSurface* src) {
    LPRECT srcRect = &src->m_fullRect;
    LPRECT dstRect = &m_fullRect;
    HRESULT hr = m_ddSurface->Blt(dstRect, src->GetDirectDrawSurface(), srcRect, DDBLT_WAIT, NULL);
    if (hr == DDERR_SURFACELOST) {
        if (RestoreSurface()) {
            hr = m_ddSurface->Blt(dstRect, src->GetDirectDrawSurface(), srcRect, DDBLT_WAIT, NULL);
        } else {
            return DDERR_SURFACELOST;
        }
    }
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 1164, hr);
    }
    return hr;
}

RVA(0x0013eef0, 0x98)
i32 CDirectDrawSurface::BltEx(
    RECT* dstRect,
    CDirectDrawSurface* src,
    RECT* srcRect,
    u32 flags,
    DDBLTFX* fx
) {
    HRESULT hr;
    if (src != NULL) {
        hr = m_ddSurface->Blt(dstRect, src->GetDirectDrawSurface(), srcRect, flags, fx);
    } else {
        hr = m_ddSurface->Blt(dstRect, NULL, srcRect, flags, fx);
    }
    if (hr == DDERR_SURFACELOST) {
        if (RestoreSurface()) {
            // Retail bug: src is NULL for a fill. The first attempt above allows for that, and this
            // one goes through the pointer.
            hr = m_ddSurface->Blt(dstRect, src->GetDirectDrawSurface(), srcRect, flags, fx);
        } else {
            return DDERR_SURFACELOST;
        }
    }
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 1200, hr);
    }
    return hr;
}

RVA(0x0013ef90, 0x8b)
i32 CDirectDrawSurface::BltFast(u32 x, u32 y, CDirectDrawSurface* src, RECT* srcRect, u32 trans) {
    HRESULT hr = m_ddSurface->BltFast(x, y, src->GetDirectDrawSurface(), srcRect, trans);
    if (hr == DDERR_SURFACELOST) {
        if (RestoreSurface()) {
            hr = m_ddSurface->BltFast(x, y, src->GetDirectDrawSurface(), srcRect, trans);
        } else {
            return DDERR_SURFACELOST;
        }
    }
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 1242, hr);
    }
    return hr;
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013f020, 0x43f)
b32 CDirectDrawSurface::ShadeBlt(RECT* dstRect, CDirectDrawSurface* src, RECT* srcRect, i32 shade) {
    RECT dr, sr;
    CopyRect(&dr, dstRect);
    CopyRect(&sr, srcRect);
    if (m_bytesPerPixel != PIXEL16_BYTES_PER_PIXEL) {
        return false;
    }
    i32 srcW = sr.right - sr.left;
    i32 dstW = dr.right - dr.left;
    if (dstW != srcW) {
        return false;
    }
    i32 srcH = sr.bottom - sr.top;
    i32 dstH = dr.bottom - dr.top;
    if (dstH != srcH) {
        return false;
    }
    if (dr.left < 0 || dr.top < 0 || dr.right > GetWidth() || dr.bottom > GetHeight()) {
        return false;
    }
    // Retail bug: the source rectangle is held against its own size and not the source surface's,
    // so every one that does not begin at 0 is refused.
    if (sr.left < 0 || sr.top < 0 || sr.right > srcW || sr.bottom > srcH) {
        return false;
    }

    u16* dstPix = static_cast<u16*>(Lock(NULL));
    u16* srcPix = static_cast<u16*>(src->Lock(NULL));
    dstPix += dr.top * (m_ddsd.lPitch / 2) + dr.left;
    srcPix += sr.top * (src->m_ddsd.lPitch / 2) + sr.left;
    i32 dstStep = m_ddsd.lPitch / 2 - (dr.right - dr.left);
    i32 srcStep = src->m_ddsd.lPitch / 2 - (sr.right - sr.left);
    i32 height = dr.bottom - dr.top;
    i32 width = dr.right - dr.left;
    u16 red, green, blue;
    u16* scratch = new u16[width * 2];
    i32 level = static_cast<u8>(shade) / (256 / BLEND_LEVEL_COUNT);
    u16* redTable = g_BlendRed[level][0];
    u16* greenTable = g_BlendGreen[level][0];
    u16* blueTable = g_BlendBlue[level][0];

    if (PIXEL_FORMAT_IS_RGB555) {
        for (i32 y = 0; y < height; y++) {
            memcpy(scratch, dstPix, width * sizeof(u16));
            for (i32 x = 0; x < width; x++) {
                red = redTable[BLEND555_RED_INDEX(*srcPix, scratch[x])];
                green = greenTable[BLEND555_GREEN_INDEX(*srcPix, scratch[x])];
                blue = blueTable[BLEND_BLUE_INDEX(*srcPix, scratch[x])];
                *dstPix = red | green | blue;
                dstPix++;
                srcPix++;
            }
            dstPix += dstStep;
            srcPix += srcStep;
        }
    } else if (PIXEL_FORMAT_IS_RGB565) {
        for (i32 y = 0; y < height; y++) {
            memcpy(scratch, dstPix, width * sizeof(u16));
            for (i32 x = 0; x < width; x++) {
                red = redTable[BLEND565_RED_INDEX(*srcPix, scratch[x])];
                green = greenTable[BLEND565_GREEN_INDEX(*srcPix, scratch[x])];
                blue = blueTable[BLEND_BLUE_INDEX(*srcPix, scratch[x])];
                *dstPix = red | green | blue;
                dstPix++;
                srcPix++;
            }
            dstPix += dstStep;
            srcPix += srcStep;
        }
    } else {
        delete[] scratch;
        Unlock();
        src->Unlock();
        return false;
    }

    Unlock();
    src->Unlock();
    delete[] scratch;
    return true;
}

RVA(0x0013f460, 0x2da)
b32 CDirectDrawSurface::ShadeRect(i32 pct, RECT* clip) {
    if (pct > 100) {
        return false;
    }
    RECT rc;
    if (clip) {
        if (clip->left < 0) {
            return false;
        }
        if (clip->right > GetWidth()) {
            return false;
        }
        if (clip->top < 0) {
            return false;
        }
        if (clip->bottom > GetHeight()) {
            return false;
        }
        CopyRect(&rc, clip);
    } else {
        rc = CRect(0, 0, m_ddsd.dwWidth, m_ddsd.dwHeight);
    }
    // Retail bug: 100 percent gives the level behind the last one, and the three tables are read
    // past their ends.
    pct = pct * BLEND_LEVEL_COUNT / 100;
    // Retail bug: a lock that fails is not noticed, and with a lost surface the picture is darkened
    // through NULL. The conversions below ask.
    u16* pixel = static_cast<u16*>(Lock(NULL));
    pixel += rc.top * (m_ddsd.lPitch / 2) + rc.left;
    i32 rowStep = m_ddsd.lPitch / 2 - (rc.right - rc.left);
    i32 height = rc.bottom - rc.top;
    i32 width = rc.right - rc.left;
    u16 red, green, blue;
    u16* scratch = new u16[width * 2];
    u16* blueTable = g_BlendBlue[pct][0];
    u16* greenTable = g_BlendGreen[pct][0];
    u16* redTable = g_BlendRed[pct][0];

    if (PIXEL_FORMAT_IS_RGB555) {
        for (i32 y = 0; y < height; y++) {
            memcpy(scratch, pixel, width * sizeof(u16));
            for (i32 x = 0; x < width; x++) {
                red = redTable[BLEND555_RED_INDEX(0, scratch[x])];
                green = greenTable[BLEND555_GREEN_INDEX(0, scratch[x])];
                blue = blueTable[BLEND_BLUE_INDEX(0, scratch[x])];
                *pixel = red | green | blue;
                pixel++;
            }
            pixel += rowStep;
        }
    } else if (PIXEL_FORMAT_IS_RGB565) {
        for (i32 y = 0; y < height; y++) {
            memcpy(scratch, pixel, width * sizeof(u16));
            for (i32 x = 0; x < width; x++) {
                red = redTable[BLEND565_RED_INDEX(0, scratch[x])];
                green = greenTable[BLEND565_GREEN_INDEX(0, scratch[x])];
                blue = blueTable[BLEND_BLUE_INDEX(0, scratch[x])];
                *pixel = red | green | blue;
                pixel++;
            }
            pixel += rowStep;
        }
    } else {
        delete[] scratch;
        Unlock();
        return false;
    }

    Unlock();
    delete[] scratch;
    return true;
}

RVA(0x0013f740, 0x1c8)
void CDirectDrawSurface::BuildColorChannelTables() {
    if (PIXEL_FORMAT_IS_RGB555) {
        for (i32 level = 0; level < BLEND_LEVEL_COUNT; level++) {
            for (i32 dst = 0; dst < BLEND_CHANNEL_VALUE_COUNT; dst++) {
                for (i32 src = 0; src < BLEND_CHANNEL_VALUE_COUNT; src++) {
                    i32 value = src * (BLEND_LEVEL_COUNT - level) / BLEND_LEVEL_COUNT
                                + dst * level / BLEND_LEVEL_COUNT;
                    g_BlendRed[level][dst][src] = static_cast<u16>(value << RGB555_RED_UP);
                    g_BlendGreen[level][dst][src] = static_cast<u16>(value << PIXEL16_GREEN_UP);
                    g_BlendBlue[level][dst][src] = static_cast<u16>(value << g_dwLeftShiftB);
                }
            }
        }
    } else {
        for (i32 level = 0; level < BLEND_LEVEL_COUNT; level++) {
            for (i32 dst = 0; dst < BLEND_CHANNEL_VALUE_COUNT; dst++) {
                for (i32 src = 0; src < BLEND_CHANNEL_VALUE_COUNT; src++) {
                    i32 value = src * (BLEND_LEVEL_COUNT - level) / BLEND_LEVEL_COUNT
                                + dst * level / BLEND_LEVEL_COUNT;
                    g_BlendRed[level][dst][src] = static_cast<u16>(value << g_dwLeftShiftR);
                    g_BlendGreen[level][dst][src] =
                        static_cast<u16>((value << g_dwLeftShiftG) << 1);
                    g_BlendBlue[level][dst][src] = static_cast<u16>(value << g_dwLeftShiftB);
                }
            }
        }
    }
}

RVA(0x0013f910, 0x4a)
b32 CDirectDrawSurface::SaveFile(char* path, FileImageFormat type, CDDPalette* pal, b32 append) {
    if (!IsValid()) {
        return false;
    }
    if (path == NULL) {
        return false;
    }
    if (*path == '\0') {
        return false;
    }
    switch (type) {
        case FMT_BMP:
            return SaveBmp(path, pal, append);
        default:
            return false;
    }
}

RVA(0x0013f960, 0x22)
b32 CDirectDrawSurface::RestoreSurface() {
    if (m_restoreCallback != NULL) {
        if (m_restoreCallback(this)) {
            return true;
        }
    }
    // Retail bug: the answer is thrown away. Even when the handler has brought all surfaces back,
    // the caller is told that it failed and does not repeat the call.
    CDirectDrawMgr::RestoreLostSurfaces();
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013f990, 0xc4)
void CDirectDrawSurface::Tile(CDirectDrawSurface* src, b32 useColorKey) {
    DWORD dwTrans = useColorKey ? DDBLTFAST_WAIT | DDBLTFAST_SRCCOLORKEY : DDBLTFAST_WAIT;
    for (i32 y = 0; y < GetHeight(); y += src->GetHeight()) {
        for (i32 x = 0; x < GetWidth(); x += src->GetWidth()) {
            RECT rect;
            RECT* pRect = NULL;
            if (x + src->GetWidth() >= GetWidth() || y + src->GetHeight() >= GetHeight()) {
                rect.left = 0;
                rect.top = 0;
                i32 w = m_ddsd.dwWidth - x;
                w = min(w, src->GetWidth());
                rect.right = w;
                i32 h = m_ddsd.dwHeight - y;
                h = min(h, src->GetHeight());
                rect.bottom = h;
                pRect = &rect;
            }
            m_ddSurface->BltFast(x, y, src->GetDirectDrawSurface(), pRect, dwTrans);
        }
    }
}

RVA(0x0013fa60, 0x40)
i32 CDirectDrawSurface::GetColorKey() {
    DDCOLORKEY key;
    HRESULT hr = m_ddSurface->GetColorKey(DDCKEY_SRCBLT, &key);
    if (hr != DDERR_NOCOLORKEY) {
        if (hr == DD_OK) {
            return key.dwColorSpaceLowValue;
        }
        CDirectDrawMgr::ReportError(DIRSURF_FILE, 1685, hr);
    }
    return COLORKEY_NONE;
}

RVA(0x0013faa0, 0x108)
b32 CDirectDrawSurface::Blit(
    u8* src,
    ColorDepth bitcount,
    PALETTEENTRY* palette,
    RasterRowOrder rowOrder
) {
    // Retail bug: the ! belongs to m_bitDepth alone, so this is never true. A picture of the
    // surface's own depth is refused below and not copied as it is.
    if (!IDX(m_bitDepth) == IDX(bitcount)) {
        return BlitDirect(src, rowOrder);
    }
    switch (m_bitDepth) {
        case BPP_PALETTED_8:
            switch (bitcount) {
                case BPP_RGB_16:
                    return Blit816(src, palette, rowOrder);
                case BPP_RGB_24:
                    return Blit824(src, palette, rowOrder);
            }
            return false;
        case BPP_RGB_16:
            switch (bitcount) {
                case BPP_PALETTED_8:
                    return Blit168(src, palette, rowOrder);
                case BPP_RGB_24:
                    return Blit1624(src, rowOrder);
            }
            return false;
        case BPP_RGB_24:
            switch (bitcount) {
                case BPP_PALETTED_8:
                    return Blit248(src, palette, rowOrder);
                case BPP_RGB_16:
                    return Blit2416(src, rowOrder);
            }
            return false;
    }
    return false;
}

RVA(0x0013fbb0, 0x126)
b32 CDirectDrawSurface::Blit168(u8* srcv, PALETTEENTRY* pal, RasterRowOrder rowOrder) {
    if (pal == NULL) {
        return false;
    }

    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        g_pal16[i] = PackPalEntry16(pal[i].peRed, pal[i].peGreen, pal[i].peBlue);
    }
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            u16* dst = Row16(locked, row, m_ddsd.lPitch);
            for (i32 col = 0; col < GetWidth(); col++) {
                *dst++ = g_pal16[*srcv];
                srcv++;
            }
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            u16* dst = Row16(locked, row, m_ddsd.lPitch);
            for (i32 col = 0; col < GetWidth(); col++) {
                *dst++ = g_pal16[*srcv];
                srcv++;
            }
        }
    }
    Unlock();
    return true;
}

RVA(0x0013fce0, 0x17f)
b32 CDirectDrawSurface::Blit1624(u8* srcv, RasterRowOrder rowOrder) {
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            u16* dst = Row16(locked, row, m_ddsd.lPitch);
            for (i32 col = 0; col < GetWidth(); col++) {
                u8 b = *srcv++;
                u8 g = *srcv++;
                u8 r = *srcv++;
                *dst++ = PackPalEntry16(r, g, b);
            }
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            u16* dst = Row16(locked, row, m_ddsd.lPitch);
            for (i32 col = 0; col < GetWidth(); col++) {
                u8 r = *srcv++;
                u8 g = *srcv++;
                u8 b = *srcv++;
                *dst++ = PackPalEntry16(r, g, b);
            }
        }
    }
    Unlock();
    return true;
}

RVA(0x0013fe60, 0x11e)
b32 CDirectDrawSurface::Blit248(u8* srcv, PALETTEENTRY* pal, RasterRowOrder rowOrder) {
    if (pal == NULL) {
        return false;
    }
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            u8* dst = locked + row * m_ddsd.lPitch;
            for (i32 col = 0; col < GetWidth(); col++) {
                u8 idx = *srcv++;
                *dst++ = pal[idx].peBlue;
                *dst++ = pal[idx].peGreen;
                *dst++ = pal[idx].peRed;
            }
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            u8* dst = locked + row * m_ddsd.lPitch;
            for (i32 col = 0; col < GetWidth(); col++) {
                u8 idx = *srcv++;
                *dst++ = pal[idx].peBlue;
                *dst++ = pal[idx].peGreen;
                *dst++ = pal[idx].peRed;
            }
        }
    }
    Unlock();
    return true;
}

RVA(0x0013ff80, 0x184)
b32 CDirectDrawSurface::Blit2416(u8* srcv, RasterRowOrder rowOrder) {
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    Pix16Ptr source;
    source.m_bytes = srcv;
    u16* src = source.m_words;
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            // Retail bug: each color byte is written as a word, so a row comes out twice as long as
            // the surface's. Blit248 writes bytes, and blue first.
            u16* dst = Row16(locked, row, m_ddsd.lPitch);
            for (i32 col = 0; col < GetWidth(); col++) {
                u16 px = *src++;
                u8 r;
                u8 g;
                u8 b;
                UnpackPixel16(px, r, g, b);
                *dst++ = r;
                *dst++ = g;
                *dst++ = b;
            }
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            // Retail bug: as above, each color byte is written as a word.
            u16* dst = Row16(locked, row, m_ddsd.lPitch);
            for (i32 col = 0; col < GetWidth(); col++) {
                u16 px = *src++;
                u8 r;
                u8 g;
                u8 b;
                UnpackPixel16(px, r, g, b);
                *dst++ = r;
                *dst++ = g;
                *dst++ = b;
            }
        }
    }
    Unlock();
    return true;
}

RVA(0x00140110, 0x30b)
b32 CDirectDrawSurface::Blit824(u8* srcv, PALETTEENTRY* pal, RasterRowOrder rowOrder) {
    if (pal == NULL) {
        return false;
    }
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            u8* dst = locked + row * m_ddsd.lPitch;
            for (i32 col = 0; col < GetWidth(); col++) {
                u8 blue = *srcv++;
                u8 green = *srcv++;
                u8 red = *srcv++;
                *dst++ = static_cast<u8>(FindNearestColor(pal, red, green, blue));
            }
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            u8* dst = locked + row * m_ddsd.lPitch;
            for (i32 col = 0; col < GetWidth(); col++) {
                // Retail bug: a picture that is read from the top has red first, as Blit1624 takes
                // it. Here red and blue change places.
                u8 blue = *srcv++;
                u8 green = *srcv++;
                u8 red = *srcv++;
                *dst++ = static_cast<u8>(FindNearestColor(pal, red, green, blue));
            }
        }
    }
    Unlock();
    return true;
}

RVA(0x00140420, 0x34f)
b32 CDirectDrawSurface::Blit816(u8* srcv, PALETTEENTRY* pal, RasterRowOrder rowOrder) {
    if (pal == NULL) {
        return false;
    }
    u8* locked = static_cast<u8*>(Lock(NULL));
    if (locked == NULL) {
        return false;
    }
    Pix16Ptr source;
    source.m_bytes = srcv;
    u16* src = source.m_words;
    u8 red;
    u8 green;
    u8 blue;
    if (rowOrder == RASTER_ROWS_BOTTOM_UP) {
        for (i32 row = GetHeight() - 1; row >= 0; row--) {
            u8* dst = locked + row * m_ddsd.lPitch;
            for (i32 col = 0; col < GetWidth(); col++) {
                u16 px = *src++;
                UnpackPixel16(px, red, green, blue);
                *dst++ = static_cast<u8>(FindNearestColor(pal, red, green, blue));
            }
        }
    } else {
        for (i32 row = 0; row < GetHeight(); row++) {
            u8* dst = locked + row * m_ddsd.lPitch;
            for (i32 col = 0; col < GetWidth(); col++) {
                u16 px = *src++;
                UnpackPixel16(px, red, green, blue);
                *dst++ = static_cast<u8>(FindNearestColor(pal, red, green, blue));
            }
        }
    }
    Unlock();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00140770, 0x326)
void CDirectDrawSurface::DumpSurfaceInfo(b32 detailed) {
    memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_ddsd.dwSize = sizeof(DDSURFACEDESC);
    LPDDSURFACEDESC desc = &m_ddsd;
    m_ddSurface->GetSurfaceDesc(desc);
    if (desc == NULL) {
        return;
    }

    if (!detailed) {
        ColorDepth depth = BPP_UNSET;
        // Retail bug: dwRGBBitCount is a number of bits and none of the DDBD flags, so no case ever
        // fits and the depth is always printed as 0.
        switch (desc->ddpfPixelFormat.dwRGBBitCount) {
            case DDBD_32:
                depth = BPP_RGB_32;
                break;
            case DDBD_16:
                depth = BPP_RGB_16;
                break;
            case DDBD_8:
                depth = BPP_PALETTED_8;
                break;
            case DDBD_4:
                depth = BPP_PALETTED_4;
                break;
            case DDBD_2:
                depth = BPP_PALETTED_2;
                break;
            case DDBD_1:
                depth = BPP_MONO_1;
                break;
        }
        DDrawLogLine(
            "Surface: width = %i, height = %i, depth = %i, pitch = %i\n",
            m_ddsd.dwWidth,
            m_ddsd.dwHeight,
            IDX(depth),
            m_ddsd.lPitch
        );
        return;
    }

    u32 caps = desc->ddsCaps.dwCaps;
    i32 colorKey = GetColorKey();
    ColorDepth depth = BPP_UNSET;
    // Retail bug: as above, no case ever fits, and the color masks below are never printed.
    switch (desc->ddpfPixelFormat.dwRGBBitCount) {
        case DDBD_32:
            depth = BPP_RGB_32;
            break;
        case DDBD_16:
            depth = BPP_RGB_16;
            break;
        case DDBD_8:
            depth = BPP_PALETTED_8;
            break;
        case DDBD_4:
            depth = BPP_PALETTED_4;
            break;
        case DDBD_2:
            depth = BPP_PALETTED_2;
            break;
        case DDBD_1:
            depth = BPP_MONO_1;
            break;
    }
    DDrawLogLine("Surface Information for surface pointer %p:\n", this);
    DDrawLogLine(
        "width = %i, height = %i, depth = %i, pitch = %i\n",
        m_ddsd.dwWidth,
        m_ddsd.dwHeight,
        IDX(depth),
        m_ddsd.lPitch
    );
    if (depth == BPP_RGB_16) {
        DDrawLogLine(
            "16-bit color bitmasks are: R = %04X, G = %04X, B = %04X\n",
            desc->ddpfPixelFormat.dwRBitMask,
            desc->ddpfPixelFormat.dwGBitMask,
            desc->ddpfPixelFormat.dwBBitMask
        );
    }
    if (colorKey != COLORKEY_NONE) {
        DDrawLogLine("Source color key = %lu", colorKey);
    }
    u32 zbuf = caps & DDSCAPS_ZBUFFER;
    if (zbuf != 0) {

        char buf[32];
        // Retail bug: this too is a number of bits and no flag, so the depth is always "Unknown".
        switch (desc->dwZBufferBitDepth) {
            case DDBD_32:
                strcpy(buf, "DDBD_32");
                break;
            case DDBD_16:
                strcpy(buf, "DDBD_16");
                break;
            case DDBD_8:
                strcpy(buf, "DDBD_8");
                break;
            case DDBD_4:
                strcpy(buf, "DDBD_4");
                break;
            case DDBD_2:
                strcpy(buf, "DDBD_2");
                break;
            case DDBD_1:
                strcpy(buf, "DDBD_1");
                break;
            default:
                strcpy(buf, "Unknown");
                break;
        }
        DDrawLogLine("Z Buffer bit depth = %s\n", buf);
    }
    if (caps & DDSCAPS_ALPHA) {
        DDrawLogLine("DDSCAPS_ALPHA is set\n");
    }
    if (caps & DDSCAPS_BACKBUFFER) {
        DDrawLogLine("DDSCAPS_BACKBUFFER is set\n");
    }
    if (caps & DDSCAPS_COMPLEX) {
        DDrawLogLine("DDSCAPS_COMPLEX is set\n");
    }
    if (caps & DDSCAPS_FLIP) {
        DDrawLogLine("DDSCAPS_FLIP is set\n");
    }
    if (caps & DDSCAPS_FRONTBUFFER) {
        DDrawLogLine("DDSCAPS_FRONTBUFFER is set\n");
    }
    if (caps & DDSCAPS_OFFSCREENPLAIN) {
        DDrawLogLine("DDSCAPS_OFFSCREENPLAIN\tis set\n");
    }
    if (caps & DDSCAPS_OVERLAY) {
        DDrawLogLine("DDSCAPS_OVERLAY is set\n");
    }
    if (caps & DDSCAPS_PALETTE) {
        DDrawLogLine("DDSCAPS_PALETTE is set\n");
    }
    if (caps & DDSCAPS_PRIMARYSURFACE) {
        DDrawLogLine("DDSCAPS_PRIMARYSURFACE is set\n");
    }
    if (caps & DDSCAPS_SYSTEMMEMORY) {
        DDrawLogLine("DDSCAPS_SYSTEMMEMORY is set\n");
    }
    if (caps & DDSCAPS_VIDEOMEMORY) {
        DDrawLogLine("DDSCAPS_VIDEOMEMORY is set\n");
    }
    if (zbuf != 0) {
        DDrawLogLine("DDSCAPS_ZBUFFER is set\n");
    }
}

#pragma optimize("", off)

RVA(0x00140aa0, 0x1a3)
b32 CDirectDrawSurface::DecodeRun8(u8* src) {
    u8* sp;
    i32 hold;
    u8* pbits;
    i32 w;
    u8 tok;
    i32 y;
    i32 runx;
    u8* dstp;
    i32 height;
    i32 kj;
    i32 nleft;
    if (src == NULL) {
        return false;
    }
    w = GetWidth();
    height = GetHeight();
    hold = 0;
    sp = src;
    pbits = static_cast<u8*>(Lock(NULL));
    if (pbits == NULL) {
        return false;
    }
    for (y = 0; y < height; y++) {
        dstp = (pbits + GetRowOffset(y));
        nleft = w;
        DECODE_BYTE_RUN_LINE(dstp, sp, nleft, hold, tok, runx, kj, 1);
    }
    Unlock();
    return true;
}

RVA(0x00140c50, 0x3e2)
b32 CDirectDrawSurface::DecodeRun24(u8* src) {
    u8* inp;
    i32 rest;
    u8* dst;
    i32 cnt;
    i32 nrow;
    u8* ln;
    u8 pm;
    i32 k;
    i32 cols;
    if (src == NULL) {
        return false;
    }
    ln = static_cast<u8*>(Lock(NULL));
    if (ln == NULL) {
        return false;
    }
    rest = 0;
    inp = src;
    dst = NULL;
    for (nrow = 0; nrow < GetHeight(); nrow++) {
        dst = (ln + GetRowOffset(nrow) + 2);
        cols = GetWidth();
        DECODE_BYTE_RUN_LINE(dst, inp, cols, rest, pm, cnt, k, 3);
        dst = (ln + GetRowOffset(nrow) + 1);
        cols = GetWidth();
        DECODE_BYTE_RUN_LINE(dst, inp, cols, rest, pm, cnt, k, 3);
        dst = (ln + GetRowOffset(nrow));
        cols = GetWidth();
        DECODE_BYTE_RUN_LINE(dst, inp, cols, rest, pm, cnt, k, 3);
    }
    Unlock();
    return true;
}

#pragma optimize("", on)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00141040, 0x36)
b32 CDirectDrawSurface::ScaleBlit(
    CDirectDrawSurface* src,
    i32* pivot,
    i32 destX,
    i32 destY,
    float scale,
    b32 useColorKey,
    i32 colorkey
) {
    ImageRotateBlit(destX, destY, pivot, this, src, 0.0f, scale, useColorKey, colorkey);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00141080, 0x174)
b32 CDirectDrawSurface::StretchBlit(
    CDirectDrawSurface* src,
    RECT* srcRect,
    RECT* dstRect,
    b32 useColorKey,
    i32 colorkey
) {
    RECT sr;
    ClipVtx v[4];

    i32 srcW = src->GetWidth();
    i32 srcH = src->GetHeight();
    if (srcRect != NULL) {
        sr = *srcRect;
    } else {
        SET_RECT_XY_EXTENTS(sr, 0, srcW - 1, 0, srcH - 1);
    }
    v[0].m_x = static_cast<float>(dstRect->left);
    v[0].m_y = static_cast<float>(dstRect->top);
    v[0].m_u = static_cast<float>(sr.left);
    v[0].m_v = static_cast<float>(sr.top);
    v[1].m_x = static_cast<float>(dstRect->right);
    v[1].m_y = static_cast<float>(dstRect->top);
    v[1].m_u = static_cast<float>(sr.right);
    v[1].m_v = static_cast<float>(sr.top);
    v[2].m_x = static_cast<float>(dstRect->right);
    v[2].m_y = static_cast<float>(dstRect->bottom);
    v[2].m_u = static_cast<float>(sr.right);
    v[2].m_v = static_cast<float>(sr.bottom);
    v[3].m_x = static_cast<float>(dstRect->left);
    v[3].m_y = static_cast<float>(dstRect->bottom);
    v[3].m_u = static_cast<float>(sr.left);
    v[3].m_v = static_cast<float>(sr.bottom);
    DrawTexturedPolygonClipped(
        v,
        4,
        this,
        src,
        useColorKey,
        colorkey,
        RASTER_CLIP_NONE,
        RASTER_CLIP_NONE,
        RASTER_CLIP_NONE,
        RASTER_CLIP_NONE
    );
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00141200, 0x39)
b32 CDirectDrawSurface::RotateBlit(
    CDirectDrawSurface* src,
    i32* pivot,
    i32 destX,
    i32 destY,
    float angle,
    b32 useColorKey,
    i32 colorkey
) {
    ImageRotateBlit(destX, destY, pivot, this, src, angle, 1.0f, useColorKey, colorkey);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00141240, 0x39)
b32 CDirectDrawSurface::RotateScaleBlit(
    CDirectDrawSurface* src,
    i32* pivot,
    i32 destX,
    i32 destY,
    float angle,
    float scale,
    b32 useColorKey,
    i32 colorkey
) {
    ImageRotateBlit(destX, destY, pivot, this, src, angle, scale, useColorKey, colorkey);
    return true;
}

RVA(0x00141280, 0x4a)
void CDirectDrawSurface::DrawWall(
    i32 x0,
    i32 y0,
    i32 x1,
    i32 y1,
    i32 halfWidth,
    i16 color,
    RECT clip
) {
    ProjectWallQuad(this, x0, y0, x1, y1, halfWidth, color, clip);
}

RVA(0x001412d0, 0x24)
b32 CDirectDrawSurface::IsValid() {
    if (m_ddSurface != NULL && m_fullRect.right > 0 && m_fullRect.bottom > 0) {
        return true;
    }
    return false;
}

RVA(0x00141300, 0x3)
DDSurfacePoolKind CDirectDrawSurface::GetPoolKind() {
    return POOLKIND_PLAIN;
}

RVA_COMPGEN(0x00141330, 0x1e, ??_GCDirectDrawSurface@@UAEPAXI@Z)
RVA_COMPGEN(0x00141350, 0x53, ??1CDirectDrawSurface@@UAE@XZ)
