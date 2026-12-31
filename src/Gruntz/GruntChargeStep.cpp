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
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ef6b0, 0x61d)
i32 CGrunt::StepDumbChaserBehavior() {
    m_defenderPx = m_lastTilePx;
    CGrunt* g = m_triggerMgr->FindNearestEnemy(this);
    b32 hitGate = false;
    if (g != NULL) {
        CGameObject* gp = g->GetSpriteObject();
        if (GRUNT_OBJECT_AT_SAVED_SCREEN_POS(gp, g)
            && IsWithinReach(gp->m_screenX, gp->m_screenY)) {
            hitGate = true;
        }
    }

    b32 inCombat = m_inCombat;
    if (inCombat != false) {
        b32 attackQueued = m_attackQueued;
        if (attackQueued == false) {
            if (m_attackWindupActive != false) {
                return 1;
            }
            if (m_stamina >= STAMINA_FULL) {
                if (TryAttackRememberedTarget(1) != NULL) {
                    return 1;
                }
                if (hitGate != false && g == NULL) {
                    return 1;
                }
                if (m_inCombat == false) {
                    return 1;
                }
                if (m_attackQueued != false) {
                    return 1;
                }
                RESET_GRUNT_COMBAT_STATE(this)
                return 1;
            }
            if (hitGate != false) {
                return 1;
            }
            if (m_inCombat == false) {
                return 1;
            }
            if (m_attackQueued != false) {
                return 1;
            }
            RESET_GRUNT_COMBAT_STATE(this)
            return 1;
        }
        m_attackQueued = false;
        return 1;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {

            if (g != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(g)
                && IsWithinReach(g->GetSpriteObject()->m_screenX, g->GetSpriteObject()->m_screenY)
                       != 0) {
                ATTACK_GRUNT(g);
                return 1;
            }
            if (g != NULL && static_cast<u32>(m_dwell) > 500) {
                if (GruntInRadius(g->GetPlayerIndex(), g->GetUnitIndex()) == 0) {
                    return 1;
                }
                if (MoveToTile(
                        g->GetSpriteObject()->m_screenX >> TILE_SHIFT_PX,
                        g->GetSpriteObject()->m_screenY >> TILE_SHIFT_PX,
                        0,
                        m_arrivalFlags,
                        1,
                        0
                    )
                    != 0) {
                    SET_GRUNT_ARRIVAL_TARGET(g);
                    m_aiState = AISTATE_CHASE;
                    PLAY_VOICE_IF_VISIBLE(0x366);
                }
                m_dwell = 0;
                return 1;
            }
            if (m_idleVariantActive == false && m_hasExtent != false
                && static_cast<u32>(m_dwell) > 3000) {
                CWwdSpriteObject* mp = m_object;
                SELECT_RANDOM_EXTENT_POINT(mp, baseX, spanX, baseY, spanY)
                if (static_cast<u32>(baseX) < static_cast<u32>(g_gameReg->GetTileGrid()->GetWidth())
                    && static_cast<u32>(baseY)
                           < static_cast<u32>(g_gameReg->GetTileGrid()->GetHeight())) {
                    MoveToTile(baseX, baseY, 0, m_arrivalFlags, 1, 0);
                }
                if (!CoordsEmpty()) {
                    spanX = Max(spanX, spanY);
                    if (CoordCount() > spanX) {
                        SetEntrancePos(1, 1);
                    }
                }
                m_dwell = 0;
            }
            break;
        }
        case AISTATE_CHASE: {

            CGrunt* t = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            CGrunt* cur = m_triggerMgr->FindNearestEnemy(this);
            if (cur != NULL && cur != t) {
                ResetToSeek();
                return 1;
            }
            if (t == NULL || t->IsEntranceCommitted() == false
                || GruntInRadius(t->GetPlayerIndex(), t->GetUnitIndex()) == 0) {
                m_aiState = AISTATE_SEEK;
                return 1;
            }
            RepathToward(t);
            if (m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsWithinReach(t->GetSpriteObject()->m_screenX, t->GetSpriteObject()->m_screenY)
                       != 0
                && IsGruntAtSavedScreenPos(t)) {
                ATTACK_GRUNT(t);
                m_aiState = AISTATE_ATTACK;
                return 1;
            }
            break;
        }
        case AISTATE_ATTACK: {

            if (m_inCombat != false) {
                CGrunt* t = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
                if (t == NULL || GruntInRadius(t->GetPlayerIndex(), t->GetUnitIndex()) == 0
                    || t->IsEntranceCommitted() == false) {
                    m_aiState = AISTATE_CHASE;
                    m_dwell = DWELL_REPATH_MS;
                    return 1;
                }
                if (m_attackQueued != false || m_attackWindupActive != false
                    || m_stamina < STAMINA_FULL) {
                    return 1;
                }
                if (IsWithinReach(t->GetSpriteObject()->m_screenX, t->GetSpriteObject()->m_screenY)
                        == 0
                    || !IsGruntAtSavedScreenPos(t)) {
                    m_aiState = AISTATE_CHASE;
                    m_dwell = DWELL_REPATH_MS;
                    return 1;
                }
                ATTACK_GRUNT(t);
                return 1;
            }
            m_aiState = AISTATE_CHASE;
            m_dwell = DWELL_REPATH_MS;
            return 1;
        }
    }
    return 1;
}
