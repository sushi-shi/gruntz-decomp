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
#include <Gruntz/GruntSpriteMacros.h>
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

RVA(0x000f1c70, 0x620)
b32 CGrunt::UpdateObjectGuard() {
    m_blockedMask |= IDX(CELL_FLAG_OBJECT);
    b32 atTarget = false;
    FIND_NEAREST_ENEMY_AT_TARGET_WITH_FLAG(enemy, atTarget)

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
            CGrunt* nearest = m_gruntMgr->GetClosestEnemyGrunt(this);
            if (nearest != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(nearest)
                && IsPtInToolAA(
                    nearest->GetSpriteObject()->m_screenX,
                    nearest->GetSpriteObject()->m_screenY
                )) {
                ATTACK_GRUNT(nearest);
                break;
            }
            if (m_inCombat == false && TilePx() == GetFinalDestination()) {
                CPoint guarded(m_defenderPx.x, m_defenderPx.y);
                ScreenTile(&guarded);
                CPoint tile(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX);
                if (tile.x < guarded.x && tile.y < guarded.y) {
                    CPoint next = m_tilePx;
                    next.x += 2 * TILE_SIZE_PX;
                    SetFinalDestination(next, ARRIVAL_ACTION_NONE, GetBlockedMask(), true, 0);
                } else if (tile.x < guarded.x && tile.y > guarded.y) {
                    CPoint next = m_tilePx;
                    next.y -= 2 * TILE_SIZE_PX;
                    SetFinalDestination(next, ARRIVAL_ACTION_NONE, GetBlockedMask(), true, 0);
                } else if (tile.x > guarded.x && tile.y < guarded.y) {
                    CPoint next = m_tilePx;
                    next.y += 2 * TILE_SIZE_PX;
                    SetFinalDestination(next, ARRIVAL_ACTION_NONE, GetBlockedMask(), true, 0);
                } else if (tile.x > guarded.x && tile.y > guarded.y) {
                    CPoint next = m_tilePx;
                    next.x -= 2 * TILE_SIZE_PX;
                    SetFinalDestination(next, ARRIVAL_ACTION_NONE, GetBlockedMask(), true, 0);
                } else {
                    m_aiState = AISTATE_RETURN;
                }
            }
            break;
        }

        case AISTATE_CHASE: {
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            CGrunt* nearest = m_gruntMgr->GetClosestEnemyGrunt(this);
            if (nearest == NULL || nearest == target) {
                if (target == NULL || target->IsEntranceCommitted() == false
                    || !IsEnemyInDefendRadius(target->GetPlayerIndex(), target->GetUnitIndex())
                    || !IsEnemyInDefendRadius(m_arrivalCell.x, m_arrivalCell.y)) {
                    m_aiState = AISTATE_RETURN;
                } else {
                    SetFinalDestination(
                        target->m_tilePx,
                        ARRIVAL_ACTION_NONE,
                        GetBlockedMask(),
                        true,
                        0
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

        case AISTATE_ATTACK:
            m_aiState = AISTATE_SEEK;
            break;

        case AISTATE_RETURN: {
            i32 postX = m_defenderPx.x - TILE_SIZE_PX;
            i32 postY = m_defenderPx.y - TILE_SIZE_PX;
            SetFinalDestination(
                CPoint(postX, postY),
                ARRIVAL_ACTION_NONE,
                GetBlockedMask(),
                true,
                0
            );
            if (m_object->m_screenX == postX && m_object->m_screenY == postY) {
                m_aiState = AISTATE_SEEK;
                break;
            }
            CGrunt* nearest = m_gruntMgr->GetClosestEnemyGrunt(this);
            if (nearest != NULL) {
                if (m_inCombat == false && m_stamina >= STAMINA_FULL
                    && IsGruntAtSavedScreenPos(nearest)
                    && IsPtInToolAA(
                        nearest->GetSpriteObject()->m_screenX,
                        nearest->GetSpriteObject()->m_screenY
                    )) {
                    ATTACK_GRUNT(nearest);
                    m_aiState = AISTATE_ATTACK;
                }
                if (IsEnemyInDefendRadius(nearest->GetPlayerIndex(), nearest->GetUnitIndex())) {
                    CPoint targetId(nearest->GetPlayerIndex(), nearest->GetUnitIndex());
                    m_arrivalCell = targetId;
                    m_aiState = AISTATE_CHASE;
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                }
            }
            break;
        }
    }
    return true;
}
