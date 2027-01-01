#ifndef GRUNTZ_CAMBIENTSOUND_H
#define GRUNTZ_CAMBIENTSOUND_H

#include <rva.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/VolumeScale.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Wap32/CoordUnset.h>

class CSoundMgr;

class CAmbientSound : public CUserBase {
public:
    CAmbientSound() {
        m_sound = NULL;
        m_volumeLevel = VOLUME_PCT_MAX;
        m_isPlaying = false;
        m_listNode = NULL;
    }

    virtual ~CAmbientSound() OVERRIDE {
        m_sound = NULL;
        m_listNode = NULL;
    }

    i32 GetScaledVolume() const {
        i32 scale = m_masterVolume;
        if (scale > 5) {
            scale -= 15;
        }
        i32 volume = (scale * m_volumeLevel) / 100;
        if (m_volumeScale > 0) {
            volume = (volume * m_volumeScale) / 100;
        }
        return LTCLAMP(volume, 0, VOLUME_PCT_MAX);
    }

    b32 IsInRegion(i32 x, i32 y) const {
        if (x > m_primaryRegion.left && x < m_primaryRegion.right && y > m_primaryRegion.top
            && y < m_primaryRegion.bottom) {
            return true;
        }
        if (m_secondaryRegion.left != COORD_UNSET && x > m_secondaryRegion.left
            && x < m_secondaryRegion.right && y > m_secondaryRegion.top
            && y < m_secondaryRegion.bottom) {
            return true;
        }
        return false;
    }

    void Stop() {
        if (m_sound != NULL) {
            m_sound->Stop();
            m_isPlaying = false;
        }
    }

    void SetVolume(i32 volumeLevel) {
        m_volumeLevel = volumeLevel;
        m_sound->SetVolumePercent(GetScaledVolume());
    }

    void RampVolume(i32 volumeLevel, unsigned long rampMs, b32 stopAndRewind) {
        m_volumeLevel = volumeLevel;
        m_sound->RampVolumeTo(GetScaledVolume(), rampMs, stopAndRewind);
    }

    void SetVolume(i32 volumeLevel, unsigned long rampMs, b32 stopAndRewind);

    virtual void Update(i32 x, i32 y, b32 immediate);

    void SetPlaying(b32 playing, i32 volumeLevel, unsigned long rampMs);

    void Restart();

    void SetMasterVolume(i32 masterVolume);

    b32 Init(
        CSoundMgr* soundMgr,
        const char* key,
        i32 volumeLevel,
        i32 masterVolume,
        RECT* region,
        i32 volumeScale
    );
    b32 Init(
        CDirectSoundBuffer* sound,
        i32 volumeLevel,
        i32 masterVolume,
        RECT* region,
        i32 volumeScale
    );

    CDirectSoundBuffer* m_sound;
    i32 m_volumeLevel;
    i32 m_masterVolume;
    i32 m_volumeScale;
    b32 m_isPlaying;
    RECT m_primaryRegion;
    RECT m_secondaryRegion;
    i32 m_panPercent;
    POSITION m_listNode;
};

class CAmbientPosSound : public CAmbientSound {
public:
    virtual void Update(i32 x, i32 y, b32 immediate) OVERRIDE;

    b32 Init(
        CSoundMgr* soundMgr,
        const char* key,
        i32 volumeLevel,
        i32 masterVolume,
        POINT* position,
        i32 volumeScale
    );
    b32 Init(
        CDirectSoundBuffer* sound,
        i32 volumeLevel,
        i32 masterVolume,
        POINT* position,
        i32 volumeScale
    );

    POINT m_position;
};

#endif // GRUNTZ_CAMBIENTSOUND_H
