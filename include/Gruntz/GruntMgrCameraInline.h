#ifndef GRUNTZ_GRUNTMGRCAMERAINLINE_H
#define GRUNTZ_GRUNTMGRCAMERAINLINE_H

#include <Gruntz/GruntMgr.h>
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
