#ifndef GRUNTZ_CEXPLOSION_H
#define GRUNTZ_CEXPLOSION_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

GZ_ENUM_CONST_BEGIN(ExplosionScore)
    EXPLOSION_HITS_AREA = 1
GZ_ENUM_CONST_END(ExplosionScore)

class CExplosion : public CUserLogic, public CWapX {
public:
    RVA(0x00012e00, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_EXPLOSION;
    }
    RVA(0x00012e20, 0x47)
    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CExplosion() {}
    CExplosion(CGameObject* obj);

    virtual void FireActivation(i32 id) OVERRIDE;

    i32 Update();
};

#endif // GRUNTZ_CEXPLOSION_H
