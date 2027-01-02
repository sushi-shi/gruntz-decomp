#ifndef GRUNTZ_GRUNTACTIONINLINE_H
#define GRUNTZ_GRUNTACTIONINLINE_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/VoiceMgr.h>
#include <Wap32/TileGeometry.h>

#include <string.h>

#define GRUNT_IS_USING_TOY() (IsAnimationAct("G") || IsAnimationAct("L") || IsAnimationAct("P"))

inline void ApplyGruntPalette(CGrunt* grunt, i32 colorIndex, b32 usingToy) {
    CShadeTable* table = g_pGruntzMgr->GruntPalettes()->GetShadeTable(colorIndex, usingToy);
    CSprite* sprite = grunt->GetSpriteObject();
    ShadeMode mode = sprite->GetShadeMode();
    SET_SHADE_OVERRIDE_SPLIT(grunt->GetSpriteObject(), sprite, mode, table);
}

#define RESTORE_PREVIOUS_APPEARANCE()                                                              \
    do {                                                                                           \
        m_busy = false;                                                                            \
        if (::GetAnimationActName(m_previousAnimationActId) == "D") {                              \
            FinishCombat();                                                                        \
            m_tileMoveCommitted = false;                                                           \
            SET_ANIMATION_ACT("D");                                                                \
            SetAni(m_poseWalk, false);                                                             \
            SetImageSetByName(FacingInfo()->WalkName().GetBuffer(0));                              \
        } else {                                                                                   \
            SetIdle(true, false, false);                                                           \
        }                                                                                          \
    } while (0)

#define RESTORE_TOOL_AFTER_TOY_USE(defer)                                                          \
    if (m_activePickupType == PICKUP_SCROLL) {                                                     \
        g_pGruntzMgr->GetVoiceMgr()->StopGruntTalking(m_object->GetObjectId());                    \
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
