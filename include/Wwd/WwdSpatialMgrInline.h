#ifndef GRUNTZ_WWD_WWDSPATIALMGRINLINE_H
#define GRUNTZ_WWD_WWDSPATIALMGRINLINE_H

#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Gruntz/WwdGameObject.h>
#include <Gruntz/WwdGrid.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdSpatialMgr.h>

inline i32 CWwdSpatialMgr::DeactivateIfOutside(
    CWwdGrid* grid,
    const RECT& bounds,
    i32 x,
    i32 y,
    POSITION pos,
    CDynamic* obj,
    WwdRegion* region,
    WwdGameObjectFlags flags
) {
    if (x >= bounds.left && y >= bounds.top && x <= bounds.right && y <= bounds.bottom) {
        return 0;
    }
    if (HAS(flags, WWD_GAME_OBJECT_FLAG_DELETE_ON_DEACTIVATE)) {
        if (HAS(flags, WWD_GAME_OBJECT_FLAG_DISPATCH_OBJECT_REMOVED)) {
            CLogic* record = obj->GetLogicRecord();
            record->SetLogicEvent(ACT_OBJECT_REMOVED);
            record->Dispatch(obj);
        }
        m_activeGroup->UnregisterObjectAt(pos, obj);
        delete obj;
    } else {
        if (HAS(flags, WWD_GAME_OBJECT_FLAG_DISPATCH_LEAVE_ACTIVE_REGION)) {
            CLogic* record = obj->GetLogicRecord();
            i32 saved = record->EventCode();
            record->SetLogicEvent(ACT_LEAVE_ACTIVE_REGION);
            record->Dispatch(obj);
            if (record->LogicEvent() == ACT_LEAVE_ACTIVE_REGION) {
                record->SetEventCode(saved);
            }
        }
        m_activeGroup->DeactivateObjectAt(pos, region->m_object);
        grid->Add(region);
    }
    return 1;
}

#endif // GRUNTZ_WWD_WWDSPATIALMGRINLINE_H
