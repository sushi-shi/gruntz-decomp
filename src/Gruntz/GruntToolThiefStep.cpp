#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WorldMgr.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f71c0, 0x721)
b32 CGrunt::UpdateToolThief() {
    m_defenderPx = m_tilePx;
    if (!CoordsEmpty() && g_gameReg->GetGruntMgr()->UnitAt(0, m_arrivalCell.x) == NULL) {
        DeletePathList();
        m_arrivalCell.x = 0;
    }

    if (GetEquippedToolType() == PICKUP_NONE && m_arrivalCell.x >= 0
        && m_arrivalCell.x < TM_UNITS_PER_PLAYER) {
        CGrunt* target = g_gameReg->GetGruntMgr()->UnitAt(0, m_arrivalCell.x);
        if (target != NULL && target->IsEntranceCommitted() != false) {
            i32 dx = abs(target->GetCurLocation().x - GetCurLocation().x);
            i32 dy = abs(target->GetCurLocation().y - GetCurLocation().y);
            if (dx <= 1 && dy <= 1) {
                PickupType tool = target->GetEquippedToolType();
                // Retail bug: a victim that has lost its tool on the way is not left out as it is
                // in the search below. The thief takes nothing, believes that it has stolen and
                // never looks for another one.
                if (tool != PICKUP_WARPSTONE && tool != PICKUP_BOMB) {
                    GiveItem(tool, 1, 0, 0);
                    target->GiveItem(PICKUP_NONE, 1, 0, 0);
                    m_aiState = AISTATE_COOLDOWN;
                    DeletePathList();
                    return true;
                }
            }
        } else {
            DeletePathList();
            m_arrivalCell.x = -1;
            return true;
        }
    }

    if (GetEquippedToolType() != PICKUP_NONE) {
        FIND_NEAREST_ENEMY_AT_TARGET(enemy, atTarget)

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

        m_defenderPx = m_tilePx;
        if (enemy != NULL && GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
            if (m_inCombat == false && m_stamina >= STAMINA_FULL && IsGruntAtSavedScreenPos(enemy)
                && IsPtInToolAA(
                    enemy->GetSpriteObject()->m_screenX,
                    enemy->GetSpriteObject()->m_screenY
                )) {
                ATTACK_GRUNT(enemy);
            }
            if (static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
                CPoint targetTile = ScreenTile(enemy);
                if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), 1, 0)) {
                    if (m_enemyDetectVoicePending != false) {
                        PlayVoiceInView(VOICE_ENEMYDETECT);
                        m_enemyDetectVoicePending = false;
                    }
                    ResetDwell();
                }
            }
        } else {
            // Retail bug: with no enemy near the cry should be made ready again. Nothing here sets
            // it.
            m_enemyDetectVoicePending = false;
        }
    } else if (CoordsEmpty()) {
        if (m_aiState == AISTATE_SEEK) {
            i32 best = INT_MAX;
            i32 bestUnit = -1;
            for (i32 unit = 0; unit < TM_UNITS_PER_PLAYER; unit++) {
                CGrunt* candidate = g_gameReg->GetGruntMgr()->UnitAt(0, unit);
                if (candidate != NULL && candidate->IsEntranceCommitted() != false) {
                    PickupType active = candidate->GetActivePickupType();
                    if (EQUIPPED_TOOL_OF_TERNARY_LE(candidate, active) != PICKUP_NONE
                        && EQUIPPED_TOOL_OF_TERNARY_LE(candidate, active) != PICKUP_WARPSTONE
                        && EQUIPPED_TOOL_OF_TERNARY_LE(candidate, active) != PICKUP_BOMB) {
                        b32 seekable = true;
                        if (candidate->GetPowerupType() == GRUNT_GHOST) {
                            seekable = false;
                        }
                        if (EQUIPPED_TOOL_OF_TERNARY_LE(candidate, active) == PICKUP_WARPSTONE) {
                            seekable = false;
                        }
                        if (seekable) {
                            CPoint tile = candidate->GetCurLocation();
                            tile.x -= GetCurLocation().x;
                            tile.y -= GetCurLocation().y;
                            i32 distance = abs(SQR(tile.x)) + abs(SQR(tile.y));
                            if (distance < best && distance <= SQR(m_defenderRadius)) {
                                best = distance;
                                bestUnit = unit;
                            }
                        }
                    }
                }
            }
            if (bestUnit != -1) {
                m_arrivalCell.x = bestUnit;
                CPoint targetTile = ScreenTile(g_gameReg->GetGruntMgr()->UnitAt(0, bestUnit));
                if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), 1, 0)) {
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                }
            }
            ResetDwell();
        }
    } else if (m_aiState == AISTATE_SEEK && static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
        CPoint targetTile = g_gameReg->GetGruntMgr()->UnitAt(0, m_arrivalCell.x)->GetCurLocation();
        MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), 1, 0);
        ResetDwell();
    }
    return true;
}
