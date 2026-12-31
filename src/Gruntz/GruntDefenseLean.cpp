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

RVA(0x000f8240, 0x5b9)
b32 CGrunt::StepMagicWandGruntBehavior() {
    m_defenderPx = m_lastTilePx;
    if (IsAnimationAct("I")) {
        return true;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            CGrunt* enemy = m_triggerMgr->FindNearestEnemy(this);
            if (rand() % 100 == 0 && m_health > 26 && enemy != NULL && m_stamina >= STAMINA_FULL
                && GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                m_triggerMgr->UseEquippedToolAt(
                    m_playerIndex,
                    m_unitIndex,
                    m_lastTilePx.m_x,
                    m_lastTilePx.m_y
                );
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
                    ResetIdleAnimation(1, 1, 0);
                    m_arrivalRerollTiming.Start(GetRandom(29999) + 30000);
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
                    m_aiState = AISTATE_SEEK;
                } else {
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
                }
            } else {
                ResetToSeek();
            }
            break;
        }

        case AISTATE_ATTACK: {
            if (m_inCombat == false) {
                m_aiState = AISTATE_CHASE;
                break;
            }
            CGrunt* target = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (target != NULL && GruntInRadius(target->GetPlayerIndex(), target->GetUnitIndex())
                && target->IsEntranceCommitted() != false) {
                if (m_attackWindupActive != false || m_stamina < STAMINA_FULL) {
                    break;
                }
                if (IsWithinReach(
                        target->GetSpriteObject()->m_screenX,
                        target->GetSpriteObject()->m_screenY
                    )
                    && IsGruntAtSavedScreenPos(target)) {
                    ATTACK_GRUNT(target);
                } else {
                    PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
                    m_aiState = AISTATE_CHASE;
                    m_dwell = DWELL_REPATH_MS;
                }
            } else if (target != NULL) {
                m_aiState = AISTATE_CHASE;
                m_dwell = DWELL_REPATH_MS;
                PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
            } else {
                m_aiState = AISTATE_SEEK;
            }
            break;
        }
    }
    return true;
}
