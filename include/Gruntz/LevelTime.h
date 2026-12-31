#ifndef GRUNTZ_CLEVELTIME_H
#define GRUNTZ_CLEVELTIME_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CLevelTime : public CUserLogic, public CWapX {
public:
    RVA(0x00011990, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_LEVELTIME;
    }
    RVA(0x000119b0, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CLevelTime() {}

    CLevelTime(CGameObject* obj);
};

#endif // GRUNTZ_CLEVELTIME_H
