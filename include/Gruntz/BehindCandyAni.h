#ifndef GRUNTZ_CBEHINDCANDYANI_H
#define GRUNTZ_CBEHINDCANDYANI_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CBehindCandyAni : public CUserLogic, public CWapX {
public:
    CBehindCandyAni() : CUserLogic(CUserLogic::INLINE_BASE) {}
    CBehindCandyAni(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();
    i32 AdvanceAnim();

    RVA(0x00010030, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BEHINDCANDYANI;
    }
    RVA(0x00010050, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#endif // GRUNTZ_CBEHINDCANDYANI_H
