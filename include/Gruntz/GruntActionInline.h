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
     && (m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1), true))

inline void ApplyGruntPalette(CGrunt* grunt, i32 colorIndex, b32 usingToy) {
    CShadeTable* table = g_gameReg->GruntPalettes()->GetShadeTable(colorIndex, usingToy);
    CSprite* sprite = grunt->GetSpriteObject();
    ShadeMode mode = sprite->GetShadeMode();
    SET_DRAW_FILL_SPLIT(grunt->GetSpriteObject(), sprite, mode, table);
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

#define RESTORE_TOOL_AFTER_TOY_USE(defer)                                                          \
    if (m_activePickupType == PICKUP_SCROLL) {                                                     \
        g_gameReg->GetVoiceMgr()->StopGruntTalking(m_object->GetObjectId());                       \
    }                                                                                              \
    GiveItem(m_savedToolType, 1, 0, defer);                                                        \
    {                                                                                              \
        i32 sortKey = m_object->m_screenY + 0x186a0;                                               \
        CSprite* object = m_object;                                                                \
        object->SetSortKey(sortKey);                                                               \
    }                                                                                              \
    HideToyTimeSprite();                                                                           \
    m_toyTime = 0;                                                                                 \
    StopLoopingToySound();

#endif // GRUNTZ_GRUNTACTIONINLINE_H
