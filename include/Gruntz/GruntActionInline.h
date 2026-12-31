#ifndef GRUNTZ_GRUNTACTIONINLINE_H
#define GRUNTZ_GRUNTACTIONINLINE_H

#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/VoiceManager.h>
#include <Wap32/TileGeometry.h>

#include <string.h>

#define GRUNT_IS_USING_TOY() (IsAnimationAct("G") || IsAnimationAct("L") || IsAnimationAct("P"))

#define COMPLETE_ACTIVE_PICKUP()                                                                   \
    (IsAnimationAct("J") && (RestorePreviousAppearance(), ApplyPendingPickup(), true))

#define SETTLE_ACTIVE_TUBE_MOVE() (IsAnimationAct("N") && (SettleTubeMove(), true))

#define TERMINATE_ACTIVE_BOMB_RUN(result)                                                          \
    (((result) = (GetAnimationActName() == "M"))                                                   \
     && (m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1), true))

inline void ApplyGruntPalette(CGrunt* grunt, i32 colorIndex, b32 usingToy) {
    CShadeTable* table = g_gameReg->GruntPalettes()->GetShadeTable(colorIndex, usingToy);
    CWwdSpriteObject* sprite = grunt->GetSpriteObject();
    ShadeMode mode = sprite->GetShadeMode();
    SET_DRAW_FILL_SPLIT(grunt->GetSpriteObject(), sprite, mode, table);
}

inline void CGrunt::ClearWingz() {
    m_wingzEnabled = false;
    m_wingzTiming.m_interval = 0;
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
}

inline void CGrunt::RestorePreviousAppearance() {
    m_busy = false;
    bool previousWasWalk = (::GetAnimationActName(m_previousAnimationActId) == "D");
    if (previousWasWalk) {
        if (m_inCombat != false && m_attackQueued == false) {
            RESET_GRUNT_COMBAT_STATE(this)
        }
        m_tileMoveCommitted = false;
        SET_ANIMATION_ACT("D");
        SwitchAnimation(m_poseWalk);
        char* name = FacingData()->WalkName().GetBuffer(0);
        SetImageSetByName(name);
    } else {
        ResetIdleAnimation(1, 0, 0);
    }
}

inline void CGrunt::ApplyPendingPickup() {
    PickupType mode = m_pendingPickupType;
    if (mode >= PICKUP_POWERUPZ_FIRST) {
        ApplyPickup(mode, 1, 0, 1);
        m_pendingPickupType = PICKUP_INVALID;
        m_helpMessageId = 0;
        return;
    }
    if (mode >= PICKUP_BRICKZ_FIRST) {
        m_brickPickupType = mode;
        m_pendingPickupType = PICKUP_INVALID;
        return;
    }
    if (mode >= PICKUP_TOYZ_FIRST) {
        SetCarriedToy(mode);
        return;
    }
    ApplyPickup(mode, 1, 0, 1);
    m_pendingPickupType = PICKUP_INVALID;
}

inline void CGrunt::SettleTubeMove() {
    CWwdSpriteObject* object = m_object;
    Coord saved = LastTilePx();
    DECLARE_SNAPPED_SCREEN_PIXEL_PAIR(object, pixelX, pixelY)
    i32 redo = 1;
    if (PIXEL_PAIR_NOT_AT_POSITION(pixelX, pixelY, saved.m_x, saved.m_y)) {
        if (IsDropReady(1)) {
            m_toobWaterMode = (m_toobWaterMode == false);
            redo = 0;
        }
    }
    SnapToLastTile(1);
    if (redo) {
        SET_ANIMATION_ACT("D");
        SetToobWaterMode(m_toobWaterMode);
    }
}

inline void CGrunt::SettleKnockback() {
    SnapToLastTile(1);
    m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
}

inline bool CGrunt::SettleActiveKnockback() {
    if (!IsAnimationAct("O")) {
        return false;
    }
    SettleKnockback();
    return true;
}

#define RESTORE_TOOL_AFTER_TOY_USE(defer)                                                          \
    if (m_activePickupType == PICKUP_SCROLL) {                                                     \
        g_gameReg->VoiceMgr()->StopVoice(m_object->GetObjectId());                                 \
    }                                                                                              \
    ApplyPickup(m_savedToolType, 1, 0, defer);                                                     \
    {                                                                                              \
        i32 sortKey = m_object->m_screenY + 0x186a0;                                               \
        CWwdSpriteObject* object = m_object;                                                       \
        object->SetSortKey(sortKey);                                                               \
    }                                                                                              \
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)                                                   \
    m_toyTime = 0;                                                                                 \
    StopVehicleLoopSound();

#endif // GRUNTZ_GRUNTACTIONINLINE_H
