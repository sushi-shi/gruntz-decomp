#ifndef GRUNTZ_COBJECTDROPPER_H
#define GRUNTZ_COBJECTDROPPER_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

GZ_ENUM_BEGIN(ObjectDropScope)
    OBJECT_DROP_ALL_PLAYERS = 0,
    OBJECT_DROP_PLAYER_ZERO_ONLY = 1
GZ_ENUM_END(ObjectDropScope)

class CObjectDropper : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;

public:
    RVA(0x000124a0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_OBJECTDROPPER;
    }
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    CObjectDropper() {}
    CObjectDropper(CDynamic* obj);

    i32 Idle();
    virtual void ProcessState(u32 id) OVERRIDE;

    static void BuildStateMap();

    double m_speed;
    double m_posX;
    double m_posY;
    i32 m_travelDx;
    i32 m_travelDy;
    i32 m_lastDropPlayerIndex;
    i32 m_lastDropUnitIndex;
    ObjectDropScope m_scrollMode;
    CTimer m_dropTiming;
};

#endif // GRUNTZ_COBJECTDROPPER_H
