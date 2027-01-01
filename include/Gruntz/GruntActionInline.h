#ifndef GRUNTZ_GRUNTACTIONINLINE_H
#define GRUNTZ_GRUNTACTIONINLINE_H

#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/VoiceMgr.h>
#include <Wap32/TileGeometry.h>

#include <string.h>

#define GRUNT_IS_USING_TOY() (IsAnimationAct("G") || IsAnimationAct("L") || IsAnimationAct("P"))

#define COMPLETE_ACTIVE_PICKUP()                                                                   \
    (IsAnimationAct("J") && (RestorePreviousAppearance(), ApplyPendingPickup(), true))

#define SETTLE_ACTIVE_TUBE_MOVE() (IsAnimationAct("N") && (SettleTubeMove(), true))

#define TERMINATE_ACTIVE_BOMB_RUN(result)                                                          \
    (((result) = (GetAnimationActName() == "M"))                                                   \
     && (m_triggerMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1), true))

inline void ApplyGruntPalette(CGrunt* grunt, i32 colorIndex, b32 usingToy) {
    CShadeTable* table = g_gameReg->GruntPalettes()->GetShadeTable(colorIndex, usingToy);
    CSprite* sprite = grunt->GetSpriteObject();
    ShadeMode mode = sprite->GetShadeMode();
    SET_DRAW_FILL_SPLIT(grunt->GetSpriteObject(), sprite, mode, table);
}

inline void CGrunt::ClearWingz() {
    m_wingzEnabled = false;
    m_wingzTiming.Stop();
    HideWingzTimeSprite();
}

#define RESTORE_PREVIOUS_APPEARANCE()                                                              \
    do {                                                                                           \
        m_busy = false;                                                                            \
        if (::GetAnimationActName(m_previousAnimationActId) == "D") {                              \
            FinishCombat();                                                                        \
            m_tileMoveCommitted = false;                                                           \
            SET_ANIMATION_ACT("D");                                                                \
            SetAni(m_poseWalk, false);                                                             \
            SetImageSetByName(FacingData()->WalkName().GetBuffer(0));                              \
        } else {                                                                                   \
            SetIdle(true, false, false);                                                           \
        }                                                                                          \
    } while (0)

inline b32 CGrunt::ApplyPendingBrick() {
    if (m_pendingPickupType < PICKUP_BRICKZ_FIRST) {
        return false;
    }
    m_brickPickupType = m_pendingPickupType;
    m_pendingPickupType = PICKUP_INVALID;
    return true;
}

inline void CGrunt::ApplyPendingPickup() {
    PickupType mode = m_pendingPickupType;
    if (mode >= PICKUP_POWERUPZ_FIRST) {
        GiveItem(mode, 1, 0, 1);
        m_pendingPickupType = PICKUP_INVALID;
        m_helpMessageId = 0;
        return;
    }
    if (mode >= PICKUP_BRICKZ_FIRST) {
        ApplyPendingBrick();
        return;
    }
    if (mode >= PICKUP_TOYZ_FIRST) {
        SetCarriedToy(mode);
        return;
    }
    GiveItem(mode, 1, 0, 1);
    m_pendingPickupType = PICKUP_INVALID;
}

inline void CGrunt::SettleTubeMove() {
    Coord center = ScreenPos(m_object);
    Coord saved = LastTilePx();
    center.m_x = (center.m_x & ~TILE_MASK_PX) + TILE_HALF_PX;
    center.m_y = (center.m_y & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 redo = 1;
    if (center.m_x != saved.m_x || center.m_y != saved.m_y) {
        if (SnapBack(1)) {
            m_toobWaterMode = (m_toobWaterMode == false);
            redo = 0;
        }
    }
    SnapForward(1);
    if (redo) {
        SET_ANIMATION_ACT("D");
        SetToobWaterMode(m_toobWaterMode);
    }
}

inline void CGrunt::SettleKnockback() {
    SnapForward(1);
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
        g_gameReg->GetVoiceMgr()->StopVoice(m_object->GetObjectId());                              \
    }                                                                                              \
    GiveItem(m_savedToolType, 1, 0, defer);                                                        \
    {                                                                                              \
        i32 sortKey = m_object->m_screenY + 0x186a0;                                               \
        CSprite* object = m_object;                                                                \
        object->SetSortKey(sortKey);                                                               \
    }                                                                                              \
    HideToyTimeSprite();                                                                           \
    m_toyTime = 0;                                                                                 \
    StopVehicleLoopSound();

#endif // GRUNTZ_GRUNTACTIONINLINE_H
