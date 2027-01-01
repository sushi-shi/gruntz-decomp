#ifndef GRUNTZ_SOUNDINLINE_H
#define GRUNTZ_SOUNDINLINE_H

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>

inline i32 CSound::IsPlaying() const {
    return m_sound->IsPlaying();
}

inline i32 PlaySoundCueIfElapsed(
    CSound* cue,
    i32 volumePercent,
    i32 panPercent,
    i32 frequencyOffsetPercent,
    b32 looping
) {
    if (g_soundEnabled == false) {
        return 0;
    }
    if (g_engineTimeMs - static_cast<u32>(cue->m_lastPlayTimeMs)
        < static_cast<u32>(cue->m_replayDelayMs)) {
        return 0;
    }
    cue->m_lastPlayTimeMs = g_engineTimeMs;
    return cue->GetSound()
        ->AcquireAndPlay(volumePercent, panPercent, frequencyOffsetPercent, looping);
}

static __inline i32 PlayRegistryCueIfElapsed(CSoundMgr* soundRegistry, const char* cueKey) {
    if (!soundRegistry->IsSilent()) {
        CSound* cue = soundRegistry->FindCue(cueKey);
        if (cue != NULL) {
            return PlaySoundCueIfElapsed(cue, g_soundVolumePercent, 0, 0, false);
        }
    }
    return 0;
}

#endif // GRUNTZ_SOUNDINLINE_H
