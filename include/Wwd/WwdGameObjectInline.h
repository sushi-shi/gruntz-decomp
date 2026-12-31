#ifndef GRUNTZ_WWD_WWDGAMEOBJECTINLINE_H
#define GRUNTZ_WWD_WWDGAMEOBJECTINLINE_H

#include <DDrawMgr/LogicRecord.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wwd/WwdGameObjectFamily.h>

static inline BOOL NotifyLogicForEventCode(CGameObject* object, i32 eventCode) {
    CLogicRecord* record = object->GetLogicRecord();
    if (!record) {
        return FALSE;
    }
    i32 savedEventCode = record->m_eventCode;
    record->SetEventCode(eventCode);
    object->GetLogicRecord()->Dispatch(object);
    if (object->GetLogicRecord()->m_eventCode == eventCode) {
        object->GetLogicRecord()->SetEventCode(savedEventCode);
    }
    return TRUE;
}

static inline BOOL LookupLinkedObject(CMapPtrToPtr& map, i32 id, CWwdGameObject*& out) {
    out = NULL;
    return MapLookupById(map, id, out);
}

#endif // GRUNTZ_WWD_WWDGAMEOBJECTINLINE_H
