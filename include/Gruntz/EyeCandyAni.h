#ifndef GRUNTZ_CEYECANDYANI_H
#define GRUNTZ_CEYECANDYANI_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CEyeCandyAni : public CUserLogic, public CWapX {
public:
    CEyeCandyAni() {}
    CEyeCandyAni(CDynamic* obj);

    RVA(0x0000ff00, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_EYECANDYANI;
    }
    RVA(0x0000ff20, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();

    i32 AdvanceAnim();
};

#endif // GRUNTZ_CEYECANDYANI_H
