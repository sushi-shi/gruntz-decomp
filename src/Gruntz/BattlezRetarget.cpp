#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezRouteInline.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCoordInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/PlayerSlot.h>
#include <Wap32/TileGeometry.h>

#include <stdlib.h>

static inline void ClearBattlezRoute(CGrunt* unit) {
    unit->RecycleCoords();
    Coord none = {-1, -1};
    unit->SetArrivalCell(none);
}

static inline b32 NearAttackWaypoint(CGrunt* unit, CBattlezAiController* opponent) {
    CGameObject* sprite = unit->GetSpriteObject();
    i32 tileX = sprite->m_screenX >> TILE_SHIFT_PX;
    i32 tileY = sprite->m_screenY >> TILE_SHIFT_PX;
    b32 nearby = false;
    i32 count = opponent->GetAttackWaypointCount();
    if (count > 0) {
        for (i32 i = 0; i < count; ++i) {
            Coord waypoint = *opponent->GetAttackWaypoint(i);
            i32 dy = abs(waypoint.m_y - tileY);
            i32 dx = abs(waypoint.m_x - tileX);
            if (dx + dy <= 6) {
                nearby = true;
            }
        }
    }
    return nearby;
}

RVA(0x000358a0, 0x2d6)
b32 CBattlezAiController::SendSpyToEnemyBase(CGrunt* unit) {
    i32 targetPlayer = unit->ArrivalCell().m_x;
    GruntzPlayer* player = NULL;
    CBattlezAiController* opponent = NULL;
    if (targetPlayer >= 0 && targetPlayer < PLAYER_SLOT_COUNT) {
        player = &m_game->GetPlayer(targetPlayer);
        opponent = player->GetBattlezAiController();
    }
    if (unit->CoordsEmpty()) {
        if (targetPlayer == -1) {
            if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_advanceRouteDelay)) {
                return true;
            }
            i32 index = ChooseOpponent();
            CBattlezAiController* target = m_game->GetPlayer(index).GetBattlezAiController();
            if (target != NULL) {
                i32 count = target->GetAttackWaypointCount();
                Coord goal = target->GetBaseTile();
                if (count != 0) {
                    Coord* waypoint = target->GetAttackWaypoint(rand() % count);
                    goal = *waypoint;
                }
                if (unit->MoveToTile(
                        goal.m_x,
                        goal.m_y,
                        0,
                        BATTLEZ_BLOCKED_TERRAIN
                            | IDX(
                                CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE
                                | CELL_FLAG_REVEALED_POWERUP
                            ),
                        0,
                        BATTLEZ_ROUTE_OTHER_TOOLS_TRIGGER
                    )) {
                    Coord assignment = {index, 0};
                    unit->SetArrivalCell(assignment);
                    AcceptAlways(unit);
                }
            }
            unit->ResetDwell();
            return true;
        }
        CBattlezAiController* target = m_game->GetPlayer(targetPlayer).GetBattlezAiController();
        if (target == NULL) {
            return true;
        }
        if (static_cast<u32>(unit->GetDwell()) <= 2000u) {
            return true;
        }
        const Coord& base = target->GetBaseTile();
        unit->MoveToTile(
            base.m_x,
            base.m_y,
            0,
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH),
            0,
            BATTLEZ_ROUTE_ALL_TOOLS_TRIGGER_NO_TOGGLE_BRIDGE
        );
        unit->ResetDwell();
        return true;
    }
    if (player == NULL || opponent == NULL) {
        Coord none = {-1, -1};
        unit->SetArrivalCell(none);
        return true;
    }
    if (!player->IsHumanControlled() && !opponent->m_active) {
        ClearBattlezRoute(unit);
        return true;
    }
    if (unit->ArrivalCell().m_y == 1) {
        return true;
    }
    if (!NearAttackWaypoint(unit, opponent)) {
        return true;
    }
    Coord reached = {unit->m_arrivalCell.m_x, 1};
    unit->SetArrivalCell(reached);
    unit->RecycleCoords();
    return true;
}
