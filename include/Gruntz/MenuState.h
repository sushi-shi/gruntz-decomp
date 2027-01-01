#ifndef GRUNTZ_GRUNTZ_MENUSTATE_H
#define GRUNTZ_GRUNTZ_MENUSTATE_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CMenuTree;
class CSound;

extern CRect g_versionRect;

class CMenuState : public CState {
    inline void HandleControllerInput();

public:
    CMenuState() {
        m_menuTree = NULL;
    }
    virtual i32 OnRebuild() OVERRIDE;

    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;
    virtual i32 OnPaint() OVERRIDE;
    virtual i32 OnRestore() OVERRIDE;
    virtual i32 OnEnter(i32 previousState) OVERRIDE;
    virtual i32 OnKeyDown(i32, long) OVERRIDE;
    virtual i32 OnLButtonDown(u16, i32, i32) OVERRIDE;
    virtual i32 OnLButtonDblClick(u16, i32, i32) OVERRIDE;
    virtual i32 OnMouseMove(u16, i32, i32) OVERRIDE;

    RVA(0x0008ce60, 0x55)
    virtual ~CMenuState() OVERRIDE {
        Term();
    }
    RVA(0x0008ce10, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_MENU;
    }
    virtual i32 OnUpdate() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual i32 OnExit(i32 nextState) OVERRIDE;

    void StartMusic();
    void StopMusicChain();

    i32 CommitState();

    CMenuTree* m_menuTree;
    i32 m_activateCueDurationMs;
    CSound* m_menuMusicCue;

    void BuildVersionString(CRect r);
};

#endif // GRUNTZ_GRUNTZ_MENUSTATE_H
