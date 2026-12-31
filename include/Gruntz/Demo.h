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
        CDemo::ReleaseResources();
    }

    virtual b32
    LoadGameAssetNamespaces(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    virtual void ReleaseResources() OVERRIDE;
    RVA(0x0008d080, 0x6)
    virtual GameStateId GetStateId() OVERRIDE {
        return GAMESTATE_DEMO;
    }
    virtual b32 Render() OVERRIDE;
    virtual b32 CompleteLevel() OVERRIDE;
    virtual b32 LoadLevelWorld(b32 reload) OVERRIDE;

    b32 SetupDemoActors();

    u32 m_demoCountdownMs;
};

#endif // GRUNTZ_GRUNTZ_CDEMO_H
