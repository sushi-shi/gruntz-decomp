#ifndef GRUNTZ_CGUARDPOINT_H
#define GRUNTZ_CGUARDPOINT_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CGuardPoint : public CUserLogic, public CWapX {
public:
    CGuardPoint() {}
    CGuardPoint(CDynamic* obj);

    RVA(0x00010350, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GUARDPOINT;
    }
    RVA(0x00010370, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#endif // GRUNTZ_CGUARDPOINT_H
