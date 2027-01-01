#ifndef GRUNTZ_GRUNTZ_GRUNTNEIGHBORHOODINLINE_H
#define GRUNTZ_GRUNTZ_GRUNTNEIGHBORHOODINLINE_H

#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/ObjectCoordInline.h>
#include <RectMacros.h>

static inline RECT AttackTileNeighborhood(CGrunt* grunt) {
    i32 halfBox = grunt->GetDefenderRadius() + grunt->m_toolAA.right + 1;
    CDynamic* object = grunt->GetSpriteObject();
    RECT box;
    box.top = (ScreenPos(object).m_y >> TILE_SHIFT_PX) - halfBox;
    box.left = (ScreenPos(object).m_x >> TILE_SHIFT_PX) - halfBox;
    box.bottom = (ScreenPos(object).m_y >> TILE_SHIFT_PX) + halfBox + 1;
    box.right = (ScreenPos(object).m_x >> TILE_SHIFT_PX) + halfBox + 1;
    return box;
}

#endif // GRUNTZ_GRUNTZ_GRUNTNEIGHBORHOODINLINE_H
