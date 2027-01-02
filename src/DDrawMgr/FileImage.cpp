#include <StdAfx.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDPalette.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawOffscreenSurface.h>
#include <DDrawMgr/DirPal.h>
#include <DDrawMgr/PixelShift.h>
#include <DDrawMgr/RasterRowOrder.h>
#include <Enums.h>
#include <Image/ByteRunEncoding.h>
#include <Image/FileImageRecords.h>
#include <Pix16.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00143cf0, 0x16b)
b32 CDirectDrawSurface::InitBmp(
    CDirectDrawMgr* manager,
    void* data,
    i32 dataSize,
    i32 surfaceCaps
) {
    BmpFileImage* image = static_cast<BmpFileImage*>(data);
    ColorDepth sourceDepth = static_cast<ColorDepth>(image->m_info.hdr.biBitCount);
    i32 width = image->m_info.hdr.biWidth;
    i32 height = image->m_info.hdr.biHeight;
    if (sourceDepth != BPP_PALETTED_8 && sourceDepth != BPP_RGB_24) {
        return false;
    }

    b32 convert = false;
    ColorDepth displayDepth = manager->m_displayColorDepth;
    if (displayDepth != sourceDepth) {
        convert = true;
    }
    if (convert && displayDepth == BPP_PALETTED_8 && !manager->m_hasPalette) {
        return false;
    }

    PALETTEENTRY* palette = NULL;
    if (convert && sourceDepth == BPP_PALETTED_8) {
        DATA(0x00283ef0)
        static PALETTEENTRY s_palette[PALETTE_ENTRY_COUNT];
        RGBQUAD* src = image->m_info.colors;
        COPY_BGRX_PALETTE(s_palette, src, i, PALETTE_ENTRY_COUNT)
        palette = s_palette;
    } else if (convert && displayDepth == BPP_PALETTED_8) {
        palette = manager->GetActivePalette();
    }

    if (!CDirectDrawSurface::Init(manager, width, height, BPP_UNSET, surfaceCaps)) {
        return false;
    }

    u8* pixels = static_cast<u8*>(data) + image->m_fh.bfOffBits;
    // Retail bug: the rows of a BMP are filled up to four bytes and neither copy steps over the
    // filling, so a picture whose width is no multiple of 4 comes out slanted. InitPid refuses such
    // widths.
    if (convert) {
        if (!Blit(pixels, sourceDepth, palette, RASTER_ROWS_BOTTOM_UP)) {
            return false;
        }
    } else {
        if (!BlitDirect(pixels, RASTER_ROWS_BOTTOM_UP)) {
            return false;
        }
    }
    return true;
}

RVA(0x00143e60, 0x15b)
b32 CDirectDrawSurface::InitBmp(CDirectDrawMgr* manager, const char* path, i32 surfaceCaps) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    DWORD size = file.GetLength();
    if (size == 0) {
        return false;
    }

    u8* data = new u8[size];
    if (data == NULL) {
        return false;
    }
    if (file.Read(data, size) != size) {
        delete[] data;
        return false;
    }

    b32 created = InitBmp(manager, data, size, surfaceCaps);
    delete[] data;
    return created;
}

// @early-stop
RVA(0x00143fc0, 0x142)
b32 CDirectDrawSurface::DecodeBmp(CDirectDrawMgr* manager, void* data, u32 dataSize) {
    BmpFileImage* image = static_cast<BmpFileImage*>(data);
    BITMAPINFOHEADER* header = &image->m_info.hdr;
    i32 width = header->biWidth;
    i32 height = header->biHeight;
    ColorDepth sourceDepth = static_cast<ColorDepth>(header->biBitCount);
    if (GetWidth() != width || GetHeight() != height) {
        return false;
    }
    if (sourceDepth != BPP_PALETTED_8 && sourceDepth != BPP_RGB_24) {
        return false;
    }

    b32 convert = false;
    ColorDepth displayDepth = manager->m_displayColorDepth;
    if (displayDepth != sourceDepth) {
        convert = true;
    }
    if (convert && displayDepth == BPP_PALETTED_8 && !manager->HasPalette()) {
        return false;
    }

    PALETTEENTRY* palette = NULL;
    if (convert && sourceDepth == BPP_PALETTED_8) {
        DATA(0x002842f0)
        static PALETTEENTRY s_palette[PALETTE_ENTRY_COUNT];
        RGBQUAD* src = image->m_info.colors;
        COPY_BGRX_PALETTE(s_palette, src, i, PALETTE_ENTRY_COUNT)
        palette = s_palette;
    } else if (convert && displayDepth == BPP_PALETTED_8) {
        palette = manager->GetActivePalette();
    }

    // Retail bug: as in InitBmp, the filling at the end of the rows is taken for pixels.
    u8* pixels = static_cast<u8*>(data) + image->m_fh.bfOffBits;
    if (convert) {
        if (!Blit(pixels, sourceDepth, palette, RASTER_ROWS_BOTTOM_UP)) {
            return false;
        }
    } else {
        if (!BlitDirect(pixels, RASTER_ROWS_BOTTOM_UP)) {
            return false;
        }
    }
    return true;
}

RVA(0x00144110, 0x156)
b32 CDirectDrawSurface::LoadBmp(CDirectDrawMgr* manager, char* path) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    DWORD size = file.GetLength();
    if (size == 0) {
        return false;
    }

    u8* data = new u8[size];
    if (data == NULL) {
        return false;
    }
    if (file.Read(data, size) != size) {
        delete[] data;
        return false;
    }

    b32 loaded = DecodeBmp(manager, data, size);
    delete[] data;
    return loaded;
}

RVA(0x00144270, 0xd2)
b32 CDirectDrawSurface::InitRes(CDirectDrawMgr* manager, char* resourceName, i32 surfaceCaps) {
    HRSRC resource = FindResource(g_resModule, resourceName, RT_BITMAP);
    if (resource == NULL) {
        return false;
    }
    HGLOBAL loaded = LoadResource(g_resModule, resource);
    if (loaded == NULL) {
        return false;
    }

    void* data = LockResource(loaded);
    if (data == NULL) {
        return false;
    }
    BITMAPINFOHEADER* bmi = static_cast<BITMAPINFOHEADER*>(data);
    i32 width = bmi->biWidth;
    i32 height = bmi->biHeight;
    if (bmi->biBitCount != IDX(BPP_PALETTED_8)) {
        return false;
    }

    memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_ddsd.dwSize = sizeof(m_ddsd);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    m_ddsd.ddsCaps.dwCaps = surfaceCaps | DDSCAPS_OFFSCREENPLAIN;
    m_ddsd.dwWidth = width;
    m_ddsd.dwHeight = height;
    if (!CDirectDrawSurface::Init(manager, NULL)) {
        return false;
    }

    // Retail bug: the 8-bit pixels are copied as they are whatever the depth of the surface. On a
    // 16-bit screen that gives garbage and reads past the resource; InitBmp converts them.
    BlitDirect(
        static_cast<u8*>(data) + bmi->biSize + PALETTE_ENTRY_COUNT * sizeof(RGBQUAD),
        RASTER_ROWS_BOTTOM_UP
    );
    return true;
}

RVA(0x00144350, 0x5f)
b32 CDirectDrawSurface::SaveBmp(char* path, CDDPalette* pal, b32 append) {
    switch (m_bitDepth) {
        case BPP_RGB_24:
            return SaveBmp24(path, pal, append);
        case BPP_RGB_16:
            return SaveBmp16(path, pal, append);
        case BPP_PALETTED_8:
            return SaveBmp8(path, pal, append);
        default:
            return false;
    }
}

RVA(0x001443b0, 0x284)
b32 CDirectDrawSurface::SaveBmp8(const char* path, CDDPalette* pal, b32 append) {
    if (!IsValid()) {
        return false;
    }
    if (path == NULL) {
        return false;
    }
    if (*path == '\0') {
        return false;
    }
    if (m_bitDepth != BPP_PALETTED_8) {
        return false;
    }
    if (pal == NULL) {
        return false;
    }
    if (pal->m_entries == NULL) {
        return false;
    }

    Bmp256Info bmi;
    memset(&bmi.hdr, 0, sizeof(bmi.hdr));
    bmi.hdr.biSize = sizeof(bmi.hdr);
    bmi.hdr.biWidth = GetWidth();
    bmi.hdr.biHeight = GetHeight();
    bmi.hdr.biPlanes = 1;
    bmi.hdr.biBitCount = IDX(BPP_PALETTED_8);
    bmi.hdr.biCompression = BI_RGB;
    bmi.hdr.biSizeImage = 0;

    PALETTEENTRY* pes = pal->m_entries;
    if (pes == NULL) {
        return false;
    }

    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        bmi.colors[i].rgbRed = pes[i].peRed;
        bmi.colors[i].rgbGreen = pes[i].peGreen;
        bmi.colors[i].rgbBlue = pes[i].peBlue;
    }

    BITMAPFILEHEADER bmf;
    memset(&bmf, 0, sizeof(bmf));
    // The spelling of the surviving CDib::Save8: proven.
    strcpy(reinterpret_cast<char*>(&bmf.bfType), "BM");
    bmf.bfSize = sizeof(bmf) + sizeof(bmi) + GetWidth() * GetHeight();
    bmf.bfOffBits = sizeof(bmf) + sizeof(bmi);

    u8* bytes = static_cast<u8*>(Lock(NULL));
    if (bytes == NULL) {
        return false;
    }

    CFile file;
    if (append) {
        if (!file.Open(path, CFile::modeNoTruncate | CFile::modeWrite)) {
            Unlock();
            return false;
        }
        // SeekToEnd introduces virtual dispatch instead of the direct CFile call.
        file.Seek(0, CFile::end);
    } else {
        if (!file.Open(path, CFile::modeCreate | CFile::modeWrite)) {
            Unlock();
            return false;
        }
    }

    file.Write(&bmf, sizeof(bmf));
    file.Write(&bmi, sizeof(bmi));

    for (i32 y = GetHeight() - 1; y >= 0; y--) {
        // Retail bug: the rows are not filled up to four bytes, so the file is damaged when the
        // width is no multiple of 4.
        file.Write(&bytes[GetRowOffset(y)], GetWidth());
    }

    Unlock();
    return true;
}

RVA(0x00144640, 0x2be)
b32 CDirectDrawSurface::SaveBmp16(char* path, CDDPalette* pal, b32 append) {
    if (!IsValid()) {
        return false;
    }
    if (path == NULL) {
        return false;
    }
    if (*path == '\0') {
        return false;
    }
    if (m_bitDepth != BPP_RGB_16) {
        return false;
    }

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = GetWidth();
    bmi.bmiHeader.biHeight = GetHeight();
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = IDX(BPP_RGB_24);
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biSizeImage = 0;

    BITMAPFILEHEADER bmf;
    memset(&bmf, 0, sizeof(bmf));
    // The spelling of the surviving CDib::Save8: proven.
    strcpy(reinterpret_cast<char*>(&bmf.bfType), "BM");
    bmf.bfSize = sizeof(bmf) + sizeof(bmi) + GetWidth() * GetHeight() * 3;
    bmf.bfOffBits = sizeof(bmf) + sizeof(bmi);

    u8* line = new u8[GetWidth() * 3];
    if (line == NULL) {
        return false;
    }

    u8* bytes = static_cast<u8*>(Lock(NULL));
    if (bytes == NULL) {
        delete[] line;
        return false;
    }

    CFile file;
    if (append) {
        if (!file.Open(path, CFile::modeNoTruncate | CFile::modeWrite)) {
            Unlock();
            delete[] line;
            return false;
        }
        // SeekToEnd introduces virtual dispatch instead of the direct CFile call.
        file.Seek(0, CFile::end);
    } else {
        if (!file.Open(path, CFile::modeCreate | CFile::modeWrite)) {
            Unlock();
            delete[] line;
            return false;
        }
    }

    file.Write(&bmf, sizeof(bmf));
    file.Write(&bmi, sizeof(bmi));

    for (i32 y = GetHeight() - 1; y >= 0; y--) {
        u16* src = Pix16(&bytes[GetRowOffset(y)]);
        i32 i = 0;
        for (i32 x = 0; x < GetWidth(); x++) {
            u16 px = src[x];
            u8 r;
            u8 g;
            u8 b;
            UnpackPixel16(px, r, g, b);
            line[i++] = b;
            line[i++] = g;
            line[i++] = r;
        }
        // Retail bug: the rows are not filled up to four bytes, so the file is damaged when the
        // width is no multiple of 4.
        file.Write(line, GetWidth() * 3);
    }

    Unlock();
    delete[] line;
    return true;
}

RVA(0x00144900, 0x227)
b32 CDirectDrawSurface::SaveBmp24(const char* path, CDDPalette* pal, b32 append) {
    if (!IsValid()) {
        return false;
    }
    if (path == NULL) {
        return false;
    }
    if (*path == '\0') {
        return false;
    }
    if (m_bitDepth != BPP_RGB_24) {
        return false;
    }

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = GetWidth();
    bmi.bmiHeader.biHeight = GetHeight();
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = IDX(BPP_RGB_24);
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biSizeImage = 0;

    BITMAPFILEHEADER bmf;
    memset(&bmf, 0, sizeof(bmf));
    // The spelling of the surviving CDib::Save8: proven.
    strcpy(reinterpret_cast<char*>(&bmf.bfType), "BM");
    bmf.bfSize = sizeof(bmf) + sizeof(bmi) + GetWidth() * GetHeight() * 3;
    bmf.bfOffBits = sizeof(bmf) + sizeof(bmi);

    u8* bytes = static_cast<u8*>(Lock(NULL));
    if (bytes == NULL) {
        return false;
    }

    CFile file;
    if (append) {
        if (!file.Open(path, CFile::modeNoTruncate | CFile::modeWrite)) {
            Unlock();
            return false;
        }
        // SeekToEnd introduces virtual dispatch instead of the direct CFile call.
        file.Seek(0, CFile::end);
    } else {
        if (!file.Open(path, CFile::modeCreate | CFile::modeWrite)) {
            Unlock();
            return false;
        }
    }

    file.Write(&bmf, sizeof(bmf));
    file.Write(&bmi, sizeof(bmi));

    for (i32 y = GetHeight() - 1; y >= 0; y--) {
        // Retail bug: a whole row is written once for each of its pixels; once would do.
        for (i32 x = 0; x < GetWidth(); x++) {
            file.Write(&bytes[GetRowOffset(y)], GetWidth() * 3);
        }
    }

    Unlock();
    return true;
}

RVA(0x00144b30, 0x250)
b32 CDirectDrawSurface::InitPcx(
    CDirectDrawMgr* manager,
    void* data,
    i32 dataSize,
    i32 surfaceCaps
) {
    PcxHeader* image = static_cast<PcxHeader*>(data);
    if (image == NULL) {
        return false;
    }

    i32 width = image->x1 - image->x0 + 1;
    i32 height = image->y1 - image->y0 + 1;

    ColorDepth sourceDepth;
    if (image->planes == PCX_PLANES_PALETTED) {
        sourceDepth = BPP_PALETTED_8;
    } else if (image->planes == PCX_PLANES_RGB) {
        sourceDepth = BPP_RGB_24;
    } else {
        return false;
    }

    b32 convert = false;
    ColorDepth displayDepth = manager->m_displayColorDepth;
    if (displayDepth != sourceDepth) {
        convert = true;
    }
    if (convert && displayDepth == BPP_PALETTED_8 && !manager->m_hasPalette) {
        return false;
    }

    PALETTEENTRY* palette = NULL;
    if (convert && sourceDepth == BPP_PALETTED_8) {
        DATA(0x00284af0)
        static PALETTEENTRY s_palette[PALETTE_ENTRY_COUNT];
        u8* src = static_cast<u8*>(data) + dataSize - PALETTE_RGB_BYTE_COUNT;
        COPY_RGB_PALETTE(s_palette, src, i, PALETTE_ENTRY_COUNT)
        palette = s_palette;
    } else if (convert && displayDepth == BPP_PALETTED_8) {
        palette = manager->GetActivePalette();
    }

    if (!Init(manager, width, height, BPP_UNSET, surfaceCaps)) {
        return false;
    }

    u8* packed = static_cast<u8*>(data) + sizeof(PcxHeader);
    u8* pixels = NULL;
    b32 decoded;
    // Retail bug: the rows of a PCX are bytesPerLine long, which is always even. An odd width is
    // refused below, but decoded straight to the surface it comes out slanted.
    if (!convert) {
        if (sourceDepth == BPP_PALETTED_8) {
            if (!DecodeRun8(packed)) {
                return false;
            }
        } else {
            if (!DecodeRun24(packed)) {
                return false;
            }
        }
    } else {
        if (sourceDepth == BPP_PALETTED_8) {
            if (width % 2 != 0) {
                return false;
            }
            pixels = new u8[width * height];
            if (pixels == NULL) {
                return false;
            }
            decoded = DecodeByteRun1Plane(pixels, packed, width, height);
        } else {
            if (width % 2 != 0) {
                return false;
            }
            pixels = new u8[width * height * 3];
            if (pixels == NULL) {
                return false;
            }
            decoded = DecodeByteRun3Planes(pixels, packed, width, height);
        }
        if (!decoded) {
            delete[] pixels;
            return false;
        }
    }

    if (convert) {
        if (!Blit(pixels, sourceDepth, palette, RASTER_ROWS_TOP_DOWN)) {
            delete[] pixels;
            return false;
        }
    }
    if (pixels != NULL) {
        delete[] pixels;
    }
    return true;
}

RVA(0x00144d80, 0x15b)
b32 CDirectDrawSurface::InitPcx(CDirectDrawMgr* manager, const char* path, i32 surfaceCaps) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    DWORD size = file.GetLength();
    if (size == 0) {
        return false;
    }

    u8* data = new u8[size];
    if (data == NULL) {
        return false;
    }
    if (file.Read(data, size) != size) {
        delete[] data;
        return false;
    }

    b32 created = InitPcx(manager, data, size, surfaceCaps);
    delete[] data;
    return created;
}

RVA(0x00144ee0, 0x225)
b32 CDirectDrawSurface::DecodePcx(CDirectDrawMgr* manager, void* data, u32 dataSize) {
    PcxHeader* image = static_cast<PcxHeader*>(data);
    if (image == NULL) {
        return false;
    }

    i32 width = image->x1 - image->x0 + 1;
    i32 height = image->y1 - image->y0 + 1;

    ColorDepth sourceDepth = BPP_UNSET;
    if (image->planes == PCX_PLANES_PALETTED) {
        sourceDepth = BPP_PALETTED_8;
    } else if (image->planes == PCX_PLANES_RGB) {
        sourceDepth = BPP_RGB_24;
    }
    if (sourceDepth == BPP_UNSET) {
        return false;
    }
    if (GetWidth() != width || GetHeight() != height) {
        return false;
    }

    b32 convert = false;
    ColorDepth displayDepth = manager->m_displayColorDepth;
    if (displayDepth != sourceDepth) {
        convert = true;
    }
    if (convert && displayDepth == BPP_PALETTED_8 && !manager->m_hasPalette) {
        return false;
    }

    PALETTEENTRY* palette = NULL;
    if (convert && sourceDepth == BPP_PALETTED_8) {
        DATA(0x002846f0)
        static PALETTEENTRY s_palette[PALETTE_ENTRY_COUNT];
        u8* src = static_cast<u8*>(data) + dataSize - PALETTE_RGB_BYTE_COUNT;
        COPY_RGB_PALETTE(s_palette, src, i, PALETTE_ENTRY_COUNT)
        palette = s_palette;
    } else if (convert && displayDepth == BPP_PALETTED_8) {
        palette = manager->GetActivePalette();
    }

    u8* packed = static_cast<u8*>(data) + sizeof(PcxHeader);
    u8* pixels = NULL;
    b32 decoded;
    // Retail bug: the rows of a PCX are bytesPerLine long, which is always even, so a picture of
    // odd width comes out slanted.
    if (!convert) {
        if (sourceDepth == BPP_PALETTED_8) {
            if (!DecodeRun8(packed)) {
                return false;
            }
        } else {
            if (!DecodeRun24(packed)) {
                return false;
            }
        }
    } else {
        if (sourceDepth == BPP_PALETTED_8) {
            pixels = new u8[width * height];
            if (pixels == NULL) {
                return false;
            }
            decoded = DecodeByteRun1Plane(pixels, packed, width, height);
        } else {
            pixels = new u8[width * height * 3];
            if (pixels == NULL) {
                return false;
            }
            decoded = DecodeByteRun3Planes(pixels, packed, width, height);
        }
        if (!decoded) {
            delete[] pixels;
            return false;
        }
    }

    if (convert) {
        if (!Blit(pixels, sourceDepth, palette, RASTER_ROWS_TOP_DOWN)) {
            delete[] pixels;
            return false;
        }
    }
    if (pixels != NULL) {
        delete[] pixels;
    }
    return true;
}

RVA(0x00145110, 0x156)
b32 CDirectDrawSurface::LoadPcx(CDirectDrawMgr* manager, char* path) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    DWORD size = file.GetLength();
    if (size == 0) {
        return false;
    }

    u8* data = new u8[size];
    if (data == NULL) {
        return false;
    }
    if (file.Read(data, size) != size) {
        delete[] data;
        return false;
    }

    b32 loaded = DecodePcx(manager, data, size);
    delete[] data;
    return loaded;
}

#pragma optimize("", off)

RVA(0x00145270, 0x17a)
b32 CDirectDrawSurface::DecodeByteRun1Plane(u8* dstBuf, u8* src, i32 width, i32 height) {
    u8* sp;
    i32 y;
    u8 tok;
    i32 hold;
    i32 k;
    u8* dstp;
    i32 len;
    i32 cols;
    if (dstBuf == NULL) {
        return false;
    }
    if (src == NULL) {
        return false;
    }
    hold = 0;
    sp = src;
    dstp = NULL;
    for (y = 0; y < height; y++) {
        dstp = dstBuf + width * y;
        cols = width;
        DECODE_BYTE_RUN_LINE(dstp, sp, cols, hold, tok, len, k, 1);
    }
    return true;
}

RVA(0x001453f0, 0x3ac)
b32 CDirectDrawSurface::DecodeByteRun3Planes(u8* dstBuf, u8* src, i32 width, i32 height) {
    u8* sp;
    i32 y;
    u8 tok;
    i32 hold;
    i32 k;
    u8* dstp;
    i32 len;
    i32 cols;
    i32 base;
    if (dstBuf == NULL) {
        return false;
    }
    if (src == NULL) {
        return false;
    }
    hold = 0;
    sp = src;
    dstp = NULL;
    for (y = 0; y < height; y++) {
        base = y * width * 3;
        dstp = dstBuf + base;
        cols = width;
        DECODE_BYTE_RUN_LINE(dstp, sp, cols, hold, tok, len, k, 3);
        dstp = dstBuf + base + 1;
        cols = width;
        DECODE_BYTE_RUN_LINE(dstp, sp, cols, hold, tok, len, k, 3);
        dstp = dstBuf + base + 2;
        cols = width;
        DECODE_BYTE_RUN_LINE(dstp, sp, cols, hold, tok, len, k, 3);
    }
    return true;
}

#pragma optimize("", on)

RVA(0x001457a0, 0x22c)
b32 CDirectDrawSurface::InitPid(
    CDirectDrawMgr* manager,
    void* data,
    i32 dataSize,
    i32 surfaceCaps,
    u32 colorKey
) {
    DWORD* dwords = static_cast<DWORD*>(data);
    DWORD id = *dwords++;
    PidFlags flags = static_cast<PidFlags>(*dwords++);
    DWORD width = *dwords++;
    DWORD height = *dwords++;
    DWORD x = *dwords++;
    DWORD y = *dwords++;
    DWORD user1 = *dwords++;
    DWORD user2 = *dwords++;
    // The packed bytes follow the eight words: proven by CDib::InitPid.
    u8* packed = reinterpret_cast<u8*>(dwords);

    if (width % 4 != 0) {
        return false;
    }
    if (HAS(flags, PID_SYSTEM_MEMORY)) {
        surfaceCaps = (surfaceCaps & ~DDSCAPS_VIDEOMEMORY) | DDSCAPS_SYSTEMMEMORY;
    } else if (HAS(flags, PID_VIDEO_MEMORY)) {
        surfaceCaps = surfaceCaps & ~DDSCAPS_SYSTEMMEMORY;
    }

    b32 convert = false;
    PALETTEENTRY* palette = manager->GetActivePalette();
    ColorDepth displayDepth = manager->m_displayColorDepth;
    if (displayDepth != BPP_PALETTED_8) {
        convert = true;
    }

    if (HAS(flags, PID_EMBEDDED_PALETTE)) {
        if (static_cast<u32>(dataSize) <= PALETTE_RGB_BYTE_COUNT) {
            return false;
        }

        DATA(0x002852f0)
        static PALETTEENTRY s_palette[PALETTE_ENTRY_COUNT];
        u8* src = static_cast<u8*>(data) + dataSize - PALETTE_RGB_BYTE_COUNT;
        COPY_RGB_PALETTE(s_palette, src, i, PALETTE_ENTRY_COUNT)
        palette = s_palette;
    } else {
        if (convert && palette == NULL) {
            return false;
        }
        if (convert && displayDepth == BPP_PALETTED_8 && !manager->m_hasPalette) {
            return false;
        }
    }

    if (!CDirectDrawSurface::Init(manager, width, height, BPP_UNSET, surfaceCaps)) {
        return false;
    }

    u8* pixels = NULL;
    if (!convert) {
        if (!DecodeRun8(packed)) {
            return false;
        }
    } else {
        pixels = new u8[width * height];
        if (pixels == NULL) {
            return false;
        }
        if (!DecodeByteRun1Plane(pixels, packed, width, height)) {
            delete[] pixels;
            return false;
        }
    }

    if (convert) {
        if (!Blit(pixels, BPP_PALETTED_8, palette, RASTER_ROWS_TOP_DOWN)) {
            delete[] pixels;
            return false;
        }
    }
    if (pixels != NULL) {
        delete[] pixels;
    }
    if (HAS(flags, PID_TRANSPARENCY)) {
        SetSrcColorKey(colorKey);
    }
    return true;
}

RVA(0x001459d0, 0x135)
b32 CDirectDrawSurface::InitPid(
    CDirectDrawMgr* manager,
    char* path,
    i32 surfaceCaps,
    u32 colorKey
) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    DWORD size = file.GetLength();
    u8* data = new u8[size];
    if (data == NULL) {
        return false;
    }
    if (file.Read(data, size) != size) {
        delete[] data;
        return false;
    }

    b32 created = InitPid(manager, data, size, surfaceCaps, colorKey);
    delete[] data;
    return created;
}

RVA(0x00145b10, 0x1b5)
b32 CDirectDrawSurface::DecodePid(CDirectDrawMgr* manager, void* data, u32 dataSize, u32 colorKey) {
    DWORD* dwords = static_cast<DWORD*>(data);
    DWORD id = *dwords++;
    PidFlags flags = static_cast<PidFlags>(*dwords++);
    DWORD width = *dwords++;
    DWORD height = *dwords++;
    DWORD x = *dwords++;
    DWORD y = *dwords++;
    DWORD user1 = *dwords++;
    DWORD user2 = *dwords++;
    // The packed bytes follow the eight words: proven by CDib::InitPid.
    u8* packed = reinterpret_cast<u8*>(dwords);

    if (width % 4 != 0) {
        return false;
    }
    if (GetWidth() != width || GetHeight() != height) {
        return false;
    }

    b32 convert = false;
    PALETTEENTRY* palette = manager->GetActivePalette();
    b32 hasPalette = manager->HasPalette();
    ColorDepth displayDepth = manager->GetDisplayColorDepth();
    if (displayDepth != BPP_PALETTED_8) {
        convert = true;
    }

    if (HAS(flags, PID_EMBEDDED_PALETTE)) {
        if (dataSize <= PALETTE_RGB_BYTE_COUNT) {
            return false;
        }

        DATA(0x00284ef0)
        static PALETTEENTRY s_palette[PALETTE_ENTRY_COUNT];
        u8* src = static_cast<u8*>(data) + dataSize - PALETTE_RGB_BYTE_COUNT;
        COPY_RGB_PALETTE(s_palette, src, i, PALETTE_ENTRY_COUNT)
        palette = s_palette;
    } else {
        if (convert && palette == NULL) {
            return false;
        }
        if (convert && displayDepth == BPP_PALETTED_8 && !hasPalette) {
            return false;
        }
    }

    u8* pixels = NULL;
    if (!convert) {
        if (!DecodeRun8(packed)) {
            return false;
        }
    } else {
        pixels = new u8[width * height];
        if (pixels == NULL) {
            return false;
        }
        if (!DecodeByteRun1Plane(pixels, packed, width, height)) {
            delete[] pixels;
            return false;
        }
    }

    if (convert) {
        if (!Blit(pixels, BPP_PALETTED_8, palette, RASTER_ROWS_TOP_DOWN)) {
            delete[] pixels;
            return false;
        }
    }
    if (pixels != NULL) {
        delete[] pixels;
    }
    if (HAS(flags, PID_TRANSPARENCY)) {
        SetSrcColorKey(colorKey);
    }
    return true;
}

RVA(0x00145cd0, 0x130)
b32 CDirectDrawSurface::LoadPid(CDirectDrawMgr* manager, char* path, u32 colorKey) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    DWORD size = file.GetLength();
    u8* data = new u8[size];
    if (data == NULL) {
        return false;
    }
    if (file.Read(data, size) != size) {
        delete[] data;
        return false;
    }

    b32 loaded = DecodePid(manager, data, size, colorKey);
    delete[] data;
    return loaded;
}
