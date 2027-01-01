#ifndef GRUNTZ_CCHECKPOINTTRIGGER_H
#define GRUNTZ_CCHECKPOINTTRIGGER_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

GZ_ENUM_CONST_BEGIN(CheckpointTriggerLimits)
    CHECKPOINT_SWITCH_MAX = 15
GZ_ENUM_CONST_END(CheckpointTriggerLimits)

class CCheckpointTrigger : public CUserLogic, public CWapX {
public:
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;
    RVA(0x00011430, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_CHECKPOINTTRIGGER;
    }

    CCheckpointTrigger() {}
    CCheckpointTrigger(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Unset();
    i32 Set();

    i32 m_switchKeys[CHECKPOINT_SWITCH_MAX];
    i32 m_switchCount;
};

#endif // GRUNTZ_CCHECKPOINTTRIGGER_H
