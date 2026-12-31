#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezRouteInline.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/MapClipInline.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/TriggerMgr.h>
#include <Wap32/TileGeometry.h>

#include <math.h>
#include <stdlib.h>

DATA(0x0020ccc0)
i32 g_battlezRouteBlockedMask =
    BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE);
DATA(0x0022b7ec)
i32 g_battlezRoutePassableMask;

inline CGrunt* CBattlezAiController::FindNearbyEnemy(CGrunt* unit) {
    i32 width = m_tileGrid->GetWidth();
    i32 height = m_tileGrid->GetHeight();
    Coord searchTile;
    unit->GetScreenPos(&searchTile);
    ScreenTile(&searchTile);
    return FindNearestEnemyInBox(
        searchTile.m_x,
        searchTile.m_y,
        static_cast<i32>(static_cast<u32>(width) / 3),
        static_cast<i32>(static_cast<u32>(height) / 3)
    );
}

RVA(0x00031610, 0x501)
b32 CBattlezAiController::PursueNearbyEnemy(CGrunt* unit) {
    if (unit->CoordsEmpty()) {
        if (unit->GetAiState() != AISTATE_ATTACK) {
            CGrunt* candidateTarget = FindNearbyEnemy(unit);
            if (candidateTarget != NULL) {
                Coord targetTile;
                candidateTarget->GetScreenTile(&targetTile);
                // The initial chase passes the mask in the arrival-action slot.
                if (unit->MoveToTile(
                        targetTile.m_x,
                        targetTile.m_y,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                        0,
                        1,
                        0
                    )
                    == 0) {
                    return true;
                }
                unit->SetAiAttackTarget(candidateTarget);
                AcceptAlways(unit);
                return true;
            }

            if (static_cast<u32>(unit->GetDwell()) > static_cast<u32>(m_idleRerouteDelay)) {
                Coord currentTile;
                unit->GetScreenTile(&currentTile);
                RerouteIdleUnit(
                    unit,
                    currentTile.m_x,
                    currentTile.m_y,
                    m_idleBurnRandX,
                    m_idleBurnRandY,
                    -1
                );
                if (unit->CoordCount() > m_idleRouteLimitX + m_idleRouteLimitY) {
                    unit->RecycleCoords();
                }
                unit->ResetDwell();
            }
            return true;
        }
    } else if (unit->GetAiState() != AISTATE_ATTACK) {
        return true;
    }

    CGrunt* target = m_triggerMgr->UnitAt(unit->ArrivalCell().m_x, unit->ArrivalCell().m_y);
    CGrunt* candidateTarget = FindNearbyEnemy(unit);

    if (target != NULL && candidateTarget != NULL && target != candidateTarget) {
        unit->RecycleCoords();
        unit->SetAiAttackTarget(candidateTarget);
        Coord tile = ScreenTile(candidateTarget->GetSpriteObject());
        if (!unit->MoveToTile(
                tile.m_x,
                tile.m_y,
                0,
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                0,
                0
            )) {
            return true;
        }
        target = candidateTarget;
    }

    if (target != NULL) {
        if (unit->IsWithinReach(
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            )) {
            unit->RecycleCoords();
            Coord cell;
            unit->SetArrivalCell(*cell.Set(-1, -1));
            HandleUnitContact(unit, target);
            unit->SetAiState(AISTATE_SEEK);
            return true;
        }

        if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_reserveBudget)) {
            return true;
        }
        Coord currentTile;
        unit->GetScreenTile(&currentTile);
        Coord start = currentTile;
        Coord targetTile = target->GetTilePos();
        i32 dx = abs(targetTile.m_x - start.m_x);
        i32 dy = abs(targetTile.m_y - start.m_y);
        i32 distance = static_cast<i32>(sqrt(static_cast<double>(SquaredDistance(dx, dy))));
        if (distance > m_assignedTargetMaxDistance) {
            unit->RecycleCoords();
            Coord none;
            unit->SetArrivalCell(*none.Set(-1, -1));
            unit->SetAiState(AISTATE_SEEK);
        } else {
            unit->RecycleCoords();
            Coord tile = ScreenTile(target->GetSpriteObject());
            if (!unit->MoveToTile(
                    tile.m_x,
                    tile.m_y,
                    0,
                    BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                    0,
                    0
                )) {
                Coord none;
                unit->SetArrivalCell(*none.Set(-1, -1));
                unit->SetAiState(AISTATE_SEEK);
            }
        }
        unit->ResetDwell();
    } else {
        unit->SetAiState(AISTATE_SEEK);
        Coord none;
        unit->SetArrivalCell(*none.Set(-1, -1));
    }
    return true;
}

RVA(0x00031c70, 0x1d)
Coord CGrunt::GetTilePos() {
    return ScreenTile(m_object);
}

RVA(0x00031ca0, 0x2f2)
b32 CBattlezAiController::TrackAssignedEnemy(CGrunt* unit) {
    if (unit->ArrivalCell().m_x == -1 || unit->ArrivalCell().m_y == -1) {
        RESUME_GRUNT_BATTLEZ_ADVANCE(unit);
        return true;
    }
    CGrunt* target = FindAssignedEnemy(m_triggerMgr, unit);
    if (target != NULL) {
        CGameObject* sprite = target->GetSpriteObject();
        if (unit->IsWithinReach(sprite->m_screenX, sprite->m_screenY) != 0) {
            unit->RecycleCoords();
            Coord cell;
            unit->SetArrivalCell(*cell.Set(-1, -1));
            HandleUnitContact(unit, target);
            return true;
        }

        m_tileGrid->Clip(NULL);
        if (static_cast<u32>(unit->GetDwell()) > DWELL_REPATH_MS && unit->CoordsEmpty()) {
            i32 flags = unit->GetRouteBlockedMask();
            unit->SetRoutePassableMask(BATTLEZ_ROUTE_ALL_TOOLS_TRIGGER);
            Coord tile = ScreenTile(target);
            unit->MoveToTile(tile.m_x, tile.m_y, 0, flags, 0, unit->GetRoutePassableMask());
            unit->ResetDwell();
        }
        return true;
    }

    RESUME_GRUNT_BATTLEZ_ADVANCE(unit);
    return true;
}

RVA(0x00032060, 0x7bd)
b32 CBattlezAiController::AdvanceToEnemyBase(CGrunt* unit) {
    i32 aiState = unit->GetAiState();
    if (aiState == AISTATE_RETURN) {
        return true;
    }
    i32 targetPlayerIndex = unit->GetBattlezTargetPlayerIndex();
    if (targetPlayerIndex == -1) {
        targetPlayerIndex = ChooseBattlezOpponent(this);
        GruntzPlayer* slot = &m_game->GetPlayer(targetPlayerIndex);
        if (slot->IsEliminated() != false) {
            return true;
        }
        if (slot->IsActive() == false) {
            return true;
        }
        unit->SetBattlezTargetPlayerIndex(targetPlayerIndex);
        Coord noGoal;
        unit->SetDefenderPosition(*noGoal.Set(-1, -1));
    } else {
        GruntzPlayer* slot = &m_game->GetPlayer(targetPlayerIndex);
        if (slot->IsEliminated() != false || slot->IsActive() == false) {
            unit->RecycleCoords();
            Coord none;
            unit->SetArrivalCell(*none.Set(-1, -1));
            Coord noGoal;
            unit->SetDefenderPosition(*noGoal.Set(-1, -1));
            unit->SetBattlezTargetPlayerIndex(-1);
            unit->SetAiState(AISTATE_SEEK);
            unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
            unit->SetRoutePassableMask(g_battlezRoutePassableMask);
            return true;
        }
    }
    targetPlayerIndex = unit->GetBattlezTargetPlayerIndex();
    CBattlezAiController* opponent = m_game->GetPlayer(targetPlayerIndex).GetBattlezAiController();
    Coord baseTile = opponent->GetBaseTile();
    if (unit->CoordsEmpty()) {
        switch (unit->GetAiState()) {
            case AISTATE_SEEK: {
                unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
                unit->SetRoutePassableMask(g_battlezRoutePassableMask);
                Coord goal = baseTile;
                Coord currentScreenPos = unit->DefenderPosition();
                if (currentScreenPos.m_x == -1) {
                    if (opponent->GetAttackWaypointCount() != 0) {
                        goal = PickAttackWaypoint(unit, targetPlayerIndex);
                    }
                    unit->SetDefenderPosition(goal);
                    unit->SetAiState(AISTATE_BATTLEZ_ROUTE_TARGET);
                    return true;
                }
                goal = unit->DefenderPosition();
                unit->GetScreenPos(&currentScreenPos);
                i32 currentDx = abs(baseTile.m_x - (currentScreenPos.m_x >> TILE_SHIFT_PX));
                unit->GetScreenPos(&currentScreenPos);
                i32 currentDy = abs(baseTile.m_y - (currentScreenPos.m_y >> TILE_SHIFT_PX));
                i32 currentDistanceSquared = SquaredDistance(currentDx, currentDy);
                i32 goalDx = abs(baseTile.m_x - goal.m_x);
                i32 goalDy = abs(baseTile.m_y - goal.m_y);
                i32 goalDistanceSquared = SquaredDistance(goalDx, goalDy);
                if (currentDistanceSquared > goalDistanceSquared) {
                    unit->SetAiState(AISTATE_BATTLEZ_ROUTE_TARGET);
                } else {
                    unit->SetAiState(AISTATE_BATTLEZ_FINAL_ROUTE);
                    unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
                    unit->SetRoutePassableMask(BATTLEZ_ROUTE_WINGZ_SHOVEL_EXPANDED);
                }
                return true;
            }
            case AISTATE_BATTLEZ_ROUTE_TARGET: {
                if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_moveBudget)) {
                    return true;
                }
                Coord defender = unit->DefenderPosition();
                if (defender.m_x == -1 || defender.m_y == -1) {
                    unit->SetAiState(AISTATE_SEEK);
                    unit->RecycleCoords();
                    Coord noGoal;
                    unit->SetDefenderPosition(*noGoal.Set(-1, -1));
                    return true;
                }
                Coord tile = ScreenTile(unit->GetSpriteObject());
                i32 dx = abs(defender.m_x - tile.m_x);
                i32 dy = abs(defender.m_y - tile.m_y);
                if (SquaredDistance(dx, dy) <= 16) {
                    unit->SetAiState(AISTATE_BATTLEZ_FINAL_ROUTE);
                    unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
                    unit->SetRoutePassableMask(BATTLEZ_ROUTE_WINGZ_SHOVEL_EXPANDED);
                    break;
                }
                i32 blockedMask = unit->GetRouteBlockedMask();
                i32 passableMask = unit->GetRoutePassableMask();
                ADD_BATTLEZ_TRAVERSAL_FLAGS(unit, passableMask);
                Coord routeTarget = unit->DefenderPosition();
                if (unit->MoveToTile(
                        routeTarget.m_x,
                        routeTarget.m_y,
                        0,
                        blockedMask,
                        0,
                        passableMask
                    )
                    == 0) {
                    i32 previousMask = unit->GetRoutePassableMask();
                    if (previousMask == g_battlezRoutePassableMask) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_WINGZ_SHOVEL);
                    } else if (previousMask == BATTLEZ_ROUTE_WINGZ_SHOVEL) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_WINGZ_SHOVEL_EXPANDED);
                    } else if (previousMask == BATTLEZ_ROUTE_WINGZ_SHOVEL_EXPANDED) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_OTHER_TOOLS);
                    } else if (previousMask == BATTLEZ_ROUTE_OTHER_TOOLS) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_OTHER_TOOLS_EXPANDED);
                    } else if (previousMask == BATTLEZ_ROUTE_OTHER_TOOLS_EXPANDED) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_ALL_TOOLS_EXPANDED);
                    } else if (previousMask == BATTLEZ_ROUTE_ALL_TOOLS_EXPANDED) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_ALL_TOOLS_TRIGGER);
                    }
                    unit->ResetDwell();
                    break;
                }
                goto routeSuccess;
            }
            case AISTATE_BATTLEZ_FINAL_ROUTE: {
                CMapMgr* board = m_tileGrid;
                board->Clip(NULL);
                i32 passableMask = unit->GetRoutePassableMask();
                ADD_BATTLEZ_TRAVERSAL_FLAGS(unit, passableMask);
                if (unit->MoveToTile(
                        baseTile.m_x,
                        baseTile.m_y,
                        0,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH),
                        1,
                        passableMask
                    )
                    != 0) {
                    goto routeSuccess;
                }
                unit->ResetDwell();
                unit->SetRoutePassableMask(BATTLEZ_ROUTE_ALL_TOOLS_TRIGGER);
                break;
            }
        }
        return true;
    routeSuccess:
        unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
        unit->SetRoutePassableMask(g_battlezRoutePassableMask);
        unit->ResetDwell();
        return true;
    }
    if (unit->GetAiState() == AISTATE_SEEK) {
        return true;
    }
    if (unit->GetAiState() != AISTATE_BATTLEZ_ROUTE_TARGET) {
        return true;
    }
    Coord defender = unit->DefenderPosition();
    if (defender.m_x == -1 || defender.m_y == -1) {
        unit->SetAiState(AISTATE_SEEK);
        unit->RecycleCoords();
        Coord noGoal;
        unit->SetDefenderPosition(*noGoal.Set(-1, -1));
        return true;
    }
    Coord tile = ScreenTile(unit->GetSpriteObject());
    i32 dx = abs(defender.m_x - tile.m_x);
    i32 dy = abs(defender.m_y - tile.m_y);
    if (SquaredDistance(dx, dy) > 16) {
        return true;
    }
    unit->RecycleCoords();
    unit->SetAiState(AISTATE_BATTLEZ_FINAL_ROUTE);
    unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
    unit->SetRoutePassableMask(BATTLEZ_ROUTE_WINGZ_SHOVEL_EXPANDED);
    return true;
}
