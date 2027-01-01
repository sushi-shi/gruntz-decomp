#ifndef GRUNTZ_CWAYPOINT_H
#define GRUNTZ_CWAYPOINT_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CWayPoint : public CUserLogic, public CWapX {
public:
    RVA(0x00010220, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WAYPOINT;
    }
    RVA(0x00010240, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)} CWayPoint() {}
    CWayPoint(CDynamic* obj);
};

#endif // GRUNTZ_CWAYPOINT_H
