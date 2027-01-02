#ifndef DDRAWMGR_CDDSURFACE_H
#define DDRAWMGR_CDDSURFACE_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/RasterRowOrder.h>
#include <Enums.h>
#include <Ints.h>

#include <ddraw.h>

struct CDDPalette;
class CDirectDrawMgr;
struct PcxHeader;
struct BmpFileImage;

GZ_ENUM_FLAGS_BEGIN(PidFlags, u32)

    PID_TRANSPARENCY = 0x01,

    PID_VIDEO_MEMORY = 0x02,

    PID_SYSTEM_MEMORY = 0x04,

    PID_MIRROR = 0x08,

    PID_INVERT = 0x10,

    PID_RLECOMPRESSED = 0x20,

    PID_SRC_8BPP_SHADE = 0x40,

    PID_EMBEDDED_PALETTE = 0x80,

    PID_KEYINDEX = 0x100,

    PID_SRC_8BPP = 0x200
GZ_ENUM_FLAGS_END(PidFlags, u32)
GZ_ENUM_FLAGS_OPS(PidFlags)

struct PidHeader {

    u32 m_id;
    PidFlags m_flags;
    i32 m_width;
    i32 m_height;
    i32 m_offsetX;
    i32 m_offsetY;
    u32 m_user1;
    u32 m_user2;

    u8 m_pixels[1];
};

GZ_ENUM_CONST_BEGIN(SurfaceColorKey)
    COLORKEY_NONE = -1
GZ_ENUM_CONST_END(SurfaceColorKey)

// Another object owns the DirectDraw surfaces, so they are not released.
GZ_ENUM_CONST_BEGIN(SurfaceFlag)
    SURFACE_FLAG_BORROWED = 0x1
GZ_ENUM_CONST_END(SurfaceFlag)

GZ_ENUM_BEGIN(FileImageFormat)
    FMT_BMP = 1,
    FMT_PCX = 2,
    FMT_RID = 3,
    FMT_PID = 4
GZ_ENUM_END(FileImageFormat)

GZ_ENUM_BEGIN(DDSurfacePoolKind)
    POOLKIND_PLAIN = 0,
    POOLKIND_PRIMARY = 1,
    POOLKIND_FILEIMAGE = 2,
    POOLKIND_OVERLAY = 3,
    POOLKIND_ZBUFFER = 4
GZ_ENUM_END(DDSurfacePoolKind)

class CDirectDrawSurface {
public:
    CDirectDrawSurface();

    virtual ~CDirectDrawSurface();
    virtual i32 Init(CDirectDrawMgr* manager, i32 width, i32 height, ColorDepth bitDepth, i32 caps);
    virtual i32 Init(CDirectDrawMgr* manager, const DDSURFACEDESC* desc);
    virtual i32 Init(IDirectDrawSurface* surface);
    virtual void Term();
    virtual i32 IsValid();

    virtual DDSurfacePoolKind GetPoolKind();
    virtual i32 RestoreSurface();
    virtual i32 CreateSurface(CDirectDrawMgr* manager);

    IDirectDrawSurface* GetDirectDrawSurface() const {
        return m_ddSurface;
    }

    const DDSURFACEDESC& GetDesc() const {
        return m_ddsd;
    }

    void* Lock(RECT* rect);

    b32 IsLost() {
        return m_ddSurface == NULL || m_ddSurface->IsLost() != DD_OK;
    }
    HRESULT Restore() {
        return m_ddSurface->Restore();
    }

    i32 PixelOffset(i32 x, i32 y) const {
        return y * m_ddsd.lPitch + x * m_bytesPerPixel;
    }

    u8 GetPixel(i32 x, i32 y);
    void PutPixel(i32 x, i32 y, u8 color);
    i32 SetPalette(CDDPalette* palette, i32 unused);
    i32 FillRect(RECT* dstRect, i32 fillColor);
    i32 Flip(CDirectDrawSurface* target);

    void EnumAttachedSurfaces();
    CDirectDrawSurface* GetAttachedSurface(i32 i);
    i32 SetColorKey(u32 flags, DDCOLORKEY* key);

    i32 SetColorKeyVal(u32 flags, u32 key);
    i32 SetColorKeyRange(u32 flags, u32 lo, u32 hi);
    i32 SetDestColorKey(u32 key);

    void WaitForFlip();
    i32 Blt(CDirectDrawSurface* src);
    i32 BltEx(RECT* dstRect, CDirectDrawSurface* src, RECT* srcRect, u32 flags, DDBLTFX* fx);
    i32 BltFast(u32 x, u32 y, CDirectDrawSurface* src, RECT* srcRect, u32 trans);
    void Tile(CDirectDrawSurface* src, b32 useColorKey);
    void DumpSurfaceInfo(i32 detailed);
    i32
    ShadeBlt(struct tagRECT* dstRect, CDirectDrawSurface* src, struct tagRECT* srcRect, i32 shade);
    i32 GetColorKey();

    i32 Fill(u32 color);
    i32 GetWidth();
    i32 GetHeight();
    ColorDepth GetBitDepth() {
        return m_bitDepth;
    }
    i32 GetRowOffset(i32 n);
    void Unlock();

    i32 SaveFile(char* buf, FileImageFormat type, CDDPalette* pal, i32 flag);
    b32 SaveBmp(char* path, CDDPalette* pal, b32 append);
    void Clear(b32 white);

    b32 SaveBmp8(const char* path, CDDPalette* pal, b32 append);
    b32 SaveBmp16(char* path, CDDPalette* pal, b32 append);
    b32 SaveBmp24(const char* path, CDDPalette* pal, b32 append);

    i32 LoadFromMemory(
        class CDirectDrawMgr* manager,
        void* data,
        FileImageFormat format,
        u32 dataSize,
        u32 colorKey
    );

    b32 DecodeBmp(class CDirectDrawMgr* manager, void* data, u32 dataSize);
    b32 DecodePcx(class CDirectDrawMgr* manager, void* data, u32 dataSize);
    b32 DecodePid(class CDirectDrawMgr* manager, void* data, u32 dataSize, u32 colorKey);
    b32
    InitPid(class CDirectDrawMgr* manager, void* data, i32 dataSize, i32 surfaceCaps, u32 colorKey);

    b32 LoadBmp(class CDirectDrawMgr* manager, char* path);
    b32 LoadPcx(class CDirectDrawMgr* manager, char* path);
    b32 LoadPid(class CDirectDrawMgr* manager, char* path, u32 colorKey);

    i32 LoadFromFile(class CDirectDrawMgr* manager, char* sFile, u32 colorKey);
    b32 InitPid(class CDirectDrawMgr* manager, char* path, i32 surfaceCaps, u32 colorKey);

    b32 InitBmp(CDirectDrawMgr* manager, void* data, i32 dataSize, i32 surfaceCaps);
    b32 InitPcx(CDirectDrawMgr* manager, void* data, i32 dataSize, i32 surfaceCaps);

    void Invert();

    b32 ScaleBlit(
        CDirectDrawSurface* src,
        i32* pivot,
        i32 destX,
        i32 destY,
        float scale,
        b32 useColorKey,
        i32 colorkey
    );
    b32 RotateBlit(
        CDirectDrawSurface* src,
        i32* pivot,
        i32 destX,
        i32 destY,
        float angle,
        b32 useColorKey,
        i32 colorkey
    );
    b32 RotateScaleBlit(
        CDirectDrawSurface* src,
        i32* pivot,
        i32 destX,
        i32 destY,
        float angle,
        float scale,
        b32 useColorKey,
        i32 colorkey
    );

    b32 StretchBlit(
        CDirectDrawSurface* src,
        RECT* srcRect,
        RECT* dstRect,
        b32 useColorKey,
        i32 colorkey
    );

    void DrawWall(i32 x0, i32 y0, i32 x1, i32 y1, i32 halfWidth, i16 color, RECT clip);
    b32 InitBmp(CDirectDrawMgr* manager, const char* path, i32 surfaceCaps);
    b32 InitPcx(CDirectDrawMgr* manager, const char* path, i32 surfaceCaps);
    b32 InitRes(CDirectDrawMgr* manager, char* resourceName, i32 surfaceCaps);

    i32 Blit(u8* src, ColorDepth bitcount, PALETTEENTRY* palette, RasterRowOrder rowOrder);
    i32 BlitDirect(u8* src, RasterRowOrder rowOrder);
    i32 DecodeRun8(u8* src);
    i32 DecodeRun24(u8* src);
    b32 DecodeByteRun1Plane(u8* dst, u8* src, i32 width, i32 height);
    b32 DecodeByteRun3Planes(u8* dst, u8* src, i32 width, i32 height);
    void SetSrcColorKey(u32 key);
    i32 ShadeRect(i32 pct, RECT* clip);
    static void BuildColorChannelTables();

    i32 Blit248(u8* src, PALETTEENTRY* palette, RasterRowOrder rowOrder);
    i32 Blit2416(u8* src, RasterRowOrder rowOrder);
    i32 Blit1624(u8* src, RasterRowOrder rowOrder);
    i32 Blit168(u8* src, PALETTEENTRY* palette, RasterRowOrder rowOrder);
    i32 Blit824(u8* src, PALETTEENTRY* palette, RasterRowOrder rowOrder);
    i32 Blit816(u8* src, PALETTEENTRY* palette, RasterRowOrder rowOrder);

    POSITION m_pos;
    IDirectDrawSurface* m_ddSurface;
    IDirectDrawSurface* m_ddSurface1;

    DDSURFACEDESC m_ddsd;
    i32 m_flags;

    RECT m_fullRect;
    i32 m_imageBytes;
    CPtrArray m_attachedSurfaces;

    ColorDepth m_bitDepth;
    i32 m_bytesPerRow;
    i32 m_bytesPerPixel;
    i32 m_pixelsPerRow;

    i32(__cdecl* m_restoreCallback)(CDirectDrawSurface*);
    b32 m_hasColorKey;
};

RVA(0x00141310, 0x4)
inline i32 CDirectDrawSurface::GetWidth() {
    return m_ddsd.dwWidth;
}

RVA(0x00141320, 0x4)
inline i32 CDirectDrawSurface::GetHeight() {
    return m_ddsd.dwHeight;
}

inline CDirectDrawSurface::CDirectDrawSurface() {
    m_ddSurface = NULL;
    m_ddSurface1 = NULL;
    m_pos = NULL;
    m_flags = 0;
    m_bitDepth = BPP_UNSET;
    m_restoreCallback = NULL;
}

inline CDirectDrawSurface::~CDirectDrawSurface() {
    Term();
}

RVA(0x001413b0, 0xf)
inline void CDirectDrawSurface::Unlock() {
    m_ddSurface->Unlock(NULL);
}

RVA(0x001413c0, 0xb)
inline i32 CDirectDrawSurface::GetRowOffset(i32 n) {
    return m_ddsd.lPitch * n;
}

inline u8 CDirectDrawSurface::GetPixel(i32 x, i32 y) {
    u8* bits = static_cast<u8*>(Lock(NULL));
    if (bits != NULL) {
        i32 offset = m_bytesPerPixel * x;
        offset += m_ddsd.lPitch * y;
        u8 color = bits[offset];
        Unlock();
        return color;
    }
    return 0;
}

inline void CDirectDrawSurface::PutPixel(i32 x, i32 y, u8 color) {
    u8* bits = static_cast<u8*>(Lock(NULL));
    if (bits != NULL) {
        i32 offset = m_bytesPerPixel * x;
        offset += m_ddsd.lPitch * y;
        // Retail bug: on a 16-bit surface this sets only the low byte of the pixel, and GetPixel
        // reads only that.
        bits[offset] = color;
        Unlock();
    }
}

extern u16 g_pal16[256];

extern CPtrArray g_enumSurfaceArray;

HRESULT __stdcall
EnumAttachedSurfacesCallback(IDirectDrawSurface* surf, DDSURFACEDESC* desc, void* ctx);

#endif // DDRAWMGR_CDDSURFACE_H
