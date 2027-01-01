#ifndef GRUNTZ_GRUNTZ_GRUNTNEIGHBORHOODINLINE_H
#define GRUNTZ_GRUNTZ_GRUNTNEIGHBORHOODINLINE_H

#include <Gruntz/GruntMovementInline.h>
#include <RectMacros.h>
#include <Gruntz/ObjectCoordInline.h>

static inline Coord ScreenPosition(CDynamic* object) {
    return Coord(object->m_screenX, object->m_screenY);
}

static inline RECT AttackTileNeighborhood(CGrunt* grunt) {
    i32 halfBox = grunt->GetDefenderRadius() + grunt->m_reachRect.right + 1;
    CDynamic* object = grunt->GetSpriteObject();
    RECT box;
    box.top = (ScreenPos(object).m_y >> TILE_SHIFT_PX) - halfBox;
    box.left = (ScreenPos(object).m_x >> TILE_SHIFT_PX) - halfBox;
    box.bottom = (ScreenPos(object).m_y >> TILE_SHIFT_PX) + halfBox + 1;
    box.right = (ScreenPos(object).m_x >> TILE_SHIFT_PX) + halfBox + 1;
    return box;
}

static inline RECT AdjacentTileNeighborhood(CGrunt* grunt) {
    Coord high = ScreenTile(grunt);
    Coord low = ScreenTile(grunt);
    RECT box;
    box.top = low.m_y - 1;
    box.bottom = high.m_y + 2;
    box.left = low.m_x - 1;
    box.right = high.m_x + 2;
    return box;
}

#endif // GRUNTZ_GRUNTZ_GRUNTNEIGHBORHOODINLINE_H
