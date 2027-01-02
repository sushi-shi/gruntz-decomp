#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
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
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f42f0, 0x15c0)
b32 CGrunt::UpdateSmartChaser() {
    m_defenderPx = m_tilePx;
    CGrunt* enemy = NULL;
    i32 best = INT_MAX;
    i32 playerIndex = m_playerIndex;
    CPoint lastTile = TilePx();
    i32 tileX = lastTile.x >> TILE_SHIFT_PX;
    i32 tileY = lastTile.y >> TILE_SHIFT_PX;
    for (i32 candidatePlayer = 0; candidatePlayer < PLAYER_SLOT_COUNT; candidatePlayer++) {
        if (candidatePlayer == playerIndex) {
            continue;
        }
        for (i32 candidateUnit = 0; candidateUnit < TM_UNITS_PER_PLAYER; candidateUnit++) {
            CGrunt* candidate = g_pGruntzMgr->GetGruntMgr()->UnitAt(candidatePlayer, candidateUnit);
            if (candidate != NULL && candidate->IsEntranceCommitted() != false
                && candidate->GetPowerupType() != PICKUP_GHOST) {
                i32 ownRank = WeaponPriority(m_activePickupType);
                i32 candidateRank = WeaponPriority(candidate->GetActivePickupType());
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

    i32 reach = m_defenderRadius + m_toolAA.right + 1;
    CRect box(
        GetCurLocation().x - reach,
        GetCurLocation().y - reach,
        GetCurLocation().x + reach + 1,
        GetCurLocation().y + reach + 1
    );
    if (enemy != NULL) {
        CPoint enemyTile = enemy->GetCurLocation();
        b32 inBox = box.PtInRect(CPoint(enemyTile.x, enemyTile.y));
        if (inBox == false) {
            enemy = NULL;
        }
    }

    b32 atTarget = false;
    MARK_ENEMY_IN_TOOL_AREA(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive != false) {
                return true;
            }
            if (m_stamina >= STAMINA_FULL) {
                CGrunt* attacked = TryAttackRememberedTarget(true);
                if (attacked != NULL) {
                    return true;
                }
                if (atTarget && enemy == NULL) {
                    return true;
                }
                FinishCombat();
                return true;
            }
            if (atTarget) {
                return true;
            }
            FinishCombat();
            return true;
        }
        m_attackQueued = false;
        return true;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            if (enemy != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(enemy)) {
                i32 ownRank = WeaponPriority(m_activePickupType);
                i32 enemyRank = WeaponPriority(enemy->GetActivePickupType());
                if (ownRank <= enemyRank
                    && IsPtInToolAA(
                        enemy->GetSpriteObject()->m_screenX,
                        enemy->GetSpriteObject()->m_screenY
                    )) {
                    ATTACK_GRUNT(enemy);
                    break;
                }
            }
            if (enemy != NULL) {
                i32 ownRank = WeaponPriority(m_activePickupType);
                i32 enemyRank = WeaponPriority(enemy->GetActivePickupType());
                if (ownRank <= enemyRank && static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
                    m_defenderPx = m_tilePx;
                    i32 ownRank = WeaponPriority(m_activePickupType);
                    i32 enemyRank = WeaponPriority(enemy->GetActivePickupType());
                    if (ownRank <= enemyRank
                        && IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                        CPoint targetTile = enemy->GetLocation();
                        ScreenTile(&targetTile);
                        if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0)) {
                            StopGrunt(true, true);
                            CPoint targetId(enemy->GetPlayerIndex(), enemy->GetUnitIndex());
                            m_arrivalCell = targetId;
                            m_aiState = AISTATE_CHASE;
                            PlayVoiceInView(VOICE_ENEMYDETECT);
                        }
                    }
                    ResetDwell();
                    break;
                }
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
            if (enemy == NULL || enemy == target) {
                if (target != NULL) {
                    i32 ownRank = WeaponPriority(m_activePickupType);
                    i32 targetRank = WeaponPriority(target->GetActivePickupType());
                    if (ownRank <= targetRank && target->IsEntranceCommitted() != false
                        && IsEnemyInDefendRadius(
                            target->GetPlayerIndex(),
                            target->GetUnitIndex()
                        )) {
                        RepathToward(target);
                        if (m_inCombat == false && m_stamina >= STAMINA_FULL
                            && IsPtInToolAA(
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
                SetDwell(DWELL_REPATH_MS);
                break;
            }
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            if (target != NULL) {
                i32 ownRank = WeaponPriority(m_activePickupType);
                i32 targetRank = WeaponPriority(target->GetActivePickupType());
                if (ownRank <= targetRank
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
                        ATTACK_GRUNT(target);
                    } else {
                        m_aiState = AISTATE_CHASE;
                        SetDwell(DWELL_REPATH_MS);
                    }
                    break;
                }
            }
            m_aiState = AISTATE_CHASE;
            SetDwell(DWELL_REPATH_MS);
            break;
        }
    }
    return true;
}
