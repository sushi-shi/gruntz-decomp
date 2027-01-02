#ifndef GRUNTZ_CVOICETRIGGER_H
#define GRUNTZ_CVOICETRIGGER_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

#define LOGIC_VOICETRIGGER 1067

class CVoiceTrigger : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00013470, 0x4b)
    CVoiceTrigger() {}
    CVoiceTrigger(CDynamic* obj);

    RVA(0x000134e0, 0x47)
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    RVA(0x00013550, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_VOICETRIGGER;
    }
    virtual void ProcessState(u32 actionId) OVERRIDE;
    static void BuildStateMap();

    i32 Idle();
};

i32 VoiceTrigger(CDynamic*);

#endif // GRUNTZ_CVOICETRIGGER_H
