#ifndef GRUNTZ_CRANDOMAMBIENTSOUND_H
#define GRUNTZ_CRANDOMAMBIENTSOUND_H

#include <rva.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Globals.h>
#include <Gruntz/AmbientSound.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Ints.h>

class CRandomAmbientSound : public CAmbientSound {
public:
    virtual void Update(i32 x, i32 y, b32 immediate) OVERRIDE;

    void SetTimes(
        unsigned long playDurationMin,
        unsigned long playDurationMax,
        unsigned long silenceDurationMin,
        unsigned long silenceDurationMax
    );

    CRange<unsigned long> m_playDuration;
    CRange<unsigned long> m_silenceDuration;
    unsigned long m_countdownMs;
    b32 m_playPhase;
};

#endif // GRUNTZ_CRANDOMAMBIENTSOUND_H
