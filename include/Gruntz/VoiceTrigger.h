#ifndef GRUNTZ_CVOICETRIGGER_H
#define GRUNTZ_CVOICETRIGGER_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CVoiceTrigger : public CUserLogic, public CWapX {
public:
    CVoiceTrigger();
    CVoiceTrigger(CDynamic* obj);

    RVA(0x000134e0, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    RVA(0x00013550, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_VOICETRIGGER;
    }
    virtual void ProcessState(u32 actionId) OVERRIDE;
    static void BuildStateMap();

    i32 Tick();
};

#endif // GRUNTZ_CVOICETRIGGER_H
