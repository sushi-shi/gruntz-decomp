#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/FrameClock.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/RezSync.h>
#include <RezMgr/rezmgr.h>
#include <Wap32/GameApp.h>

#include <stddef.h>

DATA(0x00245580)
i32 g_lastNow = 0;
DATA(0x00245584)
u32 g_frameDelta = 0;
DATA(0x00245588)
u32 g_frameTime = 0;
DATA(0x0024558c)
i32 g_frameTicks = 0;
DATA(0x00245590)
i32 g_period50CountdownMs = 0;
DATA(0x00245594)
i32 g_period100CountdownMs = 0;
DATA(0x00245598)
i32 g_period200CountdownMs = 0;
DATA(0x0024559c)
i32 g_period400CountdownMs = 0;
DATA(0x002455a0)
i32 g_period500CountdownMs = 0;

RVA(0x0008b740, 0x12d)
b32 CGruntzMgr::PerFrameTick() {
    if (m_curState == NULL) {
        return false;
    }

    CGameMgr::PerFrameTick();

    if (m_curState->GetStateId() != GAMESTATE_MULTI) {
        g_lastNow = g_gameAppNowMs;
        g_frameDelta = g_gameAppFrameDeltaMs;
        if (g_frameDelta > 100) {
            g_frameDelta = 100;
        }
        g_frameTime += g_frameDelta;

        if (g_period50CountdownMs == 0) {
            g_period50CountdownMs = FRAME_CLOCK_PERIOD_50_MS;
        }
        CountDown(g_period50CountdownMs, g_frameDelta);
        if (g_period100CountdownMs == 0) {
            g_period100CountdownMs = FRAME_CLOCK_PERIOD_100_MS;
        }
        CountDown(g_period100CountdownMs, g_frameDelta);
        if (g_period200CountdownMs == 0) {
            g_period200CountdownMs = FRAME_CLOCK_PERIOD_200_MS;
        }
        CountDown(g_period200CountdownMs, g_frameDelta);
        if (g_period400CountdownMs == 0) {
            g_period400CountdownMs = FRAME_CLOCK_PERIOD_400_MS;
        }
        CountDown(g_period400CountdownMs, g_frameDelta);
        if (g_period500CountdownMs == 0) {
            g_period500CountdownMs = FRAME_CLOCK_PERIOD_500_MS;
        }
        CountDown(g_period500CountdownMs, g_frameDelta);

        g_frameTicks++;
    }

    if (m_renderSuspended) {
        return false;
    }

    m_curState->Render();
    return true;
}
