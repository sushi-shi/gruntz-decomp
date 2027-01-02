#ifndef GRUNTZ_GRUNTZ_PROJECTILE_H
#define GRUNTZ_GRUNTZ_PROJECTILE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/DoubleVector.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/Timer.h>
#include <Ints.h>
#include <Logic/MovingLogic.h>
#include <Logic/UserLogic.h>

class CDirectSoundBuffer;

#define LOGIC_PROJECTILE 1042

class CProjectile : public CMovingLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000126e0, 0x1fc)
    CProjectile() {}
    RVA(0x00012960, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_PROJECTILE;
    }
    CProjectile(CDynamic* owner);
    virtual ~CProjectile() OVERRIDE;

    virtual b32 Init(
        i32 weaponType,
        i32 sourcePlayerIndex,
        i32 sourceUnitIndex,
        i32 targetPxX,
        i32 targetPxY,
        i32 sourcePxX,
        i32 sourcePxY
    );

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Idle();
    void ScanTargets(b32 returned);
    b32 StartSoundLoop(const char* key);
    void StopSound() {
        if (m_sound != NULL) {
            m_sound->Stop();
            m_sound = NULL;
        }
    }
    virtual void Move() OVERRIDE;

    PickupType m_weaponType;
    i32 m_sourcePlayerIndex, m_sourceUnitIndex;
    i32 m_targetPxX, m_targetPxY;
    double m_flightDist;
    u32 m_timePerTile;
    double m_speed;
    double m_posX;
    double m_posY;
    double m_dirX;
    double m_dirY;
    double m_roundX;
    double m_roundY;
    i32 m_curX, m_curY;
    b32 m_isArcing;
    b32 m_arrived;

#define PROJECTILE_ANIM_IMPACT 5
#define PROJECTILE_ANIM_FALL 6
#define PROJECTILE_ANIM_COUNT 7
    CAni* m_animations[PROJECTILE_ANIM_COUNT];
    CSprite* m_shadow;
    CDirectSoundBuffer* m_sound;
    CPtrList m_hitList;
    i32 m_sourcePxX, m_sourcePxY;
};

#define LOGIC_BOOMERANG 1043

class CBoomerang : public CProjectile {
public:
    CBoomerang() {}
    CBoomerang(CDynamic* owner);

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000129b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BOOMERANG;
    }
    virtual void Move() OVERRIDE;
    virtual b32 Init(
        i32 weaponType,
        i32 sourcePlayerIndex,
        i32 sourceUnitIndex,
        i32 targetPxX,
        i32 targetPxY,
        i32 sourcePxX,
        i32 sourcePxY
    ) OVERRIDE;

    i32 m_launchX, m_launchY;
    DoubleVector2 m_orbitRadius;
    DoubleVector2 m_orbitCenter;
    double m_orbitAngle;
    b32 m_returning;
};

#define LOGIC_TIMEBOMB 1049

class CTimeBomb : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00012a20, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TIMEBOMB;
    }

public:
    CTimeBomb() {}
    CTimeBomb(CDynamic* obj);
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Idle();

    b32 m_fastPhase;
    CTimer m_phaseTimer;
};

i32 Projectile(CDynamic*);
i32 Boomerang(CDynamic*);
i32 TimeBomb(CDynamic*);

#endif // GRUNTZ_GRUNTZ_PROJECTILE_H
