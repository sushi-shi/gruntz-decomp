#ifndef GRUNTZ_GRUNTZ_GAMELEVELINLINE_H
#define GRUNTZ_GRUNTZ_GAMELEVELINLINE_H

#include <Gruntz/GameLevel.h>
#include <RectMacros.h>
#include <Wwd/WwdGameObjectFamily.h>

static inline void SetLevelViewport(LevelCoordRect* rect, i32 w, i32 h) {
    SET_RECT_COMPONENTS(*rect, 0, 0, w - 1, h - 1);
}

static inline i32 ScreenX(const CDynamic* object) {
    return object->m_screenX;
}

static inline i32 ScreenY(const CDynamic* object) {
    return object->m_screenY;
}

static inline void SetScreenX(CDynamic* object, i32 x) {
    object->m_screenX = x;
}

static inline void SetScreenY(CDynamic* object, i32 y) {
    object->m_screenY = y;
}

RVA(0x000d53a0, 0x19)
inline i32 CLevelPlane::GetTileHandle(i32 tileX, i32 tileY) {
    i32 index = m_tileRowOffsets[tileY] + tileX;
    return m_tileHandles[index];
}

RVA(0x00161270, 0xb2)
inline TileCollisionKind CGameLevel::AxisProbe(i32 x, i32 y) {
    CLAMP_PIXEL_TO_PLANE(x, y, m_mainPlane);
    CLevelPlane* plane = m_mainPlane;
    i32 tileX = x >> plane->m_shiftX;
    i32 tileY = y >> plane->m_shiftY;
    i32 subX = x - (tileX << plane->m_shiftX);
    i32 subY = y - (tileY << plane->m_shiftY);
    i32 tile = plane->GetTileHandle(tileX, tileY);
    if (tile == WWD_TILE_FILLED || tile == s_tileInvisible) {
        return TILEKIND_CLEAR;
    }
    return TileImageAt(tile)->GetCollisionAt(subX, subY);
}

#endif // GRUNTZ_GRUNTZ_GAMELEVELINLINE_H
