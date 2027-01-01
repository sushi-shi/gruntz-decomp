#ifndef GRUNTZ_CAMBIENTSOUNDMGR_H
#define GRUNTZ_CAMBIENTSOUNDMGR_H

#include <rva.h>

#include <Dsndmgr/SoundDevice.h>
#include <Dsndmgr/VolumeScale.h>
#include <Gruntz/SoundMgr.h>

class CAmbientSound;

class CAmbientPosSound;
class CRandomAmbientSound;

class CAmbientSoundMgr {
public:
    b32 Init(CSoundMgr* soundMgr, i32 masterVolume);
    void RemoveAll();
    void SetMasterVolume(i32 masterVolume);
    void StopAll();
    void Resume();
    void SetEnabled(b32 enabled);
    b32 IsEnabled() const {
        return m_enabled;
    }
    void SetPosition(i32 x, i32 y);
    void Term();
    CAmbientSoundMgr();
    ~CAmbientSoundMgr();

    CAmbientSound*
    Add(const char* key, i32 volumeLevel, RECT* region, i32 volumeScale, unsigned long unused);
    CAmbientSound*
    Add(CDirectSoundBuffer* sound,
        i32 volumeLevel,
        RECT* region,
        i32 volumeScale,
        unsigned long unused);
    CAmbientPosSound* AddPos(
        const char* key,
        i32 volumeLevel,
        POINT* position,
        i32 volumeScale,
        unsigned long unused
    );
    CAmbientPosSound* AddPos(
        CDirectSoundBuffer* sound,
        i32 volumeLevel,
        POINT* position,
        i32 volumeScale,
        unsigned long unused
    );

    CRandomAmbientSound* AddRandom(
        CDirectSoundBuffer* sound,
        i32 volumeLevel,
        RECT* region,
        i32 volumeScale,
        unsigned long playDurationMin,
        unsigned long playDurationMax,
        unsigned long silenceDurationMin,
        unsigned long silenceDurationMax,
        unsigned long unused
    );

    CRandomAmbientSound* AddRandom(
        const char* key,
        i32 volumeLevel,
        RECT* region,
        i32 volumeScale,
        unsigned long playDurationMin,
        unsigned long playDurationMax,
        unsigned long silenceDurationMin,
        unsigned long silenceDurationMax,
        unsigned long unused
    );

    inline void Remove(CAmbientSound* sound);

    CSoundMgr* m_soundMgr;
    i32 m_masterVolume;
    CPtrList m_list;
    b32 m_enabled;

    i32 m_listenerX;
    i32 m_listenerY;
};

inline CAmbientSoundMgr::CAmbientSoundMgr() : m_list(0xa) {
    m_soundMgr = NULL;
    m_masterVolume = VOLUME_PCT_MAX;
}

inline CAmbientSoundMgr::~CAmbientSoundMgr() {
    Term();
}

inline void CAmbientSoundMgr::SetEnabled(b32 enabled) {
    if (enabled != false) {
        if (m_enabled == false) {
            m_enabled = true;
            Resume();
        }
    } else if (m_enabled != false) {
        m_enabled = false;
        StopAll();
    }
}

#endif // GRUNTZ_CAMBIENTSOUNDMGR_H
