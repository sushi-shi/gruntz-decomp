#ifndef GRUNTZ_CGUARDPOINT_H
#define GRUNTZ_CGUARDPOINT_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CGuardPoint : public CUserLogic, public CWapX {
public:
    RVA(0x00010350, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_GUARDPOINT;
    }
    RVA(0x00010370, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)} CGuardPoint() {
    }
    CGuardPoint(CGameObject* obj);
};

#endif // GRUNTZ_CGUARDPOINT_H
