#ifndef GRUNTZ_GRUNTZ_CATTRACT_H
#define GRUNTZ_GRUNTZ_CATTRACT_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CRezMgr;
class CSound;

class CGruntzMgr;

class CAttract : public CState {
public:
    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008cd90, 0x55)
    virtual ~CAttract() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;

    RVA(0x0008cd40, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_ATTRACT;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual b32 OnRebuild() OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 OnRestore() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32 virtualKey, long keyData) OVERRIDE;
    virtual b32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;

    u32 m_titleCountdownMs;
    CSound* m_titleCue;
    b32 m_titleCueEnabled;
};

#endif // GRUNTZ_GRUNTZ_CATTRACT_H
