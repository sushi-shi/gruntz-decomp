#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezGruntInline.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/TypeKeyColl.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline void SetAssignedEnemy(CGrunt* unit, CGrunt* target) {
    Coord id;
    unit->SetArrivalCell(*id.Set(target->GetPlayerIndex(), target->GetUnitIndex()));
}

static inline void ClearAssignedEnemy(CGrunt* unit) {
    Coord none;
    unit->SetArrivalCell(*none.Set(-1, -1));
    unit->SetAiState(AISTATE_SEEK);
}

// @early-stop
RVA(0x00033520, 0xbc3)
b32 CCompConAI::StepDefenderUnit(CGrunt* defender) {
    GruntAiState state = defender->GetAiState();
    if (state == AISTATE_RETURN) {
        return true;
    }
    if (state != AISTATE_ATTACK) {
        Coord searchTile;
        defender->GetScreenTile(&searchTile);
        CGrunt* target = FindNearestEnemyInBox(
            searchTile.m_x,
            searchTile.m_y,
            m_defenderSearchRadiusX,
            m_defenderSearchRadiusY
        );
        if (target != NULL) {
            defender->RecycleCoords();

            i32 blockedMask =
                BATTLEZ_BLOCKED_TERRAIN
                | IDX(CELL_FLAG_SWITCH | CELL_FLAG_REVEALED_POWERUP | CELL_FLAG_SPIKES);
            i32 manhattanDistance = abs(target->ScanCell().m_x - defender->ScanCell().m_x)
                                    + abs(target->ScanCell().m_y - defender->ScanCell().m_y);
            if (manhattanDistance <= 10) {
                CRect searchBounds(
                    defender->ScanCell().m_x - 5,
                    defender->ScanCell().m_y - 5,
                    defender->ScanCell().m_x + 5,
                    defender->ScanCell().m_y + 5
                );
                CMapMgr* grid = m_tileGrid;
                blockedMask |= BRICKZ_CELL_OCCUPIED;
                grid->Clip(&searchBounds);
            }
            {
                Coord targetTile;
                target->GetScreenTile(&targetTile);
                if (defender->MoveToTile(targetTile.m_x, targetTile.m_y, 0, blockedMask, 0, 0)) {
                    defender->SetAiState(AISTATE_ATTACK);
                    SetAssignedEnemy(defender, target);
                    defender->ResetDwell();
                }
            }
            if (manhattanDistance <= 10) {
                m_tileGrid->Clip(NULL);
            }
        }
    } else {
        CGrunt* target = FindAssignedEnemy(m_triggerMgr, defender);
        if (target != NULL) {
            CDynamic* targetSprite = target->GetSpriteObject();
            if (defender->IsWithinReach(targetSprite->m_screenX, targetSprite->m_screenY)) {
                defender->RecycleCoords();
                Coord none;
                defender->SetArrivalCell(*none.Set(-1, -1));
                if (defender != NULL && defender->IsAtSavedScreenPos()
                    && defender->IsEntranceCommitted() != false
                    && defender->IsDeathAnimationStarted() == false && defender->IsBusy() == false
                    && defender->IsInCombat() == false && BattlezActDiffersFromIGLPJCR(defender)) {
                    HandleUnitContact(defender, target);
                }
                defender->SetAiState(AISTATE_SEEK);
            } else {
                i32 targetDistance;
                {
                    Coord defenderTile = defender->GetTilePos();
                    Coord targetTile = target->GetTilePos();
                    i32 dx = abs(targetTile.m_x - defenderTile.m_x);
                    i32 dy = abs(targetTile.m_y - defenderTile.m_y);
                    targetDistance =
                        static_cast<i32>(sqrt(static_cast<double>(SquaredDistance(dx, dy))));
                }
                if (targetDistance > m_defenderTargetMaxDistance) {
                    if (GetAttackWaypointCount() != 0) {
                        Coord* attackWaypoint =
                            GetAttackWaypoint(rand() % GetAttackWaypointCount());
                        defender->MoveToTile(
                            attackWaypoint->m_x,
                            attackWaypoint->m_y,
                            0,
                            BATTLEZ_BLOCKED_TERRAIN,
                            0,
                            0
                        );
                    }
                    defender->ResetDwell();
                    Coord none;
                    defender->SetArrivalCell(*none.Set(-1, -1));
                    defender->SetAiState(AISTATE_SEEK);
                    defender->RecycleCoords();
                } else {
                    defender->RecycleCoords();
                    i32 blockedMask =
                        BATTLEZ_BLOCKED_TERRAIN
                        | IDX(CELL_FLAG_SWITCH | CELL_FLAG_REVEALED_POWERUP | CELL_FLAG_SPIKES);
                    i32 manhattanDistance =
                        abs(target->ScanCell().m_x - defender->ScanCell().m_x)
                        + abs(target->ScanCell().m_y - defender->ScanCell().m_y);
                    if (manhattanDistance <= 10) {
                        CRect searchBounds(
                            defender->ScanCell().m_x - 5,
                            defender->ScanCell().m_y - 5,
                            defender->ScanCell().m_x + 5,
                            defender->ScanCell().m_y + 5
                        );
                        CMapMgr* grid = m_tileGrid;
                        blockedMask |= BRICKZ_CELL_OCCUPIED;
                        grid->Clip(&searchBounds);
                    }
                    {
                        Coord targetTile;
                        target->GetScreenTile(&targetTile);
                        if (defender
                                ->MoveToTile(targetTile.m_x, targetTile.m_y, 0, blockedMask, 0, 0)
                            == 0) {
                            ClearAssignedEnemy(defender);
                        }
                    }
                    if (manhattanDistance <= 10) {
                        m_tileGrid->Clip(NULL);
                    }
                }
                defender->ResetDwell();
            }
        } else {
            ClearAssignedEnemy(defender);
            defender->RecycleCoords();
        }
    }

    if (CanIssueAiOrders(defender)) {
        if (defender->CoordsEmpty()
            && static_cast<u32>(defender->GetDwell()) > static_cast<u32>(m_idleAttackWaypointDelay)
            && GetAttackWaypointCount() != 0) {
            Coord* attackWaypoint = GetAttackWaypoint(rand() % GetAttackWaypointCount());
            defender->MoveToTile(
                attackWaypoint->m_x,
                attackWaypoint->m_y,
                0,
                BATTLEZ_BLOCKED_TERRAIN,
                0,
                0
            );
            defender->ResetDwell();
        }
    }
    return true;
}

RVA(0x00034460, 0x3fc)
b32 CCompConAI::CanIssueAiOrders(CGrunt* unit) {
    if (unit == NULL) {
        return false;
    }
    if (!IsGruntAtSavedScreenPos(unit)) {
        return false;
    }
    if (unit->IsEntranceCommitted() == false) {
        return false;
    }
    if (unit->IsDeathAnimationStarted() != false) {
        return false;
    }
    if (unit->IsBusy() != false) {
        return false;
    }
    if (unit->IsInCombat() != false) {
        return false;
    }

    if (unit->IsAnimationAct("I")) {
        return false;
    }
    if (unit->IsAnimationAct("G")) {
        return false;
    }
    if (unit->IsAnimationAct("L")) {
        return false;
    }
    if (unit->IsAnimationAct("P")) {
        return false;
    }
    if (unit->IsAnimationAct("J")) {
        return false;
    }
    if (unit->IsAnimationAct("C")) {
        return false;
    }
    return !unit->IsAnimationAct("R");
}

RVA_COMPGEN(0x00034960, 0x24, ?handle_inl@zErrHandling@@QBEXPBDH@Z)
