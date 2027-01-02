#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ActNames.h>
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
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/UnsetCoord.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline void SetAssignedEnemy(CGrunt* unit, CGrunt* target) {
    unit->SetArrivalCell(CPoint(target->GetPlayerIndex(), target->GetUnitIndex()));
}

RVA(0x00033520, 0xbc3)
b32 CCompConAI::StepDefenderUnit(CGrunt* defender) {
    GruntAiState state = defender->GetAiState();
    if (state == AISTATE_RETURN) {
        return true;
    }
    if (state != AISTATE_ATTACK) {
        CPoint searchTile = defender->GetLocation();
        ScreenTile(&searchTile);
        CGrunt* target =
            FindClosestGrunt(searchTile, m_defenderSearchRadiusX, m_defenderSearchRadiusY);
        if (target != NULL) {
            defender->DeletePathList();

            i32 blockedMask =
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_HOLE | CELL_FLAG_SPIKEZ);
            i32 manhattanDistance =
                abs(target->GetCurLocation().x - defender->GetCurLocation().x)
                + abs(target->GetCurLocation().y - defender->GetCurLocation().y);
            if (manhattanDistance <= 10) {
                CRect searchBounds(
                    defender->GetCurLocation().x - 5,
                    defender->GetCurLocation().y - 5,
                    defender->GetCurLocation().x + 5,
                    defender->GetCurLocation().y + 5
                );
                blockedMask |= IDX(CELL_FLAG_OCCUPIED);
                m_mapMgr->SetClipRect(&searchBounds);
            }
            {
                CPoint targetTile = target->GetLocation();
                ScreenTile(&targetTile);
                if (defender->MoveToTile(targetTile.x, targetTile.y, 0, blockedMask, false, 0)) {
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
                defender->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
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
                        CPoint* attackWaypoint =
                            GetAttackWaypoint(rand() % GetAttackWaypointCount());
                        defender->MoveToTile(
                            attackWaypoint->x,
                            attackWaypoint->y,
                            0,
                            BATTLEZ_BLOCKED_TERRAIN,
                            false,
                            0
                        );
                    }
                    defender->ResetDwell();
                    defender->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
                    // Retail bug: with this goes the way back to a guard post that has just been
                    // found above. The defender stays where the chase has ended.
                    defender->SetAiState(AISTATE_SEEK);
                    defender->DeletePathList();
                } else {
                    defender->DeletePathList();
                    i32 blockedMask = BATTLEZ_BLOCKED_TERRAIN
                                      | IDX(CELL_FLAG_SWITCH | CELL_FLAG_HOLE | CELL_FLAG_SPIKEZ);
                    i32 manhattanDistance =
                        abs(target->GetCurLocation().x - defender->GetCurLocation().x)
                        + abs(target->GetCurLocation().y - defender->GetCurLocation().y);
                    if (manhattanDistance <= 10) {
                        CRect searchBounds(
                            defender->GetCurLocation().x - 5,
                            defender->GetCurLocation().y - 5,
                            defender->GetCurLocation().x + 5,
                            defender->GetCurLocation().y + 5
                        );
                        blockedMask |= IDX(CELL_FLAG_OCCUPIED);
                        m_mapMgr->SetClipRect(&searchBounds);
                    }
                    {
                        CPoint targetTile = target->GetLocation();
                        ScreenTile(&targetTile);
                        if (!defender->MoveToTile(
                                targetTile.x,
                                targetTile.y,
                                0,
                                blockedMask,
                                false,
                                0
                            )) {
                            defender->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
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
            defender->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));
            defender->SetAiState(AISTATE_SEEK);
            defender->DeletePathList();
        }
    }

    if (IsGruntIdle(defender)) {
        if (defender->CoordsEmpty()
            && static_cast<u32>(defender->GetDwell())
                   > static_cast<u32>(m_idleAttackWaypointDelay)) {
            if (GetAttackWaypointCount() != 0) {
                CPoint* attackWaypoint = GetAttackWaypoint(rand() % GetAttackWaypointCount());
                defender->MoveToTile(
                    attackWaypoint->x,
                    attackWaypoint->y,
                    0,
                    BATTLEZ_BLOCKED_TERRAIN,
                    false,
                    0
                );
            }
            defender->ResetDwell();
        }
    }
    return true;
}

RVA_COMPGEN(0x00034960, 0x24, ?handle_inl@zErrHandling@@QBEXPBDH@Z)
