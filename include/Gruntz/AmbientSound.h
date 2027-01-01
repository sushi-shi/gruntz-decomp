#ifndef GRUNTZ_CAMBIENTSOUND_H
#define GRUNTZ_CAMBIENTSOUND_H

#include <rva.h>

#include <Enums.h>

GZ_ENUM_CONST_BEGIN(AmbientSoundActState)
    AMBIENT_SOUND_ACTIVE = 0x1e
GZ_ENUM_CONST_END(AmbientSoundActState)

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Wap32/CoordUnset.h>

struct AmbientPoint {
    i32 m_x;
    i32 m_y;
};

class CSoundMgr;

class CAmbientSound : public CUserBase {
public:
    CAmbientSound() {
        m_sound = NULL;
        m_volumeLevel = 0x64;
        m_isPlaying = false;
        m_listNode = NULL;
    }

    virtual ~CAmbientSound() OVERRIDE {
        m_sound = NULL;
        m_listNode = NULL;
    }

    i32 ScaleVolume(i32 volumeLevel) {
        i32 scale = m_masterVolume;
        if (scale > 5) {
            scale -= 0xf;
        }
        i32 volume = (scale * volumeLevel) / 100;
        if (m_volumeScale > 0) {
            volume = (volume * m_volumeScale) / 100;
        }
        return LTCLAMP(volume, 0, 0x64);
    }

    b32 IsListenerInRange(i32 x, i32 y) const {
        i32 firstBoxLeft = m_primaryRegion.left;
        b32 inBox = false;
        if (firstBoxLeft == COORD_UNSET) {
            inBox = true;
        } else if (x > firstBoxLeft && x < m_primaryRegion.right && y > m_primaryRegion.top
                   && y < m_primaryRegion.bottom) {
            inBox = true;
        } else {
            i32 secondBoxLeft = m_secondaryRegion.left;
            if (secondBoxLeft != COORD_UNSET && x > secondBoxLeft && x < m_secondaryRegion.right
                && y > m_secondaryRegion.top && y < m_secondaryRegion.bottom) {
                inBox = true;
            }
        }
        return inBox;
    }

    i32 SetVolumeLevel(i32 volumeLevel, i32 rampMs, b32 stopAndRewind);

    virtual void Update(i32 x, i32 y, b32 immediate);

    void FadePlayback(b32 startPlaying, i32 volumeLevel, i32 rampMs);

    void StartPlayback();

    void ApplyMasterVolume(i32 masterVolume);

    i32 InitFromKey(
        CSoundMgr* cueRegistry,
        const char* key,
        i32 volumeLevel,
        i32 masterVolume,
        RECT* region,
        i32 volumeScale
    );
    i32 InitFromSound(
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

    i32 InitFromKey(
        CSoundMgr* cueRegistry,
        const char* key,
        i32 volumeLevel,
        i32 masterVolume,
        AmbientPoint* position,
        i32 volumeScale
    );
    i32 InitFromSound(
        CDirectSoundBuffer* sound,
        i32 volumeLevel,
        i32 masterVolume,
        AmbientPoint* position,
        i32 volumeScale
    );

    AmbientPoint m_position;
};

#endif // GRUNTZ_CAMBIENTSOUND_H
