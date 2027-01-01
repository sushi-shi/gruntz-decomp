#ifndef GRUNTZ_CBEHINDCANDY_H
#define GRUNTZ_CBEHINDCANDY_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CBehindCandy : public CUserLogic, public CWapX {
public:
    CBehindCandy() : CUserLogic(CUserLogic::INLINE_BASE) {}
    CBehindCandy(CDynamic* obj);

    RVA(0x0000fb70, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BEHINDCANDY;
    }
    RVA(0x0000fb90, 0x47)
    virtual i32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#endif // GRUNTZ_CBEHINDCANDY_H
