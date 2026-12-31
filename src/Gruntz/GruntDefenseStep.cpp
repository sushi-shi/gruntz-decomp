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
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f2b20, 0x6e1)
i32 CGrunt::StepScrollGruntBehavior() {
    m_defenderPx = m_lastTilePx;
    CGrunt* occ;
    switch (m_aiState) {
        case AISTATE_ATTACK:
            if (m_inCombat == false) {
                m_aiState = AISTATE_CHASE;
                return 1;
            }
            occ = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (occ != NULL && GruntInRadius(occ->GetPlayerIndex(), occ->GetUnitIndex()) != 0
                && occ->IsEntranceCommitted() != false) {
                if (m_attackQueued != false) {
                    return 1;
                }
                if (m_attackWindupActive != false) {
                    return 1;
                }
                if (m_stamina < STAMINA_FULL) {
                    return 1;
                }
                if (IsWithinReach(
                        occ->GetSpriteObject()->m_screenX,
                        occ->GetSpriteObject()->m_screenY
                    ) != 0
                    && IsGruntAtSavedScreenPos(occ)) {
                    if (m_carriedToyType == PICKUP_SCROLL) {
                        g_gameReg->GetTriggerMgr()->UseToyAt(
                            m_playerIndex,
                            m_unitIndex,
                            occ->GetSpriteObject()->m_screenX,
                            occ->GetSpriteObject()->m_screenY
                        );
                        return 1;
                    }
                    ATTACK_GRUNT(occ);
                    return 1;
                }
            } else if (occ == NULL) {
                goto seek;
            }
            m_aiState = AISTATE_CHASE;
            PLAY_VOICE_IN_VIEW(0x366);
            return 1;

        case AISTATE_CHASE: {
            occ = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            CGrunt* g = m_triggerMgr->FindNearestEnemy(this);
            if (g != NULL && g != occ) {
                ResetToSeek();
                return 1;
            }
            if (occ == NULL || occ->IsEntranceCommitted() == false
                || GruntInRadius(occ->GetPlayerIndex(), occ->GetUnitIndex()) == 0) {
                goto seek;
            }
            RepathToward(occ);
            if (m_inCombat != false) {
                return 1;
            }
            if (m_stamina < STAMINA_FULL) {
                return 1;
            }
            if (IsWithinReach(occ->GetSpriteObject()->m_screenX, occ->GetSpriteObject()->m_screenY)
                == 0) {
                return 1;
            }
            if (m_carriedToyType == PICKUP_SCROLL) {
                g_gameReg->GetTriggerMgr()->UseToyAt(
                    m_playerIndex,
                    m_unitIndex,
                    occ->GetSpriteObject()->m_screenX,
                    occ->GetSpriteObject()->m_screenY
                );
                m_aiState = AISTATE_ATTACK;
                return 1;
            }
            if (IsGruntAtSavedScreenPos(occ)) {
                ATTACK_GRUNT(occ);
            }
            m_aiState = AISTATE_ATTACK;
            return 1;
        }

        case AISTATE_SEEK:
            occ = m_triggerMgr->FindNearestEnemy(this);
            if (occ != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                && IsGruntAtSavedScreenPos(occ)
                && IsWithinReach(
                       occ->GetSpriteObject()->m_screenX,
                       occ->GetSpriteObject()->m_screenY
                   ) != 0) {
                if (m_carriedToyType == PICKUP_SCROLL) {
                    g_gameReg->GetTriggerMgr()->UseToyAt(
                        m_playerIndex,
                        m_unitIndex,
                        occ->GetSpriteObject()->m_screenX,
                        occ->GetSpriteObject()->m_screenY
                    );
                    return 1;
                }
                if (!IsGruntAtSavedScreenPos(occ)) {
                    return 1;
                }
                ATTACK_GRUNT(occ);
                return 1;
            }
            if (occ != NULL && static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
                if (GruntInRadius(occ->GetPlayerIndex(), occ->GetUnitIndex()) != 0) {
                    Coord sp;
                    occ->GetScreenPos(&sp);
                    ScreenTile(&sp);
                    if (MoveToTile(sp.m_x, sp.m_y, 0, m_arrivalFlags, 1, 0) != 0) {
                        SET_GRUNT_ARRIVAL_TARGET(occ);
                        m_aiState = AISTATE_CHASE;
                        PLAY_VOICE_IF_VISIBLE(0x366);
                    }
                }
                m_dwell = 0;
                return 1;
            }
            if (m_idleVariantActive != false) {
                return 1;
            }
            if (m_hasExtent == false) {
                return 1;
            }
            if (static_cast<u32>(m_dwell) <= DWELL_STUCK_RESET_MS) {
                return 1;
            }
            if (IsArrivalRerollPending() != 0) {
                CWwdSpriteObject* h = m_object;
                SELECT_RANDOM_EXTENT_POINT_SEPARATE_BASE(h, baseX, spanX, baseY, spanY, outX, outY)
                if (outX < g_gameReg->GetTileGrid()->GetWidth()
                    && outY < g_gameReg->GetTileGrid()->GetHeight()) {
                    MoveToTile(outX, outY, 0, m_arrivalFlags, 1, 0);
                }
                i32 coordCount = CoordCount();
                if (coordCount != 0) {
                    i32 mx = Max(spanX, spanY);
                    if (coordCount > mx) {
                        SetEntrancePos(1, 1);
                    }
                }
            } else {
                ResetArrivalReroll();
            }
            m_dwell = 0;
            return 1;

        default:
            return 1;
    }
seek:
    m_aiState = AISTATE_SEEK;
    return 1;
}
