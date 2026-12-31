#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezGruntInline.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/TriggerMgr.h>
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
i32 CBattlezAiController::StepDefenderUnit(CGrunt* defender) {
    GruntAiState state = defender->GetAiState();
    if (state == AISTATE_RETURN) {
        return 1;
    }
    if (state != AISTATE_ATTACK) {
        CGrunt* target;
        {
            Coord searchTile;
            defender->GetScreenTile(&searchTile);
            target = FindNearestEnemyInBox(
                searchTile.m_x,
                searchTile.m_y,
                m_defenderSearchRadiusX,
                m_defenderSearchRadiusY
            );
        }
        if (target != NULL) {
            defender->RecycleCoords();

            i32 arrivalMask = 0xdc7;
            i32 manhattanDistance = abs(target->ScanCell().m_x - defender->ScanCell().m_x)
                                    + abs(target->ScanCell().m_y - defender->ScanCell().m_y);
            if (manhattanDistance <= 0xa) {
                CRect searchBounds(
                    defender->ScanCell().m_x - 5,
                    defender->ScanCell().m_y - 5,
                    defender->ScanCell().m_x + 5,
                    defender->ScanCell().m_y + 5
                );
                CMapMgr* grid = m_tileGrid;
                arrivalMask = 0x20000dc7;
                grid->Clip(&searchBounds);
            }
            {
                Coord targetTile;
                target->GetScreenTile(&targetTile);
                if (defender->MoveToTile(targetTile.m_x, targetTile.m_y, 0, arrivalMask, 0, 0)) {
                    defender->SetAiState(AISTATE_ATTACK);
                    SetAssignedEnemy(defender, target);
                    defender->ResetDwell();
                }
            }
            if (manhattanDistance <= 0xa) {
                m_tileGrid->Clip(NULL);
            }
        }
    } else {
        CGrunt* target = FindAssignedEnemy(m_triggerMgr, defender);
        if (target != NULL) {
            CGameObject* targetSprite = target->GetSpriteObject();
            if (defender->IsWithinReach(targetSprite->m_screenX, targetSprite->m_screenY) != 0) {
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
                        defender
                            ->MoveToTile(attackWaypoint->m_x, attackWaypoint->m_y, 0, 0x983, 0, 0);
                    }
                    defender->ResetDwell();
                    Coord none;
                    defender->SetArrivalCell(*none.Set(-1, -1));
                    defender->SetAiState(AISTATE_SEEK);
                    defender->RecycleCoords();
                } else {
                    defender->RecycleCoords();
                    i32 arrivalMask = 0xdc7;
                    i32 manhattanDistance =
                        abs(target->ScanCell().m_x - defender->ScanCell().m_x)
                        + abs(target->ScanCell().m_y - defender->ScanCell().m_y);
                    if (manhattanDistance <= 0xa) {
                        CRect searchBounds(
                            defender->ScanCell().m_x - 5,
                            defender->ScanCell().m_y - 5,
                            defender->ScanCell().m_x + 5,
                            defender->ScanCell().m_y + 5
                        );
                        CMapMgr* grid = m_tileGrid;
                        arrivalMask = 0x20000dc7;
                        grid->Clip(&searchBounds);
                    }
                    {
                        Coord targetTile;
                        target->GetScreenTile(&targetTile);
                        if (defender
                                ->MoveToTile(targetTile.m_x, targetTile.m_y, 0, arrivalMask, 0, 0)
                            == 0) {
                            ClearAssignedEnemy(defender);
                        }
                    }
                    if (manhattanDistance <= 0xa) {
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
            defender->MoveToTile(attackWaypoint->m_x, attackWaypoint->m_y, 0, 0x983, 0, 0);
            defender->ResetDwell();
        }
    }
    return 1;
}
