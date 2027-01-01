#ifndef GRUNTZ_SOUNDMGRINLINE_H
#define GRUNTZ_SOUNDMGRINLINE_H

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>

inline void CSoundMgr::TickVolumeRamps() {
    if (m_soundStream != NULL) {
        m_soundStream->TickVolumeRamps(-1);
    }
}

#endif // GRUNTZ_SOUNDMGRINLINE_H
