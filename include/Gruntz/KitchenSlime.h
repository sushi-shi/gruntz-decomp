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
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x000130b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_KITCHENSLIME;
    }

public:
    static void BuildStateMap();
    virtual void ProcessState(u32 id) OVERRIDE;
    i32 Idle();
    b32 SetNextDestination();
    CKitchenSlime() {}
    CKitchenSlime(CDynamic* obj);

    double m_speed;
    double m_posX;
    double m_posY;
    double m_dirX;
    double m_dirY;
    CPoint m_target;
    double m_overshoot;
};

#endif // GRUNTZ_CKITCHENSLIME_H
