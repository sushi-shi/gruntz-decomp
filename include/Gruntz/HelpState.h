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
        CHelpState::Term();
    }

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;
    virtual void Term() OVERRIDE;
    RVA(0x0008cee0, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_HELP;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual b32 OnRebuild() OVERRIDE;
    virtual b32 OnRestore() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32 virtualKey, long keyData) OVERRIDE;
    virtual b32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;

    // @identity-TODO: no member accesses this word; the size of TransitionState's
    // allocation shows it.
    i32 m_reserved1b4;
};

#endif // GRUNTZ_HELPSTATE_H
