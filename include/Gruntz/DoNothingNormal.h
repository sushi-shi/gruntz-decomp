#ifndef GRUNTZ_CDONOTHINGNORMAL_H
#define GRUNTZ_CDONOTHINGNORMAL_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CDoNothingNormal : public CUserLogic, public CWapX {
public:
    CDoNothingNormal() : CUserLogic(CUserLogic::INLINE_BASE) {}

    CDoNothingNormal(CGameObject* owner) : CUserLogic(owner), CWapX(owner) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_SKIP_COLLISION));
    }
    RVA(0x0000f7e0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_DONOTHINGNORMAL;
    }
    RVA(0x0000f800, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#endif // GRUNTZ_CDONOTHINGNORMAL_H
