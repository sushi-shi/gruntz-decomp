#ifndef GRUNTZ_GRUNTZ_MAPCELLINLINE_H
#define GRUNTZ_GRUNTZ_MAPCELLINLINE_H

#include <Gruntz/Brickz.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/WorldMgr.h>
#include <Wap/Dynamic.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Plane.h>

static inline void TBombGridClear(CDynamic* obj) {
    CMapMgr* g = g_gameReg->GetMapMgr();
    i32 cy = obj->m_screenY >> TILE_SHIFT_PX;
    i32 cx = obj->m_screenX >> TILE_SHIFT_PX;
    if (static_cast<u32>(cx) < static_cast<u32>(g->GetWidth())
        && static_cast<u32>(cy) < static_cast<u32>(g->GetHeight())) {
        g->CellFlagsAtUnchecked(cx, cy) &= ~IDX(CELL_FLAG_TIME_BOMB);
    }
}

#endif // GRUNTZ_GRUNTZ_MAPCELLINLINE_H
