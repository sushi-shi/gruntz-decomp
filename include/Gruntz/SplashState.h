#ifndef GRUNTZ_SPLASHSTATE_H
#define GRUNTZ_SPLASHSTATE_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CSplashState : public CState {
public:
    CSplashState() {
        m_reserved1b4 = 0;
    }

    RVA(0x0008d000, 0x55)
    virtual ~CSplashState() OVERRIDE {
        CSplashState::ReleaseResources();
    }

    virtual b32
    LoadGameAssetNamespaces(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;
    virtual void ReleaseResources() OVERRIDE;

    RVA(0x0008cfb0, 0x6)
    virtual GameStateId GetStateId() OVERRIDE {
        return GAMESTATE_SPLASH;
    }
    virtual b32 Render() OVERRIDE;
    virtual b32 RestoreDisplay() OVERRIDE;
    virtual b32 RestoreGraphics() OVERRIDE;
    virtual b32 EnterState(GameStateId previousState) OVERRIDE;
    virtual b32 LeaveState(GameStateId nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32 virtualKey, i32 keyData) OVERRIDE;
    virtual b32 OnLButtonDown(i32 keyFlags, i32 x, i32 y) OVERRIDE;

    inline b32 IsAdvanceRequested();

    static CString s_titleName;

    // @identity-TODO: constructor zeroes this word; splash timing never reads it.
    i32 m_reserved1b4;
    u32 m_splashCountdownMs;
};

#endif // GRUNTZ_SPLASHSTATE_H
