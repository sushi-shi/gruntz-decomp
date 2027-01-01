#ifndef GRUNTZ_GRUNTZ_MENUSTATE_H
#define GRUNTZ_GRUNTZ_MENUSTATE_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CMenuTree;
class CSound;

class CMenuState : public CState {
public:
    CMenuState() {
        m_menuTree = NULL;
    }
    virtual b32 OnRebuild() OVERRIDE;

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 OnRestore() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnKeyDown(i32, long) OVERRIDE;
    virtual b32 OnLButtonDown(u16, i32, i32) OVERRIDE;
    virtual b32 OnLButtonDblClick(u16, i32, i32) OVERRIDE;
    virtual b32 OnMouseMove(u16, i32, i32) OVERRIDE;

    RVA(0x0008ce60, 0x55)
    virtual ~CMenuState() OVERRIDE {
        Term();
    }
    RVA(0x0008ce10, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_MENU;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;

    void StartLoopingMusic();
    void StopLoopingMusic();

    CMenuTree* m_menuTree;
    u32 m_activateCueDurationMs;
    CSound* m_menuMusicCue;

    void DisplayVersionInfo(CRect bounds);
};

#endif // GRUNTZ_GRUNTZ_MENUSTATE_H
