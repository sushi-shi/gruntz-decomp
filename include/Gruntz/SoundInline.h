#ifndef GRUNTZ_SOUNDINLINE_H
#define GRUNTZ_SOUNDINLINE_H

#include <Gruntz/SoundMgr.h>

inline i32 PlayRegistryCueIfElapsed(CSoundMgr* soundRegistry, const char* cueKey) {
    return soundRegistry->PlaySound(cueKey);
}

#endif // GRUNTZ_SOUNDINLINE_H
