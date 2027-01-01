#ifndef GRUNTZ_GRUNTZ_CLIGHTFX_H
#define GRUNTZ_GRUNTZ_CLIGHTFX_H

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>
#include <Wap/Dynamic.h>

class CLightFx : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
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

    void SetShade(i32 shadeTableIndex, b32 deleteWhenComplete) {
        m_shadeTableIndex = shadeTableIndex;
        m_deleteWhenComplete = deleteWhenComplete;
    }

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
    static_cast<CLightFx*>(sprite->GetLogicRecord()->UserLogic())
        ->Init(imageSetName, animationName, shadeTableIndex, deleteWhenComplete);
}

#endif // GRUNTZ_GRUNTZ_CLIGHTFX_H
