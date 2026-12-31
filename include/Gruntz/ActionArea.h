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
    CActionArea() {}
    CActionArea(CGameObject* obj);

    virtual void FireActivation(i32 id) OVERRIDE;

    b32 ApplyColor(ActionAreaColor color);

    RVA(0x00007f80, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_ACTIONAREA;
    }

    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE;

    i32 UpdateLightPulse();

    b32 m_dimming;
    ClockInterval m_pulseTimer;
};

#endif // GRUNTZ_CACTIONAREA_H
