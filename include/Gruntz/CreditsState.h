#ifndef GRUNTZ_GRUNTZ_CREDITSSTATE_H
#define GRUNTZ_GRUNTZ_CREDITSSTATE_H

#include <rva.h>

#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Ints.h>
#include <Wap32/ScreenGeometry.h>

class CSmackMgr;

class CCreditsState : public CState {
public:
    CCreditsState() {
        m_flashColor = 0;
        m_flashTimer = 0;
        m_danceTextTimer = 0;
        m_cheatEnabled = false;
        m_scrollTime = 0;
        m_scrollOffset = 0;
        m_scrollSpeed = 0;
        m_scrollRect.SetRect(0, 0, SCREEN_W_PX, SCREEN_H_PX);
        m_drawRect.SetRect(0, 0, SCREEN_W_PX, SCREEN_H_PX);
        m_unusedPhase = 1;
        m_smackMgr = NULL;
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
    i32 m_danceTextTimer;
    b32 m_cheatEnabled;

    CRect m_scrollRect;
    CRect m_drawRect;
    CRgn m_clipRegion;
    CString m_creditsText;
    i32 m_scrollTime;

    double m_scrollOffset;
    double m_scrollSpeed;
    b32 m_videoPlaying;
    i32 m_unusedPhase;
    CSmackMgr* m_smackMgr;

    i32 InitAttractTitle();

    i32 SetupTitle();
};

#endif // GRUNTZ_GRUNTZ_CREDITSSTATE_H
