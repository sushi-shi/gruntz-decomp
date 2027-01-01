#ifndef GRUNTZ_GRUNTZ_SCROLLSTATE_H
#define GRUNTZ_GRUNTZ_SCROLLSTATE_H

#include <Gruntz/ClockInterval.h>

extern CTimer g_scrollPace;
extern u32 g_screenShakeEndTime;
extern u32 g_screenShakeDelayRemainingMs;

extern i32 g_serializedScrollReservedFirst;
extern i32 g_serializedScrollReservedSecond;
extern i32 g_lastScrollX;
extern i32 g_lastScrollY;

#endif // GRUNTZ_GRUNTZ_SCROLLSTATE_H
