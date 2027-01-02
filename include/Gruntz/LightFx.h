#ifndef GRUNTZ_GRUNTZ_LIGHTFX_H
#define GRUNTZ_GRUNTZ_LIGHTFX_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Logic/UserLogic.h>
#include <Wap/Dynamic.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/Logic.h>

#define LOGIC_LIGHTFX 1037

class CLightFx : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000123e0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_LIGHTFX;
    }

public:
    CLightFx() {}
    CLightFx(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    static void BuildStateMap();

    i32 Idle();

    void Init(
        const char* imageSetName,
        const char* animationName,
        i32 shadeTableIndex,
        b32 deleteWhenComplete
    );

    i32 SetIdle();

    i32 m_shadeTableIndex;
    b32 m_deleteWhenComplete;
};

inline void CreateLightFx(
    CDynamicMgr* group,
    i32 x,
    i32 y,
    i32 sortKey,
    const char* imageSetName,
    const char* animationName,
    i32 shadeTableIndex,
    b32 deleteWhenComplete
) {
    CSprite* sprite =
        group->CreateSprite(0, x, y, sortKey, "LightFx", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    sprite->GetLogicRecord()->Dispatch(sprite);

    CUserLogic* userLogic = sprite->GetLogicRecord()->UserLogic();
    CLightFx* logic = static_cast<CLightFx*>(userLogic);
    logic->Init(imageSetName, animationName, shadeTableIndex, deleteWhenComplete);
}

i32 LightFx(CDynamic*);

#endif // GRUNTZ_GRUNTZ_LIGHTFX_H
