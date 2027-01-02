#ifndef GRUNTZ_CDDRAWSHADEBLIT_H
#define GRUNTZ_CDDRAWSHADEBLIT_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <Enums.h>
#include <Ints.h>
#include <ShadeTable/ShadeTableCache.h>

class CString;
class CDirectDrawSurface;

struct PidHeader;

GZ_ENUM_CONST_BEGIN(ShadeRleLayout)
    SHADE_RLE_MAX_RUN = 0x7e,
    SHADE_RLE_TRANSPARENT_FLAG = 0x80
GZ_ENUM_CONST_END(ShadeRleLayout)

// A 16-bit shade table has sixteen light levels of 4-4-4 colours.
GZ_ENUM_CONST_BEGIN(Shade16Layout)
    SHADE16_LEVEL_SHIFT = 4,
    SHADE16_LEVEL_INDEX_SHIFT = 12
GZ_ENUM_CONST_END(Shade16Layout)

GZ_ENUM_CONST_BEGIN(ShadeLightLevel)
    SHADE_LIGHT_MIDPOINT = 0x80,
    SHADE_LIGHT_MAX = 0xff
GZ_ENUM_CONST_END(ShadeLightLevel)

// The eight words CDib::InitPid reads: m_user1 holds the key index under
// PID_FILL_IS_WORD, and no decoder gives m_user2 a meaning.
struct PidWriteHeader {
    i32 m_id;
    i32 m_flags;
    i32 m_width;
    i32 m_height;
    i32 m_offsetX;
    i32 m_offsetY;
    i32 m_user1;
    i32 m_user2;
};

class CDDrawShadeBlit {
public:
    CDDrawShadeBlit();
    b32 BuildRle(u8* pixels, i32 width, i32 height, i32 stride, i32 keyVal, PALETTEENTRY* palette);
    b32 LoadFromFile(CString name, ColorDepth fmt);

    b32 BuildFromSurface(CDirectDrawSurface* surf, i32 keyVal, PALETTEENTRY* palette);
    b32 Build(PidHeader* src, i32 size, GZ_ENUM_PARAM(ColorDepth, u8) fmt);

    u8* EncodeRle16(const u8* src);
    void Teardown();
    b32 WritePidFile(CString path, PidWriteHeader header);

    b32 SavePid(CString path, i32 offsetX, i32 offsetY);
    b32 Decompress(u8* dest);

    b32 BlitAt(CDirectDrawSurface* dstSurf, i32 x, i32 y, b32 mirror, b32 flip);
    b32 Blit(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 mirror, b32 flip);

    static void SetDefaultShadeTable(CShadeTable* v, ShadeMode mode);
    void Select(ShadeMode mode, CShadeTable* descr);

    inline void CopyRow(u8* dst, u8* src, i32 bytes);
    void BlitCopyForward(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip);
    void BlitCopyMirrored(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip);
    inline void CopyRowMirrored(u8* dst, u8* src, i32 bytes);
    void BlitShadedForward(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip);
    void BlitShadedMirrored(RECT* dst, CDirectDrawSurface* surf, RECT* clip, b32 flip);

    inline void ConvertRow(u8* dst, u8* src, i32 count);

    inline void ConvertRowMirrored(u8* dst, u8* src, i32 count);

    inline void ConvertRowDoubleForward(u8* dst, u8* src, i32 count, i32 rowDelta);

    inline void ConvertRowDoubleMirrored(u8* dst, u8* src, i32 count, i32 rowDelta);

    b32 m_doubleScanlines;
    i32 m_width;
    i32 m_height;
    u8* m_rleData;
    u32 m_rleLen;
    ShadeMode m_shadeMode;
    i32 m_light;
    CShadeTable* m_shadeTable;

    PALETTEENTRY* m_palette;
    i32 m_colorKey;
    u8 m_srcBpp;
    u8 m_dstBpp;
    b32 m_isRgb555;

    u16* m_redTable;
    u16* m_greenTable;
    u16* m_blueTable;
};

#endif // GRUNTZ_CDDRAWSHADEBLIT_H
