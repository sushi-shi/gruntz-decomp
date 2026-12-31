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
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPuddle.h>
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
#include <Lith/BDefs.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// @early-stop
RVA(0x000f71c0, 0x721)
b32 CGrunt::StepToolThiefBehavior() {
    m_defenderPx = m_lastTilePx;
    if (!CoordsEmpty() && g_gameReg->GetTriggerMgr()->UnitAt(0, m_arrivalCell.m_x) == NULL) {
        RecycleCoords();
        m_arrivalCell.m_x = 0;
    }

    if (GetEquippedToolType() == PICKUP_NONE && m_arrivalCell.m_x >= 0
        && m_arrivalCell.m_x < TM_UNITS_PER_PLAYER) {
        CGrunt* target = g_gameReg->GetTriggerMgr()->UnitAt(0, m_arrivalCell.m_x);
        if (target != NULL && target->IsEntranceCommitted() != false) {
            i32 dx = abs(target->ScanCell().m_x - ScanCell().m_x);
            i32 dy = abs(target->ScanCell().m_y - ScanCell().m_y);
            if (dx <= 1 && dy <= 1) {
                PickupType tool = target->GetEquippedToolType();
                if (tool != PICKUP_WARPSTONE && tool != PICKUP_BOMB) {
                    ApplyPickup(tool, 1, 0, 0);
                    target->ApplyPickup(PICKUP_NONE, 1, 0, 0);
                    m_aiState = AISTATE_COOLDOWN;
                    RecycleCoords();
                    return true;
                }
            }
        } else {
            RecycleCoords();
            m_arrivalCell.m_x = -1;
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
                    if (m_inCombat == false) {
                        return true;
                    }
                    if (m_attackQueued != false) {
                        return true;
                    }
                    RESET_GRUNT_COMBAT_STATE(this)
                    return true;
                }
                if (atTarget) {
                    return true;
                }
                if (m_inCombat == false) {
                    return true;
                }
                if (m_attackQueued != false) {
                    return true;
                }
                RESET_GRUNT_COMBAT_STATE(this)
                return true;
            }
            m_attackQueued = false;
            return true;
        }

        m_defenderPx = m_lastTilePx;
        if (enemy != NULL && GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
            if (m_inCombat == false && m_stamina >= STAMINA_FULL && IsGruntAtSavedScreenPos(enemy)
                && IsWithinReach(
                    enemy->GetSpriteObject()->m_screenX,
                    enemy->GetSpriteObject()->m_screenY
                )) {
                ATTACK_GRUNT(enemy);
            }
            if (static_cast<u32>(m_dwell) > DWELL_REPATH_MS) {
                Coord targetTile = ScreenTile(enemy);
                if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0)) {
                    if (m_blockedVoicePending != false) {
                        PLAY_VOICE_IF_VISIBLE(VOICE_ENEMYDETECT);
                        m_blockedVoicePending = false;
                    }
                    m_dwell = 0;
                }
            }
        } else {
            m_blockedVoicePending = false;
        }
    } else if (CoordsEmpty()) {
        if (m_aiState == AISTATE_SEEK) {
            i32 best = INT_MAX;
            i32 bestUnit = -1;
            for (i32 unit = 0; unit < TM_UNITS_PER_PLAYER; unit++) {
                CGrunt* candidate = g_gameReg->GetTriggerMgr()->UnitAt(0, unit);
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
                            Coord candidateTile = {
                                candidate->GetScreenTileX(),
                                candidate->GetScreenTileY()
                            };
                            i32 dx = candidateTile.m_x - GetScreenTileX();
                            i32 dy = candidateTile.m_y - GetScreenTileY();
                            i32 distance = abs(SQR(dx)) + abs(SQR(dy));
                            if (distance < best && distance <= SQR(m_defenderRadius)) {
                                best = distance;
                                bestUnit = unit;
                            }
                        }
                    }
                }
            }
            if (bestUnit != -1) {
                m_arrivalCell.m_x = bestUnit;
                Coord targetTile = ScreenTile(g_gameReg->GetTriggerMgr()->UnitAt(0, bestUnit));
                if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0)) {
                    PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
                }
            }
            m_dwell = 0;
        }
    } else if (m_aiState == AISTATE_SEEK && static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
        Coord targetTile = ScreenTile(g_gameReg->GetTriggerMgr()->UnitAt(0, m_arrivalCell.m_x));
        MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0);
        m_dwell = 0;
    }
    return true;
}
