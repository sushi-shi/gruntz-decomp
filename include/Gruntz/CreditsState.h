#ifndef GRUNTZ_GRUNTZ_CREDITSSTATE_H
#define GRUNTZ_GRUNTZ_CREDITSSTATE_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>

class CSmackMgr;

class CCreditsState : public CState {
public:
    CCreditsState() {
        m_flashColor = 0;
        m_flashTimer = 0;
        m_fadeCountdown = 0;
        m_fxEnabled = false;
        m_scrollReseedTimer = 0;
        m_scrollAccum = 0;
        m_scrollStep = 0;
        m_scrollRect.SetRect(0, 0, 0x280, 0x1e0);
        m_drawRect.SetRect(0, 0, 0x280, 0x1e0);
        m_reserved20c = 1;
        m_videoHandle = NULL;
        m_videoPlaying = false;
        m_musicStarted = false;
    }

    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008d5e0, 0x8b)
    virtual ~CCreditsState() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;
    RVA(0x0008d590, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_CREDITS;
    }
    virtual i32 OnUpdate() OVERRIDE;
    virtual i32 OnRebuild() OVERRIDE;
    virtual i32 OnRestore() OVERRIDE;
    virtual i32 OnEnter(i32 previousState) OVERRIDE;
    virtual i32 OnExit(i32 nextState) OVERRIDE;
    virtual i32 OnKeyDown(i32, long) OVERRIDE;
    virtual i32 OnLButtonDown(u16, i32, i32) OVERRIDE;

private:
    i32 UpdateCredits();

public:
    i32 FinishState();

private:
    i32 UpdateMovie();

    unsigned long GetCurrentColor();

public:
    void ToggleCheat();

    b32 m_musicStarted;
    i32 m_flashColor;
    i32 m_flashTimer;
    i32 m_fadeCountdown;
    b32 m_fxEnabled;

    CRect m_scrollRect;
    CRect m_drawRect;
    CRgn m_clipRegion;
    CString m_caption;
    i32 m_scrollReseedTimer;

    double m_scrollAccum;
    double m_scrollStep;
    b32 m_videoPlaying;
    i32 m_reserved20c; // 1 in init, 2 in credits; never read
    CSmackMgr* m_videoHandle;

    i32 InitAttractTitle();

    i32 SetupTitle();
};

#endif // GRUNTZ_GRUNTZ_CREDITSSTATE_H
