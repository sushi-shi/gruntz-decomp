#ifndef GRUNTZ_GRUNTZ_CDEMO_H
#define GRUNTZ_GRUNTZ_CDEMO_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/Play.h>
#include <Ints.h>

class CDemo : public CPlay {
public:
    RVA(0x0008d0d0, 0xc4)
    virtual ~CDemo() OVERRIDE {
        CDemo::Term();
    }

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    virtual void Term() OVERRIDE;
    RVA(0x0008d080, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_DEMO;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual b32 OnNextLevel() OVERRIDE;
    virtual b32 LoadWorld(b32 reload) OVERRIDE;

    b32 SetupDemoActors();

    u32 m_demoCountdownMs;
};

i32 DemoMover(CDynamic*);
i32 DemoSign(CDynamic*);

#endif // GRUNTZ_GRUNTZ_CDEMO_H
