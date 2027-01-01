#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/AmbientSoundMgr.h>

#include <Dsndmgr/SoundStream.h>
#include <Globals.h>
#include <Gruntz/AmbientSound.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/RandomAmbientSound.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Lith/BDefs.h>
#include <Logic/UserLogic.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Wap/Dynamic.h>
#include <Wap/SoundMgr.h>
#include <Wap32/CoordUnset.h>

#include <math.h>
#include <new>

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
void CAmbientSoundMgr::Restart() {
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
    CSound* cue = soundMgr->GetSound(key);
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
    SetVolume(m_volumeLevel, 0, false);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0000bfb0, 0xa9)
void CAmbientSound::Restart() {
    i32 volumeLevel = m_volumeLevel;
    SetPlaying(true, volumeLevel, 0);
}

RVA(0x0000c090, 0x118)
void CAmbientSound::Update(i32 x, i32 y, b32 immediate) {
    if (m_primaryRegion.left == COORD_UNSET) {
        if (m_isPlaying == false) {
            // Retail bug: the volume stands where true should, and the full volume where the
            // sound's own should. Both have the same value for every sound the game makes.
            SetPlaying(m_volumeLevel, VOLUME_PCT_MAX, 0);
        }
        return;
    }

    b32 inRange = IsInRegion(x, y);
    if (m_isPlaying == false) {
        if (inRange == false) {
            return;
        }
        if (g_pGruntzMgr->IsSoundEnabled() == false
            || g_pGruntzMgr->GetAmbientSoundMgr()->IsEnabled() == false) {
            return;
        }
        if (immediate != false) {
            SetPlaying(true, VOLUME_PCT_MAX, 0);
        } else {
            SetPlaying(true, VOLUME_PCT_MAX, AMBIENT_FADE_MS);
        }
    } else if (inRange == false) {
        SetPlaying(false, 0, AMBIENT_FADE_MS);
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
    CSound* cue = soundMgr->GetSound(key);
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

    SetVolume(vol, 0, false);
    m_panPercent = pan;
    m_sound->SetPanPercent(pan);

    if (m_isPlaying == false) {
        SetPlaying(true, vol, 0);
    }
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
    if (record->EventCode() == AMBIENT_SOUND_UNPLACED) {
        obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
        obj->Hide();
        if (record->GetDispatch() == GlobalAmbientSound) {
            obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        } else {
            obj->ClearFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        }
        CSound* cue = sprite->GetSoundCue();
        if (cue != NULL && g_pGruntzMgr != NULL) {
            RECT region;
            CopyRect(&region, &obj->m_hitRect);
            if (record->GetMinX() > 0 || record->GetMaxX() > 0) {
                SetRect(
                    &region,
                    record->GetMinX(),
                    record->GetMinY(),
                    record->GetMaxX(),
                    record->GetMaxY()
                );
            }
            if (g_pGruntzMgr->GetAmbientSoundMgr() != NULL) {
                CAmbientSound* placed;
                if (obj->m_moveRect.top > 0) {
                    placed = g_pGruntzMgr->GetAmbientSoundMgr()->AddRandom(
                        cue->GetSound(),
                        VOLUME_PCT_MAX,
                        &region,
                        obj->GetDamage(),
                        obj->m_moveRect.left,
                        obj->m_moveRect.top,
                        obj->m_moveRect.right,
                        obj->m_moveRect.bottom,
                        0
                    );
                } else {
                    placed =
                        g_pGruntzMgr->GetAmbientSoundMgr()
                            ->Add(cue->GetSound(), VOLUME_PCT_MAX, &region, obj->GetDamage(), 0);
                }
                if (placed != NULL && obj->m_attackRect.top > 0) {
                    placed->m_secondaryRegion = obj->m_attackRect;
                }
            }
        }
        obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        record->SetState(AMBIENT_SOUND_PLACED);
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
    switch (record->EventCode()) {
        case AMBIENT_SOUND_UNPLACED: {
            obj->Hide();
            obj->AddFlags(
                IDX(WWD_GAME_OBJECT_FLAG_NO_HIT | WWD_GAME_OBJECT_FLAG_DISPATCH_LEAVE_ACTIVE_REGION)
            );
            obj->ClearFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
            record->SetPositionedSound(NULL);
            CSound* cue = sprite->GetSoundCue();
            if (cue != NULL && g_pGruntzMgr != NULL) {
                CAmbientSoundMgr* worldSounds = g_pGruntzMgr->GetAmbientSoundMgr();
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
                        record->SetPositionedSound(placed);
                    }
                }
            }
            record->SetState(AMBIENT_SOUND_PLACED);
            break;
        }
        case ACT_LEAVE_ACTIVE_REGION: {
            CAmbientPosSound* sound = record->GetPositionedSound();
            if (sound != NULL) {
                g_pGruntzMgr->GetAmbientSoundMgr()->Remove(sound);
                record->SetPositionedSound(NULL);
                record->SetState(AMBIENT_SOUND_UNPLACED);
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
        if (m_isPlaying != false) {
            SetPlaying(false, 0, AMBIENT_FADE_MS);
        }
        m_playPhase = false;
        return;
    }

    // Retail bug: Restart, the only caller that asks for this, has just cleared m_isPlaying. A
    // sound that was playing stays silent until its next turn.
    if (immediate != false && m_playPhase != false && m_isPlaying != false) {
        SetPlaying(true, VOLUME_PCT_MAX, 0);
        return;
    }

    CountDown(m_countdownMs, g_frameDelta);
    if (m_countdownMs != 0) {
        return;
    }

    m_playPhase ^= 1;
    if (m_playPhase != false) {
        m_countdownMs =
            g_pGruntzMgr->GetRandomNumber(m_playDuration.GetMin(), m_playDuration.GetMax());
        i32 fadeMs = m_countdownMs / 2;
        if (fadeMs > AMBIENT_FADE_MS) {
            fadeMs = AMBIENT_FADE_MS;
        }
        SetPlaying(true, VOLUME_PCT_MAX, fadeMs);
    } else {
        m_countdownMs =
            g_pGruntzMgr->GetRandomNumber(m_silenceDuration.GetMin(), m_silenceDuration.GetMax());
        i32 fadeMs = m_countdownMs / 2;
        if (fadeMs > AMBIENT_FADE_MS) {
            fadeMs = AMBIENT_FADE_MS;
        }
        SetPlaying(false, VOLUME_PCT_MAX, fadeMs);
    }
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
    m_countdownMs = g_pGruntzMgr->GetRandomNumber(playDurationMin, playDurationMax);
    m_playPhase = true;
}
