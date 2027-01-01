#ifndef GRUNTZ_GRUNTSPRITEMACROS_H
#define GRUNTZ_GRUNTSPRITEMACROS_H

#include <Gruntz/GameLevel.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/VoiceMgr.h>
#include <Wwd/WwdGameObjectFlags.h>

#define HIDE_AND_CLEAR_GRUNT_SPRITE(sprite)                                                        \
    if (sprite) {                                                                                  \
        sprite->m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE);                               \
        sprite = NULL;                                                                             \
    }

inline void HideSprite(CSprite*& sprite) {
    if (sprite) {
        sprite->m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE);
        sprite = NULL;
    }
}

#define LOAD_POSE(dst, sfx)                                                                        \
    ((dst) = MapFind<CAni>(                                                                        \
         m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,                            \
         "GRUNTZ_" + m_animSetName + (sfx)                                                         \
     ))

#define DEATH_FRAME()                                                                              \
    (m_wwdObject->m_animationCursor.GetAnimation()->RecordAt(0)->GetFrameParameter())

// These call CGameLevel::PointInBounds; CGrunt::PlayVoiceInView expands ::PtInRect.
#define PLAY_VOICE_IF_VISIBLE(tag)                                                                 \
    do {                                                                                           \
        CGruntzMgr* _g = g_gameReg;                                                                \
        if (CGameLevel::PointInBounds(                                                             \
                _g->m_world->m_level->m_mainPlane->GetPlaneViewRect(),                             \
                m_object->m_screenX,                                                               \
                m_object->m_screenY                                                                \
            )) {                                                                                   \
            _g->GetVoiceMgr()->PlayVoice(this, (tag), -1, 0, -1, -1);                              \
        }                                                                                          \
    } while (0)

#define PLAY_GRUNT_CUE_IF_VISIBLE(cue)                                                             \
    do {                                                                                           \
        CGruntzMgr* _g = g_gameReg;                                                                \
        if (CGameLevel::PointInBounds(                                                             \
                _g->World()->m_level->m_mainPlane->GetPlaneViewRect(),                             \
                m_object->m_screenX,                                                               \
                m_object->m_screenY                                                                \
            )) {                                                                                   \
            _g->GetVoiceMgr()->PlayGruntVoice(this, (cue), -1, -1, -1);                            \
        }                                                                                          \
    } while (0)

inline void CGrunt::PlayVoiceInView(i32 tag) {
    CGruntzMgr* reg = g_gameReg;
    if (::PtInRect(
            reg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(),
            m_object->m_screenX,
            m_object->m_screenY
        )) {
        reg->GetVoiceMgr()->PlayVoice(this, tag, -1, 0, -1, -1);
    }
}

inline void CGrunt::PlayGruntVoiceInView(i32 cue) {
    CGruntzMgr* reg = g_gameReg;
    if (::PtInRect(
            reg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(),
            m_object->m_screenX,
            m_object->m_screenY
        )) {
        reg->GetVoiceMgr()->PlayGruntVoice(this, cue, -1, -1, -1);
    }
}

#define PICKUP(key, idv)                                                                           \
    do {                                                                                           \
        CAni* pickupAnimation =                                                                    \
            MapFind<CAni>(m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations, (key));   \
        m_pickupAnimation = pickupAnimation;                                                       \
        id = (idv);                                                                                \
    } while (0)

#endif // GRUNTZ_GRUNTSPRITEMACROS_H
