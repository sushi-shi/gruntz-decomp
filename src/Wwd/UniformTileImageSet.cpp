#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/ImageSetInline.h>

// @early-stop
RVA(0x00166d40, 0x24)
i32 CUniformTileImageSet::Parse(WwdTileImageRecord* record) {
    READ_TILE_IMAGE_DIMENSIONS(record, cursor)
    ReadTileField(cursor, m_collisionValue);
    return 1;
}
