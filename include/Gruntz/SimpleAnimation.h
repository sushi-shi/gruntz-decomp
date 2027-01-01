#ifndef GRUNTZ_CSIMPLEANIMATION_H
#define GRUNTZ_CSIMPLEANIMATION_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicFnTable.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CSimpleAnimation : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    RVA(0x0000f910, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SIMPLEANIMATION;
    }
    RVA(0x0000f930, 0x47)
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSimpleAnimation()
        : CUserLogic(CUserLogic::INLINE_BASE) {}
    CSimpleAnimation(CDynamic* obj);
    i32 Wait();

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
};

#endif // GRUNTZ_CSIMPLEANIMATION_H
