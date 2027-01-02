#ifndef GRUNTZ_GRUNTZ_TOOBSPIKEZ_H
#define GRUNTZ_GRUNTZ_TOOBSPIKEZ_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

#define LOGIC_TOOBSPIKEZ 1048

class CToobSpikez : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    CToobSpikez() {}
    CToobSpikez(CDynamic* obj);

    i32 Idle();

    RVA(0x00012ba0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TOOBSPIKEZ;
    }
    RVA(0x00012bc0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
};

i32 ToobSpikez(CDynamic*);

#endif // GRUNTZ_GRUNTZ_TOOBSPIKEZ_H
