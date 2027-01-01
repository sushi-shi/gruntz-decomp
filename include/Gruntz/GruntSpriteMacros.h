#ifndef GRUNTZ_GRUNTSPRITEMACROS_H
#define GRUNTZ_GRUNTSPRITEMACROS_H

#include <Gruntz/GameLevel.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/VoiceMgr.h>
#include <Wwd/WwdGameObjectFlags.h>

#define LOAD_POSE(dst, sfx) ((dst) = FindAnimation("GRUNTZ_" + m_animSetName + (sfx)))

#define DEATH_FRAME()                                                                              \
    (m_wwdObject->m_animationCursor.GetAnimation()->RecordAt(0)->GetFrameParameter())

inline void CGrunt::HideHealthSprite() {
    if (m_healthSprite != NULL) {
        m_healthSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_healthSprite = NULL;
    }
}

inline void CGrunt::HideStaminaSprite() {
    if (m_staminaSprite != NULL) {
        m_staminaSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_staminaSprite = NULL;
    }
}

inline void CGrunt::HideToySprite() {
    if (m_toySprite != NULL) {
        m_toySprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toySprite = NULL;
    }
}

inline void CGrunt::HideToyTimeSprite() {
    if (m_toyTimeSprite != NULL) {
        m_toyTimeSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toyTimeSprite = NULL;
    }
}

inline void CGrunt::HideWingzTimeSprite() {
    if (m_wingzTimeSprite != NULL) {
        m_wingzTimeSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_wingzTimeSprite = NULL;
    }
}

inline void CGrunt::HidePowerupSprite() {
    if (m_powerupSprite != NULL) {
        m_powerupSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_powerupSprite = NULL;
    }
}

inline void CGrunt::HideSelectedSprite() {
    if (m_selectedSprite != NULL) {
        m_selectedSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_selectedSprite = NULL;
    }
}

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
