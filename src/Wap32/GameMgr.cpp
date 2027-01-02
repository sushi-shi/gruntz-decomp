#include <StdAfx.h>

#include <rva.h>

#include <Wap32/GameApp.h>
#include <Wap32/Wap32.h>

#include <mmsystem.h>

DATA(0x00253c70)
u32 g_gameAppNowMs = 0;
DATA(0x00253c74)
u32 g_gameAppFrameDeltaMs = 0;
DATA(0x00253c78)
u32 g_framePacingEpochMs = 0;
DATA(0x00253c7c)
u32 g_gameAppTimerRemainingMs = 0;
DATA(0x00253c80)
u32 g_gameAppTimerPeriodMs = 0;

RVA(0x0013dd10, 0x35)
CGameMgr::CGameMgr() {
    m_soundEnabled = true;
    m_musicEnabled = true;
    m_gameWnd = NULL;
    m_owner = NULL;
    m_paused = false;
    m_targetFps = 0;
    ResetFpsSampleWindow(true);
    ResetFrameTiming();
}

RVA(0x0013dd50, 0x54)
b32 CGameMgr::Init(CGameWnd* pGameWnd, const char* szCmdLine) {
    if (!pGameWnd) {
        return false;
    }
    if (!pGameWnd->GetHwnd()) {
        return false;
    }

    m_gameWnd = pGameWnd;
    m_owner = pGameWnd->m_owner;
    m_targetFps = 0;
    ResetFpsSampleWindow(true);
    ResetFrameTiming();
    g_gameAppTimerPeriodMs = GAMEAPP_PERIODIC_TIMER_MS;
    g_gameAppTimerRemainingMs = GAMEAPP_PERIODIC_TIMER_MS;
    return true;
}

RVA(0x0013ddb0, 0x9)
void CGameMgr::Term() {
    m_gameWnd = NULL;
    m_owner = NULL;
}

RVA(0x0013ddc0, 0xaa)
b32 CGameMgr::OnUpdate() {
    u32 now = timeGetTime();
    u32 delta = now - g_gameAppNowMs;
    g_gameAppNowMs = now;
    g_gameAppFrameDeltaMs = delta;
    if (g_gameAppTimerRemainingMs == 0) {
        g_gameAppTimerRemainingMs = g_gameAppTimerPeriodMs;
    } else if (delta >= g_gameAppTimerRemainingMs) {
        g_gameAppTimerRemainingMs = 0;
    } else {
        g_gameAppTimerRemainingMs -= delta;
    }

    if (m_targetFps > 0) {
        if (g_framePacingEpochMs > 0) {
            u32 elapsed = timeGetTime() - g_framePacingEpochMs;
            if (elapsed < m_frameBudgetMs) {
                SpinWaitForMs(m_frameBudgetMs - elapsed);
            }
        }
        g_framePacingEpochMs = timeGetTime();
    }

    m_fpsSampleFrameCount++;
    if (g_gameAppNowMs - m_fpsSampleStartMs >= GAMEAPP_FPS_SAMPLE_INTERVAL_MS) {
        m_fps = m_fpsSampleFrameCount / GAMEAPP_FPS_SAMPLE_SECONDS;
        ResetFpsSampleWindow(false);
    }
    return true;
}

RVA(0x0013de70, 0x26)
void CGameMgr::ResetFpsSampleWindow(b32 reset) {
    m_fpsSampleFrameCount = 0;
    m_fpsSampleStartMs = timeGetTime();
    if (reset) {
        m_fps = GAMEAPP_FPS_UNAVAILABLE;
    }
}

RVA(0x0013dea0, 0x18)
void CGameMgr::ResetFrameTiming() {
    g_gameAppNowMs = timeGetTime();
    g_gameAppFrameDeltaMs = 0;
    g_framePacingEpochMs = 0;
}

RVA(0x0013dec0, 0x20)
void CGameMgr::SpinWaitForMs(u32 ms) {
    u32 now = timeGetTime();
    u32 end = now + ms;
    while (now <= end) {
        now = timeGetTime();
    }
}

RVA(0x0013dee0, 0x1b)
void CGameMgr::SetFrameRate(i32 fps) {
    m_targetFps = fps;
    if (fps > 0) {
        m_frameBudgetMs = MILLIS_PER_SECOND / fps;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013df00, 0x25)
b32 CGameMgr::TrySetFrameRate(i32 fps) {
    if (m_targetFps > 0) {
        SetFrameRate(0);
        return false;
    }
    SetFrameRate(fps);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0013df30, 0xaf)
void WaitKeyEdge(int vk, int timeoutMs) {
    if (timeoutMs == 0) {
        while (!(GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN))
            ;
        while (GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN)
            ;
    } else {
        u32 deadline = timeGetTime() + timeoutMs;
        while (!(GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN)) {
            if (timeGetTime() > deadline) {
                return;
            }
        }
        while (GetAsyncKeyState(vk) & ASYNC_KEYSTATE_DOWN) {
            if (timeGetTime() > deadline) {
                return;
            }
        }
    }
}
