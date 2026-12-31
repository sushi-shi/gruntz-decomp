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
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f42f0, 0x15c0)
b32 CGrunt::StepSmartChaserBehavior() {
    m_defenderPx = m_lastTilePx;
    CGrunt* enemy = NULL;
    i32 best = INT_MAX;
    Coord lastTile = LastTilePx();
    i32 tileX = lastTile.m_x >> TILE_SHIFT_PX;
    i32 tileY = lastTile.m_y >> TILE_SHIFT_PX;
    for (i32 candidatePlayer = 0; candidatePlayer < PLAYER_SLOT_COUNT; candidatePlayer++) {
        if (candidatePlayer == m_playerIndex) {
            continue;
        }
        for (i32 candidateUnit = 0; candidateUnit < TM_UNITS_PER_PLAYER; candidateUnit++) {
            CGrunt* candidate = g_gameReg->GetTriggerMgr()->UnitAt(candidatePlayer, candidateUnit);
            if (candidate != NULL && candidate->IsEntranceCommitted() != false
                && candidate->GetPowerupType() != GRUNT_GHOST) {
                i32 ownRank;
                PRIO(ownRank, m_activePickupType);
                i32 candidateRank;
                PRIO(candidateRank, candidate->GetActivePickupType());
                if (ownRank <= candidateRank) {
                    i32 dx = candidate->GetScreenTileX() - tileX;
                    i32 dy = candidate->GetScreenTileY() - tileY;
                    i32 distance = SquaredDistance(dx, dy);
                    if (distance < best) {
                        enemy = candidate;
                        best = distance;
                    }
                }
            }
        }
    }

    i32 reach = m_defenderRadius + m_reachRect.right + 1;
    CRect box(
        ScanCell().m_x - reach,
        ScanCell().m_y - reach,
        ScanCell().m_x + reach + 1,
        ScanCell().m_y + reach + 1
    );
    if (enemy != NULL) {
        Coord enemyPos;
        enemy->GetScreenPos(&enemyPos);
        if (!box.PtInRect(CPoint(enemyPos.m_x >> TILE_SHIFT_PX, enemyPos.m_y >> TILE_SHIFT_PX))) {
            enemy = NULL;
        }
    }

    b32 atTarget = false;
    MARK_NEAREST_ENEMY_AT_TARGET(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive != false) {
                return true;
            }
            if (m_stamina >= STAMINA_FULL) {
                CGrunt* attacked = TryAttackRememberedTarget(1);
                if (attacked != NULL) {
                    return true;
                }
                if (atTarget && enemy == NULL) {
                    return true;
                }
                FinishGruntCombat(this);
                return true;
            }
            if (atTarget) {
                return true;
            }
            FinishGruntCombat(this);
            return true;
        }
        m_attackQueued = false;
        return true;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            if (enemy != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(enemy)) {
                i32 ownRank;
                PRIO(ownRank, m_activePickupType);
                i32 enemyRank;
                PRIO(enemyRank, enemy->GetActivePickupType());
                if (ownRank <= enemyRank
                    && IsWithinReach(
                        enemy->GetSpriteObject()->m_screenX,
                        enemy->GetSpriteObject()->m_screenY
                    )) {
                    ATTACK_GRUNT(enemy);
                    break;
                }
            }
            if (enemy != NULL) {
                i32 ownRank;
                PRIO(ownRank, m_activePickupType);
                i32 enemyRank;
                PRIO(enemyRank, enemy->GetActivePickupType());
                if (ownRank <= enemyRank && static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
                    m_defenderPx = m_lastTilePx;
                    i32 ownRank;
                    PRIO(ownRank, m_activePickupType);
                    i32 enemyRank;
                    PRIO(enemyRank, enemy->GetActivePickupType());
                    if (ownRank <= enemyRank
                        && GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                        Coord targetTile;
                        enemy->GetScreenTile(&targetTile);
                        if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0)) {
                            SetEntrancePos(1, 1);
                            Coord targetId = {enemy->GetPlayerIndex(), enemy->GetUnitIndex()};
                            m_arrivalCell = targetId;
                            m_aiState = AISTATE_CHASE;
                            PLAY_VOICE_IF_VISIBLE(VOICE_ENEMYDETECT);
                        }
                    }
                    m_dwell = 0;
                    break;
                }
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
            if (enemy == NULL || enemy == target) {
                if (target != NULL) {
                    i32 ownRank;
                    PRIO(ownRank, m_activePickupType);
                    i32 targetRank;
                    PRIO(targetRank, target->GetActivePickupType());
                    if (ownRank <= targetRank && target->IsEntranceCommitted() != false
                        && GruntInRadius(target->GetPlayerIndex(), target->GetUnitIndex())) {
                        RepathToward(target);
                        if (m_inCombat == false && m_stamina >= STAMINA_FULL
                            && IsWithinReach(
                                target->GetSpriteObject()->m_screenX,
                                target->GetSpriteObject()->m_screenY
                            )
                            && IsGruntAtSavedScreenPos(target)) {
                            ATTACK_GRUNT(target);
                            m_aiState = AISTATE_ATTACK;
                        }
                        break;
                    }
                }
                m_aiState = AISTATE_SEEK;
            } else {
                ResetToSeek();
            }
            break;
        }

        case AISTATE_ATTACK: {
            if (m_inCombat == false) {
                m_aiState = AISTATE_CHASE;
                m_dwell = DWELL_REPATH_MS;
                break;
            }
            CGrunt* target = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (target != NULL) {
                i32 ownRank;
                PRIO(ownRank, m_activePickupType);
                i32 targetRank;
                PRIO(targetRank, target->GetActivePickupType());
                if (ownRank <= targetRank
                    && GruntInRadius(target->GetPlayerIndex(), target->GetUnitIndex())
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
                        ATTACK_GRUNT(target);
                    } else {
                        m_aiState = AISTATE_CHASE;
                        m_dwell = DWELL_REPATH_MS;
                    }
                    break;
                }
            }
            m_aiState = AISTATE_CHASE;
            m_dwell = DWELL_REPATH_MS;
            break;
        }
    }
    return true;
}
