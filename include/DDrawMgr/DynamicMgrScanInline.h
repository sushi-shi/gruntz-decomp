#ifndef GRUNTZ_DYNAMICMGRSCANINLINE_H
#define GRUNTZ_DYNAMICMGRSCANINLINE_H

#include <DDrawMgr/DynamicMgr.h>
#include <Wap/Dynamic.h>

RVA(0x00031250, 0x33)
inline CSprite* CDynamicMgr::GetNextSprite() {
    if (m_spriteScanCursor == NULL) {
        return NULL;
    }
    CDynamic* object = GetNextObject(m_spriteScanCursor);
    if (object->GetType() == CLASSID_WWD_SPRITE_OBJECT) {
        return static_cast<CSprite*>(object);
    }
    return GetNextSprite();
}

inline CSprite* CDynamicMgr::GetFirstSprite() {
    m_spriteScanCursor = m_list.GetHeadPosition();
    return GetNextSprite();
}

#endif // GRUNTZ_DYNAMICMGRSCANINLINE_H
