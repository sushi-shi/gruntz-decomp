#ifndef GRUNTZ_CKITCHENSLIME_H
#define GRUNTZ_CKITCHENSLIME_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

GZ_ENUM_CONST_BEGIN(KitchenSlimeDirection)
    KITCHENSLIME_CLOCKWISE = 0,
    KITCHENSLIME_COUNTERCLOCKWISE = 1
GZ_ENUM_CONST_END(KitchenSlimeDirection)

class CKitchenSlime : public CUserLogic, public CWapX {
public:
    virtual b32 SerializeDispatch(CFileMemBase*, SerialMode, LogicTypeId, CGameObject*) OVERRIDE;
    RVA(0x000130b0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_KITCHENSLIME;
    }

public:
    static void RegisterType();
    virtual void FireActivation(i32 id) OVERRIDE;
    i32 Tick();
    b32 StartNextTile();
    CKitchenSlime() {}
    CKitchenSlime(CGameObject* obj);

    double m_speed;
    double m_posX;
    double m_posY;
    double m_dirX;
    double m_dirY;
    Coord m_tilePosition;
    double m_stepMag;
};

#endif // GRUNTZ_CKITCHENSLIME_H
