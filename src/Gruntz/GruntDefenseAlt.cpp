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
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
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

RVA(0x000f1c70, 0x620)
b32 CGrunt::StepObjectGuardBehavior() {
    m_arrivalFlags |= IDX(CELL_FLAG_OBJECT);
    b32 atTarget = false;
    FIND_NEAREST_ENEMY_AT_TARGET_WITH_FLAG(enemy, atTarget)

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
                if (m_inCombat != false && m_attackQueued == false) {
                    RESET_GRUNT_COMBAT_STATE(this)
                }
                return true;
            }
            if (atTarget) {
                return true;
            }
            if (m_inCombat != false && m_attackQueued == false) {
                RESET_GRUNT_COMBAT_STATE(this)
            }
            return true;
        }
        m_attackQueued = false;
        return true;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            CGrunt* nearest = m_triggerMgr->FindNearestEnemy(this);
            if (nearest != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(nearest)
                && IsWithinReach(
                    nearest->GetSpriteObject()->m_screenX,
                    nearest->GetSpriteObject()->m_screenY
                )) {
                ATTACK_GRUNT(nearest);
                break;
            }
            if (m_inCombat == false && LastTilePx() == EntrancePx()) {
                Coord guarded = ScreenTile(m_defenderPx);
                Coord tile = ScreenTile(m_lastTilePx);
                if (tile.m_x < guarded.m_x && tile.m_y < guarded.m_y) {
                    MoveTo(
                        m_lastTilePx.m_x + 2 * TILE_SIZE_PX,
                        m_lastTilePx.m_y,
                        0,
                        m_arrivalFlags,
                        1,
                        0
                    );
                } else if (tile.m_x < guarded.m_x && tile.m_y > guarded.m_y) {
                    MoveTo(
                        m_lastTilePx.m_x,
                        m_lastTilePx.m_y - 2 * TILE_SIZE_PX,
                        0,
                        m_arrivalFlags,
                        1,
                        0
                    );
                } else if (tile.m_x > guarded.m_x && tile.m_y < guarded.m_y) {
                    MoveTo(
                        m_lastTilePx.m_x,
                        m_lastTilePx.m_y + 2 * TILE_SIZE_PX,
                        0,
                        m_arrivalFlags,
                        1,
                        0
                    );
                } else if (tile.m_x > guarded.m_x && tile.m_y > guarded.m_y) {
                    MoveTo(
                        m_lastTilePx.m_x - 2 * TILE_SIZE_PX,
                        m_lastTilePx.m_y,
                        0,
                        m_arrivalFlags,
                        1,
                        0
                    );
                } else {
                    m_aiState = AISTATE_RETURN;
                }
            }
            break;
        }

        case AISTATE_CHASE: {
            CGrunt* target = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            CGrunt* nearest = m_triggerMgr->FindNearestEnemy(this);
            if (nearest == NULL || nearest == target) {
                if (target == NULL || target->IsEntranceCommitted() == false
                    || !GruntInRadius(target->GetPlayerIndex(), target->GetUnitIndex())
                    || !GruntInRadius(m_arrivalCell.m_x, m_arrivalCell.m_y)) {
                    m_aiState = AISTATE_RETURN;
                } else {
                    MoveTo(
                        target->m_lastTilePx.m_x,
                        target->m_lastTilePx.m_y,
                        0,
                        m_arrivalFlags,
                        1,
                        0
                    );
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

        case AISTATE_ATTACK:
            m_aiState = AISTATE_SEEK;
            break;

        case AISTATE_RETURN: {
            i32 postX = m_defenderPx.m_x - TILE_SIZE_PX;
            i32 postY = m_defenderPx.m_y - TILE_SIZE_PX;
            MoveTo(postX, postY, 0, m_arrivalFlags, 1, 0);
            if (m_object->m_screenX == postX && m_object->m_screenY == postY) {
                m_aiState = AISTATE_SEEK;
                break;
            }
            CGrunt* nearest = m_triggerMgr->FindNearestEnemy(this);
            if (nearest != NULL) {
                if (m_inCombat == false && m_stamina >= STAMINA_FULL
                    && IsGruntAtSavedScreenPos(nearest)
                    && IsWithinReach(
                        nearest->GetSpriteObject()->m_screenX,
                        nearest->GetSpriteObject()->m_screenY
                    )) {
                    ATTACK_GRUNT(nearest);
                    m_aiState = AISTATE_ATTACK;
                }
                if (GruntInRadius(nearest->GetPlayerIndex(), nearest->GetUnitIndex())) {
                    Coord targetId = {nearest->GetPlayerIndex(), nearest->GetUnitIndex()};
                    m_arrivalCell = targetId;
                    m_aiState = AISTATE_CHASE;
                    PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
                }
            }
            break;
        }
    }
    return true;
}
