#ifndef GRUNTZ_TILETRIGGERTRANSITION_H
#define GRUNTZ_TILETRIGGERTRANSITION_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>

class CTileTriggerTransition : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00011730, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILETRIGGERTRANSITION;
    }

    CTileTriggerTransition() {}
    CTileTriggerTransition(CDynamic* obj);

    RVA(0x00011750, 0x47)
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    b32 Init(const char* imageSetName, const char* animationName);
    i32 Idle();
};

#endif // GRUNTZ_TILETRIGGERTRANSITION_H
