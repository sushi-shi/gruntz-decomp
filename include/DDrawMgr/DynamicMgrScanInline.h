#ifndef GRUNTZ_DYNAMICMGRSCANINLINE_H
#define GRUNTZ_DYNAMICMGRSCANINLINE_H

#include <DDrawMgr/DynamicMgr.h>
#include <Wwd/WwdGameObjectFamily.h>

RVA(0x00031250, 0x33)
inline CDynamic* CDynamicMgr::NextSpriteChild() {
    if (m_spriteScanCursor == NULL) {
        return NULL;
    }
    CDynamic* object = NextChild(m_spriteScanCursor);
    if (object->GetClassId() == CLASSID_WWD_SPRITE_OBJECT) {
        return object;
    }
    return NextSpriteChild();
}

inline CDynamic* CDynamicMgr::FirstSpriteChild() {
    m_spriteScanCursor = m_list.GetHeadPosition();
    return NextSpriteChild();
}

#endif // GRUNTZ_DYNAMICMGRSCANINLINE_H
