#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntRandomPointMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ed9f0, 0x900)
b32 CGrunt::StepHitAndRunnerBehavior() {
    m_defenderPx = m_lastTilePx;
    b32 atTarget = false;
    FIND_NEAREST_ENEMY_AT_TARGET_WITH_FLAG(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    CGrunt* attacked = TryAttackRememberedTarget(1);
                    if (attacked != NULL) {
                        SetAiState(AISTATE_RETREAT);
                        return true;
                    }
                    if (!atTarget || enemy != NULL) {
                        FinishGruntCombat(this);
                    }
                } else if (!atTarget) {
                    FinishGruntCombat(this);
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
                && IsWithinReach(
                    enemy->GetSpriteObject()->m_screenX,
                    enemy->GetSpriteObject()->m_screenY
                )) {
                COMMIT_HIT_AND_RUN_ATTACK(enemy);
                break;
            }
            if (enemy != NULL && static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
                if (GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                    Coord targetTile;
                    enemy->GetScreenTile(&targetTile);
                    if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0)) {
                        SetEntrancePos(1, 1);
                        Coord targetId = {enemy->GetPlayerIndex(), enemy->GetUnitIndex()};
                        m_arrivalCell = targetId;
                        SetAiState(AISTATE_CHASE);
                        PLAY_VOICE_IF_VISIBLE(VOICE_ENEMYDETECT);
                    }
                }
                m_dwell = 0;
                break;
            }
            if (m_idleVariantActive == false && m_hasExtent != false
                && static_cast<u32>(m_dwell) > DWELL_STUCK_RESET_MS) {
                if (IsArrivalRerollPending()) {
                    CGameObject* object = m_object;
                    SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST(object, spanX, spanY, destination)
                    if (static_cast<u32>(destination.m_x) < g_gameReg->GetTileGrid()->GetWidth()
                        && static_cast<u32>(destination.m_y)
                               < g_gameReg->GetTileGrid()->GetHeight()) {
                        MoveToTile(destination.m_x, destination.m_y, 0, m_arrivalFlags, 1, 0);
                    }
                    i32 routeLength = CoordCount();
                    if (routeLength != 0 && routeLength > Max(spanX, spanY)) {
                        SetEntrancePos(1, 1);
                    }
                } else {
                    ResetArrivalReroll();
                }
                m_dwell = 0;
            }
            break;
        }

        case AISTATE_CHASE: {
            CGrunt* target = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            CGrunt* nearest = m_triggerMgr->FindNearestEnemy(this);
            if (nearest == NULL || nearest == target) {
                if (target == NULL || target->IsEntranceCommitted() == false
                    || !GruntInRadius(target->GetPlayerIndex(), target->GetUnitIndex())) {
                    SetAiState(AISTATE_SEEK);
                } else {
                    RepathToward(target);
                    if (m_inCombat == false && m_stamina >= STAMINA_FULL
                        && IsWithinReach(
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
            CGrunt* target = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (target != NULL && GruntInRadius(target->GetPlayerIndex(), target->GetUnitIndex())
                && target->IsEntranceCommitted() != false) {
                if (m_attackQueued != false || m_attackWindupActive != false
                    || m_stamina < STAMINA_FULL) {
                    break;
                }
                if (IsWithinReach(
                        target->GetSpriteObject()->m_screenX,
                        target->GetSpriteObject()->m_screenY
                    )
                    && IsGruntAtSavedScreenPos(target)) {
                    COMMIT_HIT_AND_RUN_ATTACK(target);
                    m_dwell = DWELL_REPATH_MS;
                } else {
                    SetAiState(AISTATE_CHASE);
                    m_dwell = DWELL_REPATH_MS;
                }
            } else {
                SetAiState(AISTATE_CHASE);
                m_dwell = DWELL_REPATH_MS;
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
                i32 retreatY = GetRandom(3) + tileY - 2;
                i32 retreatX = GetRandom(3) + tileX - 2;
                if (static_cast<u32>(m_arrivalCell.m_x) < PLAYER_SLOT_COUNT
                    && static_cast<u32>(m_arrivalCell.m_y) < TM_UNITS_PER_PLAYER) {
                    CGrunt* target =
                        g_gameReg->GetTriggerMgr()->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
                    if (target != NULL) {
                        CRect targetArea(
                            ScreenTile(target).m_x - 2,
                            ScreenTile(target).m_y - 2,
                            ScreenTile(target).m_x + 3,
                            ScreenTile(target).m_y + 3
                        );
                        if (targetArea.PtInRect(CPoint(retreatX, retreatY))) {
                            clearOfTarget = false;
                        }
                    }
                }
                if (clearOfTarget != false
                    && static_cast<u32>(retreatX) < g_gameReg->GetTileGrid()->GetWidth()
                    && static_cast<u32>(retreatY) < g_gameReg->GetTileGrid()->GetHeight()) {
                    MoveToTile(retreatX, retreatY, 0, m_arrivalFlags, 1, 0);
                }
            }
            break;
        }
    }
    return true;
}
