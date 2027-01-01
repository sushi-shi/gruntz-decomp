#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawWorkerList.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Dsndmgr/SoundStream.h>
#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObjInline.h>

#include <dsound.h>

#define SAMPLE_BUFFER_CAPS                                                                         \
    (DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT | DSBCAPS_LOCSOFTWARE | DSBCAPS_STATIC)

DATA(0x0021ab20)
b32 g_soundEnabled = true;
DATA(0x0021ab24)
i32 g_soundVolumePercent = VOLUME_PCT_MAX;

RVA(0x00157a80, 0x51)
b32 CSoundMgr::BindSoundStream(b32 allowUnavailable) {
    CWap* mgr = GetWorld();
    if (mgr == NULL) {
        return false;
    }
    SoundStream* stream = mgr->GetSoundStream();
    if (!allowUnavailable) {
        if (stream == NULL) {
            return false;
        }
        if (!stream->m_initialized) {
            return false;
        }
    }
    if (stream == NULL) {
        m_silentMode = true;
    } else {
        m_silentMode = false;
    }
    m_soundStream = stream;
    g_soundVolumePercent = VOLUME_PCT_MAX;
    return true;
}

RVA(0x00157ae0, 0x11)
void CSoundMgr::Unload() {
    ClearCues();
    m_soundStream = NULL;
}

RVA(0x00157b00, 0xb2)
void CSoundMgr::RemoveCue(CSound* cue) {
    if (cue == NULL) {
        return;
    }
    POSITION pos = m_cues.GetStartPosition();
    CString key;
    CSound* mappedCue = NULL;
    while (pos != NULL) {
        MapGetNext(m_cues, pos, key, mappedCue);
        if (cue == mappedCue) {
            m_cues.RemoveKey(key);
            delete cue;
            return;
        }
    }
}

RVA(0x00157bc0, 0xa2)
void CSoundMgr::ClearCues() {
    POSITION pos = m_cues.GetStartPosition();
    CString key;
    CSound* cue = NULL;
    while (pos != NULL) {
        MapGetNext(m_cues, pos, key, cue);
        if (cue != NULL) {
            delete cue;
        }
    }
    m_cues.RemoveAll();
}

RVA(0x00157c70, 0xf8)
i32 CSoundMgr::RemoveWithPrefix(const char* prefix, const char* separator) {
    CString match(prefix);
    match += separator;
    i32 prefixLength = match.GetLength();
    CString key;
    CSound* cue = NULL;
    POSITION pos = m_cues.GetStartPosition();
    i32 removedCount = 0;
    while (pos != NULL) {
        MapGetNext(m_cues, pos, key, cue);
        if (strncmp(key, match, prefixLength) == 0) {
            m_cues.RemoveKey(key);
            if (cue != NULL) {
                delete cue;
            }
            ++removedCount;
        }
    }
    return removedCount;
}

RVA(0x00157d70, 0x90)
CSound* CSoundMgr::LoadCueFromSource(const char* key, CRezItm* source) {
    if (m_silentMode) {
        return NULL;
    }
    CSound* cue = new CSound(CueCount(), m_world);
    if (cue == NULL) {
        return NULL;
    }
    if (!cue->LoadFromSource(source)) {
        delete cue;
        return NULL;
    }
    ADD_SOUND_CUE_ENTRY(cue, key);
    return cue;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00157e00, 0x90)
CSound* CSoundMgr::LoadCueFromFile(const char* key, char* path) {
    if (m_silentMode) {
        return NULL;
    }
    CSound* cue = new CSound(CueCount(), m_world);
    if (cue == NULL) {
        return NULL;
    }
    if (!cue->LoadFromFile(path)) {
        delete cue;
        return NULL;
    }
    ADD_SOUND_CUE_ENTRY(cue, key);
    return cue;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00157e90, 0x23)
CSound* CSoundMgr::LoadNamedCue(CRezItm* source) {
    if (m_silentMode) {
        return NULL;
    }
    if (source == NULL) {
        return NULL;
    }
    return LoadCueFromSource(source->GetName(), source);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00157ec0, 0x20)
void CSoundMgr::AddCue(CSound* cue, const char* key) {
    ADD_SOUND_CUE_ENTRY(cue, key);
}

RVA(0x00157ee0, 0x1c6)
i32 CSoundMgr::LoadFromTree(CRezDir* tree, const char* prefix, const char* separator) {
    if (m_silentMode) {
        return 0;
    }
    i32 count = 0;
    char* cueKey = new char[0x100];
    if (cueKey == NULL) {
        return 0;
    }
    cueKey[0] = 0;
    CRezDir* node = static_cast<CRezDir*>(tree->GetFirstSubDir());
    while (node != NULL) {
        if (prefix != NULL && *prefix != 0) {
            sprintf(cueKey, "%s%s%s", prefix, separator, node->GetDirName());
        } else {
            strcpy(cueKey, node->GetDirName());
        }
        count += LoadFromTree(node, cueKey, separator);
        node = static_cast<CRezDir*>(tree->GetNextSubDir(node));
    }

    CRezTyp* file = tree->GetFirstType();
    while (file != NULL) {
        CRezItm* source = tree->GetFirstItem(file);
        while (source != NULL) {
            if (source->GetType() == REZ_TAG_WAV) {
                if (prefix != NULL && *prefix != 0) {
                    sprintf(cueKey, "%s%s%s", prefix, separator, source->GetName());
                } else {
                    strcpy(cueKey, source->GetName());
                }
                CSound* cue = GetSound(cueKey);
                if (cue == NULL) {
                    if (LoadCueFromSource(cueKey, source) != NULL) {
                        ++count;
                    }
                }
            }
            source = tree->GetNextItem(source);
        }
        file = tree->GetNextType(file);
    }
    delete[] cueKey;
    return count;
}

RVA(0x001580b0, 0xf6)
i32 CSoundMgr::SumAudioBytes(const char* prefix) {
    if (m_silentMode) {
        return 0;
    }
    POSITION pos = m_cues.GetStartPosition();
    i32 sum = 0;
    CSound* cue = NULL;
    CString key;
    while (pos != NULL) {
        cue = NULL;
        MapGetNext(m_cues, pos, key, cue);
        if (cue != NULL) {
            if (prefix == NULL || *prefix == 0) {
                sum += cue->GetSound()->m_sampleCount;
            } else if (strncmp(key, prefix, strlen(prefix)) == 0) {
                sum += cue->GetSound()->m_sampleCount;
            }
        }
    }
    return sum;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001581b0, 0x5b)
b32 CSoundMgr::PlaySpatializedCue(
    const char* key,
    i32 sourceX,
    i32 maxPanOffsetPx,
    i32 fullPanOffsetPx
) {
    CGameLevel* level = GetWorld()->GetLevel();
    if (level != NULL && level->m_mainPlane != NULL && !m_silentMode) {
        CSound* cue = GetSound(key);
        if (cue != NULL) {
            return cue->PlaySpatialized(sourceX, -1, maxPanOffsetPx, fullPanOffsetPx);
        }
    }
    return false;
}

RVA(0x00158210, 0xaa)
CSound* CSoundMgr::GetFirstCue() {
    if (m_silentMode) {
        return NULL;
    }
    POSITION pos = m_cues.GetStartPosition();
    if (pos == NULL) {
        return NULL;
    }
    CSound* cue = NULL;
    CString key;
    MapGetNext(m_cues, pos, key, cue);
    return cue;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001582c0, 0xf6)
CSound* CSoundMgr::GetNextCueAfter(CSound* target) {
    if (target == NULL) {
        return NULL;
    }
    if (m_silentMode) {
        return NULL;
    }
    POSITION pos = m_cues.GetStartPosition();
    if (pos == NULL) {
        return NULL;
    }
    CSound* cue = NULL;
    CString key;
    while (pos != NULL) {
        MapGetNext(m_cues, pos, key, cue);
        if (cue == target) {
            if (pos == NULL) {
                return NULL;
            }
            cue = NULL;
            MapGetNext(m_cues, pos, key, cue);
            return cue;
        }
    }
    return NULL;
}

RVA(0x001583c0, 0xdc)
b32 CSoundMgr::HasWithPrefix(const char* prefix) {
    i32 prefixLength = strlen(prefix);
    CString key;
    CSound* cue = NULL;
    POSITION pos = m_cues.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_cues, pos, key, cue);
        if (strncmp(key, prefix, prefixLength) == 0) {
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001584a0, 0x43)
b32 CSoundMgr::ConfigurePrimaryFromFirstCue(b32 startPrimary) {
    if (m_soundStream == NULL) {
        return false;
    }
    CSound* cue = GetFirstCue();
    if (cue == NULL) {
        return false;
    }

    if (cue->GetSound() == NULL) {
        return false;
    }
    return ConfigurePrimaryFromCue(cue, startPrimary) != 0;
}

RVA(0x001584f0, 0x80)
b32 CSoundMgr::ConfigurePrimaryFromCue(CSound* cue, b32 startPrimary) {
    if (cue == NULL) {
        return false;
    }
    if (m_soundStream == NULL) {
        return false;
    }

    WAVEFORMATEX fmt;
    if (!cue->GetSound()->GetFormat(&fmt, sizeof(fmt), NULL)) {
        return false;
    }
    if (!m_soundStream->SetPrimaryFormat(&fmt)) {
        return false;
    }
    if (startPrimary) {
        if (!m_soundStream->StartPrimaryBuffer()) {
            return false;
        }
    }
    return true;
}

RVA(0x00158570, 0xd4)
CString CSoundMgr::FindCueKey(CSound* target) {
    CString key;
    if (target == NULL) {
        return key;
    }
    CSound* cue = NULL;
    POSITION pos = m_cues.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_cues, pos, key, cue);
        if (cue == target) {
            return key;
        }
    }
    key.Empty();
    return key;
}

RVA_COMPGEN(0x00158660, 0x1e, ??_GCSound@@UAEPAXI@Z)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001586e0, 0x34)
b32 CSound::LoadFromWave(RiffWaveHeader* riff) {
    CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
    if (!dev) {
        return false;
    }
    m_sound = dev->LoadSample(riff, SAMPLE_BUFFER_CAPS, 0);
    return m_sound != NULL;
}

RVA(0x00158720, 0x34)
b32 CSound::LoadFromFile(char* path) {
    CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
    if (!dev) {
        return false;
    }
    m_sound = dev->LoadSampleFile(path, SAMPLE_BUFFER_CAPS, 0);
    return m_sound != NULL;
}

RVA(0x00158760, 0x59)
b32 CSound::LoadFromSource(CRezItm* source) {
    u8* blob = source->Load();
    if (blob == NULL) {
        return false;
    }
    CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
    b32 loaded;
    if (dev == NULL) {
        loaded = false;
    } else {
        RecordBytes<RiffWaveHeader> riff;
        riff.m_bytes = blob;
        m_sound = dev->LoadSample(riff.m_rec, SAMPLE_BUFFER_CAPS, 0);
        loaded = m_sound != NULL;
    }
    source->UnLoad();
    return loaded;
}

RVA(0x001587c0, 0x23)
void CSound::Unload() {
    if (m_sound != NULL) {
        CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
        if (dev != NULL) {
            dev->DestroyBuffer(m_sound);
            m_sound = NULL;
        }
    }
}

RVA(0x001587f0, 0xf1)
b32 CSound::PlaySpatialized(i32 sourceX, i32 listenerX, i32 maxPanOffsetPx, i32 fullPanOffsetPx) {
    if (!g_soundEnabled) {
        return false;
    }
    if (listenerX <= 0) {
        listenerX = GetWorld()->GetLevel()->m_mainPlane->GetScrollPixelX();
    }
    if (maxPanOffsetPx <= 0) {
        maxPanOffsetPx = GetWorld()->GetDisplayBuffers()->GetFrontSurface()->GetWidth() * 4;
    }
    if (fullPanOffsetPx <= 0) {
        fullPanOffsetPx = GetWorld()->GetDisplayBuffers()->GetFrontSurface()->GetWidth() / 3;
    }

    i32 panOffsetPx = sourceX - listenerX;
    if (panOffsetPx >= 0) {
        if (panOffsetPx >= maxPanOffsetPx || panOffsetPx >= fullPanOffsetPx) {
            panOffsetPx = min(maxPanOffsetPx, fullPanOffsetPx);
        }
    } else {
        i32 absPanOffsetPx = abs(panOffsetPx);
        if (absPanOffsetPx >= maxPanOffsetPx || absPanOffsetPx >= fullPanOffsetPx) {
            panOffsetPx = -min(maxPanOffsetPx, fullPanOffsetPx);
        }
    }
    i32 panPercent = (panOffsetPx * VOLUME_PCT_MAX) / fullPanOffsetPx;

    i32 volumePercent = abs(VOLUME_PCT_MAX);
    if (g_soundVolumePercent != VOLUME_PCT_MAX) {
        volumePercent = static_cast<i32>(volumePercent * (g_soundVolumePercent * 0.01f));
    }
    return m_sound->AcquireAndPlay(volumePercent, panPercent, 0, false);
}
