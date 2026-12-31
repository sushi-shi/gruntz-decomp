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
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntRandomPointMacros.h>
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
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f0130, 0x7c0)
i32 CGrunt::StepGauntletGruntBehavior() {
    if (IsAnimationAct("I")) {
        return 1;
    }
    this->m_defenderPx = this->m_lastTilePx;
    FIND_NEAREST_ENEMY_AT_TARGET(g, atTarget)

    b32 inCombat = this->m_inCombat;
    if (inCombat != false) {
        b32 attackQueued = this->m_attackQueued;
        if (attackQueued == false) {
            if (this->m_attackWindupActive != false) {
                return 1;
            }
            if (this->m_stamina >= STAMINA_FULL) {
                CGrunt* attacked = TryAttackRememberedTarget(1);
                if (attacked != NULL) {
                    return 1;
                }
                if (atTarget && g == NULL) {
                    return 1;
                }
                if (this->m_inCombat == false) {
                    return 1;
                }
                if (this->m_attackQueued != false) {
                    return 1;
                }
                this->m_busy = false;
                this->m_attackWindupActive = false;
                this->m_attackQueued = false;
                this->m_inCombat = false;
                ResetIdleAnimation(1, 0, 0);
                return 1;
            }
            if (atTarget) {
                return 1;
            }
            if (this->m_inCombat == false) {
                return 1;
            }
            if (this->m_attackQueued != false) {
                return 1;
            }
            this->m_busy = false;
            this->m_attackWindupActive = false;
            this->m_attackQueued = false;
            this->m_inCombat = false;
            ResetIdleAnimation(1, 0, 0);
            return 1;
        }
        this->m_attackQueued = false;
        return 1;
    }

    switch (this->m_aiState) {
        case AISTATE_SEEK: {
            if (g != NULL && this->m_inCombat == false && this->m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(g)
                && IsWithinReach(g->GetSpriteObject()->m_screenX, g->GetSpriteObject()->m_screenY)
                       != 0) {
                ATTACK_GRUNT(g);
                break;
            }
            if (g != NULL && static_cast<u32>(this->m_dwell) > 1000) {
                if (GruntInRadius(g->GetPlayerIndex(), g->GetUnitIndex()) != 0) {
                    Coord targetTile;
                    g->GetScreenTile(&targetTile);
                    if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 0, 0x20)) {
                        SetEntrancePos(1, 1);
                        Coord identity = {g->GetPlayerIndex(), g->GetUnitIndex()};
                        m_arrivalCell = identity;
                        this->m_aiState = AISTATE_CHASE;
                        PLAY_VOICE_IF_VISIBLE(0x366);
                    }
                }
                this->m_dwell = 0;
                break;
            }
            if (this->m_idleVariantActive == false && this->m_hasExtent != false
                && static_cast<u32>(this->m_dwell) > 3000) {
                if (IsArrivalRerollPending() != 0) {
                    CGameObject* base = m_object;
                    SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST(base, spanX, spanY, destination)
                    if (static_cast<u32>(destination.m_x) < g_gameReg->GetTileGrid()->GetWidth()
                        && static_cast<u32>(destination.m_y)
                               < g_gameReg->GetTileGrid()->GetHeight()) {
                        MoveToTile(destination.m_x, destination.m_y, 0, m_arrivalFlags, 1, 0);
                    }
                    i32 count = CoordCount();
                    if (count != 0 && count > Max(spanX, spanY)) {
                        SetEntrancePos(1, 1);
                    }
                } else {
                    ResetArrivalReroll();
                }
                this->m_dwell = 0;
            }
            break;
        }
        case AISTATE_CHASE: {
            CGrunt* slot = m_triggerMgr->UnitAt(this->m_arrivalCell.m_x, this->m_arrivalCell.m_y);
            CGrunt* found = m_triggerMgr->FindNearestEnemy(this);
            if (found == NULL || found == slot) {
                if (slot == NULL || slot->IsEntranceCommitted() == false
                    || GruntInRadius(slot->GetPlayerIndex(), slot->GetUnitIndex()) == 0) {
                    this->m_aiState = AISTATE_SEEK;
                } else {
                    MoveTo(
                        slot->m_lastTilePx.m_x,
                        slot->m_lastTilePx.m_y,
                        0,
                        this->m_arrivalFlags,
                        0,
                        0x20
                    );
                    if (this->m_inCombat == false && this->m_stamina >= STAMINA_FULL
                        && IsWithinReach(
                               slot->GetSpriteObject()->m_screenX,
                               slot->GetSpriteObject()->m_screenY
                           ) != 0
                        && IsGruntAtSavedScreenPos(slot)) {
                        ATTACK_GRUNT(slot);
                        this->m_aiState = AISTATE_ATTACK;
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
            CGrunt* slot = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (slot != NULL && GruntInRadius(slot->GetPlayerIndex(), slot->GetUnitIndex()) != 0
                && slot->IsEntranceCommitted() != false) {
                if (m_attackQueued != false || m_attackWindupActive != false
                    || m_stamina < STAMINA_FULL) {
                    break;
                }
                if (IsWithinReach(
                        slot->GetSpriteObject()->m_screenX,
                        slot->GetSpriteObject()->m_screenY
                    ) != 0
                    && IsGruntAtSavedScreenPos(slot)) {
                    ATTACK_GRUNT(slot);
                    break;
                }
            }
            if (slot != NULL) {
                m_aiState = AISTATE_CHASE;
                PLAY_VOICE_IN_VIEW(0x366);
            } else {
                m_aiState = AISTATE_SEEK;
            }
            break;
        }
    }

    if (!this->CoordsEmpty()) {

        Coord* cell = GetHeadCoord();

        BrickzCell& gc = g_gameReg->GetTileGrid()->CellAtUnchecked(cell->m_x, cell->m_y);
        if ((gc.m_flags & IDX(CELL_FLAG_BREAKABLE)) != 0) {
            SetEntrancePos(1, 1);
            if (!this->CoordsEmpty()) {
                this->RecycleCoords();
            }
            g_gameReg->GetTriggerMgr()->UseEquippedToolAt(
                m_playerIndex,
                m_unitIndex,
                cell->m_x * 0x20 + 0x10,
                cell->m_y * 0x20 + 0x10
            );
        }
    }
    return 1;
}
