#ifndef GRUNTZ_HELPSTATE_H
#define GRUNTZ_HELPSTATE_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CHelpState : public CState {
public:
    RVA(0x0008cf30, 0x55)
    virtual ~CHelpState() OVERRIDE {
        CHelpState::ReleaseResources();
    }

    virtual b32
    LoadGameAssetNamespaces(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;
    virtual void ReleaseResources() OVERRIDE;
    RVA(0x0008cee0, 0x6)
    virtual GameStateId GetStateId() OVERRIDE {
        return GAMESTATE_HELP;
    }
    virtual b32 Render() OVERRIDE;
    virtual b32 RestoreDisplay() OVERRIDE;
    virtual b32 RestoreGraphics() OVERRIDE;
    virtual b32 EnterState(GameStateId previousState) OVERRIDE;
    virtual b32 LeaveState(GameStateId nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32 virtualKey, i32 keyData) OVERRIDE;
    virtual b32 OnLButtonDown(i32 keyFlags, i32 x, i32 y) OVERRIDE;

    // @identity-TODO: no member accesses this word; the size of TransitionState's
    // allocation shows it.
    i32 m_reserved1b4;
};

#endif // GRUNTZ_HELPSTATE_H
