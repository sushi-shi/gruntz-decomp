#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezGruntInline.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CompConAI.h>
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
    unit->SetArrivalCell(Coord(target->GetPlayerIndex(), target->GetUnitIndex()));
}

RVA(0x00033520, 0xbc3)
b32 CCompConAI::StepDefenderUnit(CGrunt* defender) {
    GruntAiState state = defender->GetAiState();
    if (state == AISTATE_RETURN) {
        return true;
    }
    if (state != AISTATE_ATTACK) {
        Coord searchTile;
        defender->GetCurLocation(&searchTile);
        CGrunt* target =
            FindNearestEnemyInBox(searchTile, m_defenderSearchRadiusX, m_defenderSearchRadiusY);
        if (target != NULL) {
            defender->DeletePathList();

            i32 blockedMask =
                BATTLEZ_BLOCKED_TERRAIN
                | IDX(CELL_FLAG_SWITCH | CELL_FLAG_REVEALED_POWERUP | CELL_FLAG_SPIKES);
            i32 manhattanDistance =
                abs(target->GetCurLocation().m_x - defender->GetCurLocation().m_x)
                + abs(target->GetCurLocation().m_y - defender->GetCurLocation().m_y);
            if (manhattanDistance <= 10) {
                CRect searchBounds(
                    defender->GetCurLocation().m_x - 5,
                    defender->GetCurLocation().m_y - 5,
                    defender->GetCurLocation().m_x + 5,
                    defender->GetCurLocation().m_y + 5
                );
                blockedMask |= BRICKZ_CELL_OCCUPIED;
                m_mapMgr->SetClipRect(&searchBounds);
            }
            {
                Coord targetTile;
                target->GetCurLocation(&targetTile);
                if (defender->MoveToTile(targetTile.m_x, targetTile.m_y, 0, blockedMask, 0, 0)) {
                    defender->SetAiState(AISTATE_ATTACK);
                    SetAssignedEnemy(defender, target);
                    defender->ResetDwell();
                }
            }
            if (manhattanDistance <= 10) {
                m_mapMgr->SetClipRect(NULL);
            }
        }
    } else {
        CGrunt* target = FindAssignedEnemy(m_gruntMgr, defender);
        if (target != NULL) {
            CDynamic* targetSprite = target->GetSpriteObject();
            if (defender->IsPtInToolAA(targetSprite->m_screenX, targetSprite->m_screenY)) {
                defender->DeletePathList();
                defender->SetArrivalCell(Coord(-1, -1));
                if (IsGruntIdle(defender)) {
                    HandleUnitContact(defender, target);
                }
                defender->SetAiState(AISTATE_SEEK);
            } else {
                if (static_cast<i32>(
                        sqrt(static_cast<double>(defender->GetSquaredTileDistance(target)))
                    )
                    > m_defenderTargetMaxDistance) {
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
                    defender->SetArrivalCell(Coord(-1, -1));
                    defender->SetAiState(AISTATE_SEEK);
                    defender->DeletePathList();
                } else {
                    defender->DeletePathList();
                    i32 blockedMask =
                        BATTLEZ_BLOCKED_TERRAIN
                        | IDX(CELL_FLAG_SWITCH | CELL_FLAG_REVEALED_POWERUP | CELL_FLAG_SPIKES);
                    i32 manhattanDistance =
                        abs(target->GetCurLocation().m_x - defender->GetCurLocation().m_x)
                        + abs(target->GetCurLocation().m_y - defender->GetCurLocation().m_y);
                    if (manhattanDistance <= 10) {
                        CRect searchBounds(
                            defender->GetCurLocation().m_x - 5,
                            defender->GetCurLocation().m_y - 5,
                            defender->GetCurLocation().m_x + 5,
                            defender->GetCurLocation().m_y + 5
                        );
                        blockedMask |= BRICKZ_CELL_OCCUPIED;
                        m_mapMgr->SetClipRect(&searchBounds);
                    }
                    {
                        Coord targetTile;
                        target->GetCurLocation(&targetTile);
                        if (!defender->MoveToTile(
                                targetTile.m_x,
                                targetTile.m_y,
                                0,
                                blockedMask,
                                0,
                                0
                            )) {
                            defender->SetArrivalCell(Coord(-1, -1));
                            defender->SetAiState(AISTATE_SEEK);
                        }
                    }
                    if (manhattanDistance <= 10) {
                        m_mapMgr->SetClipRect(NULL);
                    }
                }
                defender->ResetDwell();
            }
        } else {
            defender->SetArrivalCell(Coord(-1, -1));
            defender->SetAiState(AISTATE_SEEK);
            defender->DeletePathList();
        }
    }

    if (IsGruntIdle(defender)) {
        if (defender->CoordsEmpty()
            && static_cast<u32>(defender->GetDwell())
                   > static_cast<u32>(m_idleAttackWaypointDelay)) {
            if (GetAttackWaypointCount() != 0) {
                Coord* attackWaypoint = GetAttackWaypoint(rand() % GetAttackWaypointCount());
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
        }
    }
    return true;
}

RVA_COMPGEN(0x00034960, 0x24, ?handle_inl@zErrHandling@@QBEXPBDH@Z)
