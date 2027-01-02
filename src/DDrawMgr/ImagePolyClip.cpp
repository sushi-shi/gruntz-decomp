#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/WallProject.h>
#include <Image/PolygonWinding.h>
#include <Image/RasterVtx.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Pix16.h>

#include <ddraw.h>
#include <math.h>
#include <string.h>

DATA(0x002856f0)
static i32 s_texU = 0;
DATA(0x002856f4)
static i32 s_texV = 0;
DATA(0x002856f8)
static ClipVtx s_leftEdge[RASTER_ROW_COUNT] = {0};
DATA(0x002a16f8)
static i16* s_texBase = NULL;
DATA(0x002a16fc)
static i32 s_texUStep = 0;
DATA(0x002a1700)
static i32 s_texVStep = 0;
DATA(0x002a1708)
static ClipVtx s_clipOdd[CLIP_VERTEX_CAPACITY] = {0};
DATA(0x002a21f8)
static ClipVtx s_clipEven[CLIP_VERTEX_CAPACITY] = {0};
DATA(0x002a2ce8)
static u8* s_destRow = NULL;
DATA(0x002a2cf0)
static ClipVtx s_rightEdge[RASTER_ROW_COUNT] = {0};
DATA(0x002becf0)
static u32 s_texVMask = 0;
DATA(0x002becf4)
static i16* s_destPixels = NULL;
DATA(0x002becf8)
static i32 s_clipCount = 0;
DATA(0x002becfc)
static i16 s_texColorKey = 0;

RVA(0x00145e00, 0x26)
b32 IsPowerOf2(i32 x) {
    i32 bits = 0;
    for (i32 i = 0; i < 32; i++) {
        if ((x & 1) == 1) {
            bits++;
        }
        x >>= 1;
    }
    return bits == 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00145e30, 0x125)
b32 PolyIsConvexCW(ClipVtx* verts, i32 count) {
    PolygonWinding sign = POLYGON_WINDING_UNSET;
    PolygonWinding dir = POLYGON_WINDING_UNSET;
    for (i32 i = 0; i <= count; i++) {
        ClipVtx* v0 = &verts[i % count];
        ClipVtx* v1 = &verts[(i + 1) % count];
        ClipVtx* v2 = &verts[(i + 2) % count];
        float x0 = v0->m_x;
        float y0 = v0->m_y;
        float x1 = v1->m_x;
        float y1 = v1->m_y;
        float dx2, dy2, dx1, dy1;
        dx1 = x1 - x0;
        dy1 = y1 - y0;
        dx2 = v2->m_x - x0;
        dy2 = v2->m_y - y0;
        // Not recovered text: this TRACE, its condition and words are ours, for one dead lea.
        if (dx1 == 0.0f && dy1 == 0.0f) {
            TRACE("two points of the polygon coincide\n");
        }
        float cross = (-dy1) * dx2 + dx1 * dy2;
        if (cross != 0.0f) {
            if (cross > 0.0f) {
                sign = POLYGON_WINDING_COUNTERCLOCKWISE;
            } else {
                sign = POLYGON_WINDING_CLOCKWISE;
            }
        }
        if (sign != POLYGON_WINDING_UNSET) {
            if (sign != dir && dir != POLYGON_WINDING_UNSET) {
                return false;
            }
            dir = sign;
        }
    }
    return dir == POLYGON_WINDING_CLOCKWISE;
}

RVA(0x00145f60, 0x242)
void ImageRotateBlit(
    i32 destX,
    i32 destY,
    i32* pivot,
    CDirectDrawSurface* dst,
    CDirectDrawSurface* src,
    float rot,
    float scale,
    b32 useColorKey,
    i32 colorkey
) {

    i32 w = src->GetWidth();
    i32 h = src->GetHeight();

    i32 sq[4];
    if (pivot != NULL) {
        sq[0] = pivot[0];
        sq[1] = pivot[1];
        sq[2] = pivot[2];
        sq[3] = pivot[3];
    } else {
        sq[0] = 0;
        sq[1] = 0;
        sq[2] = w - 1;
        sq[3] = h - 1;
    }

    float rad = rot * -0.0174532925f;

    i32 cx = w >> 1;
    i32 cy = h >> 1;

    ClipVtx prod[4];
    prod[0].m_x = -cx * scale;
    prod[0].m_y = -cy * scale;
    prod[1].m_x = (w - cx) * scale;
    prod[1].m_y = -cy * scale;
    prod[2].m_x = (w - cx) * scale;
    prod[2].m_y = (h - cy) * scale;
    prod[3].m_x = -cx * scale;
    prod[3].m_y = (h - cy) * scale;

    ClipVtx mtx[4];
    for (i32 k = 0; k < 4; k++) {
        float sn = static_cast<float>(sin(rad));
        float cs = static_cast<float>(cos(rad));
        mtx[k].m_x = ((prod[k].m_x * cs) + (prod[k].m_y * sn)) + destX;
        mtx[k].m_y = ((prod[k].m_y * cs) - (prod[k].m_x * sn)) + destY;
    }

    mtx[0].m_u = static_cast<float>(sq[0]);
    mtx[0].m_v = static_cast<float>(sq[1]);
    mtx[1].m_u = static_cast<float>(sq[2]);
    mtx[1].m_v = static_cast<float>(sq[1]);
    mtx[2].m_u = static_cast<float>(sq[2]);
    mtx[2].m_v = static_cast<float>(sq[3]);
    mtx[3].m_u = static_cast<float>(sq[0]);
    mtx[3].m_v = static_cast<float>(sq[3]);

    DrawTexturedPolygonClipped(
        mtx,
        4,
        dst,
        src,
        useColorKey,
        colorkey,
        RASTER_CLIP_NONE,
        RASTER_CLIP_NONE,
        RASTER_CLIP_NONE,
        RASTER_CLIP_NONE
    );
}

RVA(0x001461b0, 0x399)
b32 ClipPolygonToRect(
    ClipVtx* poly,
    i32 n,
    i32 clipLeft,
    i32 clipTop,
    i32 clipRight,
    i32 clipBottom
) {
    float left = static_cast<float>(clipLeft);
    float right = static_cast<float>(clipRight);
    float top = static_cast<float>(clipTop);
    float bottom = static_cast<float>(clipBottom);
    i32 i;

    ClipVtx* out;
    ClipVtx* prev;
    ClipVtx* cur;

    prev = &poly[n - 1];
    cur = poly;
    out = s_clipOdd;
    for (i = n; i > 0; i--) {
        if (!(prev->m_x < left)) {
            *out++ = *prev;
        }
        if ((prev->m_x < left && !(cur->m_x < left)) || (!(prev->m_x < left) && cur->m_x < left)) {
            out->m_x = left;
            out->m_y =
                prev->m_y + (left - prev->m_x) * ((cur->m_y - prev->m_y) / (cur->m_x - prev->m_x));
            out++;
        }
        prev = cur;
        cur++;
    }
    i32 n1 = out - s_clipOdd;
    if (n1 == 0) {
        return false;
    }

    prev = &s_clipOdd[n1 - 1];
    cur = s_clipOdd;
    out = s_clipEven;
    for (i = n1; i > 0; i--) {
        if (prev->m_x < right) {
            *out++ = *prev;
        }
        if ((prev->m_x < right && !(cur->m_x < right))
            || (!(prev->m_x < right) && cur->m_x < right)) {
            out->m_x = right;
            out->m_y =
                prev->m_y + (right - prev->m_x) * ((cur->m_y - prev->m_y) / (cur->m_x - prev->m_x));
            out++;
        }
        prev = cur;
        cur++;
    }
    i32 n2 = out - s_clipEven;
    if (n2 == 0) {
        return false;
    }

    prev = &s_clipEven[n2 - 1];
    cur = s_clipEven;
    out = s_clipOdd;
    for (i = n2; i > 0; i--) {
        if (!(prev->m_y < top)) {
            *out++ = *prev;
        }
        if ((!(prev->m_y < top) && cur->m_y < top) || (prev->m_y < top && !(cur->m_y < top))) {
            out->m_y = top;
            out->m_x =
                prev->m_x + (top - prev->m_y) * ((cur->m_x - prev->m_x) / (cur->m_y - prev->m_y));
            out++;
        }
        prev = cur;
        cur++;
    }
    i32 n3 = out - s_clipOdd;
    if (n3 == 0) {
        return false;
    }

    prev = &s_clipOdd[n3 - 1];
    cur = s_clipOdd;
    out = s_clipEven;
    for (i = n3; i > 0; i--) {
        if (prev->m_y < bottom) {
            *out++ = *prev;
        }
        if ((prev->m_y < bottom && !(cur->m_y < bottom))
            || (!(prev->m_y < bottom) && cur->m_y < bottom)) {
            out->m_y = bottom;
            out->m_x = prev->m_x
                       + (bottom - prev->m_y) * ((cur->m_x - prev->m_x) / (cur->m_y - prev->m_y));
            out++;
        }
        prev = cur;
        cur++;
    }
    i32 n4 = out - s_clipEven;
    if (n4 == 0) {
        return false;
    }
    s_clipCount = n4;
    return true;
}

RVA(0x00146550, 0x4ca)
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
) {
    float leftBound, topBound, rightBound, bottomBound;
    i32 i;
    if (clipLeft == RASTER_CLIP_NONE) {
        topBound = 0.0f;
        rightBound = static_cast<float>(dst->GetWidth());
        bottomBound = static_cast<float>(dst->GetHeight());
        leftBound = 0.0f;
    } else {
        leftBound = static_cast<float>(clipLeft);
        rightBound = static_cast<float>(clipRight);
        topBound = static_cast<float>(clipTop);
        bottomBound = static_cast<float>(clipBottom);
    }

    ClipVtx* out;
    ClipVtx* prev;
    ClipVtx* cur;

    prev = &verts[n - 1];
    cur = verts;
    out = s_clipOdd;
    for (i = n; i > 0; i--) {
        if (prev->m_x >= leftBound) {
            *out++ = *prev;
        }
        if ((prev->m_x < leftBound && cur->m_x >= leftBound)
            || (prev->m_x >= leftBound && cur->m_x < leftBound)) {
            out->m_x = leftBound;
            out->m_y =
                prev->m_y
                + (((cur->m_y - prev->m_y) / (cur->m_x - prev->m_x)) * (leftBound - prev->m_x));
            out->m_u =
                prev->m_u
                + (((cur->m_u - prev->m_u) / (cur->m_x - prev->m_x)) * (leftBound - prev->m_x));
            out->m_v =
                prev->m_v
                + (((cur->m_v - prev->m_v) / (cur->m_x - prev->m_x)) * (leftBound - prev->m_x));
            out++;
        }
        prev = cur;
        cur++;
    }
    n = out - s_clipOdd;
    if (n == 0) {
        return false;
    }

    prev = &s_clipOdd[n - 1];
    cur = s_clipOdd;
    out = s_clipEven;
    for (i = n; i > 0; i--) {
        if (prev->m_x < rightBound) {
            *out++ = *prev;
        }
        if ((prev->m_x < rightBound && cur->m_x >= rightBound)
            || (prev->m_x >= rightBound && cur->m_x < rightBound)) {
            out->m_x = rightBound;
            out->m_y =
                prev->m_y
                + (((cur->m_y - prev->m_y) / (cur->m_x - prev->m_x)) * (rightBound - prev->m_x));
            out->m_u =
                prev->m_u
                + (((cur->m_u - prev->m_u) / (cur->m_x - prev->m_x)) * (rightBound - prev->m_x));
            out->m_v =
                prev->m_v
                + (((cur->m_v - prev->m_v) / (cur->m_x - prev->m_x)) * (rightBound - prev->m_x));
            out++;
        }
        prev = cur;
        cur++;
    }
    n = out - s_clipEven;
    if (n == 0) {
        return false;
    }

    prev = &s_clipEven[n - 1];
    cur = s_clipEven;
    out = s_clipOdd;
    for (i = n; i > 0; i--) {
        if (prev->m_y >= topBound) {
            *out++ = *prev;
        }
        if ((prev->m_y >= topBound && cur->m_y < topBound)
            || (prev->m_y < topBound && cur->m_y >= topBound)) {
            out->m_y = topBound;
            out->m_x =
                prev->m_x
                + (((cur->m_x - prev->m_x) / (cur->m_y - prev->m_y)) * (topBound - prev->m_y));
            out->m_u =
                prev->m_u
                + (((cur->m_u - prev->m_u) / (cur->m_y - prev->m_y)) * (topBound - prev->m_y));
            out->m_v =
                prev->m_v
                + (((cur->m_v - prev->m_v) / (cur->m_y - prev->m_y)) * (topBound - prev->m_y));
            out++;
        }
        prev = cur;
        cur++;
    }
    n = out - s_clipOdd;
    if (n == 0) {
        return false;
    }

    prev = &s_clipOdd[n - 1];
    cur = s_clipOdd;
    out = s_clipEven;
    for (i = n; i > 0; i--) {
        if (prev->m_y < bottomBound) {
            *out++ = *prev;
        }
        if ((prev->m_y < bottomBound && cur->m_y >= bottomBound)
            || (prev->m_y >= bottomBound && cur->m_y < bottomBound)) {
            out->m_y = bottomBound;
            out->m_x =
                prev->m_x
                + (((cur->m_x - prev->m_x) / (cur->m_y - prev->m_y)) * (bottomBound - prev->m_y));
            out->m_u =
                prev->m_u
                + (((cur->m_u - prev->m_u) / (cur->m_y - prev->m_y)) * (bottomBound - prev->m_y));
            out->m_v =
                prev->m_v
                + (((cur->m_v - prev->m_v) / (cur->m_y - prev->m_y)) * (bottomBound - prev->m_y));
            out++;
        }
        prev = cur;
        cur++;
    }
    n = out - s_clipEven;
    if (n == 0) {
        return false;
    }

    DrawTexturedPolygon(s_clipEven, n, dst, src, useColorKey, colorkey);
    return true;
}

RVA(0x00146a20, 0x5b7)
b32 DrawTexturedPolygon(
    ClipVtx* va,
    i32 n,
    CDirectDrawSurface* dst,
    CDirectDrawSurface* src,
    b32 useColorKey,
    i32 colorkey
) {
    i32 minY = RASTER_ROW_COUNT + 1;
    i32 maxY = -1;
    if (!IsPowerOf2(src->GetWidth())) {
        return false;
    }
    s_texColorKey = static_cast<i16>(colorkey);

    u32 shift = 0;
    i32 bit = 1;
    while (shift < 32 && !(src->GetWidth() & bit)) {
        bit <<= 1;
        shift++;
    }

    ClipVtx* prev = &va[n - 1];
    ClipVtx* cur = va;
    i32 i = n;
    while (i-- > 0) {
        ClipVtx* top = prev;
        ClipVtx* bot = cur;
        if (static_cast<i32>(top->m_y) != static_cast<i32>(bot->m_y)) {
            ClipVtx* table;
            if (top->m_y < bot->m_y) {
                table = s_rightEdge;
            } else {
                top = cur;
                bot = prev;
                table = s_leftEdge;
            }

            i32 topU = static_cast<i32>(top->m_u * 16384.0f);
            i32 topV = static_cast<i32>(top->m_v * 16384.0f);
            i32 topX = static_cast<i32>(top->m_x * 16384.0f);
            i32 topYi = static_cast<i32>(top->m_y * 16384.0f);
            i32 botYi = static_cast<i32>(bot->m_y * 16384.0f);
            i32 topRow = topYi >> RASTER_FRACTION_BITS;
            i32 botRow = botYi >> RASTER_FRACTION_BITS;
            i32 h = botRow - topRow;

            table += topRow;
            i32 dx = (static_cast<i32>(bot->m_x * 16384.0f) - topX) / h;
            i32 du = (static_cast<i32>(bot->m_u * 16384.0f) - topU) / h;
            i32 dv = (static_cast<i32>(bot->m_v * 16384.0f) - topV) / h;

            for (i32 y = topRow; y < botRow; y++) {
                table->m_fx = topX;
                table->m_fu = topU;
                table->m_fv = topV;
                topX += dx;
                topU += du;
                topV += dv;
                table++;
            }
        }
        i32 vy = static_cast<i32>(prev->m_y);
        minY = min(vy, minY);
        maxY = max(vy, maxY);
        prev = cur;
        cur++;
    }

    ClipVtx* right = &s_rightEdge[minY];
    s_texBase = static_cast<i16*>(src->Lock(NULL));
    i32 dstPitch = dst->m_ddsd.lPitch;
    s_destRow = static_cast<u8*>(dst->Lock(NULL));
    s_destRow += dstPitch * minY;
    s_texVMask = (src->GetWidth() - 1) << RASTER_FRACTION_BITS << shift;

    if (!useColorKey) {
        for (i32 y = minY; y < maxY; y++, right++, s_destRow += dst->m_ddsd.lPitch) {
            ClipVtx* left = &s_leftEdge[y];
            i32 leftX = left->m_fx >> RASTER_FRACTION_BITS;
            i32 rightX = right->m_fx >> RASTER_FRACTION_BITS;
            i32 span = rightX - leftX;
            if (span > 0) {
                s_texU = left->m_fu;
                s_texV = left->m_fv;
                s_texUStep = (right->m_fu - s_texU) / span;
                s_texVStep = (right->m_fv - s_texV) / span;
                s_texV <<= shift;
                s_texVStep <<= shift;

                s_destPixels = Span16(s_destRow) + leftX;
                __asm {
                    mov  edi, s_destPixels
                    mov  esi, s_texBase
                    mov  ebx, s_texU
                    mov  edx, s_texV
                    mov  ecx, span
                    push ebp
                    mov  ebp, s_texVStep
                lpOpaque:
                    mov  eax, edx
                    add  edx, ebp
                    and  eax, s_texVMask
                    or   eax, ebx
                    shr  eax, RASTER_FRACTION_BITS
                    add  ebx, s_texUStep
                    mov  ax, word ptr [esi + eax * 2]
                    mov  word ptr [edi], ax
                    inc  edi
                    inc  edi
                    dec  ecx
                    jne  lpOpaque
                    pop  ebp
                }
            }
        }
    } else if (s_texColorKey == 0) {
        for (i32 y = minY; y < maxY; y++, right++, s_destRow += dst->m_ddsd.lPitch) {
            ClipVtx* left = &s_leftEdge[y];
            i32 leftX = left->m_fx >> RASTER_FRACTION_BITS;
            i32 rightX = right->m_fx >> RASTER_FRACTION_BITS;
            i32 span = rightX - leftX;
            if (span > 0) {
                s_texU = left->m_fu;
                s_texV = left->m_fv;
                s_texUStep = (right->m_fu - s_texU) / span;
                s_texVStep = (right->m_fv - s_texV) / span;
                s_texV <<= shift;
                s_texVStep <<= shift;

                s_destPixels = Span16(s_destRow) + leftX;
                __asm {
                    mov  edi, s_destPixels
                    mov  esi, s_texBase
                    mov  ebx, s_texU
                    mov  edx, s_texV
                    mov  ecx, span
                    push ebp
                    mov  ebp, s_texVStep
                lpZeroKey:
                    mov  eax, edx
                    add  edx, ebp
                    and  eax, s_texVMask
                    or   eax, ebx
                    shr  eax, RASTER_FRACTION_BITS
                    add  ebx, s_texUStep
                    mov  ax, word ptr [esi + eax * 2]
                    or   ax, ax
                    je   nextZeroKey
                    mov  word ptr [edi], ax
                nextZeroKey:
                    inc  edi
                    inc  edi
                    dec  ecx
                    jne  lpZeroKey
                    pop  ebp
                }
            }
        }
    } else {
        for (i32 y = minY; y < maxY; y++, right++, s_destRow += dst->m_ddsd.lPitch) {
            ClipVtx* left = &s_leftEdge[y];
            i32 leftX = left->m_fx >> RASTER_FRACTION_BITS;
            i32 rightX = right->m_fx >> RASTER_FRACTION_BITS;
            i32 span = rightX - leftX;
            if (span > 0) {
                s_texU = left->m_fu;
                s_texV = left->m_fv;
                s_texUStep = (right->m_fu - s_texU) / span;
                s_texVStep = (right->m_fv - s_texV) / span;
                s_texV <<= shift;
                s_texVStep <<= shift;

                s_destPixels = Span16(s_destRow) + leftX;
                __asm {
                    mov  edi, s_destPixels
                    mov  esi, s_texBase
                    mov  ebx, s_texU
                    mov  edx, s_texV
                    mov  ecx, span
                    push ebp
                    mov  ebp, s_texVStep
                lpColorKey:
                    mov  eax, edx
                    add  edx, ebp
                    and  eax, s_texVMask
                    or   eax, ebx
                    shr  eax, RASTER_FRACTION_BITS
                    add  ebx, s_texUStep
                    mov  ax, word ptr [esi + eax * 2]
                    cmp  ax, s_texColorKey
                    je   nextColorKey
                    mov  word ptr [edi], ax
                nextColorKey:
                    inc  edi
                    inc  edi
                    dec  ecx
                    jne  lpColorKey
                    pop  ebp
                }
            }
        }
    }

    src->Unlock();
    dst->Unlock();
    return true;
}

RVA(0x00146fe0, 0x1e2)
b32 FillPolygon(ClipVtx* verts, i32 count, CDirectDrawSurface* surf, i16 color) {
    i32 minY = RASTER_ROW_COUNT + 1;
    i32 maxY = -1;
    ClipVtx* prev = &verts[count - 1];
    ClipVtx* cur = verts;
    i32 i = count;
    while (i-- > 0) {
        ClipVtx* top = prev;
        ClipVtx* bottom = cur;
        if (static_cast<i32>(top->m_y) != static_cast<i32>(bottom->m_y)) {
            ClipVtx* table;
            if (top->m_y < bottom->m_y) {
                table = s_rightEdge;
            } else {
                top = cur;
                bottom = prev;
                table = s_leftEdge;
            }
            i32 topX = static_cast<i32>(top->m_x * 16384.0f);
            i32 topYi = static_cast<i32>(top->m_y * 16384.0f);
            i32 botYi = static_cast<i32>(bottom->m_y * 16384.0f);
            i32 topRow = topYi >> RASTER_FRACTION_BITS;
            i32 botRow = botYi >> RASTER_FRACTION_BITS;
            i32 height = botRow - topRow;
            ClipVtx* entry = &table[topRow];
            i32 xSlope = (static_cast<i32>(bottom->m_x * 16384.0f) - topX) / height;
            for (i32 y = topRow; y < botRow; y++) {
                entry->m_fx = topX;
                topX += xSlope;
                entry++;
            }
        }
        i32 py = static_cast<i32>(prev->m_y);
        minY = min(py, minY);
        maxY = max(py, maxY);
        prev = cur;
        cur++;
    }
    ClipVtx* right = &s_rightEdge[minY];
    i32 stride = surf->m_ddsd.lPitch;
    // Retail bug: a lock that fails is not noticed, and with a lost surface the polygon is filled
    // through NULL.
    s_destRow = static_cast<u8*>(surf->Lock(NULL));
    s_destRow += stride * minY;
    for (i32 y = minY; y < maxY; y++, right++, s_destRow += surf->m_ddsd.lPitch) {
        i32 lo = s_leftEdge[y].m_fx >> RASTER_FRACTION_BITS;
        i32 hi = right->m_fx >> RASTER_FRACTION_BITS;
        if (lo > hi) {
            i32 t = lo;
            lo = hi;
            hi = t;
        }
        i32 width = hi - lo;
        if (width > 0) {
            s_destPixels = Span16(s_destRow) + lo;
            __asm {
                xor eax, eax
                mov ax, color
                mov ecx, width
                mov edi, s_destPixels
                rep stosw
            }
        }
    }
    surf->Unlock();
    return true;
}

RVA(0x001471d0, 0x1b4)
b32 ProjectWallQuad(
    CDirectDrawSurface* surface,
    i32 x0,
    i32 y0,
    i32 x1,
    i32 y1,
    i32 width,
    i16 color,
    RECT clip
) {
    float adx = static_cast<float>(fabs(static_cast<float>(x1 - x0)));
    float ady = static_cast<float>(fabs(static_cast<float>(y1 - y0)));
    float len = static_cast<float>(sqrt(SQR(adx) + SQR(ady)));
    s_clipEven[0].m_x = -(width * 0.5f);
    s_clipEven[0].m_y = len;
    s_clipEven[1].m_x = s_clipEven[0].m_x + width;
    s_clipEven[1].m_y = len;
    s_clipEven[2].m_x = s_clipEven[0].m_x + width;
    s_clipEven[2].m_y = 0.0f;
    s_clipEven[3].m_x = -(width * 0.5f);
    s_clipEven[3].m_y = 0.0f;

    float turn =
        static_cast<float>(atan2(static_cast<double>(x1 - x0), static_cast<double>(y1 - y0)))
        + 3.1415927f;
    double s = sin(turn);
    double c = cos(turn);
    for (i32 i = 0; i < 4; i++) {
        float bx = s_clipEven[i].m_x;
        float by = -s_clipEven[i].m_y;
        double rx = (by * s) - (bx * c);
        double ry = (bx * s) + (by * c);
        s_clipEven[i].m_x = static_cast<float>(rx);
        s_clipEven[i].m_y = static_cast<float>(ry);
    }
    for (i32 j = 0; j < 4; j++) {
        s_clipEven[j].m_x = static_cast<float>(x0) + s_clipEven[j].m_x;
        s_clipEven[j].m_y = static_cast<float>(y0) + s_clipEven[j].m_y;
    }

    if (ClipPolygonToRect(s_clipEven, 4, clip.left, clip.top, clip.right, clip.bottom)) {
        FillPolygon(s_clipEven, s_clipCount, surface, color);
    }
    return true;
}
