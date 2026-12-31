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

#define CENTER_OBJECT_ON_TILE(object)                                                              \
    (object)->m_screenX = (ScreenPos(object).m_x & ~TILE_MASK_PX) + TILE_HALF_PX;                  \
    (object)->m_screenY = (ScreenPos(object).m_y & ~TILE_MASK_PX) + TILE_HALF_PX

#endif // GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H
