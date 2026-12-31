#ifndef GRUNTZ_GRUNTZ_CATTRACT_H
#define GRUNTZ_GRUNTZ_CATTRACT_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CRezMgr;
struct SoundCue;

class CGruntzMgr;

class CAttract : public CState {
public:
    virtual b32
    LoadGameAssetNamespaces(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008cd90, 0x55)
    virtual ~CAttract() OVERRIDE {
        ReleaseResources();
    }
    virtual void ReleaseResources() OVERRIDE;

    RVA(0x0008cd40, 0x6)
    virtual GameStateId GetStateId() OVERRIDE {
        return GAMESTATE_ATTRACT;
    }
    virtual b32 Render() OVERRIDE;
    virtual b32 RestoreDisplay() OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 RestoreGraphics() OVERRIDE;
    virtual b32 EnterState(GameStateId previousState) OVERRIDE;
    virtual b32 LeaveState(GameStateId nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32 virtualKey, i32 keyData) OVERRIDE;
    virtual b32 OnLButtonDown(i32 keyFlags, i32 x, i32 y) OVERRIDE;

    u32 m_titleCountdownMs;
    SoundCue* m_titleCue;
    b32 m_titleCueEnabled;
};

extern b32 g_skipNextScreenShade;
#endif // GRUNTZ_GRUNTZ_CATTRACT_H
