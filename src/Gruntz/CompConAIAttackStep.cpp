#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/UnsetCoord.h>
#include <Wap32/TileGeometry.h>

#include <math.h>
#include <stdlib.h>

DATA(0x0020ccc0)
i32 g_battlezRouteBlockedMask =
    BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE);
DATA(0x0022b7ec)
i32 g_battlezRoutePassableMask;

inline CGrunt* CCompConAI::FindNearbyEnemy(CGrunt* unit) {
    i32 width = m_mapMgr->GetWidth();
    i32 height = m_mapMgr->GetHeight();
    CPoint searchTile = unit->GetPos();
    ScreenTile(&searchTile);
    return FindClosestGrunt(
        searchTile,
        static_cast<i32>(static_cast<u32>(width) / 3),
        static_cast<i32>(static_cast<u32>(height) / 3)
    );
}

RVA(0x00031610, 0x501)
b32 CCompConAI::PursueNearbyEnemy(CGrunt* unit) {
    if (unit->CoordsEmpty()) {
        if (unit->GetAiState() != AISTATE_ATTACK) {
            CGrunt* candidateTarget = FindNearbyEnemy(unit);
            if (candidateTarget != NULL) {
                CPoint targetTile = candidateTarget->GetLocation();
                ScreenTile(&targetTile);
                // Retail bug: the mask stands one place too early. The grunt gets it as what to do
                // at the end of the way, and nothing blocks the way itself. The calls below have
                // it in the right place.
                if (unit->MoveToTile(
                        targetTile,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKEZ),
                        0,
                        true,
                        0
                    )
                    == false) {
                    return true;
                }
                unit->SetArrivalCell(
                    CPoint(candidateTarget->GetPlayerIndex(), candidateTarget->GetUnitIndex())
                );
                unit->SetAiState(AISTATE_ATTACK);
                unit->ResetDwell();
                ReturnTrue(unit);
                return true;
            }

            if (static_cast<u32>(unit->GetDwell()) > static_cast<u32>(m_idleRerouteDelay)) {
                CPoint currentTile = unit->GetLocation();
                ScreenTile(&currentTile);
                RerouteIdleUnit(unit, currentTile, m_idleWanderRangeX, m_idleWanderRangeY, -1);
                if (unit->CoordCount() > m_idleRouteLimitX + m_idleRouteLimitY) {
                    unit->DeletePathList();
                }
                unit->ResetDwell();
            }
            return true;
        }
    } else if (unit->GetAiState() != AISTATE_ATTACK) {
        return true;
    }

    CGrunt* target = m_gruntMgr->UnitAt(unit->ArrivalCell().x, unit->ArrivalCell().y);
    CGrunt* candidateTarget = FindNearbyEnemy(unit);

    if (target != NULL && candidateTarget != NULL && target != candidateTarget) {
        unit->DeletePathList();
        unit->SetArrivalCell(
            CPoint(candidateTarget->GetPlayerIndex(), candidateTarget->GetUnitIndex())
        );
        unit->SetAiState(AISTATE_ATTACK);
        unit->ResetDwell();
        CPoint tile = ScreenTile(candidateTarget->GetSpriteObject());
        if (!unit->MoveToTile(
                tile,
                0,
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKEZ),
                false,
                0
            )) {
            return true;
        }
        target = candidateTarget;
    }

    if (target != NULL) {
        if (unit->IsPtInToolAA(
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            )) {
            unit->DeletePathList();
            unit->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
            HandleUnitContact(unit, target);
            unit->SetAiState(AISTATE_SEEK);
            return true;
        }

        if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_targetRerouteDelay)) {
            return true;
        }
        i32 distance =
            static_cast<i32>(sqrt(static_cast<double>(unit->GetSquaredTileDistance(target))));
        if (distance > m_assignedTargetMaxDistance) {
            unit->DeletePathList();
            unit->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
            unit->SetAiState(AISTATE_SEEK);
        } else {
            unit->DeletePathList();
            CPoint tile = ScreenTile(target->GetSpriteObject());
            if (!unit->MoveToTile(
                    tile,
                    0,
                    BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKEZ),
                    false,
                    0
                )) {
                unit->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
                unit->SetAiState(AISTATE_SEEK);
            }
        }
        unit->ResetDwell();
    } else {
        unit->SetAiState(AISTATE_SEEK);
        unit->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
    }
    return true;
}

RVA(0x00031ca0, 0x2f2)
b32 CCompConAI::TrackAssignedEnemy(CGrunt* unit) {
    if (unit->ArrivalCell().x == COORD_NONE || unit->ArrivalCell().y == COORD_NONE) {
        RESUME_GRUNT_BATTLEZ_ADVANCE(unit);
        return true;
    }
    CGrunt* target = FindAssignedEnemy(m_gruntMgr, unit);
    if (target != NULL) {
        if (unit->IsPtInToolAA(
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            )
            != false) {
            unit->DeletePathList();
            unit->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
            HandleUnitContact(unit, target);
            return true;
        }

        m_mapMgr->SetClipRect(NULL);
        if (static_cast<u32>(unit->GetDwell()) > DWELL_REPATH_MS && unit->CoordsEmpty()) {
            i32 flags = unit->GetRouteBlockedMask();
            unit->SetRoutePassableMask(BATTLEZ_ROUTE_BREAKABLE_HOLEZ_SWITCHED_BRICKZ);
            CPoint tile = target->GetScreenTile();
            unit->MoveToTile(tile, 0, flags, false, unit->GetRoutePassableMask());
            unit->ResetDwell();
        }
        return true;
    }

    RESUME_GRUNT_BATTLEZ_ADVANCE(unit);
    return true;
}

// CGrunt has one getter for the tool; why this route alone needs two other forms is not explained.
static inline PickupType ToolOverActive(CGrunt* unit, PickupType active) {
    PickupType tool = active;
    if (active > PICKUP_TOOLZ_LAST) {
        tool = unit->GetSavedToolType();
    }
    return tool;
}

#define ADD_BATTLEZ_TRAVERSAL_FLAGS(grunt, flags)                                                  \
    {                                                                                              \
        PickupType active = (grunt)->GetActivePickupType();                                        \
        if ((active <= PICKUP_TOOLZ_LAST ? active : (grunt)->GetSavedToolType()) == PICKUP_TOOB) { \
            (flags) |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;                                               \
        } else if (ToolOverActive((grunt), active) == PICKUP_SPRING) {                             \
            (flags) |= BATTLEZ_ROUTE_SPRING_TRAVERSAL;                                             \
        } else if (ToolOverActive((grunt), active) == PICKUP_WINGZ) {                              \
            (flags) |= BATTLEZ_ROUTE_WINGZ_TRAVERSAL;                                              \
        }                                                                                          \
    }

RVA(0x00032060, 0x7bd)
b32 CCompConAI::AdvanceToEnemyBase(CGrunt* unit) {
    i32 aiState = unit->GetAiState();
    if (aiState == AISTATE_RETURN) {
        return true;
    }
    i32 targetPlayerIndex = unit->GetBattlezTargetPlayerIndex();
    if (targetPlayerIndex == IDX(PLAYER_SLOT_NONE)) {
        targetPlayerIndex = ChooseOpponent();
        CPlayerSlot* slot = &m_game->GetPlayer(targetPlayerIndex);
        if (slot->IsEliminated() != false) {
            return true;
        }
        if (slot->IsActive() == false) {
            return true;
        }
        unit->SetBattlezTargetPlayerIndex(targetPlayerIndex);
        unit->SetDefenderPosition(CPoint(COORD_NONE, COORD_NONE));
    } else {
        CPlayerSlot* slot = &m_game->GetPlayer(targetPlayerIndex);
        if (slot->IsEliminated() != false || slot->IsActive() == false) {
            unit->DeletePathList();
            unit->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
            unit->SetBattlezTargetPlayerIndex(IDX(PLAYER_SLOT_NONE));
            unit->SetDefenderPosition(CPoint(COORD_NONE, COORD_NONE));
            unit->SetAiState(AISTATE_SEEK);
            unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
            unit->SetRoutePassableMask(g_battlezRoutePassableMask);
            return true;
        }
    }
    targetPlayerIndex = unit->GetBattlezTargetPlayerIndex();
    CCompConAI* opponent = m_game->GetPlayer(targetPlayerIndex).GetCompConAI();
    CPoint baseTile = opponent->GetBaseTile();
    if (unit->CoordsEmpty()) {
        switch (unit->GetAiState()) {
            case AISTATE_SEEK: {
                unit->m_routeBlockedMask = g_battlezRouteBlockedMask;
                unit->SetRoutePassableMask(g_battlezRoutePassableMask);
                CPoint goal = baseTile;
                CPoint currentScreenPos = unit->DefenderPosition();
                if (currentScreenPos.x == COORD_NONE) {
                    if (opponent->GetAttackWaypointCount() != 0) {
                        goal = GetRandomWaypoint(unit, targetPlayerIndex);
                    }
                    unit->SetDefenderPosition(CPoint(goal.x, goal.y));
                    unit->SetAiState(AISTATE_BATTLEZ_ROUTE_TARGET);
                    return true;
                }
                goal = unit->DefenderPosition();
                i32 dx = abs(baseTile.x - unit->GetCurLocation().x);
                i32 dy = abs(baseTile.y - unit->GetCurLocation().y);
                i32 currentDistanceSquared = SquaredDistance(dx, dy);
                dx = abs(baseTile.x - goal.x);
                dy = abs(baseTile.y - goal.y);
                i32 goalDistanceSquared = SquaredDistance(dx, dy);
                if (currentDistanceSquared > goalDistanceSquared) {
                    unit->SetAiState(AISTATE_BATTLEZ_ROUTE_TARGET);
                } else {
                    unit->SetAiState(AISTATE_BATTLEZ_FINAL_ROUTE);
                    unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
                    unit->SetRoutePassableMask(BATTLEZ_ROUTE_HOLEZ_SWITCHED);
                }
                return true;
            }
            case AISTATE_BATTLEZ_ROUTE_TARGET: {
                if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_advanceRouteDelay)) {
                    return true;
                }
                CPoint defender = unit->DefenderPosition();
                if (defender.x == COORD_NONE || defender.y == COORD_NONE) {
                    unit->SetAiState(AISTATE_SEEK);
                    unit->DeletePathList();
                    unit->SetDefenderPosition(CPoint(COORD_NONE, COORD_NONE));
                    return true;
                }
                i32 dx = abs(defender.x - unit->GetScreenTile().x);
                i32 dy = abs(defender.y - unit->GetScreenTile().y);
                if (SquaredDistance(dx, dy) <= 16) {
                    unit->SetAiState(AISTATE_BATTLEZ_FINAL_ROUTE);
                    unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
                    unit->SetRoutePassableMask(BATTLEZ_ROUTE_HOLEZ_SWITCHED);
                    break;
                }
                i32 blockedMask = unit->GetRouteBlockedMask();
                i32 passableMask = unit->GetRoutePassableMask();
                ADD_BATTLEZ_TRAVERSAL_FLAGS(unit, passableMask);
                if (unit->MoveToTile(unit->m_defenderPx, 0, blockedMask, false, passableMask)
                    == false) {
                    i32 previousMask = unit->GetRoutePassableMask();
                    if (previousMask == g_battlezRoutePassableMask) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_HOLEZ);
                    } else if (previousMask == BATTLEZ_ROUTE_HOLEZ) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_HOLEZ_SWITCHED);
                    } else if (previousMask == BATTLEZ_ROUTE_HOLEZ_SWITCHED) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_BREAKABLE);
                    } else if (previousMask == BATTLEZ_ROUTE_BREAKABLE) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_BREAKABLE_SWITCHED);
                    } else if (previousMask == BATTLEZ_ROUTE_BREAKABLE_SWITCHED) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_BREAKABLE_HOLEZ_SWITCHED);
                    } else if (previousMask == BATTLEZ_ROUTE_BREAKABLE_HOLEZ_SWITCHED) {
                        unit->SetRoutePassableMask(BATTLEZ_ROUTE_BREAKABLE_HOLEZ_SWITCHED_BRICKZ);
                    }
                    unit->ResetDwell();
                    break;
                }
                goto routeSuccess;
            }
            case AISTATE_BATTLEZ_FINAL_ROUTE: {
                m_mapMgr->SetClipRect(NULL);
                i32 passableMask = unit->GetRoutePassableMask();
                ADD_BATTLEZ_TRAVERSAL_FLAGS(unit, passableMask);
                if (unit->MoveToTile(
                        baseTile,
                        0,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH),
                        true,
                        passableMask
                    )
                    != false) {
                    goto routeSuccess;
                }
                unit->ResetDwell();
                unit->SetRoutePassableMask(BATTLEZ_ROUTE_BREAKABLE_HOLEZ_SWITCHED_BRICKZ);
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
    CPoint defender = unit->DefenderPosition();
    if (defender.x == COORD_NONE || defender.y == COORD_NONE) {
        unit->SetAiState(AISTATE_SEEK);
        unit->DeletePathList();
        unit->SetDefenderPosition(CPoint(COORD_NONE, COORD_NONE));
        return true;
    }
    i32 dx = abs(defender.x - unit->GetScreenTile().x);
    i32 dy = abs(defender.y - unit->GetScreenTile().y);
    if (SquaredDistance(dx, dy) > 16) {
        return true;
    }
    unit->DeletePathList();
    unit->SetAiState(AISTATE_BATTLEZ_FINAL_ROUTE);
    unit->SetRouteBlockedMask(g_battlezRouteBlockedMask);
    unit->SetRoutePassableMask(BATTLEZ_ROUTE_HOLEZ_SWITCHED);
    return true;
}
