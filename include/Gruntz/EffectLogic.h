#ifndef GRUNTZ_GRUNTZ_EFFECTLOGIC_H
#define GRUNTZ_GRUNTZ_EFFECTLOGIC_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Logic/UserLogic.h>
#include <Wap/Dynamic.h>
#include <Wwd/DynamicMgr.h>

#define LOGIC_PARTICLEZ 1052

class CParticlez : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    CParticlez() {}
    CParticlez(CDynamic* obj);

    RVA(0x00012cd0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_PARTICLEZ;
    }
    RVA(0x00012cf0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
    virtual void ProcessState(u32 id) OVERRIDE;

    static void BuildStateMap();
    i32 Idle();
};

#define LOGIC_EXPLOSION 1051

class CExplosion : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    RVA(0x00012e00, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_EXPLOSION;
    }
    RVA(0x00012e20, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CExplosion() {}
    CExplosion(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    i32 Idle();
};

i32 Particlez(CDynamic*);
i32 Explosion(CDynamic*);

inline void CreateParticlez(
    CDynamicMgr* group,
    i32 x,
    i32 y,
    const char* imageSetName,
    const char* animationName
) {
    CSprite* sprite = group->CreateSprite(
        0,
        x,
        y,
        SORTKEY_ACTOR_BEHIND,
        "Particlez",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (sprite != NULL) {
        sprite->SetImageSetByName(imageSetName);
        sprite->SetAnimationByName(animationName, false);
    }
}

#endif // GRUNTZ_GRUNTZ_EFFECTLOGIC_H
