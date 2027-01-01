#ifndef GRUNTZ_CTILETRIGGERSWITCH_H
#define GRUNTZ_CTILETRIGGERSWITCH_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CTileTriggerSwitch : public CUserLogic, public CWapX {
public:
    RVA(0x00011030, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILETRIGGERSWITCH;
    }

public:
    RVA(0x00011050, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CTileTriggerSwitch() {}
    CTileTriggerSwitch(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 AdvanceAnim();
};

#endif // GRUNTZ_CTILETRIGGERSWITCH_H
