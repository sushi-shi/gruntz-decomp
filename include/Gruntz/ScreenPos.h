#ifndef GRUNTZ_GRUNTZ_SCREENPOS_H
#define GRUNTZ_GRUNTZ_SCREENPOS_H

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CGruntzMgr;
class CGruntzStatusBar;

void ScreenPos_Reset();
void ScreenPos_Update(CGruntzMgr* pm, CGruntzStatusBar* bar, b32 snapFlag);
void ScreenPos_Shake(
    unsigned long durationMs,
    i32 amplitudeX,
    i32 amplitudeY,
    i32 minDelayMs,
    i32 maxDelayMs
);
i32 ScreenPos_Archive(CArchiver* ar, i32 mode, u32, long);

#endif // GRUNTZ_GRUNTZ_SCREENPOS_H
