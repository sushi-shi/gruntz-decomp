#ifndef GRUNTZ_CSTATUSBARSPRITE_H
#define GRUNTZ_CSTATUSBARSPRITE_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CStatusBarSprite : public CUserLogic, public CWapX {
public:
    RVA(0x00011ac0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_STATUSBARSPRITE;
    }
    RVA(0x00011ae0, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CStatusBarSprite() {}
    CStatusBarSprite(CDynamic* obj);
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 AdvanceAnim();
};

#endif // GRUNTZ_CSTATUSBARSPRITE_H
