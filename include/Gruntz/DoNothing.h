#ifndef GRUNTZ_CDONOTHING_H
#define GRUNTZ_CDONOTHING_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CDoNothing : public CUserLogic, public CWapX {
public:
    CDoNothing() : CUserLogic(CUserLogic::INLINE_BASE) {}
    CDoNothing(CDynamic* obj);

    RVA(0x0000f6b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_DONOTHING;
    }
    RVA(0x0000f6d0, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#endif // GRUNTZ_CDONOTHING_H
