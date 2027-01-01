#ifndef GRUNTZ_GRUNTSPRITEMACROS_H
#define GRUNTZ_GRUNTSPRITEMACROS_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WorldMgr.h>
#include <Wwd/WwdGameObjectFlags.h>

#define LOAD_POSE(dst, sfx) ((dst) = FindAnimation("GRUNTZ_" + m_animSetName + (sfx)))

#define DEATH_FRAME()                                                                              \
    (m_wwdObject->m_animationCursor.GetAnimation()->RecordAt(0)->GetFrameParameter())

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
        CAni* pickupAnimation = FindAnimation((key));                                              \
        m_pickupAnimation = pickupAnimation;                                                       \
        id = (idv);                                                                                \
    } while (0)

#endif // GRUNTZ_GRUNTSPRITEMACROS_H
