#ifndef GRUNTZ_SOUND_H
#define GRUNTZ_SOUND_H

#include <rva.h>

#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class SoundSample;
class CRezItm;
struct RiffWaveHeader;

class CSound : public CWapObj {
public:
    RVA(0x00158650, 0xb)
    virtual i32 IsValid() OVERRIDE {
        return m_sound != NULL;
    }

    virtual void Unload() OVERRIDE;

    virtual ~CSound() OVERRIDE;

    CSound(i32 cueId, class CWap* owner);

    i32 LoadFromWave(RiffWaveHeader* riff);
    i32 LoadFromFile(char* path);
    i32 LoadFromSource(CRezItm* source);

    i32 Play(i32 volumePercent, i32 panPercent, i32 frequencyOffsetPercent, b32 looping);

    i32 PlaySpatialized(i32 sourceX, i32 listenerX, i32 maxPanOffsetPx, i32 fullPanOffsetPx);

    i32 IsPlaying() const;

    SoundSample* const& GetSound() const {
        return m_sound;
    }

    SoundSample* m_sound;
    i32 m_lastPlayTimeMs;
    i32 m_replayDelayMs;
};
inline CSound::CSound(i32 cueId, CWap* owner) : CWapObj(owner, cueId, 0) {
    m_sound = NULL;
    m_replayDelayMs = 0;
    m_lastPlayTimeMs = 0;
}

RVA(0x00158680, 0x5b)
inline CSound::~CSound() {
    Unload();
}

#endif // GRUNTZ_SOUND_H
