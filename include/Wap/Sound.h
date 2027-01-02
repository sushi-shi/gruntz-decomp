#ifndef GRUNTZ_SOUND_H
#define GRUNTZ_SOUND_H

#include <rva.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Gruntz/FrameClock.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap/SoundState.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CRezItm;
struct RiffWaveHeader;

// PlaySpatialized takes the view and the screen for what is not given.
GZ_ENUM_CONST_BEGIN(SpatializeArgument)
    SPATIALIZE_NO_LISTENER = -1,
    SPATIALIZE_DEFAULT = 0
GZ_ENUM_CONST_END(SpatializeArgument)

class CSound : public CWapObj {
public:
    RVA(0x00158650, 0xb)
    virtual i32 IsValid() OVERRIDE {
        return m_sound != NULL;
    }

    virtual void Term() OVERRIDE;

    virtual ~CSound() OVERRIDE;

    CSound(i32 cueId, class CWap* owner);

    i32 LoadFromWave(RiffWaveHeader* riff);
    i32 LoadFromFile(char* path);
    i32 LoadFromSource(CRezItm* source);

    // clang-format off: an inserted brace pair makes the body dearer in the inline budget
    RVA(0x0001f940, 0x4c)
    b32 Play(i32 volumePercent, i32 panPercent, i32 frequencyOffsetPercent, b32 looping) {
        if (!g_soundEnabled)
            return false;
        if (g_engineTimeMs - m_lastPlayTimeMs < m_replayDelayMs)
            return false;
        m_lastPlayTimeMs = g_engineTimeMs;
        return m_sound->AcquireAndPlay(volumePercent, panPercent, frequencyOffsetPercent, looping);
    }
    // clang-format on

    i32 PlaySpatialized(i32 sourceX, i32 listenerX, i32 maxPanOffsetPx, i32 fullPanOffsetPx);

    i32 IsPlaying() const {
        return m_sound->IsPlaying();
    }

    SoundSample* const& GetSound() const {
        return m_sound;
    }

    SoundSample* m_sound;
    u32 m_lastPlayTimeMs;
    u32 m_replayDelayMs;
};
inline CSound::CSound(i32 cueId, CWap* owner) : CWapObj(owner, cueId, 0) {
    m_sound = NULL;
    m_replayDelayMs = 0;
    m_lastPlayTimeMs = 0;
}

RVA(0x00158680, 0x5b)
inline CSound::~CSound() {
    Term();
}

#endif // GRUNTZ_SOUND_H
