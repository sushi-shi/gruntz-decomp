#ifndef GRUNTZ_WAP32_GAMEAPP_H
#define GRUNTZ_WAP32_GAMEAPP_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <Utils/AsyncKeyState.h>
#include <Utils/MillisPer.h>

GZ_ENUM_CONST_BEGIN(GameAppTiming)
    GAMEAPP_PERIODIC_TIMER_MS = 100,
    GAMEAPP_FPS_UNAVAILABLE = -1,
    GAMEAPP_FPS_SAMPLE_SECONDS = 2,
    GAMEAPP_FPS_SAMPLE_INTERVAL_MS = GAMEAPP_FPS_SAMPLE_SECONDS * MILLIS_PER_SECOND
GZ_ENUM_CONST_END(GameAppTiming)

extern u32 g_gameAppNowMs;
extern u32 g_gameAppFrameDeltaMs;
extern u32 g_framePacingEpochMs;
extern u32 g_gameAppTimerRemainingMs;
extern u32 g_gameAppTimerPeriodMs;

#endif // GRUNTZ_WAP32_GAMEAPP_H
