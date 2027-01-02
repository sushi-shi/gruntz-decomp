#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>

#include <stdlib.h>

RVA(0x00032ce0, 0x448)
b32 CCompConAI::UpdateBrickzGrunt(CGrunt* unit) {
    if (unit->GetStamina() >= STAMINA_FULL) {
        if (!unit->CoordsEmpty()) {
            CPoint* goal = unit->GetTailCoord();
            i32 col = goal->x;
            i32 row = goal->y;
            CMapMgr* grid = m_mapMgr;
            i32 flags = grid->CellFlagsAt(col, row);
            if ((flags & IDX(CELL_FLAG_GAUNTLET_BRICK))
                && grid->CellAtUnchecked(col, row).m_tileKind == TILEKIND_GAUNTLET_BRICK_C) {
                unit->DeletePathList();
                return true;
            }
        }
        if (unit->GetDwell() > static_cast<u32>(m_nearbyRouteSearchDelay) && unit->CoordsEmpty()) {
            i32 tileY = unit->GetScreenTileY();
            // Retail bug: the right and the lower edge are left out below, so the grunt looks 5
            // tiles to the left and up but 4 to the right and down.
            CRect box(
                unit->GetCurLocation().x - 5,
                unit->GetCurLocation().y - 5,
                unit->GetCurLocation().x + 5,
                tileY + 5
            );
            CRect map(0, 0, m_mapMgr->GetWidth(), m_mapMgr->GetHeight());
            RECT search;
            if (IntersectRect(&search, &box, &map)) {
                u32 attempts = 0;
                for (i32 row = search.top; row < search.bottom; row++) {
                    MapCell* cell = &m_mapMgr->CellAtUnchecked(search.left, row);
                    if (attempts > 4) {
                        break;
                    }
                    for (i32 col = search.left; col < search.right; col++) {
                        if (attempts < 5) {
                            i32 flags = cell->m_flags;
                            if (flags & IDX(CELL_FLAG_HIDDEN_POWERUP)) {
                                if (RouteUnitTo(
                                        unit,
                                        col,
                                        row,
                                        BATTLEZ_BLOCKED_TERRAIN
                                            | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                                        0,
                                        0
                                    )) {
                                    m_mapMgr->SetClipRect(NULL);
                                    return true;
                                }
                                attempts++;
                            } else if ((flags & IDX(CELL_FLAG_GAUNTLET_BRICK))
                                       && cell->m_tileKind != TILEKIND_GAUNTLET_BRICK_C) {
                                if (RouteUnitTo(
                                        unit,
                                        col,
                                        row,
                                        BATTLEZ_BLOCKED_TERRAIN
                                            | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                                        0,
                                        0
                                    )) {
                                    m_mapMgr->SetClipRect(NULL);
                                    return true;
                                }
                                attempts++;
                            }
                        }
                        cell++;
                    }
                }
            }
            m_mapMgr->SetClipRect(NULL);
            if (GetAttackWaypointCount() != 0) {
                CPoint* waypoint = GetAttackWaypoint(rand() % GetAttackWaypointCount());
                unit->MoveToTile(waypoint->x, waypoint->y, 0, BATTLEZ_BLOCKED_TERRAIN, 0, 0);
            }
            unit->ResetDwell();
        }
    }
    return true;
}
