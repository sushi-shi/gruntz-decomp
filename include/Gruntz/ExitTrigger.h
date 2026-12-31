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
    CExitTrigger(CGameObject* obj);

    RVA(0x00010870, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_EXITTRIGGER;
    }
    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE;

    virtual void FireActivation(i32 id) OVERRIDE;
    static CActReg m_stateMap;
    static void RegisterActs();
    i32 AdvanceAnim();

    CWarlord* m_warlordLogic;
    b32 m_active;
};

#endif // GRUNTZ_CEXITTRIGGER_H
