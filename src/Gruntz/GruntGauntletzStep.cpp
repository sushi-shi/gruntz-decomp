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
#include <Gruntz/MapCellFlags.h>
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

RVA(0x000f0130, 0x7c0)
b32 CGrunt::UpdateGauntletz() {
    if (IsAnimationAct("I")) {
        return true;
    }
    m_defenderPx = m_tilePx;
    FIND_CLOSEST_ENEMY(enemy, atTarget)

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
                && IsGruntAtSavedScreenPos(enemy)
                && IsPtInToolAA(
                    enemy->GetSpriteObject()->m_screenX,
                    enemy->GetSpriteObject()->m_screenY
                )) {
                ATTACK_GRUNT(enemy);
                break;
            }
            if (enemy != NULL && static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
                if (IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                    CPoint targetTile = enemy->GetLocation();
                    ScreenTile(&targetTile);
                    if (MoveToTile(
                            targetTile.x,
                            targetTile.y,
                            0,
                            GetBlockedMask(),
                            false,
                            IDX(CELL_FLAG_BREAKABLE)
                        )) {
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
                    m_aiState = AISTATE_SEEK;
                } else {
                    SetFinalDestination(
                        target->m_tilePx,
                        ARRIVAL_ACTION_NONE,
                        GetBlockedMask(),
                        false,
                        IDX(CELL_FLAG_BREAKABLE)
                    );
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
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                }
            } else if (target != NULL) {
                m_aiState = AISTATE_CHASE;
                PlayVoiceInView(VOICE_ENEMYDETECT);
            } else {
                m_aiState = AISTATE_SEEK;
            }
            break;
        }
    }

    if (!CoordsEmpty()) {
        CPoint* step = GetHeadCoord();
        MapCell& cell = g_pGruntzMgr->GetMapMgr()->CellAtUnchecked(step->x, step->y);
        if ((cell.m_flags & IDX(CELL_FLAG_BREAKABLE)) != 0) {
            StopGrunt(true, true);
            if (!CoordsEmpty()) {
                DeletePathList();
            }
            g_pGruntzMgr->GetGruntMgr()->UseTool(
                m_playerIndex,
                m_unitIndex,
                TileCenterPixel(step->x),
                TileCenterPixel(step->y)
            );
        }
    }
    return true;
}
