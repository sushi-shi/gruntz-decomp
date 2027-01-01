#ifndef GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H
#define GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H

#include <Gruntz/CoordNode.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Wap/Dynamic.h>
#include <Wap32/TileGeometry.h>

inline CPoint ScreenPos(const CDynamic* object) {
    CPoint pos(object->m_screenX, object->m_screenY);
    return pos;
}

inline CPoint FrameSize(const CImage* frame) {
    CPoint size(frame->GetWidth(), frame->GetHeight());
    return size;
}

#define CENTER_OBJECT_ON_TILE(object)                                                              \
    (object)->m_screenX = (ScreenPos(object).x & ~TILE_MASK_PX) + TILE_HALF_PX;                    \
    (object)->m_screenY = (ScreenPos(object).y & ~TILE_MASK_PX) + TILE_HALF_PX

#endif // GRUNTZ_GRUNTZ_OBJECTCOORDINLINE_H
