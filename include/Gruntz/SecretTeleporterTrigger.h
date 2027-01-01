#ifndef GRUNTZ_CSECRETTELEPORTERTRIGGER_H
#define GRUNTZ_CSECRETTELEPORTERTRIGGER_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CSecretTeleporterTrigger : public CUserLogic, public CWapX {
public:
    RVA(0x000109f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SECRETTELEPORTERTRIGGER;
    }
    RVA(0x00010a10, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSecretTeleporterTrigger() {}
    CSecretTeleporterTrigger(CDynamic* obj);

    static void BuildStateMap();

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 Idle();
};

#endif // GRUNTZ_CSECRETTELEPORTERTRIGGER_H
