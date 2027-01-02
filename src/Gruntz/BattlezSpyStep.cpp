#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/UnsetCoord.h>
#include <Wap32/TileGeometry.h>

#include <stdlib.h>

static inline void ClearBattlezRoute(CGrunt* unit) {
    unit->DeletePathList();
    UNSET_COORD(unit->m_arrivalCell);
}

static inline b32 NearAttackWaypoint(CGrunt* unit, CCompConAI* opponent) {
    b32 nearby = false;
    CDynamic* sprite = unit->GetSpriteObject();
    i32 tileX = sprite->m_screenX >> TILE_SHIFT_PX;
    i32 tileY = sprite->m_screenY >> TILE_SHIFT_PX;
    i32 count = opponent->GetAttackWaypointCount();
    if (count > 0) {
        for (i32 i = 0; i < count; ++i) {
            CPoint waypoint = *opponent->GetAttackWaypoint(i);
            i32 dx = abs(waypoint.x - tileX);
            i32 dy = abs(waypoint.y - tileY);
            i32 distance = dx + dy;
            if (distance <= 6) {
                nearby = true;
            }
        }
    }
    return nearby;
}

// @early-stop
RVA(0x000358a0, 0x2d6)
b32 CCompConAI::UpdateSpyzGrunt(CGrunt* unit) {
    i32 targetPlayer = unit->ArrivalCell().x;
    CPlayerSlot* player = NULL;
    CCompConAI* opponent = NULL;
    if (targetPlayer >= 0 && targetPlayer < PLAYER_SLOT_COUNT) {
        player = &m_game->GetPlayer(targetPlayer);
        opponent = player->GetCompConAI();
    }
    if (unit->CoordsEmpty()) {
        if (targetPlayer == -1) {
            if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_advanceRouteDelay)) {
                return true;
            }
            i32 index = ChooseOpponent();
            CCompConAI* target = m_game->GetPlayer(index).GetCompConAI();
            if (target != NULL) {
                i32 count = target->GetAttackWaypointCount();
                CPoint goal = target->GetBaseTile();
                if (count != 0) {
                    CPoint* waypoint = target->GetAttackWaypoint(rand() % count);
                    goal = *waypoint;
                }
                if (unit->MoveToTile(
                        goal.x,
                        goal.y,
                        0,
                        BATTLEZ_BLOCKED_TERRAIN
                            | IDX(
                                CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE
                                | CELL_FLAG_REVEALED_POWERUP
                            ),
                        0,
                        BATTLEZ_ROUTE_OTHER_TOOLS_TRIGGER
                    )) {
                    CPoint assignment(index, 0);
                    unit->SetArrivalCell(assignment);
                    AcceptAlways(unit);
                }
            }
            unit->ResetDwell();
            return true;
        }
        CCompConAI* target = m_game->GetPlayer(targetPlayer).GetCompConAI();
        if (target == NULL) {
            return true;
        }
        if (static_cast<u32>(unit->GetDwell()) <= 2000u) {
            return true;
        }
        const CPoint& base = target->GetBaseTile();
        unit->MoveToTile(
            base.x,
            base.y,
            0,
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH),
            0,
            BATTLEZ_ROUTE_ALL_TOOLS_TRIGGER_NO_TOGGLE_BRIDGE
        );
        unit->ResetDwell();
        return true;
    }
    if (player == NULL || opponent == NULL) {
        UNSET_COORD(unit->m_arrivalCell);
        return true;
    }
    if (!player->IsHumanControlled() && !opponent->m_active) {
        ClearBattlezRoute(unit);
        return true;
    }
    if (unit->ArrivalCell().y == 1) {
        return true;
    }
    if (!NearAttackWaypoint(unit, opponent)) {
        return true;
    }
    unit->m_arrivalCell = CPoint(unit->m_arrivalCell.x, 1);
    unit->DeletePathList();
    return true;
}
