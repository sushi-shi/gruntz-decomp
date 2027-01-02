#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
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
#include <Lith/BDefs.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ztools.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f71c0, 0x721)
b32 CGrunt::UpdateToolThief() {
    m_defenderPx = m_tilePx;
    if (!CoordsEmpty()
        && g_pGruntzMgr->GetGruntMgr()->UnitAt(IDX(PLAYER_SLOT_0), m_arrivalCell.x) == NULL) {
        DeletePathList();
        m_arrivalCell.x = 0;
    }

    if (GetEquippedToolType() == PICKUP_NONE && m_arrivalCell.x >= 0
        && m_arrivalCell.x < TM_UNITS_PER_PLAYER) {
        CGrunt* target = g_pGruntzMgr->GetGruntMgr()->UnitAt(IDX(PLAYER_SLOT_0), m_arrivalCell.x);
        if (target != NULL && target->IsEntranceCommitted() != false) {
            i32 dx = abs(target->GetCurLocation().x - GetCurLocation().x);
            i32 dy = abs(target->GetCurLocation().y - GetCurLocation().y);
            if (dx <= 1 && dy <= 1) {
                PickupType tool = target->GetEquippedToolType();
                // Retail bug: a victim that has lost its tool on the way is not left out as it is
                // in the search below. The thief takes nothing, believes that it has stolen and
                // never looks for another one.
                if (tool != PICKUP_WARPSTONE && tool != PICKUP_BOMB) {
                    GiveItem(tool, true, 0, false);
                    target->GiveItem(PICKUP_NONE, true, 0, false);
                    m_aiState = AISTATE_COOLDOWN;
                    DeletePathList();
                    return true;
                }
            }
        } else {
            DeletePathList();
            m_arrivalCell.x = TM_UNIT_NONE;
            return true;
        }
    }

    if (GetEquippedToolType() != PICKUP_NONE) {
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

        m_defenderPx = m_tilePx;
        if (enemy != NULL
            && IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
            if (m_inCombat == false && m_stamina >= STAMINA_FULL && enemy->IsAtSavedScreenPos()
                && IsPtInToolAA(
                    enemy->GetSpriteObject()->m_screenX,
                    enemy->GetSpriteObject()->m_screenY
                )) {
                ATTACK_GRUNT(enemy);
            }
            if (static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
                CPoint targetTile = enemy->GetScreenTile();
                if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0)) {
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
            i32 bestUnit = TM_UNIT_NONE;
            for (i32 unit = 0; unit < TM_UNITS_PER_PLAYER; unit++) {
                CGrunt* candidate = g_pGruntzMgr->GetGruntMgr()->UnitAt(IDX(PLAYER_SLOT_0), unit);
                if (candidate != NULL && candidate->IsEntranceCommitted() != false) {
                    PickupType active = candidate->GetActivePickupType();
                    if (ACTIVE_OR_SAVED_TOOL_OF(candidate, active) != PICKUP_NONE
                        && ACTIVE_OR_SAVED_TOOL_OF(candidate, active) != PICKUP_WARPSTONE
                        && ACTIVE_OR_SAVED_TOOL_OF(candidate, active) != PICKUP_BOMB) {
                        b32 seekable = true;
                        if (candidate->GetPowerupType() == PICKUP_GHOST) {
                            seekable = false;
                        }
                        if (ACTIVE_OR_SAVED_TOOL_OF(candidate, active) == PICKUP_WARPSTONE) {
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
            if (bestUnit != TM_UNIT_NONE) {
                m_arrivalCell.x = bestUnit;
                CPoint targetTile = ScreenTile(g_pGruntzMgr->GetGruntMgr()
                                                   ->UnitAt(IDX(PLAYER_SLOT_0), bestUnit)
                                                   ->GetSpriteObject());
                if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0)) {
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                }
            }
            ResetDwell();
        }
    } else if (m_aiState == AISTATE_SEEK && static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
        CPoint targetTile = g_pGruntzMgr->GetGruntMgr()
                                ->UnitAt(IDX(PLAYER_SLOT_0), m_arrivalCell.x)
                                ->GetCurLocation();
        MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0);
        ResetDwell();
    }
    return true;
}
