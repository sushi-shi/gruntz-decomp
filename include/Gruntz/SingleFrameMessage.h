#ifndef GRUNTZ_CSINGLEFRAMEMESSAGE_H
#define GRUNTZ_CSINGLEFRAMEMESSAGE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CSingleFrameMessage : public CUserLogic, public CWapX {
public:
    RVA(0x0000f580, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SINGLEFRAMEMESSAGE;
    }
    RVA(0x0000f5a0, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSingleFrameMessage()
        : CUserLogic(CUserLogic::INLINE_BASE) {}
    CSingleFrameMessage(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();

    i32 AdvanceAnim();
};

#endif // GRUNTZ_CSINGLEFRAMEMESSAGE_H
