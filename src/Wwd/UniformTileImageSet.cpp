#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Gruntz/ImageSets.h>

RVA(0x00166d40, 0x24)
i32 CUniformTileImageSet::Parse(WwdTileImageRecord* record) {
    // Byte-forced view of packed WWD storage.
    i32* cursor = reinterpret_cast<i32*>(record);
    cursor++;
    cursor++;
    m_width = *cursor++;
    m_height = *cursor++;
    m_collisionValue = *cursor++;
    return 1;
}
