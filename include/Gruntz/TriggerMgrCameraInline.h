#ifndef GRUNTZ_TRIGGERMGRCAMERAINLINE_H
#define GRUNTZ_TRIGGERMGRCAMERAINLINE_H

#include <Gruntz/TriggerMgr.h>
#include <Wwd/WwdGameObjectFamily.h>

inline void CGruntMgr::ClearCameraSprite() {
    if (m_cameraSprite != NULL) {
        m_cameraSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_cameraSprite = NULL;
    }
}

inline void CGruntMgr::StopCameraTracking() {
    ClearCameraSprite();
    m_cameraTrackingActive = false;
}

#endif
