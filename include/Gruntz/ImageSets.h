#ifndef GRUNTZ_IMAGESETS_H
#define GRUNTZ_IMAGESETS_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileImageSet.h>
#include <Ints.h>

#include <stddef.h>

struct CUniformTileImageSet : public CTileImageSet {
    CUniformTileImageSet() {
        m_width = 0;
    }

    virtual i32 Parse(WwdTileImageRecord* record) OVERRIDE;
    RVA(0x00161330, 0x1)
    virtual void FreePixels() OVERRIDE {}
    RVA(0x00161340, 0x6)
    virtual i32 GetKind() OVERRIDE {
        return TILE_IMAGESET_SINGLE;
    }
    virtual TileCollisionKind GetCollisionAt(i32 x, i32 y) OVERRIDE;
    virtual i32 GetRecordSize() OVERRIDE;

    virtual i32 ScanLeft(i32 x, i32 y, i32* outX, i32* outValue);
    virtual i32 ScanLeftForValue(i32 x, i32 y, i32 value, i32* outX);
    virtual i32 ScanUp(i32 x, i32 y, i32* outY, i32* outValue);
    virtual i32 ScanUpForValue(i32 x, i32 y, i32 value, i32* outY);
    virtual i32 ScanRight(i32 x, i32 y, i32* outX, i32* outValue);
    virtual i32 ScanRightForValue(i32 x, i32 y, i32 value, i32* outX);
    virtual i32 ScanDown(i32 x, i32 y, i32* outY, i32* outValue);
    virtual i32 ScanDownForValue(i32 x, i32 y, i32 value, i32* outY);

    i32 m_attribute;
};

RVA(0x00161380, 0x6)
inline TileCollisionKind CUniformTileImageSet::GetCollisionAt(i32, i32) {
    return static_cast<TileCollisionKind>(m_attribute);
}

RVA(0x00161390, 0x5)
inline i32 CUniformTileImageSet::ScanLeft(i32, i32, i32*, i32*) {
    return 0;
}

RVA(0x001613a0, 0x5)
inline i32 CUniformTileImageSet::ScanLeftForValue(i32, i32, i32, i32*) {
    return 0;
}

RVA(0x001613b0, 0x5)
inline i32 CUniformTileImageSet::ScanUp(i32, i32, i32*, i32*) {
    return 0;
}

RVA(0x001613c0, 0x5)
inline i32 CUniformTileImageSet::ScanUpForValue(i32, i32, i32, i32*) {
    return 0;
}

RVA(0x001613d0, 0x7)
inline i32 CUniformTileImageSet::ScanRight(i32, i32, i32*, i32*) {
    return m_width - 1;
}

RVA(0x001613e0, 0x5)
inline i32 CUniformTileImageSet::ScanRightForValue(i32, i32, i32, i32*) {
    return 0;
}

RVA(0x001613f0, 0x7)
inline i32 CUniformTileImageSet::ScanDown(i32, i32, i32*, i32*) {
    return m_height - 1;
}

RVA(0x00161400, 0x5)
inline i32 CUniformTileImageSet::ScanDownForValue(i32, i32, i32, i32*) {
    return 0;
}

RVA(0x00161410, 0x6)
inline i32 CUniformTileImageSet::GetRecordSize() {
    return sizeof(WwdTileImageRecord);
}

struct CRectTileImageSet : public CTileImageSet {
    CRectTileImageSet() {
        m_width = 0;
    }

    virtual i32 Parse(WwdTileImageRecord* record) OVERRIDE;
    RVA(0x00161420, 0x1)
    virtual void FreePixels() OVERRIDE {}
    RVA(0x00161430, 0x6)
    virtual i32 GetKind() OVERRIDE {
        return TILE_IMAGESET_DOUBLE;
    }
    virtual TileCollisionKind GetCollisionAt(i32 x, i32 y) OVERRIDE;
    virtual i32 GetRecordSize() OVERRIDE;

    virtual i32 ScanLeft(i32 x, i32 y, i32* outX, i32* outValue);
    virtual i32 ScanLeftForValue(i32 x, i32 y, i32 value, i32* outX);
    virtual i32 ScanUp(i32 x, i32 y, i32* outY, i32* outValue);
    virtual i32 ScanUpForValue(i32 x, i32 y, i32 value, i32* outY);
    virtual i32 ScanRight(i32 x, i32 y, i32* outX, i32* outValue);
    virtual i32 ScanRightForValue(i32 x, i32 y, i32 value, i32* outX);
    virtual i32 ScanDown(i32 x, i32 y, i32* outY, i32* outValue);
    virtual i32 ScanDownForValue(i32 x, i32 y, i32 value, i32* outY);

    i32 m_outsideAttribute;
    i32 m_insideAttribute;
    i32 m_left;
    i32 m_top;
    i32 m_right;
    i32 m_bottom;
};

RVA(0x00161470, 0x2c)
inline TileCollisionKind CRectTileImageSet::GetCollisionAt(i32 x, i32 y) {
    if (x < m_left || x > m_right || y < m_top || y > m_bottom) {
        return static_cast<TileCollisionKind>(m_outsideAttribute);
    }
    return static_cast<TileCollisionKind>(m_insideAttribute);
}

RVA(0x001614a0, 0x6)
inline i32 CRectTileImageSet::GetRecordSize() {
    return offsetof(WwdTileImageRecord, m_collisionData) + 6 * sizeof(i32);
}

struct CPixelTileImageSet : public CTileImageSet {
    CPixelTileImageSet() {
        m_width = 0;
        m_pixels = NULL;
    }
    virtual ~CPixelTileImageSet() OVERRIDE;

    virtual i32 Parse(WwdTileImageRecord* record) OVERRIDE;
    RVA(0x001614b0, 0x1c)
    virtual void FreePixels() OVERRIDE {
        if (m_pixels) {
            delete[] m_pixels;
        }
        m_pixels = NULL;
    }
    RVA(0x001614d0, 0x6)
    virtual i32 GetKind() OVERRIDE {
        return TILE_IMAGESET_MASK;
    }
    virtual TileCollisionKind GetCollisionAt(i32 x, i32 y) OVERRIDE;
    virtual i32 GetRecordSize() OVERRIDE;

    virtual i32 ScanLeft(i32 x, i32 y, i32* outX, i32* outValue);
    virtual i32 ScanLeftForValue(i32 x, i32 y, i32 value, i32* outX);
    virtual i32 ScanUp(i32 x, i32 y, i32* outY, i32* outValue);
    virtual i32 ScanUpForValue(i32 x, i32 y, i32 value, i32* outY);
    virtual i32 ScanRight(i32 x, i32 y, i32* outX, i32* outValue);
    virtual i32 ScanRightForValue(i32 x, i32 y, i32 value, i32* outX);
    virtual i32 ScanDown(i32 x, i32 y, i32* outY, i32* outValue);
    virtual i32 ScanDownForValue(i32 x, i32 y, i32 value, i32* outY);

    i32 m_heightLog2;
    i32 m_byteSize;

    u8* m_pixels;
};

RVA(0x00161500, 0x58)
inline CPixelTileImageSet::~CPixelTileImageSet() {
    FreePixels();
}

RVA(0x00161570, 0x1d)
inline TileCollisionKind CPixelTileImageSet::GetCollisionAt(i32 x, i32 y) {
    return static_cast<TileCollisionKind>(m_pixels[(y << m_heightLog2) + x]);
}

RVA(0x00161590, 0xb)
inline i32 CPixelTileImageSet::GetRecordSize() {
    return m_height * m_width + offsetof(WwdTileImageRecord, m_collisionData);
}

#endif // GRUNTZ_IMAGESETS_H
