#ifndef GRUNTZ_TILEIMAGESET_H
#define GRUNTZ_TILEIMAGESET_H

#include <Enums.h>
#include <Gruntz/TileCollisionKind.h>
#include <Ints.h>
#include <Wap32/Object.h>

GZ_ENUM_CONST_BEGIN(TileImageSetKind)
    TILE_IMAGESET_SINGLE = 1,
    TILE_IMAGESET_DOUBLE = 2,
    TILE_IMAGESET_MASK = 3
GZ_ENUM_CONST_END(TileImageSetKind)

struct WwdTileImageRecord {
    i32 m_kind;
    // @identity-TODO: all three collision parsers skip this word before dimensions;
    // record strides include it, but no reader establishes its meaning.
    i32 m_reserved4;
    i32 m_width;
    i32 m_height;
    i32 m_collisionData[1];
};

class CTileImageSet : public CObject {
public:
    virtual i32 Parse(WwdTileImageRecord* record);
    virtual void FreePixels();
    virtual i32 GetKind();

    virtual TileCollisionKind GetCollisionAt(i32 x, i32 y);
    virtual i32 GetRecordSize();

    i32 m_width;
    i32 m_height;
};

#endif // GRUNTZ_TILEIMAGESET_H
