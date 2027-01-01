#ifndef GRUNTZ_PROJECTILE_H
#define GRUNTZ_PROJECTILE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MovingLogic.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CDirectSoundBuffer;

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

    enum {
        PROJECTILE_ANIM_IMPACT = 5,
        PROJECTILE_ANIM_FALL = 6,
        PROJECTILE_ANIM_COUNT = 7
    };
    CAni* m_animations[PROJECTILE_ANIM_COUNT];
    CSprite* m_shadow;
    CDirectSoundBuffer* m_sound;
    CPtrList m_hitList;
    i32 m_sourcePxX, m_sourcePxY;
};

#endif // GRUNTZ_PROJECTILE_H
