#ifndef DSNDMGR_SOUNDVOLUMERAMP_H
#define DSNDMGR_SOUNDVOLUMERAMP_H

#include <rva.h>

#include <Dsndmgr/SoundTask.h>

class CDirectSoundBuffer;

struct SoundVolumeRamp : public SoundTask {

    virtual BOOL Tick(u32 timestampMs) OVERRIDE;
    virtual BOOL Stop() OVERRIDE;

    i32 m_targetVolumePct;
    i32 m_initialVolumePct;
    u32 m_rampDurationMs;
    u32 m_rampStartTime;

    SoundVolumeRamp(
        i32 targetVolumePct,
        i32 initialVolumePct,
        u32 durationMs,
        CDirectSoundBuffer* buffer,
        BOOL stopAndRewind,
        u32 startTime
    );
};

#endif // DSNDMGR_SOUNDVOLUMERAMP_H
