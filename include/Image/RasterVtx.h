#ifndef GRUNTZ_IMAGE_RASTERVTX_H
#define GRUNTZ_IMAGE_RASTERVTX_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

class CDirectDrawSurface;

struct ClipVtx {
    float m_x, m_y, m_u, m_v;

    i32 m_fx, m_fu, m_fv;
};

GZ_ENUM_CONST_BEGIN(RasterLimits)
    RASTER_CLIP_NONE = -1,
    RASTER_FRACTION_BITS = 14,
    CLIP_VERTEX_CAPACITY = 100,
    RASTER_ROW_COUNT = 4096
GZ_ENUM_CONST_END(RasterLimits)

b32 DrawTexturedPolygonClipped(
    ClipVtx* verts,
    i32 n,
    CDirectDrawSurface* dst,
    CDirectDrawSurface* src,
    b32 useColorKey,
    i32 colorkey,
    i32 clipLeft,
    i32 clipRight,
    i32 clipTop,
    i32 clipBottom
);

b32 DrawTexturedPolygon(
    ClipVtx* va,
    i32 n,
    CDirectDrawSurface* dst,
    CDirectDrawSurface* src,
    b32 useColorKey,
    i32 colorkey
);

b32 ClipPolygonToRect(
    ClipVtx* poly,
    i32 n,
    i32 clipLeft,
    i32 clipTop,
    i32 clipRight,
    i32 clipBottom
);

b32 FillPolygon(ClipVtx* verts, i32 count, CDirectDrawSurface* surf, i16 color);

#endif
