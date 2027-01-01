#ifndef GRUNTZ_CPATHHAZARD_H
#define GRUNTZ_CPATHHAZARD_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(PathHazardConstants)
    PATHHAZARD_WAYPOINT_COUNT = 13,
    HAZARD_CONTACT_INSET_PX = 7
GZ_ENUM_CONST_END(PathHazardConstants)

GZ_ENUM_CONST_BEGIN(RainCloudShade)
    RAINCLOUD_SHADE_FLASH = 0,
    RAINCLOUD_SHADE_NORMAL = 5
GZ_ENUM_CONST_END(RainCloudShade)

class CPathHazard : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual b32 Archive(CArchiver*, i32, u32, long) OVERRIDE;

    virtual void ProcessState(u32 id) OVERRIDE;

public:
    CPathHazard();
    CPathHazard(CUserLogic::EInlineBase) {}
    CPathHazard(CDynamic* obj);

    RVA(0x00013210, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_PATHHAZARD;
    }

    virtual i32 Moving();
    virtual i32 Pause();

    virtual b32 AdvanceWaypoint();

    virtual b32 StartWaypointMovement();

    RVA(0x00013230, 0x8)
    virtual b32 HandleCollision(i32 playerIndex, i32 unitIndex) {
        return true;
    }

    inline b32 CheckGruntContact();
    inline void UpdateFlash();

    i32 HandleMovementAct();
    i32 HandlePauseAct();

    double m_speed;
    double m_posX;
    double m_posY;
    double m_unitX;
    double m_unitY;
    double m_roundBiasX;
    double m_roundBiasY;
    Coord m_waypoints[PATHHAZARD_WAYPOINT_COUNT];
    i32 m_waypointIndex;
    i32 m_targetX;
    i32 m_targetY;
    i32 m_waypointCount;

    CTimer m_waypointPauseTimer;
    b32 m_flashActive;
    CTimer m_flashTimer;
};

#endif // GRUNTZ_CPATHHAZARD_H
