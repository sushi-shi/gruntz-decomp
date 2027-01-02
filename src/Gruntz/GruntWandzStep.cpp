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
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntRandomPointMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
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

RVA(0x000f8240, 0x5b9)
b32 CGrunt::UpdateWandz() {
    m_defenderPx = m_tilePx;
    if (IsAnimationAct("I")) {
        return true;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            CGrunt* enemy = m_gruntMgr->GetClosestEnemyGrunt(this);
            if (rand() % 100 == 0 && m_health > 26 && enemy != NULL && m_stamina >= STAMINA_FULL
                && IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                m_gruntMgr->UseTool(m_playerIndex, m_unitIndex, m_tilePx.x, m_tilePx.y);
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
                    SetIdle(true, true, false);
                    m_arrivalRerollTiming.Start(GetRandom(29999) + 30000);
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
                    m_aiState = AISTATE_SEEK;
                } else {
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
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            if (target != NULL
                && IsEnemyInDefendRadius(target->GetPlayerIndex(), target->GetUnitIndex())
                && target->IsEntranceCommitted() != false) {
                if (m_attackWindupActive != false || m_stamina < STAMINA_FULL) {
                    break;
                }
                if (IsPtInToolAA(
                        target->GetSpriteObject()->m_screenX,
                        target->GetSpriteObject()->m_screenY
                    )
                    && IsGruntAtSavedScreenPos(target)) {
                    ATTACK_GRUNT(target);
                } else {
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                    m_aiState = AISTATE_CHASE;
                    SetDwell(DWELL_REPATH_MS);
                }
            } else if (target != NULL) {
                m_aiState = AISTATE_CHASE;
                SetDwell(DWELL_REPATH_MS);
                PlayVoiceInView(VOICE_ENEMYDETECT);
            } else {
                m_aiState = AISTATE_SEEK;
            }
            break;
        }
    }
    return true;
}
