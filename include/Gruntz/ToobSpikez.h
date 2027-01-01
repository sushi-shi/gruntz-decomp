#ifndef GRUNTZ_CTOOBSPIKEZ_H
#define GRUNTZ_CTOOBSPIKEZ_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CToobSpikez : public CUserLogic, public CWapX {
public:
    CToobSpikez() {}
    CToobSpikez(CDynamic* obj);

    i32 AdvanceAnim();

    RVA(0x00012ba0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TOOBSPIKEZ;
    }
    RVA(0x00012bc0, 0x47)
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
};

#endif // GRUNTZ_CTOOBSPIKEZ_H
