#ifndef GRUNTZ_GRUNTZ_GRUNTVOICEINLINE_H
#define GRUNTZ_GRUNTZ_GRUNTVOICEINLINE_H

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntVoice.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/UserLogic.h>
#include <Image/CImage.h>
#include <Utils/MapTyped.h>
#include <Wwd/WwdGameObjectFamily.h>

inline b32 CGruntVoice::PositionIndicatorAtLogicObject() {
    CDynamic* resolved = LookupSpriteObjectById(
        g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById,
        m_sourceObjectId
    );
    if (resolved == NULL) {
        return false;
    }
    CUserLogic* logic = resolved->GetLogicRecord()->UserLogic();
    if (logic == NULL) {
        return false;
    }
    m_object->Show();
    m_object->SetScreenX(logic->GetSpriteObject()->m_screenX);
    m_object->SetScreenY(logic->GetSpriteObject()->m_screenY - 0x32);
    return true;
}

inline b32 CGruntVoice::PositionIndicatorAtSourceObject() {
    CDynamic* resolved = LookupSpriteObjectById(
        g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById,
        m_sourceObjectId
    );

    if (resolved != NULL) {
        m_object->Show();
        i32 dx = 0, dy = 0;
        CImage* layer = static_cast<CSprite*>(resolved)->GetFrameImage();
        if (layer != NULL) {
            dx = layer->m_originX;
            dy = layer->m_originY;
        }
        m_object->SetScreenX(resolved->m_screenX + dx);
        m_object->SetScreenY(resolved->m_screenY + dy - 0x32);
        return true;
    }
    return false;
}

#endif // GRUNTZ_GRUNTZ_GRUNTVOICEINLINE_H
