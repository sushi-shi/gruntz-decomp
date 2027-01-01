#ifndef GRUNTZ_CEXITTRIGGER_H
#define GRUNTZ_CEXITTRIGGER_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CWarlord;

class CExitTrigger : public CUserLogic, public CWapX {
public:
    CExitTrigger() {}
    CExitTrigger(CDynamic* obj);

    RVA(0x00010870, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_EXITTRIGGER;
    }
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    static void BuildStateMap();
    i32 AdvanceAnim();

    CWarlord* m_warlordLogic;
    b32 m_active;
};

#endif // GRUNTZ_CEXITTRIGGER_H
