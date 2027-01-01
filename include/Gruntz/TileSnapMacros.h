#ifndef GRUNTZ_TILESNAPMACROS_H
#define GRUNTZ_TILESNAPMACROS_H

#include <Gruntz/ObjectCoordInline.h>

#define SNAP_OBJECT_TO_TILE_CENTER(object)                                                         \
    object->SetScreenX(((object->GetScreenX() >> TILE_SHIFT_PX) << TILE_SHIFT_PX) + TILE_HALF_PX); \
    object->SetScreenY(((object->GetScreenY() >> TILE_SHIFT_PX) << TILE_SHIFT_PX) + TILE_HALF_PX);

#define SNAP_OBJECT_TO_TILE_CENTER_COPY(object, snapX, snapY)                                      \
    i32 snapX = (ScreenPos(object).m_x & ~TILE_MASK_PX) + TILE_HALF_PX;                            \
    i32 snapY = (ScreenPos(object).m_y & ~TILE_MASK_PX) + TILE_HALF_PX;                            \
    object->m_screenX = snapX;                                                                     \
    GetOwnObject()->m_screenY = snapY;

#define SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(object, snapX, snapY, posX, posY)                    \
    SNAP_OBJECT_TO_TILE_CENTER_COPY(object, snapX, snapY)                                          \
    posX = static_cast<double>(snapX);                                                             \
    posY = static_cast<double>(snapY);

#endif // GRUNTZ_TILESNAPMACROS_H
