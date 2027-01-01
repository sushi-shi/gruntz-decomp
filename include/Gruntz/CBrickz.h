#ifndef GRUNTZ_CBRICKZ_H
#define GRUNTZ_CBRICKZ_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CBrickz : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    CBrickz() {}
    CBrickz(CDynamic* obj);

    RVA(0x00011300, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BRICKZ;
    }
    RVA(0x00011320, 0x47)
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#endif // GRUNTZ_CBRICKZ_H
