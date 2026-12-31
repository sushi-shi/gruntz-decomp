#ifndef GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H
#define GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H

#include <Gruntz/CoordNode.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdGameObjectFamily.h>

inline Coord ScreenPos(const CGameObject* object) {
    Coord pos;
    pos.Set(object->m_screenX, object->m_screenY);
    return pos;
}

inline Coord FrameSize(const CImage* frame) {
    Coord size;
    size.Set(frame->GetWidth(), frame->GetHeight());
    return size;
}

inline Coord SnapToTileCenter(i32 x, i32 y) {
    Coord center;
    center.Set((x & ~TILE_MASK_PX) + TILE_HALF_PX, (y & ~TILE_MASK_PX) + TILE_HALF_PX);
    return center;
}

#define CENTER_OBJECT_ON_TILE(object)                                                              \
    (object)->m_screenX = SnapToTileCenter((object)->m_screenX, (object)->m_screenY).m_x;          \
    (object)->m_screenY = SnapToTileCenter((object)->m_screenX, (object)->m_screenY).m_y

#endif // GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H
