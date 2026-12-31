#ifndef GRUNTZ_CWAYPOINT_H
#define GRUNTZ_CWAYPOINT_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CWayPoint : public CUserLogic, public CWapX {
public:
    RVA(0x00010220, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_WAYPOINT;
    }
    RVA(0x00010240, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)} CWayPoint() {}
    CWayPoint(CGameObject* obj);
};

#endif // GRUNTZ_CWAYPOINT_H
