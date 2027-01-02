#ifndef GRUNTZ_CACTIONAREA_H
#define GRUNTZ_CACTIONAREA_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/HaznColl.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/Timer.h>
#include <Logic/UserLogic.h>

GZ_ENUM_BEGIN(ActionAreaColor)
    ACTION_AREA_BLUE = 1,
    ACTION_AREA_RED = 2
GZ_ENUM_END(ActionAreaColor)

#define LOGIC_ACTIONAREA 1059

class CActionArea : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    CActionArea() {}
    CActionArea(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    b32 Init(i32 color);

    RVA(0x00007f80, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_ACTIONAREA;
    }

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    i32 Idle();

    b32 m_dimming;
    CTimer m_pulseTimer;
};

i32 ActionArea(CDynamic*);

#endif // GRUNTZ_CACTIONAREA_H
