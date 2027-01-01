#ifndef GRUNTZ_CACTIONAREA_H
#define GRUNTZ_CACTIONAREA_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/HaznColl.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/UserLogic.h>

GZ_ENUM_BEGIN(ActionAreaColor)
    ACTION_AREA_BLUE = 1,
    ACTION_AREA_RED = 2
GZ_ENUM_END(ActionAreaColor)

class CActionArea : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    CActionArea() {}
    CActionArea(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    b32 Init(i32 color);

    RVA(0x00007f80, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_ACTIONAREA;
    }

    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;

    i32 Idle();

    b32 m_dimming;
    CTimer m_pulseTimer;
};

#endif // GRUNTZ_CACTIONAREA_H
