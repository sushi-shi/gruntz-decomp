#include <ShadeBlit/StdAfx.h>

#include <rva.h>

#include <ShadeBlit/DDrawShadeBlit.h>

#include <DDrawMgr/BlendTable.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/PixelFormatMacros.h>
#include <DDrawMgr/PixelShift.h>
#include <Enums.h>
#include <Ints.h>
#include <Pix16.h>
#include <RectMacros.h>

#include <ddraw.h>
#include <string.h>

DATA(0x002bed08)
u8 g_scratch[1280];

DATA(0x002bf208)
static CShadeTable* s_dstBySrcShadeTable = NULL;
DATA(0x002bf20c)
static CShadeTable* s_dstByLevelShadeTable = NULL;
DATA(0x002bf210)
static CShadeTable* s_srcByLevelShadeTable = NULL;
DATA(0x002bf214)
static CShadeTable* s_lerpLevelShadeTable = NULL;
DATA(0x002bf218)
static CShadeTable* s_rgb444ShadeTable = NULL;
DATA(0x002bf21c)
static CShadeTable* s_dstBySrc16ShadeTable = NULL;
DATA(0x002bf220)
static CShadeTable* s_palette16ShadeTable = NULL;

RVA(0x00148ce0, 0x2f)
CDDrawShadeBlit::CDDrawShadeBlit() {
    m_rleData = NULL;
    m_rleLen = 0;
    m_shadeTable = NULL;
    m_shadeMode = SHADE_COPY;
    m_light = SHADE_LIGHT_MIDPOINT;
    m_doubleScanlines = false;
    m_palette = NULL;
    m_srcBpp = PIXEL8_BYTES_PER_PIXEL;
    m_dstBpp = PIXEL8_BYTES_PER_PIXEL;
    m_colorKey = COLORKEY_NONE;
}

RVA(0x00148d10, 0x25)
CDDrawShadeBlit::~CDDrawShadeBlit() {
    if (m_rleData) {
        delete[] m_rleData;
    }
    if (m_palette) {
        delete[] m_palette;
    }
}

RVA(0x00148d40, 0x202)
b32 CDDrawShadeBlit::BuildRle(
    u8* pixels,
    i32 width,
    i32 height,
    i32 stride,
    i32 keyVal,
    PALETTEENTRY* palette
) {
    u8* src = pixels;
    if (src == NULL) {
        return false;
    }
    m_colorKey = keyVal;
    if (stride == -1) {
        stride = width;
    }
    m_size = CSize(width, height);

    CByteArray ba;
    ba.SetSize(0, 1000);

    i32 row = 0;
    while (row < m_size.cy) {
        i32 i = 0;
        i32 runStart = 0;
        while (i < m_size.cx) {
            if (src[i] != keyVal) {
                while (i < m_size.cx && i - runStart < SHADE_RLE_MAX_RUN && src[i] != keyVal) {
                    i++;
                }
                ba.Add(static_cast<u8>(i - runStart));
                for (i32 j = runStart; j < i; j++) {
                    ba.Add(src[j]);
                }
                runStart = i;
            } else {
                while (i < m_size.cx && i - runStart < SHADE_RLE_MAX_RUN && src[i] == keyVal) {
                    i++;
                }
                ba.Add(static_cast<u8>((i - runStart) | SHADE_RLE_TRANSPARENT_FLAG));
                runStart = i;
            }
        }
        row++;
        src += stride;
    }

    if (m_rleData != NULL) {
        delete[] m_rleData;
    }
    m_rleLen = ba.GetSize();
    m_rleData = new u8[ba.GetSize()];
    for (i32 k = 0; k < static_cast<i32>(m_rleLen); k++) {
        m_rleData[k] = ba.GetAt(k);
    }

    if (palette != NULL) {
        if (m_palette != NULL) {
            delete[] m_palette;
        }
        m_palette = new PALETTEENTRY[PALETTE_ENTRY_COUNT];
        memcpy(m_palette, palette, PALETTE_ENTRY_COUNT * sizeof(PALETTEENTRY));
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00148f50, 0x61)
b32 CDDrawShadeBlit::BuildFromSurface(CDirectDrawSurface* surf, i32 keyVal, PALETTEENTRY* palette) {
    if (surf == NULL) {
        return false;
    }
    m_colorKey = keyVal;
    u8* bits = static_cast<u8*>(surf->Lock(NULL));
    if (bits == NULL) {
        return false;
    }
    b32 built =
        BuildRle(bits, surf->GetWidth(), surf->GetHeight(), surf->m_ddsd.lPitch, keyVal, palette);
    surf->Unlock();
    return built;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00148fc0, 0x104)
b32 CDDrawShadeBlit::LoadFromFile(CString name, ColorDepth fmt) {
    CFile file;
    if (!file.Open(name, CFile::modeRead | CFile::typeBinary, NULL)) {
        return false;
    }
    u8* data = new u8[file.GetLength()];
    file.Read(data, file.GetLength());
    // byte-forced: the whole file was read into the buffer.
    b32 built = Build(reinterpret_cast<PidHeader*>(data), file.GetLength(), fmt);
    file.Close();
    delete[] data;
    return built;
}

RVA(0x001490d0, 0x173)
b32 CDDrawShadeBlit::Build(PidHeader* src, i32 size, GZ_ENUM_PARAM(ColorDepth, u8) fmt) {
    if (HAS(src->m_flags, PID_SRC_8BPP_SHADE) || HAS(src->m_flags, PID_SRC_8BPP)) {
        if (fmt == BPP_RGB_16) {
            m_srcBpp = PIXEL8_BYTES_PER_PIXEL;
            m_dstBpp = PIXEL16_BYTES_PER_PIXEL;
        } else {
            m_srcBpp = PIXEL8_BYTES_PER_PIXEL;
            m_dstBpp = PIXEL8_BYTES_PER_PIXEL;
        }
    } else if (fmt == BPP_RGB_16) {
        m_srcBpp = PIXEL16_BYTES_PER_PIXEL;
        m_dstBpp = PIXEL16_BYTES_PER_PIXEL;
    } else {
        m_srcBpp = PIXEL8_BYTES_PER_PIXEL;
        m_dstBpp = PIXEL8_BYTES_PER_PIXEL;
    }

    if (HAS(src->m_flags, PID_KEYINDEX)) {
        m_colorKey = static_cast<u8>(src->m_user1);
    } else {
        m_colorKey = COLORKEY_NONE;
    }

    m_rleLen = size - sizeof(PidWriteHeader);
    if (fmt != BPP_PALETTED_8 && fmt != BPP_RGB_16) {
        return false;
    }

    if (HAS(src->m_flags, PID_EMBEDDED_PALETTE)) {
        m_rleLen -= PALETTE_RGB_BYTE_COUNT;
        if (fmt == BPP_RGB_16) {
            if (m_palette != NULL) {
                delete[] m_palette;
            }
            m_palette = new PALETTEENTRY[PALETTE_ENTRY_COUNT];

            for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
                m_palette[i].peRed = *(src->m_pixels + m_rleLen + i * 3);
                m_palette[i].peGreen = *(src->m_pixels + m_rleLen + i * 3 + 1);
                m_palette[i].peBlue = *(src->m_pixels + m_rleLen + i * 3 + 2);
            }
        }
    }

    i32 width = src->m_width;
    i32 height = src->m_height;
    m_size.cy = height;
    m_size.cx = width;
    if (m_rleData != NULL) {
        delete[] m_rleData;
    }
    u32 dataSize = m_rleLen;
    m_rleData = new u8[dataSize];

    memcpy(m_rleData, src->m_pixels, m_rleLen);

    if (m_srcBpp == PIXEL16_BYTES_PER_PIXEL) {
        // Retail bug: a picture that brings no palette of its own has m_palette NULL here, and the
        // encoder reads its colors through it.
        u8* remapped = EncodeRle16(m_rleData);
        delete[] m_rleData;
        m_rleData = remapped;
        delete[] m_palette;
        m_palette = NULL;
    }
    return true;
}

RVA(0x00149250, 0x158)
b32 CDDrawShadeBlit::WritePidFile(CString path, PidWriteHeader header) {
    if (m_srcBpp != PIXEL8_BYTES_PER_PIXEL) {
        return false;
    }

    CFile file;
    if (file.Open(path, CFile::modeCreate | CFile::modeWrite | CFile::typeBinary, NULL) == false) {
        return false;
    }
    file.Write(&header, sizeof(header));
    file.Write(m_rleData, m_rleLen);
    if (HAS(static_cast<PidFlags>(header.m_flags), PID_EMBEDDED_PALETTE)) {
        if (m_palette == NULL) {
            return false;
        }
        for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
            file.Write(&m_palette[i].peRed, sizeof(m_palette[i].peRed));
            file.Write(&m_palette[i].peGreen, sizeof(m_palette[i].peGreen));
            file.Write(&m_palette[i].peBlue, sizeof(m_palette[i].peBlue));
        }
    }
    file.Close();
    return true;
}

// A saved file is transparent, for system memory and run-length coded. No decoder
// reads PID_MIRROR and PID_INVERT.
const i32 PID_SHADE_FILE_FLAGS = IDX(PID_TRANSPARENCY) | IDX(PID_SYSTEM_MEMORY) | IDX(PID_MIRROR)
                                 | IDX(PID_INVERT) | IDX(PID_RLECOMPRESSED);

// cl computes m_flags here and never stores it: the file gets an uninitialized word.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001493b0, 0xfd)
b32 CDDrawShadeBlit::SavePid(CString path, i32 offsetX, i32 offsetY) {
    if (m_srcBpp != PIXEL8_BYTES_PER_PIXEL) {
        return false;
    }
    PidWriteHeader header;
    header.m_id = 0;
    header.m_flags = PID_SHADE_FILE_FLAGS;
    if (m_palette != NULL) {
        header.m_flags = PID_SHADE_FILE_FLAGS | IDX(PID_EMBEDDED_PALETTE);
    }
    header.m_width = m_size.cx;
    header.m_height = m_size.cy;
    header.m_offsetX = offsetX;
    header.m_offsetY = offsetY;
    header.m_user1 = 0;
    header.m_user2 = 0;
    if (m_colorKey != COLORKEY_NONE) {
        header.m_user1 = static_cast<u8>(m_colorKey);
        header.m_flags |= IDX(PID_KEYINDEX);
    }
    if (m_palette != NULL) {
        header.m_flags |= IDX(PID_EMBEDDED_PALETTE);
    }
    return WritePidFile(path, header);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001494b0, 0x11a)
b32 CDDrawShadeBlit::Decompress(u8* dest) {
    if (m_srcBpp != PIXEL8_BYTES_PER_PIXEL) {
        return false;
    }
    if (dest == NULL) {
        return false;
    }
    i32 fill = m_colorKey;
    if (fill == COLORKEY_NONE) {
        fill = 0;
    }
    i32 x = 0;
    i32 y = 0;
    i32 pos = 0;
    while (y < m_size.cy) {
        if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
            memset(dest + y * m_size.cx + x, fill, m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG);
            x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
            pos++;
        } else {
            memcpy(dest + y * m_size.cx + x, m_rleData + pos + 1, m_rleData[pos]);
            x += m_rleData[pos];
            pos += m_rleData[pos] + 1;
        }
        if (x >= m_size.cx) {
            y++;
            x = 0;
        }
    }
    return true;
}

RVA(0x001495d0, 0x1a6)
u8* CDDrawShadeBlit::EncodeRle16(const u8* src) {
    i32 i;
    u16 table[PALETTE_ENTRY_COUNT];
    PALETTEENTRY* pal = m_palette;
    u16* entry = table;
    for (i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        *entry = PackPalEntry16(pal->peRed, pal->peGreen, pal->peBlue);
        pal++;
        entry++;
    }

    m_rleLen = 0;
    i32 row = 0;
    i32 pos = 0;
    i32 x = 0;
    while (row < m_size.cy) {
        if (src[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
            m_rleLen++;
            x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
            pos++;
        } else {
            m_rleLen++;
            m_rleLen += src[pos] * 2;
            x += m_rleData[pos];
            pos += m_rleData[pos] + 1;
        }
        // Retail bug: a row ends at the last pixel, not behind it, so a run that stops one pixel short
        // of the edge counts as the end of the row. The blits compare with m_size.cx.
        if (x >= m_size.cx - 1) {
            row++;
            x = 0;
        }
    }

    u8* out = new u8[m_rleLen];
    pos = 0;
    i32 outPos = 0;
    x = 0;
    row = 0;
    while (row < m_size.cy) {
        if (src[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
            out[outPos++] = src[pos];
            x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
            pos++;
        } else {
            out[outPos++] = src[pos];
            for (i = 0; i < src[pos]; i++) {
                u16 color = table[src[pos + i + 1]];
                out[outPos++] = static_cast<u8>(color);
                out[outPos++] = static_cast<u8>(color >> PIXEL_BITS_PER_BYTE);
            }
            x += m_rleData[pos];
            pos += m_rleData[pos] + 1;
        }
        // Retail bug: a row ends at the last pixel, not behind it, so a run that stops one pixel short
        // of the edge counts as the end of the row. The blits compare with m_size.cx.
        if (x >= m_size.cx - 1) {
            row++;
            x = 0;
        }
    }
    return out;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00149780, 0x69)
b32 CDDrawShadeBlit::BlitAt(CDirectDrawSurface* dstSurf, i32 x, i32 y, b32 mirror, b32 flip) {
    RECT clip;
    RECT dst;
    SET_RECT_COMPONENTS(clip, 0, 0, m_size.cx - 1, m_size.cy - 1);
    SET_RECT_COMPONENTS(dst, x, y, x + m_size.cx - 1, y + m_size.cy - 1);
    return Blit(&dst, dstSurf, &clip, mirror, flip);
}

RVA(0x001497f0, 0x154)
b32 CDDrawShadeBlit::Blit(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 mirror, b32 flip) {
    if (clip->left < 0 || clip->right > m_size.cx - 1 || clip->top < 0
        || clip->bottom > m_size.cy - 1) {
        return false;
    }

    i32 bytesPerPixel = surf->m_bytesPerPixel;
    m_dstBpp = static_cast<u8>(bytesPerPixel);
    if (static_cast<u8>(bytesPerPixel) == PIXEL16_BYTES_PER_PIXEL) {
        if (PIXEL_FORMAT_IS_RGB555) {
            m_isRgb555 = true;
        } else {
            m_isRgb555 = false;
        }
    }

    if (m_shadeMode == SHADE_COPY) {
        if (mirror) {
            BlitCopyMirrored(dst, surf, clip, flip);
        } else {
            BlitCopyForward(dst, surf, clip, flip);
        }
        return true;
    }

    if (m_shadeMode == SHADE_DST_BY_SRC_16) {
        if (m_srcBpp != PIXEL8_BYTES_PER_PIXEL
            || static_cast<u8>(bytesPerPixel) != PIXEL16_BYTES_PER_PIXEL) {
            return false;
        }
    }
    if (m_shadeMode == SHADE_PAL_16 || m_shadeMode == SHADE_PAL_ALPHA_16) {
        if (m_srcBpp != PIXEL8_BYTES_PER_PIXEL
            || static_cast<u8>(bytesPerPixel) != PIXEL16_BYTES_PER_PIXEL) {
            return false;
        }
    }
    if (m_shadeMode == SHADE_ALPHA_16 || m_shadeMode == SHADE_PAL_ALPHA_16) {
        i32 level = m_light >> BLEND_LEVEL_SHIFT;
        m_redTable = g_BlendRed[level][0];
        m_greenTable = g_BlendGreen[level][0];
        m_blueTable = g_BlendBlue[level][0];
    }

    if (mirror) {
        BlitShadedMirrored(dst, surf, clip, flip);
    } else {
        BlitShadedForward(dst, surf, clip, flip);
    }
    return true;
}

inline void CDDrawShadeBlit::CopyRow(u8* dst, u8* src, i32 bytes) {
    memcpy(dst, src, bytes);
}

RVA(0x00149950, 0x3a1)
void CDDrawShadeBlit::BlitCopyForward(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip) {
    i32 pitch = surf->m_ddsd.lPitch;
    // Retail bug: a lock that fails is not noticed, and with a lost surface the rows are written
    // through NULL. BuildFromSurface asks.
    u8* base = static_cast<u8*>(surf->Lock(NULL));

    i32 pos = 0;
    i32 row = 0;
    i32 x = 0;

    if (clip->top != 0) {
        while (row < clip->top) {
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                x += m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x >= m_size.cx) {
                row++;
                x = 0;
            }
        }
    }

    i32 rowInc;
    if (flip) {
        base += dst->bottom * pitch + dst->left * m_dstBpp;
        rowInc = -pitch;
    } else {
        base += dst->top * pitch + dst->left * m_dstBpp;
        rowInc = pitch;
    }

    x = 0;
    if (clip->left == 0 && clip->right == m_size.cx - 1) {

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                CopyRow(base + x * m_dstBpp, &m_rleData[pos + 1], m_rleData[pos] * m_srcBpp);
                x += m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x >= m_size.cx) {
                row++;
                base += rowInc;
                x = 0;
            }
        }
    } else if (clip->left != 0) {

        // Retail bug: the last row of a picture clipped on this side is left out; bottom is inclusive
        // and the other branches draw it.
        while (row < clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (x < clip->left) {
                b32 trans;
                while (x < clip->left) {
                    if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                        x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                        pos++;
                        trans = true;
                    } else {
                        x += m_rleData[pos];
                        pos += m_rleData[pos] * m_srcBpp + 1;
                        trans = false;
                    }
                }
                if (x > clip->left && trans == false) {
                    CopyRow(
                        base,
                        &m_rleData[pos] - (x - clip->left) * m_srcBpp,
                        (x - clip->left) * m_srcBpp
                    );
                }
            }
            // Retail bug: this branch does not look at clip->right, so a picture that is clipped on
            // both sides is drawn past the right one.
            if (x < m_size.cx) {
                if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                    x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                    pos++;
                } else {
                    CopyRow(
                        base + (x - clip->left) * m_dstBpp,
                        &m_rleData[pos + 1],
                        m_rleData[pos] * m_srcBpp
                    );
                    x += m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            } else {
                row++;
                base += rowInc;
                x = 0;
            }
        }
    } else if (clip->right != m_size.cx - 1) {

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                // Retail bug: right is the last column and is to be drawn, but the run is cut in
                // front of it, so a picture clipped on this side loses its last visible column.
                if (x + m_rleData[pos] >= clip->right) {
                    CopyRow(
                        base + x * m_dstBpp,
                        &m_rleData[pos + 1],
                        max(0, (clip->right - x) * m_srcBpp)
                    );
                    x += m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                } else {
                    CopyRow(base + x * m_dstBpp, &m_rleData[pos + 1], m_rleData[pos] * m_srcBpp);
                    x += m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            }
            if (x >= m_size.cx) {
                row++;
                base += rowInc;
                x = 0;
            }
        }
    }

    surf->Unlock();
}

inline void CDDrawShadeBlit::CopyRowMirrored(u8* dst, u8* src, i32 bytes) {
    if (m_srcBpp == PIXEL8_BYTES_PER_PIXEL) {
        while (bytes-- > 0) {
            *dst-- = *src++;
        }
    } else {
        u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
        u16* srcPix = reinterpret_cast<u16*>(src); // byte-forced
        while (bytes-- > 0) {
            *dstPix-- = *srcPix++;
            bytes--;
        }
    }
}

RVA(0x00149d00, 0x4f8)
void CDDrawShadeBlit::BlitCopyMirrored(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip) {
    i32 pitch = surf->m_ddsd.lPitch;
    // Retail bug: a lock that fails is not noticed, and with a lost surface the rows are written
    // through NULL.
    u8* base = static_cast<u8*>(surf->Lock(NULL));

    i32 pos = 0;
    i32 row = 0;
    i32 x = 0;

    if (clip->top != 0) {
        while (row < clip->top) {
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                x += m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x >= m_size.cx) {
                row++;
                x = 0;
            }
        }
    }

    i32 rowInc;
    if (flip) {
        base += dst->bottom * pitch + dst->left * m_dstBpp;
        rowInc = -pitch;
    } else {
        base += dst->top * pitch + dst->left * m_dstBpp;
        rowInc = pitch;
    }

    if (clip->left == 0 && clip->right == m_size.cx - 1) {
        // Retail bug: x is the column behind the picture and the first pixel goes there. Every
        // mirrored picture stands one pixel too far right and writes a column outside dst; the rows
        // have to begin at m_size.cx - 1.
        x = m_size.cx;

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                pos++;
            } else {
                CopyRowMirrored(
                    base + x * m_dstBpp,
                    &m_rleData[pos + 1],
                    m_rleData[pos] * m_srcBpp
                );
                x -= m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x <= 0) {
                row++;
                base += rowInc;
                x = m_size.cx;
            }
        }
    } else if (clip->left != 0) {
        x = m_size.cx;

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                pos++;
            } else {
                // Retail bug: this branch does not look at clip->right, so a picture that is
                // clipped on both sides is drawn past the right one.
                if (x - m_rleData[pos] <= clip->left) {
                    CopyRowMirrored(
                        base + (x - clip->left) * m_dstBpp,
                        &m_rleData[pos + 1],
                        max(0, (x - clip->left) * m_srcBpp)
                    );
                    x -= m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                } else {
                    CopyRowMirrored(
                        base + (x - clip->left) * m_dstBpp,
                        &m_rleData[pos + 1],
                        m_rleData[pos] * m_srcBpp
                    );
                    x -= m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            }
            if (x <= 0) {
                row++;
                base += rowInc;
                x = m_size.cx;
            }
        }
    } else if (clip->right != m_size.cx - 1) {
        x = m_size.cx;

        // Retail bug: the last row of a picture clipped on this side is left out; bottom is inclusive
        // and the other branches draw it.
        while (row < clip->bottom) {
            if (x > clip->right) {
                b32 trans = false;
                while (x > clip->right) {
                    if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                        x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                        pos++;
                        trans = true;
                    } else {
                        x -= m_rleData[pos];
                        pos += m_rleData[pos] * m_srcBpp + 1;
                        trans = false;
                    }
                }
                if (x >= 0 && trans == false) {
                    CopyRowMirrored(
                        base + clip->right * m_dstBpp,
                        &m_rleData[pos] - (clip->right - x) * m_srcBpp,
                        (clip->right - x) * m_srcBpp
                    );
                }
            }
            if (x > 0) {
                if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                    x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                    pos++;
                } else {
                    CopyRowMirrored(
                        base + x * m_dstBpp,
                        &m_rleData[pos + 1],
                        m_rleData[pos] * m_srcBpp
                    );
                    x -= m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            } else {
                row++;
                base += rowInc;
                x = m_size.cx;
            }
        }
    }

    surf->Unlock();
}

// One run of opaque pixels. Under m_doubleScanlines every second row draws itself
// and the row below it, and the rows between are left out.
#define SHADE_RUN(convertRow, convertRowDouble, to, from, count)                                   \
    if (m_doubleScanlines) {                                                                       \
        if ((dst->top + row) % 2) {                                                                \
            convertRowDouble(to, from, count, pitch);                                              \
        }                                                                                          \
    } else {                                                                                       \
        convertRow(to, from, count);                                                               \
    }

// @early-stop
RVA(0x0014a200, 0x1570)
void CDDrawShadeBlit::BlitShadedForward(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip) {
    i32 pitch = surf->m_ddsd.lPitch;
    u8* base = static_cast<u8*>(surf->Lock(NULL));

    u32 pos = 0;
    i32 row = 0, x = 0;

    if (clip->top != 0) {
        while (row < clip->top) {
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                x += m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x >= m_size.cx) {
                row++;
                x = 0;
            }
        }
    }

    i32 rowInc;
    if (flip) {
        base += dst->bottom * pitch + dst->left * m_dstBpp;
        rowInc = -pitch;
    } else {
        base += dst->top * pitch + dst->left * m_dstBpp;
        rowInc = pitch;
    }

    x = 0;
    if (clip->left == 0 && clip->right == m_size.cx - 1) {

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                SHADE_RUN(
                    ConvertRow,
                    ConvertRowDoubleForward,
                    base + x * m_dstBpp,
                    m_rleData + pos + 1,
                    m_rleData[pos]
                )
                x += m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x >= m_size.cx) {
                row++;
                base += rowInc;
                x = 0;
            }
        }
    } else if (clip->left != 0) {

        // Retail bug: the last row of a picture clipped on this side is left out; bottom is inclusive
        // and the other branches draw it.
        while (row < clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (x < clip->left) {
                b32 trans;
                while (x < clip->left) {
                    if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                        x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                        pos++;
                        trans = true;
                    } else {
                        x += m_rleData[pos];
                        pos += m_rleData[pos] * m_srcBpp + 1;
                        trans = false;
                    }
                }
                if (x > clip->left && trans == false) {
                    SHADE_RUN(
                        ConvertRow,
                        ConvertRowDoubleForward,
                        base,
                        &m_rleData[pos] - (x - clip->left) * m_srcBpp,
                        x - clip->left
                    )
                }
            }
            if (x < m_size.cx) {
                if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                    x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                    pos++;
                } else {
                    SHADE_RUN(
                        ConvertRow,
                        ConvertRowDoubleForward,
                        base + (x - clip->left) * m_dstBpp,
                        m_rleData + pos + 1,
                        m_rleData[pos]
                    )
                    x += m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            } else {
                row++;
                base += rowInc;
                x = 0;
            }
        }
    } else if (clip->right != m_size.cx - 1) {

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                if (x + m_rleData[pos] >= clip->right) {
                    SHADE_RUN(
                        ConvertRow,
                        ConvertRowDoubleForward,
                        base + x * m_dstBpp,
                        m_rleData + pos + 1,
                        max(0, clip->right - x)
                    )
                    x += m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                } else {
                    SHADE_RUN(
                        ConvertRow,
                        ConvertRowDoubleForward,
                        base + x * m_dstBpp,
                        m_rleData + pos + 1,
                        m_rleData[pos]
                    )
                    x += m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            }
            if (x >= m_size.cx) {
                row++;
                base += rowInc;
                x = 0;
            }
        }
    }

    surf->Unlock();
}

RVA(0x0014b770, 0x1280)
void CDDrawShadeBlit::BlitShadedMirrored(
    RECT* dst,
    CDirectDrawSurface* surf,
    RECT* clip,
    b32 flip
) {
    i32 pitch = surf->m_ddsd.lPitch;
    u8* base = static_cast<u8*>(surf->Lock(NULL));

    u32 pos = 0;
    i32 row = 0, x = 0;

    if (clip->top != 0) {
        while (row < clip->top) {
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += m_rleData[pos] - SHADE_RLE_TRANSPARENT_FLAG;
                pos++;
            } else {
                x += m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x >= m_size.cx) {
                row++;
                x = 0;
            }
        }
    }

    i32 rowInc;
    if (flip) {
        base += dst->bottom * pitch + dst->left * m_dstBpp;
        rowInc = -pitch;
    } else {
        base += dst->top * pitch + dst->left * m_dstBpp;
        rowInc = pitch;
    }

    if (clip->left == 0 && clip->right == m_size.cx - 1) {
        x = m_size.cx;

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                pos++;
            } else {
                SHADE_RUN(
                    ConvertRowMirrored,
                    ConvertRowDoubleMirrored,
                    base + x * m_dstBpp,
                    m_rleData + pos + 1,
                    m_rleData[pos]
                )
                x -= m_rleData[pos];
                pos += m_rleData[pos] * m_srcBpp + 1;
            }
            if (x <= 0) {
                row++;
                base += rowInc;
                x = m_size.cx;
            }
        }
    } else if (clip->left != 0) {
        x = m_size.cx;

        while (row <= clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                pos++;
            } else {
                if (x - m_rleData[pos] <= clip->left) {
                    SHADE_RUN(
                        ConvertRowMirrored,
                        ConvertRowDoubleMirrored,
                        base + (x - clip->left) * m_dstBpp,
                        m_rleData + pos + 1,
                        max(0, x - clip->left)
                    )
                    x -= m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                } else {
                    SHADE_RUN(
                        ConvertRowMirrored,
                        ConvertRowDoubleMirrored,
                        base + (x - clip->left) * m_dstBpp,
                        m_rleData + pos + 1,
                        m_rleData[pos]
                    )
                    x -= m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            }
            if (x <= 0) {
                row++;
                base += rowInc;
                x = m_size.cx;
            }
        }
    } else if (clip->right != m_size.cx - 1) {
        x = m_size.cx;

        // Retail bug: the last row of a picture clipped on this side is left out; bottom is inclusive
        // and the other branches draw it.
        while (row < clip->bottom) {
            if (pos >= m_rleLen) {
                break;
            }
            if (x > clip->right) {
                b32 trans = false;
                while (x > clip->right) {
                    if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                        x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                        pos++;
                        trans = true;
                    } else {
                        x -= m_rleData[pos];
                        pos += m_rleData[pos] * m_srcBpp + 1;
                        trans = false;
                    }
                }
                if (x >= 0 && trans == false) {
                    SHADE_RUN(
                        ConvertRowMirrored,
                        ConvertRowDoubleMirrored,
                        base + clip->right * m_dstBpp,
                        &m_rleData[pos] - (clip->right - x) * m_srcBpp,
                        clip->right - x
                    )
                }
            }
            if (x > 0) {
                if (m_rleData[pos] & SHADE_RLE_TRANSPARENT_FLAG) {
                    x += SHADE_RLE_TRANSPARENT_FLAG - m_rleData[pos];
                    pos++;
                } else {
                    SHADE_RUN(
                        ConvertRowMirrored,
                        ConvertRowDoubleMirrored,
                        base + x * m_dstBpp,
                        m_rleData + pos + 1,
                        m_rleData[pos]
                    )
                    x -= m_rleData[pos];
                    pos += m_rleData[pos] * m_srcBpp + 1;
                }
            } else {
                row++;
                base += rowInc;
                x = m_size.cx;
            }
        }
    }

    surf->Unlock();
}

RVA(0x0014c9f0, 0x5d0)
void CDDrawShadeBlit::ConvertRow(u8* dst, u8* src, i32 count) {
    switch (m_shadeMode) {
        case SHADE_DST_BY_SRC: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst, count);
            u8* scratch = g_scratch;
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                dst++;
                scratch++;
                src++;
            }
            break;
        }
        case SHADE_DST_BY_SRC_16: {
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table = m_shadeTable->Lut16();
            u16* rgb444 = s_rgb444ShadeTable->Lut16();
            memcpy(g_scratch, dst, count * 2);
            u16* scratch = reinterpret_cast<u16*>(g_scratch); // byte-forced
            while (count-- > 0) {
                u16 color = table
                    [rgb444[*scratch]
                     + (static_cast<u16>(*src >> SHADE16_LEVEL_SHIFT)
                        << SHADE16_LEVEL_INDEX_SHIFT)];
                *dstPix = color;
                dstPix++;
                scratch++;
                src++;
            }
            break;
        }
        case SHADE_PAL_16: {
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table = m_shadeTable->Lut16();
            while (count-- > 0) {
                u16 color = table[*src];
                *dstPix = color;
                dstPix++;
                src++;
            }
            break;
        }
        case SHADE_ALPHA_16: {
            u16 red, green, blue;
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            memcpy(g_scratch, dst, count * 2);
            u16* srcPix = reinterpret_cast<u16*>(src);        // byte-forced
            u16* scratch = reinterpret_cast<u16*>(g_scratch); // byte-forced
            if (m_isRgb555) {
                while (count-- > 0) {
                    red = m_redTable[BLEND555_RED_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND555_GREEN_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix++;
                    srcPix++;
                    scratch++;
                }
            } else {
                while (count-- > 0) {
                    red = m_redTable[BLEND565_RED_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND565_GREEN_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix++;
                    srcPix++;
                    scratch++;
                }
            }
            break;
        }
        case SHADE_PAL_ALPHA_16: {
            u16 red, green, blue;
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            memcpy(g_scratch, dst, count * 2);
            u16* scratch = reinterpret_cast<u16*>(g_scratch); // byte-forced
            u16* table = m_shadeTable->Lut16();
            if (m_isRgb555) {
                while (count-- > 0) {
                    u16 color = table[*src];
                    red = m_redTable[BLEND555_RED_INDEX(color, *scratch)];
                    green = m_greenTable[BLEND555_GREEN_INDEX(color, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(color, *scratch)];
                    color = red | green | blue;
                    *dstPix = color;
                    dstPix++;
                    src++;
                    scratch++;
                }
            } else {
                while (count-- > 0) {
                    u16 color = table[*src];
                    red = m_redTable[BLEND565_RED_INDEX(color, *scratch)];
                    green = m_greenTable[BLEND565_GREEN_INDEX(color, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(color, *scratch)];
                    color = red | green | blue;
                    *dstPix = color;
                    dstPix++;
                    src++;
                    scratch++;
                }
            }
            break;
        }
        case SHADE_DST_BY_LEVEL: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst, count);
            u8* scratch = g_scratch;
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + m_light];
                scratch++;
                dst++;
            }
            break;
        }
        case SHADE_SRC_BY_LEVEL: {
            u8* table = m_shadeTable->GetData();
            while (count-- > 0) {
                *dst = table[(*src << PALETTE_INDEX_BITS) + m_light];
                dst++;
                src++;
            }
            break;
        }
        case SHADE_FILL_LEVEL: {
            while (count-- > 0) {
                *dst = static_cast<u8>(m_light);
                dst++;
            }
            break;
        }
        case SHADE_LERP_LEVEL: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst, count);
            u8* scratch = g_scratch;
            while (count-- > 0) {
                i32 from = table[*scratch + PALETTE_ENTRY_COUNT];
                i32 to = table[*src + PALETTE_ENTRY_COUNT];
                *dst = table[(to - from) * m_light / SHADE_LIGHT_MAX + from];
                scratch++;
                dst++;
                src++;
            }
            break;
        }
    }
}

RVA(0x0014cfc0, 0x620)
void CDDrawShadeBlit::ConvertRowMirrored(u8* dst, u8* src, i32 count) {
    u8* table;
    if (m_shadeTable) {
        table = m_shadeTable->GetData();
    }
    switch (m_shadeMode) {
        case SHADE_DST_BY_SRC: {
            memcpy(g_scratch, dst - count + 1, count);
            u8* scratch = &g_scratch[count - 1];
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                scratch--;
                dst--;
                src++;
            }
            break;
        }
        case SHADE_DST_BY_SRC_16: {
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table16 = m_shadeTable->Lut16();
            u16* rgb444 = s_rgb444ShadeTable->Lut16();
            // Retail bug: the copy begins two pixels too far left; the run begins at
            // dst - (count - 1) * 2.
            memcpy(g_scratch, dst - (count + 1) * 2, count * 2);
            u16* scratch = reinterpret_cast<u16*>(&g_scratch[(count - 1) * 2]); // byte-forced
            while (count-- > 0) {
                u16 color = table16
                    [rgb444[*scratch]
                     + (static_cast<u16>(*src >> SHADE16_LEVEL_SHIFT)
                        << SHADE16_LEVEL_INDEX_SHIFT)];
                *dstPix = color;
                dstPix--;
                scratch--;
                src++;
            }
            break;
        }
        case SHADE_PAL_16: {
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table16 = m_shadeTable->Lut16();
            while (count-- > 0) {
                u16 color = table16[*src];
                *dstPix = color;
                dstPix--;
                src++;
            }
            break;
        }
        case SHADE_ALPHA_16: {
            u16 red, green, blue;
            // Retail bug: the copy begins two pixels too far left; the run begins at
            // dst - (count - 1) * 2.
            memcpy(g_scratch, dst - (count + 1) * 2, count * 2);
            u16* dstPix = reinterpret_cast<u16*>(dst);                          // byte-forced
            u16* srcPix = reinterpret_cast<u16*>(src);                          // byte-forced
            u16* scratch = reinterpret_cast<u16*>(&g_scratch[(count - 1) * 2]); // byte-forced
            if (m_isRgb555) {
                while (count-- > 0) {
                    red = m_redTable[BLEND555_RED_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND555_GREEN_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix--;
                    srcPix++;
                    scratch--;
                }
            } else {
                while (count-- > 0) {
                    red = m_redTable[BLEND565_RED_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND565_GREEN_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix--;
                    srcPix++;
                    scratch--;
                }
            }
            break;
        }
        case SHADE_PAL_ALPHA_16: {
            u16 red, green, blue, color;
            // Retail bug: the copy begins two pixels too far left; the run begins at
            // dst - (count - 1) * 2.
            memcpy(g_scratch, dst - (count + 1) * 2, count * 2);
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table16 = m_shadeTable->Lut16();
            u16* scratch = reinterpret_cast<u16*>(&g_scratch[(count - 1) * 2]); // byte-forced
            if (m_isRgb555) {
                while (count-- > 0) {
                    color = table16[*src];
                    red = m_redTable[BLEND555_RED_INDEX(color, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(color, *scratch)];
                    green = m_greenTable[BLEND555_GREEN_INDEX(color, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix--;
                    src++;
                    scratch--;
                }
            } else {
                while (count-- > 0) {
                    color = table16[*src];
                    red = m_redTable[BLEND565_RED_INDEX(color, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(color, *scratch)];
                    green = m_greenTable[BLEND565_GREEN_INDEX(color, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix--;
                    src++;
                    scratch--;
                }
            }
            break;
        }
        case SHADE_DST_BY_LEVEL: {
            memcpy(g_scratch, dst - count + 1, count);
            u8* scratch = &g_scratch[count - 1];
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + m_light];
                scratch--;
                dst--;
            }
            break;
        }
        case SHADE_SRC_BY_LEVEL: {
            while (count-- > 0) {
                *dst = table[(*src << PALETTE_INDEX_BITS) + m_light];
                dst--;
                src++;
            }
            break;
        }
        case SHADE_FILL_LEVEL: {
            while (count-- > 0) {
                *dst = static_cast<u8>(m_light);
                dst--;
            }
            break;
        }
        case SHADE_LERP_LEVEL: {
            // Retail bug: both signs are wrong; the other modes copy from dst - count + 1 and start
            // at g_scratch[count - 1].
            memcpy(g_scratch, dst - count - 1, count);
            u8* scratch = &g_scratch[count + 1];
            while (count-- > 0) {
                i32 from = table[*scratch + PALETTE_ENTRY_COUNT];
                i32 to = table[*src + PALETTE_ENTRY_COUNT];
                *dst = table[(to - from) * m_light / SHADE_LIGHT_MAX + from];
                scratch--;
                dst--;
                src++;
            }
            break;
        }
    }
}

RVA(0x0014d5e0, 0x370)
void CDDrawShadeBlit::ConvertRowDoubleForward(u8* dst, u8* src, i32 count, i32 rowDelta) {
    switch (m_shadeMode) {
        case SHADE_DST_BY_SRC: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst, count);
            u8* scratch = g_scratch;
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                dst[rowDelta] = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                dst++;
                scratch++;
                src++;
            }
            break;
        }
        case SHADE_DST_BY_LEVEL: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst, count);
            u8* scratch = g_scratch;
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + m_light];
                dst[rowDelta] = table[(*scratch << PALETTE_INDEX_BITS) + m_light];
                scratch++;
                dst++;
            }
            break;
        }
        case SHADE_DST_BY_SRC_16: {
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table = m_shadeTable->Lut16();
            u16* rgb444 = s_rgb444ShadeTable->Lut16();
            memcpy(g_scratch, dst, count * 2);
            u16* scratch = reinterpret_cast<u16*>(g_scratch); // byte-forced
            while (count-- > 0) {
                u16 color = table
                    [rgb444[*scratch]
                     + (static_cast<u16>(*src >> SHADE16_LEVEL_SHIFT)
                        << SHADE16_LEVEL_INDEX_SHIFT)];
                *dstPix = color;
                dstPix[rowDelta / 2] = *dstPix;
                dstPix++;
                scratch++;
                src++;
            }
            break;
        }
        case SHADE_ALPHA_16: {
            u16 red, green, blue;
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            memcpy(g_scratch, dst, count * 2);
            u16* srcPix = reinterpret_cast<u16*>(src);        // byte-forced
            u16* scratch = reinterpret_cast<u16*>(g_scratch); // byte-forced
            if (m_isRgb555) {
                while (count-- > 0) {
                    red = m_redTable[BLEND555_RED_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND555_GREEN_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix[rowDelta / 2] = red | green | blue;
                    dstPix++;
                    srcPix++;
                    scratch++;
                }
            } else {
                while (count-- > 0) {
                    red = m_redTable[BLEND565_RED_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND565_GREEN_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix[rowDelta / 2] = red | green | blue;
                    dstPix++;
                    srcPix++;
                    scratch++;
                }
            }
            break;
        }
    }
}

RVA(0x0014d950, 0x3a0)
void CDDrawShadeBlit::ConvertRowDoubleMirrored(u8* dst, u8* src, i32 count, i32 rowDelta) {
    switch (m_shadeMode) {
        case SHADE_DST_BY_SRC: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst - count + 1, count);
            u8* scratch = &g_scratch[count - 1];
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                dst[rowDelta] = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                scratch--;
                dst--;
                src++;
            }
            break;
        }
        case SHADE_DST_BY_LEVEL: {
            u8* table = m_shadeTable->GetData();
            memcpy(g_scratch, dst - count + 1, count);
            u8* scratch = &g_scratch[count - 1];
            while (count-- > 0) {
                *dst = table[(*scratch << PALETTE_INDEX_BITS) + m_light];
                // Retail bug: the row below is shaded by the source pixel, which this mode never
                // advances, and not by m_light as the row above it.
                dst[rowDelta] = table[(*scratch << PALETTE_INDEX_BITS) + *src];
                scratch--;
                dst--;
            }
            break;
        }
        case SHADE_DST_BY_SRC_16: {
            u16* dstPix = reinterpret_cast<u16*>(dst); // byte-forced
            u16* table = m_shadeTable->Lut16();
            u16* rgb444 = s_rgb444ShadeTable->Lut16();
            // Retail bug: the copy begins two pixels too far left; the run begins at
            // dst - (count - 1) * 2.
            memcpy(g_scratch, dst - (count + 1) * 2, count * 2);
            u16* scratch = reinterpret_cast<u16*>(&g_scratch[(count - 1) * 2]); // byte-forced
            while (count-- > 0) {
                u8 level = *src >> SHADE16_LEVEL_SHIFT;
                *dstPix = table[rgb444[*scratch] + (level << SHADE16_LEVEL_INDEX_SHIFT)];
                dstPix[rowDelta / 2] = *dstPix;
                dstPix--;
                scratch--;
                src++;
            }
            break;
        }
        case SHADE_ALPHA_16: {
            u16 red, green, blue;
            // Retail bug: the copy begins two pixels too far left; the run begins at
            // dst - (count - 1) * 2.
            memcpy(g_scratch, dst - (count + 1) * 2, count * 2);
            u16* dstPix = reinterpret_cast<u16*>(dst);                          // byte-forced
            u16* srcPix = reinterpret_cast<u16*>(src);                          // byte-forced
            u16* scratch = reinterpret_cast<u16*>(&g_scratch[(count - 1) * 2]); // byte-forced
            if (m_isRgb555) {
                while (count-- > 0) {
                    red = m_redTable[BLEND555_RED_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND555_GREEN_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix[rowDelta / 2] = red | green | blue;
                    dstPix--;
                    srcPix++;
                    scratch--;
                }
            } else {
                while (count-- > 0) {
                    red = m_redTable[BLEND565_RED_INDEX(*srcPix, *scratch)];
                    green = m_greenTable[BLEND565_GREEN_INDEX(*srcPix, *scratch)];
                    blue = m_blueTable[BLEND_BLUE_INDEX(*srcPix, *scratch)];
                    *dstPix = red | green | blue;
                    dstPix[rowDelta / 2] = red | green | blue;
                    dstPix--;
                    srcPix++;
                    scratch--;
                }
            }
            break;
        }
    }
}

RVA(0x0014dcf0, 0xa0)
void CDDrawShadeBlit::SetDefaultShadeTable(CShadeTable* v, ShadeMode mode) {
    switch (mode) {
        case SHADE_DST_BY_SRC:
            s_dstBySrcShadeTable = v;
            break;
        case SHADE_DST_BY_LEVEL:
            s_dstByLevelShadeTable = v;
            break;
        case SHADE_SRC_BY_LEVEL:
            s_srcByLevelShadeTable = v;
            break;
        case SHADE_LERP_LEVEL:
            s_lerpLevelShadeTable = v;
            break;
        case SHADE_DST_BY_SRC_16:
            s_dstBySrc16ShadeTable = v;
            break;
        case SHADE_PAL_16:
            s_palette16ShadeTable = v;
            break;
        case SHADE_PAL_ALPHA_16:
            s_palette16ShadeTable = v;
            break;
        case SHADE_RGB444_TABLE:
            s_rgb444ShadeTable = v;
            break;
    }
}

RVA(0x0014dd90, 0xa0)
void CDDrawShadeBlit::Select(ShadeMode mode, CShadeTable* descr) {
    m_shadeMode = mode;
    if (descr == NULL) {
        switch (mode) {
            case SHADE_DST_BY_SRC:
                m_shadeTable = s_dstBySrcShadeTable;
                break;
            case SHADE_DST_BY_LEVEL:
                m_shadeTable = s_dstByLevelShadeTable;
                break;
            case SHADE_SRC_BY_LEVEL:
                m_shadeTable = s_srcByLevelShadeTable;
                break;
            case SHADE_LERP_LEVEL:
                m_shadeTable = s_lerpLevelShadeTable;
                break;
            case SHADE_DST_BY_SRC_16:
                m_shadeTable = s_dstBySrc16ShadeTable;
                break;
            case SHADE_PAL_16:
                m_shadeTable = s_palette16ShadeTable;
                break;
            case SHADE_PAL_ALPHA_16:
                m_shadeTable = s_palette16ShadeTable;
                break;
        }
    } else {
        m_shadeTable = descr;
    }
}
