#ifndef GRUNTZ_CCURSORSNAPSPRITE_H
#define GRUNTZ_CCURSORSNAPSPRITE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CCursorSnapSprite : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    RVA(0x00011860, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_CURSORSNAPSPRITE;
    }
    RVA(0x00011880, 0x47)
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CCursorSnapSprite() {}
    CCursorSnapSprite(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    i32 Idle();
};

#endif // GRUNTZ_CCURSORSNAPSPRITE_H
