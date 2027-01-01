#ifndef GRUNTZ_CSTATICHAZARD_H
#define GRUNTZ_CSTATICHAZARD_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

GZ_ENUM_CONST_BEGIN(StaticHazardConstants)
    HAZARD_AREA_HALF_PX = 7
GZ_ENUM_CONST_END(StaticHazardConstants)

class CStaticHazard : public CUserLogic, public CWapX {
public:
    RVA(0x00012ae0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_STATICHAZARD;
    }
    virtual b32 SerializeDispatch(CArchiver*, SerialMode, LogicTypeId, CDynamic*) OVERRIDE;
    CStaticHazard() {}
    CStaticHazard(CDynamic* obj);
    static void RegisterActs();
    i32 UpdateIdleState();
    i32 UpdateActiveState();
    virtual void FireActivation(i32 id) OVERRIDE;

    u32 m_pulseEpoch;
    i32 m_activeWindow;
    i32 m_idleWindow;
    b32 m_fired;
    i32 m_tileCol;
    i32 m_tileRow;
};

i32 DispatchStaticHazardLogic(CDynamic* obj);

#endif // GRUNTZ_CSTATICHAZARD_H
