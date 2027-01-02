#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntRandomPointMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ed9f0, 0x900)
b32 CGrunt::UpdateCheapChaser() {
    m_defenderPx = m_tilePx;
    b32 atTarget = false;
    FIND_NEAREST_ENEMY_AT_TARGET_WITH_FLAG(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    CGrunt* attacked = TryAttackRememberedTarget(true);
                    if (attacked != NULL) {
                        SetAiState(AISTATE_RETREAT);
                        return true;
                    }
                    if (!atTarget || enemy != NULL) {
                        FinishCombat();
                    }
                } else if (!atTarget) {
                    FinishCombat();
                }
            }
        } else {
            m_attackQueued = false;
        }
        SetAiState(AISTATE_RETREAT);
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            if (enemy != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(enemy)
                && IsPtInToolAA(
                    enemy->GetSpriteObject()->m_screenX,
                    enemy->GetSpriteObject()->m_screenY
                )) {
                COMMIT_HIT_AND_RUN_ATTACK(enemy);
                break;
            }
            if (enemy != NULL && static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
                if (IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                    CPoint targetTile = enemy->GetLocation();
                    ScreenTile(&targetTile);
                    if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0)) {
                        StopGrunt(true, true);
                        CPoint targetId(enemy->GetPlayerIndex(), enemy->GetUnitIndex());
                        m_arrivalCell = targetId;
                        SetAiState(AISTATE_CHASE);
                        PlayVoiceInView(VOICE_ENEMYDETECT);
                    }
                }
                ResetDwell();
                break;
            }
            if (m_idleVariantActive == false && m_hasExtent != false
                && static_cast<u32>(GetDwell()) > DWELL_WANDER_MS) {
                if (IsArrivalRerollPending()) {
                    CDynamic* object = m_object;
                    SELECT_RANDOM_EXTENT_POINT(object, spanX, spanY, destination)
                    if (g_pGruntzMgr->GetMapMgr()->IsValidTile(destination.x, destination.y)) {
                        MoveToTile(destination.x, destination.y, 0, GetBlockedMask(), true, 0);
                    }
                    i32 routeLength = CoordCount();
                    if (routeLength != 0 && routeLength > Max(spanX, spanY)) {
                        StopGrunt(true, true);
                    }
                } else {
                    ResetArrivalReroll();
                }
                ResetDwell();
            }
            break;
        }

        case AISTATE_CHASE: {
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            CGrunt* nearest = m_gruntMgr->GetClosestEnemyGrunt(this);
            if (nearest == NULL || nearest == target) {
                if (target == NULL || target->IsEntranceCommitted() == false
                    || !IsEnemyInDefendRadius(target->GetPlayerIndex(), target->GetUnitIndex())) {
                    SetAiState(AISTATE_SEEK);
                } else {
                    RepathToward(target);
                    if (m_inCombat == false && m_stamina >= STAMINA_FULL
                        && IsPtInToolAA(
                            target->GetSpriteObject()->m_screenX,
                            target->GetSpriteObject()->m_screenY
                        )
                        && IsGruntAtSavedScreenPos(target)) {
                        COMMIT_HIT_AND_RUN_ATTACK(target);
                    }
                }
            } else {
                ResetToSeek();
            }
            break;
        }

        case AISTATE_ATTACK: {
            if (m_inCombat == false) {
                SetAiState(AISTATE_SEEK);
                break;
            }
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            if (target != NULL
                && IsEnemyInDefendRadius(target->GetPlayerIndex(), target->GetUnitIndex())
                && target->IsEntranceCommitted() != false) {
                if (m_attackQueued != false || m_attackWindupActive != false
                    || m_stamina < STAMINA_FULL) {
                    break;
                }
                if (IsPtInToolAA(
                        target->GetSpriteObject()->m_screenX,
                        target->GetSpriteObject()->m_screenY
                    )
                    && IsGruntAtSavedScreenPos(target)) {
                    COMMIT_HIT_AND_RUN_ATTACK(target);
                    SetDwell(DWELL_REPATH_MS);
                } else {
                    SetAiState(AISTATE_CHASE);
                    SetDwell(DWELL_REPATH_MS);
                }
            } else {
                SetAiState(AISTATE_CHASE);
                SetDwell(DWELL_REPATH_MS);
            }
            break;
        }

        case AISTATE_RETREAT: {
            if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL) {
                SetAiState(AISTATE_SEEK);
            } else if (m_attackWindupActive == false && CoordsEmpty()) {
                b32 clearOfTarget = true;
                i32 tileY = GetScreenTileY();
                i32 tileX = GetScreenTileX();
                // Retail bug: both offsets run from -2 to 1, so the grunt backs off further up and to
                // the left than down and to the right. They should be even around its tile.
                i32 retreatY = GetRandom(3) + tileY - 2;
                i32 retreatX = GetRandom(3) + tileX - 2;
                if (static_cast<u32>(m_arrivalCell.x) < PLAYER_SLOT_COUNT
                    && static_cast<u32>(m_arrivalCell.y) < TM_UNITS_PER_PLAYER) {
                    CGrunt* target =
                        g_pGruntzMgr->GetGruntMgr()->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
                    if (target != NULL) {
                        CRect targetArea(
                            target->GetCurLocation().x - 2,
                            target->GetCurLocation().y - 2,
                            target->GetCurLocation().x + 3,
                            target->GetCurLocation().y + 3
                        );
                        if (targetArea.PtInRect(CPoint(retreatX, retreatY))) {
                            clearOfTarget = false;
                        }
                    }
                }
                if (clearOfTarget != false
                    && g_pGruntzMgr->GetMapMgr()->IsValidTile(retreatX, retreatY)) {
                    MoveToTile(retreatX, retreatY, 0, GetBlockedMask(), true, 0);
                }
            }
            break;
        }
    }
    return true;
}
