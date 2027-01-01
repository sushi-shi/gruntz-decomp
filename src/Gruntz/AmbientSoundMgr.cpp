#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/AmbientSoundMgr.h>

#include <Dsndmgr/SoundStream.h>
#include <Globals.h>
#include <Gruntz/AmbientSound.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/RandomAmbientSound.h>
#include <Gruntz/RandomRange.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundMgrInline.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/UserLogic.h>
#include <Lith/BDefs.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wwd/WwdGameObjectFamily.h>

#include <math.h>
#include <new>

GZ_ENUM_CONST_BEGIN(AmbientSoundConstants)
    AMBIENT_FADE_MS = 1000,
    AMBIENT_AUDIBLE_RANGE_PX = 640
GZ_ENUM_CONST_END(AmbientSoundConstants)

GZ_ENUM_CONST_BEGIN(AmbientSoundLogicState)
    AMBIENT_SOUND_UNPLACED = 0,
    AMBIENT_SOUND_PLACED = 5
GZ_ENUM_CONST_END(AmbientSoundLogicState)

GZ_ENUM_CONST_BEGIN(AmbientSoundKind)
    AMBIENT_SOUND_KIND_GLOBAL = 1,
    AMBIENT_SOUND_KIND_POSITIONED = 2
GZ_ENUM_CONST_END(AmbientSoundKind)

DATA(0x0022990c)
static i32 s_ambientSoundKind;

RVA(0x0000b5e0, 0x29)
b32 CAmbientSoundMgr::Init(CSoundMgr* soundMgr, i32 masterVolume) {
    if (soundMgr == NULL) {
        return false;
    }
    m_soundMgr = soundMgr;
    m_masterVolume = masterVolume;
    m_enabled = true;
    m_listenerX = 0;
    m_listenerY = 0;
    return true;
}

RVA(0x0000b620, 0x26)
void CAmbientSoundMgr::Term() {
    if (m_soundMgr != NULL && m_soundMgr->GetSoundStream() != NULL) {
        m_soundMgr->GetSoundStream()->ClearVolumeRamps();
    }
    RemoveAll();
    m_soundMgr = NULL;
}

RVA(0x0000b660, 0x2b)
void CAmbientSoundMgr::RemoveAll() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CAmbientSound* sound = static_cast<CAmbientSound*>(m_list.GetNext(pos));
        if (sound != NULL) {
            delete sound;
        }
    }
    m_list.RemoveAll();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0000b6a0, 0x83)
CAmbientSound* CAmbientSoundMgr::Add(
    const char* key,
    i32 volumeLevel,
    RECT* region,
    i32 volumeScale,
    unsigned long unused
) {
    CAmbientSound* obj = new CAmbientSound;
    if (obj == NULL) {
        return NULL;
    }
    if (obj->Init(m_soundMgr, key, volumeLevel, m_masterVolume, region, volumeScale) == false) {
        delete obj;
        return NULL;
    }
    obj->m_listNode = m_list.AddTail(obj);
    return obj;
}

RVA_COMPGEN(0x0000b760, 0x1e, ??_GCAmbientSound@@UAEPAXI@Z)

RVA_COMPGEN(0x0000b790, 0xf, ??1CAmbientSound@@UAE@XZ)

RVA(0x0000b7b0, 0x80)
CAmbientSound* CAmbientSoundMgr::Add(
    CDirectSoundBuffer* sound,
    i32 volumeLevel,
    RECT* region,
    i32 volumeScale,
    unsigned long unused
) {
    CAmbientSound* obj = new CAmbientSound;
    if (obj == NULL) {
        return NULL;
    }
    if (obj->Init(sound, volumeLevel, m_masterVolume, region, volumeScale) == false) {
        delete obj;
        return NULL;
    }
    obj->m_listNode = m_list.AddTail(obj);
    return obj;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0000b850, 0x83)
CAmbientPosSound* CAmbientSoundMgr::AddPos(
    const char* key,
    i32 volumeLevel,
    POINT* position,
    i32 volumeScale,
    unsigned long unused
) {
    CAmbientPosSound* obj = new CAmbientPosSound;
    if (obj == NULL) {
        return NULL;
    }
    if (obj->Init(m_soundMgr, key, volumeLevel, m_masterVolume, position, volumeScale) == false) {
        delete obj;
        return NULL;
    }
    obj->m_listNode = m_list.AddTail(obj);
    return obj;
}

RVA_COMPGEN(0x0000b910, 0x1e, ??_GCAmbientPosSound@@UAEPAXI@Z)

RVA_COMPGEN(0x0000b940, 0xf, ??1CAmbientPosSound@@UAE@XZ)

RVA(0x0000b960, 0x80)
CAmbientPosSound* CAmbientSoundMgr::AddPos(
    CDirectSoundBuffer* sound,
    i32 volumeLevel,
    POINT* position,
    i32 volumeScale,
    unsigned long unused
) {
    CAmbientPosSound* obj = new CAmbientPosSound;
    if (obj == NULL) {
        return NULL;
    }
    if (obj->Init(sound, volumeLevel, m_masterVolume, position, volumeScale) == false) {
        delete obj;
        return NULL;
    }
    obj->m_listNode = m_list.AddTail(obj);
    return obj;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0000ba00, 0xc6)
CRandomAmbientSound* CAmbientSoundMgr::AddRandom(
    const char* key,
    i32 volumeLevel,
    RECT* region,
    i32 volumeScale,
    unsigned long playDurationMin,
    unsigned long playDurationMax,
    unsigned long silenceDurationMin,
    unsigned long silenceDurationMax,
    unsigned long unused
) {
    if (playDurationMax < playDurationMin) {
        return NULL;
    }
    if (silenceDurationMax < silenceDurationMin) {
        return NULL;
    }
    CRandomAmbientSound* obj = new CRandomAmbientSound;
    if (obj == NULL) {
        return NULL;
    }
    if (obj->Init(m_soundMgr, key, volumeLevel, m_masterVolume, region, volumeScale) == false) {
        delete obj;
        return NULL;
    }
    obj->SetTimes(playDurationMin, playDurationMax, silenceDurationMin, silenceDurationMax);
    obj->m_listNode = m_list.AddTail(obj);
    return obj;
}

RVA_COMPGEN(0x0000bb10, 0x1e, ??_GCRandomAmbientSound@@UAEPAXI@Z)
RVA_COMPGEN(0x0000bb40, 0xf, ??1CRandomAmbientSound@@UAE@XZ)

RVA(0x0000bb60, 0x9b)
CRandomAmbientSound* CAmbientSoundMgr::AddRandom(
    CDirectSoundBuffer* sound,
    i32 volumeLevel,
    RECT* region,
    i32 volumeScale,
    unsigned long playDurationMin,
    unsigned long playDurationMax,
    unsigned long silenceDurationMin,
    unsigned long silenceDurationMax,
    unsigned long unused
) {
    CRandomAmbientSound* obj = new CRandomAmbientSound;
    if (obj == NULL) {
        return NULL;
    }
    if (obj->Init(sound, volumeLevel, m_masterVolume, region, volumeScale) == false) {
        delete obj;
        return NULL;
    }
    obj->SetTimes(playDurationMin, playDurationMax, silenceDurationMin, silenceDurationMax);
    obj->m_listNode = m_list.AddTail(obj);
    return obj;
}

RVA(0x0000bc30, 0x3a)
void CAmbientSoundMgr::SetMasterVolume(i32 masterVolume) {
    m_masterVolume = masterVolume;
    if (m_soundMgr->GetSoundStream() != NULL) {
        m_soundMgr->GetSoundStream()->ClearVolumeRamps();
    }
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CAmbientSound* sound = static_cast<CAmbientSound*>(m_list.GetNext(pos));
        if (sound != NULL) {
            sound->SetMasterVolume(masterVolume);
        }
    }
}

RVA(0x0000bc80, 0x44)
void CAmbientSoundMgr::StopAll() {
    if (m_soundMgr != NULL && m_soundMgr->GetSoundStream() != NULL) {
        m_soundMgr->GetSoundStream()->ClearVolumeRamps();
    }
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CAmbientSound* sound = static_cast<CAmbientSound*>(m_list.GetNext(pos));
        if (sound != NULL) {
            sound->Stop();
        }
    }
}

RVA(0x0000bcf0, 0x43)
void CAmbientSoundMgr::Resume() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CAmbientSound* sound = static_cast<CAmbientSound*>(m_list.GetNext(pos));
        if (sound != NULL) {
            sound->m_isPlaying = false;
            sound->Update(m_listenerX, m_listenerY, true);
        }
    }

    m_soundMgr->TickVolumeRamps();
}

RVA(0x0000bd60, 0x4b)
void CAmbientSoundMgr::SetPosition(i32 x, i32 y) {
    m_listenerX = x;
    m_listenerY = y;
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CAmbientSound* sound = static_cast<CAmbientSound*>(m_list.GetNext(pos));
        if (sound != NULL) {
            sound->Update(x, y, false);
        }
    }

    m_soundMgr->TickVolumeRamps();
}

RVA(0x0000bdd0, 0x53)
b32 CAmbientSound::Init(
    CSoundMgr* soundMgr,
    const char* key,
    i32 volumeLevel,
    i32 masterVolume,
    RECT* region,
    i32 volumeScale
) {
    CSound* cue = soundMgr->FindCue(key);
    if (cue == NULL) {
        return false;
    }
    return Init(cue->GetSound(), volumeLevel, masterVolume, region, volumeScale);
}

RVA(0x0000be50, 0x8f)
b32 CAmbientSound::Init(
    CDirectSoundBuffer* sound,
    i32 volumeLevel,
    i32 masterVolume,
    RECT* region,
    i32 volumeScale
) {
    if (sound == NULL) {
        return false;
    }
    m_sound = sound;
    m_volumeLevel = volumeLevel;
    m_masterVolume = masterVolume;
    m_volumeScale = volumeScale;
    m_panPercent = 0;
    m_isPlaying = false;
    if (region != NULL) {
        m_primaryRegion = *region;
    } else {
        m_primaryRegion.left = COORD_UNSET;
    }
    if (m_primaryRegion.left == 0 && m_primaryRegion.top == 0 && m_primaryRegion.right == 0
        && m_primaryRegion.bottom == 0) {
        m_primaryRegion.left = COORD_UNSET;
    }
    m_secondaryRegion.left = COORD_UNSET;
    return true;
}

RVA(0x0000bf10, 0x72)
void CAmbientSound::SetMasterVolume(i32 masterVolume) {
    if (m_masterVolume == masterVolume) {
        return;
    }
    m_masterVolume = masterVolume;
    SetVolume(m_volumeLevel);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0000bfb0, 0xa9)
void CAmbientSound::Restart() {
    i32 volumeLevel = m_volumeLevel;
    if (m_sound == NULL || m_isPlaying != false) {
        return;
    }
    if (g_gameReg->IsSoundEnabled() == false || g_gameReg->m_worldSounds->IsEnabled() == false) {
        return;
    }
    m_sound->ApplyAndPlay(1, m_panPercent, 0, true);
    SetVolume(volumeLevel);
    m_volumeLevel = volumeLevel;
    m_isPlaying = true;
}

RVA(0x0000c090, 0x118)
void CAmbientSound::Update(i32 x, i32 y, b32 immediate) {
    if (m_primaryRegion.left == COORD_UNSET) {
        if (m_isPlaying != false) {
            return;
        }
        i32 volumeLevel = m_volumeLevel;
        if (m_sound == NULL || volumeLevel == 0) {
            return;
        }
        if (g_gameReg->IsSoundEnabled() == false
            || g_gameReg->m_worldSounds->IsEnabled() == false) {
            return;
        }
        m_sound->ApplyAndPlay(1, m_panPercent, 0, true);
        SetVolume(VOLUME_PCT_MAX, 0, false);
        m_volumeLevel = VOLUME_PCT_MAX;
        m_isPlaying = true;
        return;
    }

    b32 inRange = IsInRegion(x, y);
    if (m_isPlaying == false) {
        if (inRange == false) {
            return;
        }
        if (g_gameReg->IsSoundEnabled() == false
            || g_gameReg->m_worldSounds->IsEnabled() == false) {
            return;
        }
        if (immediate != false) {
            if (m_sound != NULL) {
                m_sound->ApplyAndPlay(1, m_panPercent, 0, true);
                SetVolume(VOLUME_PCT_MAX, 0, false);
                m_volumeLevel = VOLUME_PCT_MAX;
                m_isPlaying = true;
            }
        } else {
            SetPlaying(true, VOLUME_PCT_MAX, AMBIENT_FADE_MS);
        }
    } else if (inRange == false) {
        SetPlaying(false, 0, AMBIENT_FADE_MS);
    }
}

RVA(0x0000c200, 0x7e)
void CAmbientSound::SetVolume(i32 volumeLevel, unsigned long rampMs, b32 stopAndRewind) {
    m_volumeLevel = volumeLevel;
    i32 volumePct = GetScaledVolume();
    if (rampMs == 0) {
        m_sound->SetVolumePercent(volumePct);
    } else {
        m_sound->RampVolumeTo(volumePct, rampMs, stopAndRewind);
    }
}

RVA(0x0000c2a0, 0x19e)
void CAmbientSound::SetPlaying(b32 playing, i32 volumeLevel, unsigned long rampMs) {
    if (m_sound == NULL) {
        return;
    }
    if (playing != false) {
        if (m_isPlaying != false) {
            return;
        }
        if (g_gameReg->IsSoundEnabled() == false
            || g_gameReg->m_worldSounds->IsEnabled() == false) {
            return;
        }
        if (rampMs == 0) {
            m_sound->ApplyAndPlay(1, m_panPercent, 0, true);
            SetVolume(volumeLevel);
        } else {
            m_sound->ApplyAndPlay(1, m_panPercent, 0, true);
            RampVolume(volumeLevel, rampMs, false);
        }
        m_volumeLevel = volumeLevel;
        m_isPlaying = true;
    } else {
        if (m_isPlaying == false) {
            return;
        }
        if (rampMs == 0) {
            m_sound->Stop();
        } else {
            RampVolume(0, rampMs, true);
        }
        m_isPlaying = false;
    }
}

RVA(0x0000c4b0, 0x53)
b32 CAmbientPosSound::Init(
    CSoundMgr* soundMgr,
    const char* key,
    i32 volumeLevel,
    i32 masterVolume,
    POINT* position,
    i32 volumeScale
) {
    CSound* cue = soundMgr->FindCue(key);
    if (cue == NULL) {
        return false;
    }
    return Init(cue->GetSound(), volumeLevel, masterVolume, position, volumeScale);
}

RVA(0x0000c530, 0x51)
b32 CAmbientPosSound::Init(
    CDirectSoundBuffer* sound,
    i32 volumeLevel,
    i32 masterVolume,
    POINT* position,
    i32 volumeScale
) {
    if (sound == NULL) {
        return false;
    }
    if (position == NULL) {
        return false;
    }
    m_sound = sound;
    m_volumeLevel = volumeLevel;
    m_masterVolume = masterVolume;
    m_panPercent = 0;
    m_volumeScale = volumeScale;
    m_isPlaying = false;
    m_position = *position;
    return true;
}

RVA(0x0000c5b0, 0x1df)
void CAmbientPosSound::Update(i32 x, i32 y, b32 immediate) {
    i32 dx = abs(m_position.x - x);
    i32 dy = abs(m_position.y - y);
    i32 dist2 = SQR(dx) + SQR(dy);
    if (dx > AMBIENT_AUDIBLE_RANGE_PX || dy > AMBIENT_AUDIBLE_RANGE_PX) {
        if (m_sound != NULL && m_isPlaying != false) {
            m_sound->Stop();
            m_isPlaying = false;
        }
        return;
    }

    i32 dist = static_cast<i32>(sqrt(static_cast<double>(dist2)));
    i32 vol = VOLUME_PCT_MAX - dist / 12;
    if (vol > VOLUME_PCT_MAX) {
        vol = VOLUME_PCT_MAX;
    } else if (vol < 0) {
        vol = 0;
    }
    i32 pan = dx / 4;
    if (pan > 100) {
        pan = 100;
    } else if (pan < 0) {
        pan = 0;
    }
    if (m_position.x < x) {
        pan = -pan;
    }

    SetVolume(vol);
    m_panPercent = pan;
    m_sound->SetPanPercent(pan);

    if (m_isPlaying != false || m_sound == NULL) {
        return;
    }
    if (g_gameReg->IsSoundEnabled() == false || g_gameReg->m_worldSounds->IsEnabled() == false) {
        return;
    }
    m_sound->ApplyAndPlay(1, m_panPercent, 0, true);
    SetVolume(vol);
    m_volumeLevel = vol;
    m_isPlaying = true;
}

RVA(0x0000c810, 0x18)
i32 GlobalAmbientSound(CDynamic* obj) {
    s_ambientSoundKind = AMBIENT_SOUND_KIND_GLOBAL;
    return AmbientSound(obj);
}

RVA(0x0000c840, 0x13d)
i32 AmbientSound(CDynamic* obj) {
    CLogic* record = obj->GetLogicRecord();
    CSprite* sprite = static_cast<CSprite*>(obj);
    if (record->m_eventCode == AMBIENT_SOUND_UNPLACED) {
        obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
        obj->Hide();
        if (record->GetDispatch() == GlobalAmbientSound) {
            obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        } else {
            obj->ClearFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        }
        CSound* cue = sprite->m_soundCue;
        if (cue != NULL && g_gameReg != NULL) {
            RECT region;
            CopyRect(&region, &obj->m_area);
            if (record->m_minX > 0 || record->m_maxX > 0) {
                SetRect(&region, record->m_minX, record->m_minY, record->m_maxX, record->m_maxY);
            }
            if (g_gameReg->m_worldSounds != NULL) {
                CAmbientSound* placed;
                if (obj->m_extent.top > 0) {
                    placed = g_gameReg->m_worldSounds->AddRandom(
                        cue->GetSound(),
                        VOLUME_PCT_MAX,
                        &region,
                        obj->GetDamage(),
                        obj->m_extent.left,
                        obj->m_extent.top,
                        obj->m_extent.right,
                        obj->m_extent.bottom,
                        0
                    );
                } else {
                    placed =
                        g_gameReg->m_worldSounds
                            ->Add(cue->GetSound(), VOLUME_PCT_MAX, &region, obj->GetDamage(), 0);
                }
                if (placed != NULL && obj->m_switchRect.top > 0) {
                    placed->m_secondaryRegion = obj->m_switchRect;
                }
            }
        }
        obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        record->SetEventCode(AMBIENT_SOUND_PLACED);
    }
    return 1;
}

RVA(0x0000c9d0, 0x18)
i32 AmbientPosSound(CDynamic* obj) {
    s_ambientSoundKind = AMBIENT_SOUND_KIND_POSITIONED;
    return SpotAmbientSound(obj);
}

inline void CAmbientSoundMgr::Remove(CAmbientSound* sound) {
    sound->Stop();
    if (sound->m_listNode != NULL) {
        m_list.RemoveAt(sound->m_listNode);
        delete sound;
    }
}

RVA(0x0000ca00, 0xf0)
i32 SpotAmbientSound(CDynamic* obj) {
    CLogic* record = obj->GetLogicRecord();
    CSprite* sprite = static_cast<CSprite*>(obj);
    switch (record->m_eventCode) {
        case AMBIENT_SOUND_UNPLACED: {
            obj->Hide();
            obj->AddFlags(
                IDX(WWD_GAME_OBJECT_FLAG_NO_HIT | WWD_GAME_OBJECT_FLAG_DISPATCH_LEAVE_ACTIVE_REGION)
            );
            obj->ClearFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
            record->m_positionedSound = NULL;
            CSound* cue = sprite->m_soundCue;
            if (cue != NULL && g_gameReg != NULL) {
                CAmbientSoundMgr* worldSounds = g_gameReg->m_worldSounds;
                if (worldSounds != NULL) {
                    POINT position;
                    position.x = obj->m_screenX;
                    position.y = obj->m_screenY;
                    CAmbientPosSound* placed = worldSounds->AddPos(
                        cue->GetSound(),
                        VOLUME_PCT_MAX,
                        &position,
                        obj->GetDamage(),
                        0
                    );
                    if (placed != NULL) {
                        record->m_positionedSound = placed;
                    }
                }
            }
            record->SetEventCode(AMBIENT_SOUND_PLACED);
            break;
        }
        case ACT_LEAVE_ACTIVE_REGION: {
            CAmbientPosSound* sound = record->m_positionedSound;
            if (sound != NULL) {
                g_gameReg->m_worldSounds->Remove(sound);
                record->m_positionedSound = NULL;
                record->SetEventCode(AMBIENT_SOUND_UNPLACED);
            }
            break;
        }
    }
    return 1;
}

RVA(0x0000cb30, 0x168)
void CRandomAmbientSound::Update(i32 x, i32 y, b32 immediate) {
    b32 inRange = false;
    if (m_primaryRegion.left == COORD_UNSET || IsInRegion(x, y)) {
        inRange = true;
    }
    if (inRange == false) {
        if (m_isPlaying != false && m_sound != NULL) {
            SetVolume(0, AMBIENT_FADE_MS, true);
            m_isPlaying = false;
        }
        m_playPhase = false;
        return;
    }

    if (immediate != false && m_playPhase != false && m_isPlaying != false) {
        return;
    }

    CountDown(m_countdownMs, g_frameDelta);
    if (m_countdownMs != 0) {
        return;
    }

    m_playPhase ^= 1;
    if (m_playPhase != false) {
        m_countdownMs = RandRange(g_gameReg, m_playDuration.GetMin(), m_playDuration.GetMax());
        i32 fadeMs = m_countdownMs / 2;
        if (fadeMs > AMBIENT_FADE_MS) {
            fadeMs = AMBIENT_FADE_MS;
        }
        SetPlaying(true, VOLUME_PCT_MAX, fadeMs);
    } else {
        m_countdownMs =
            RandRange(g_gameReg, m_silenceDuration.GetMin(), m_silenceDuration.GetMax());
        i32 fadeMs = m_countdownMs / 2;
        if (fadeMs > AMBIENT_FADE_MS) {
            fadeMs = AMBIENT_FADE_MS;
        }
        SetPlaying(false, VOLUME_PCT_MAX, fadeMs);
    }
}

RVA(0x0000cd00, 0x46)
i32 CGruntzMgr::GetRandomNumber() {
    i32 seed;
    return ::GetRandomNumber();
}

RVA(0x0000cd70, 0xe5)
void CRandomAmbientSound::SetTimes(
    unsigned long playDurationMin,
    unsigned long playDurationMax,
    unsigned long silenceDurationMin,
    unsigned long silenceDurationMax
) {
    m_playDuration.Set(playDurationMin, playDurationMax);
    m_silenceDuration.Set(silenceDurationMin, silenceDurationMax);
    m_countdownMs = RandRange(playDurationMin, playDurationMax);
    m_playPhase = true;
}
