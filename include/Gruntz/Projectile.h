#ifndef GRUNTZ_PROJECTILE_H
#define GRUNTZ_PROJECTILE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/HaznColl.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MovingLogic.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class SoundBuffer;

class CProjectile : public CMovingLogic, public CWapX {
public:
    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE;
    RVA(0x00012960, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_PROJECTILE;
    }
    CProjectile();
    CProjectile(CUserLogic::EInlineBase) {}
    CProjectile(CGameObject* owner);
    virtual ~CProjectile() OVERRIDE;

    virtual b32 LaunchProjectile(
        PickupType weaponType,
        i32 sourcePlayerIndex,
        i32 sourceUnitIndex,
        i32 targetPxX,
        i32 targetPxY,
        i32 sourcePxX,
        i32 sourcePxY
    );

    virtual void FireActivation(i32 id) OVERRIDE;
    static void RegisterType();

    i32 AdvanceAnimationAndDeleteWhenComplete();
    void ScanTargets(b32 returned);
    b32 LaunchSound(const char* key);
    void StopSound();
    void SetFlightAnimation(i32 index);
    virtual void AdvanceMotion() OVERRIDE;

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
    CAnimationSequence* m_animations[PROJECTILE_ANIM_COUNT];
    CWwdSpriteObject* m_shadow;
    SoundBuffer* m_sound;
    CPtrList m_hitList;
    i32 m_sourcePxX, m_sourcePxY;
};

#endif // GRUNTZ_PROJECTILE_H
