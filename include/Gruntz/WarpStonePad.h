#ifndef GRUNTZ_CWARPSTONEPAD_H
#define GRUNTZ_CWARPSTONEPAD_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CWarpStonePad : public CUserLogic, public CWapX {
public:
    RVA(0x00010f00, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WARPSTONEPAD;
    }

private:
    RVA(0x00010f20, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CWarpStonePad() {}
    CWarpStonePad(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 AdvanceAnim();
};

#endif // GRUNTZ_CWARPSTONEPAD_H
