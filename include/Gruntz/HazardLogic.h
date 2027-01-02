#ifndef GRUNTZ_GRUNTZ_HAZARDLOGIC_H
#define GRUNTZ_GRUNTZ_HAZARDLOGIC_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/DoubleVector.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Timer.h>
#include <Gruntz/UnsetCoord.h>
#include <Ints.h>
#include <Logic/UserLogic.h>

#define LOGIC_ROLLINGBALL 1001

class CRollingBall : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00012f30, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_ROLLINGBALL;
    }

public:
    CRollingBall() {}
    CRollingBall(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    static void BuildStateMap();

    i32 Idle();

    double m_speed;

    double m_posX;
    double m_posY;
    i32 m_stepDirX;
    i32 m_stepDirY;
    CPoint m_target;
    b32 m_isEnding;
    b32 m_fallLatch;

    CTimer m_lifeTimer;
    double m_overshoot;
};

#define LOGIC_SPOTLIGHT 1053

class CSpotLight : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    RVA(0x00012ff0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SPOTLIGHT;
    }

public:
    CSpotLight() {}
    CSpotLight(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    i32 Idle();
    i32 Stop();

    double m_orbitAngularVelocity;
    DoubleVector2 m_position;
    DoubleVector2 m_orbitCenter;
    DoubleVector2 m_orbitOffset;
    double m_orbitAngle;
    CSprite* m_orbitCenterObject;

    i32 m_targetPlayerIndex;
    i32 m_targetUnitIndex;
    b32 m_isQuestz;
};

#define LOGIC_KITCHENSLIME 1055

class CKitchenSlime : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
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

#define LOGIC_PATHHAZARD 1060

#define PATHHAZARD_WAYPOINT_COUNT 13

class CPathHazard : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    virtual void ProcessState(u32 id) OVERRIDE;

public:
    RVA(0x00013170, 0x7b)
    CPathHazard() {}
    CPathHazard(CDynamic* obj);

    RVA(0x00013210, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_PATHHAZARD;
    }

    virtual i32 Moving();
    virtual i32 Stopped();

    virtual b32 AdvanceWaypoint();

    virtual b32 SetNextDestination();

    RVA(0x00013230, 0x8)
    virtual b32 HandleCollision(i32 playerIndex, i32 unitIndex) {
        return true;
    }

    inline b32 CheckGruntContact();
    inline void UpdateFlash();

    double m_speed;
    DoubleVector2 m_pos;
    DoubleVector2 m_unit;
    DoubleVector2 m_roundBias;
    POINT m_waypoints[PATHHAZARD_WAYPOINT_COUNT];
    i32 m_waypointIndex;
    CPoint m_target;
    i32 m_waypointCount;

    CTimer m_waypointPauseTimer;
    b32 m_flashActive;
    CTimer m_flashTimer;
};

#define LOGIC_RAINCLOUD 1061

class CRainCloud : public CPathHazard {
public:
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000132f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_RAINCLOUD;
    }
    CRainCloud() {}
    CRainCloud(CDynamic* obj);

    virtual i32 Moving() OVERRIDE;
    virtual b32 HandleCollision(i32 playerIndex, i32 unitIndex) OVERRIDE;
};

#define LOGIC_UFO 1062

class CUFO : public CPathHazard {
public:
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    RVA(0x000133b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_UFO;
    }
    CUFO() {}
    CUFO(CDynamic* obj);

    virtual i32 Moving() OVERRIDE;
};

i32 RollingBall(CDynamic*);
i32 SpotLight(CDynamic*);
i32 KitchenSlime(CDynamic*);
i32 PathHazard(CDynamic*);
i32 RainCloud(CDynamic*);
i32 UFO(CDynamic*);

#endif // GRUNTZ_GRUNTZ_HAZARDLOGIC_H
