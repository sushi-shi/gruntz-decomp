#include <Wap/StdAfx.h>

#include <rva.h>

#include <Wap/SoundMgr.h>

#include <Dsndmgr/SoundStream.h>
#include <Dsndmgr/VolumeScale.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Wap/Sound.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/WapObjInline.h>
#include <Wwd/WorldMgr.h>

#include <dsound.h>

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
void CSoundMgr::Term() {
    ClearSounds();
    m_soundStream = NULL;
}

RVA(0x00157b00, 0xb2)
void CSoundMgr::RemoveSound(CSound* cue) {
    if (cue == NULL) {
        return;
    }
    POSITION pos = m_sounds.GetStartPosition();
    CString key;
    CSound* mappedCue = NULL;
    while (pos != NULL) {
        MapGetNext(m_sounds, pos, key, mappedCue);
        if (cue == mappedCue) {
            m_sounds.RemoveKey(key);
            delete cue;
            return;
        }
    }
}

RVA(0x00157bc0, 0xa2)
void CSoundMgr::ClearSounds() {
    POSITION pos = m_sounds.GetStartPosition();
    CString key;
    CSound* cue = NULL;
    while (pos != NULL) {
        MapGetNext(m_sounds, pos, key, cue);
        if (cue != NULL) {
            delete cue;
        }
    }
    m_sounds.RemoveAll();
}

RVA(0x00157c70, 0xf8)
i32 CSoundMgr::RemoveWithPrefix(const char* prefix, const char* separator) {
    CString match(prefix);
    match += separator;
    i32 prefixLength = match.GetLength();
    CString key;
    CSound* cue = NULL;
    POSITION pos = m_sounds.GetStartPosition();
    i32 removedCount = 0;
    while (pos != NULL) {
        MapGetNext(m_sounds, pos, key, cue);
        if (strncmp(key, match, prefixLength) == 0) {
            m_sounds.RemoveKey(key);
            if (cue != NULL) {
                delete cue;
            }
            ++removedCount;
        }
    }
    return removedCount;
}

RVA(0x00157d70, 0x90)
CSound* CSoundMgr::LoadSoundFromSource(const char* key, CRezItm* source) {
    if (m_silentMode) {
        return NULL;
    }
    CSound* cue = new CSound(GetCount(), m_world);
    if (cue == NULL) {
        return NULL;
    }
    if (!cue->LoadFromSource(source)) {
        delete cue;
        return NULL;
    }
    AddSound(cue, key);
    return cue;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00157e00, 0x90)
CSound* CSoundMgr::LoadSoundFromFile(const char* key, char* path) {
    if (m_silentMode) {
        return NULL;
    }
    CSound* cue = new CSound(GetCount(), m_world);
    if (cue == NULL) {
        return NULL;
    }
    if (!cue->LoadFromFile(path)) {
        delete cue;
        return NULL;
    }
    AddSound(cue, key);
    return cue;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00157e90, 0x23)
CSound* CSoundMgr::LoadNamedSound(CRezItm* source) {
    if (m_silentMode) {
        return NULL;
    }
    if (source == NULL) {
        return NULL;
    }
    return LoadSoundFromSource(source->GetName(), source);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00157ec0, 0x20)
void CSoundMgr::AddSound(CSound* cue, const char* key) {
    m_sounds[key] = cue;
    cue->m_replayDelayMs = m_defaultReplayDelayMs;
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
                    if (LoadSoundFromSource(cueKey, source) != NULL) {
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
    POSITION pos = m_sounds.GetStartPosition();
    i32 sum = 0;
    CSound* cue = NULL;
    CString key;
    while (pos != NULL) {
        cue = NULL;
        MapGetNext(m_sounds, pos, key, cue);
        if (cue != NULL) {
            if (prefix == NULL || *prefix == 0) {
                sum += cue->GetSound()->m_bufferBytes;
            } else if (strncmp(key, prefix, strlen(prefix)) == 0) {
                sum += cue->GetSound()->m_bufferBytes;
            }
        }
    }
    return sum;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001581b0, 0x5b)
b32 CSoundMgr::PlaySpatializedSound(
    const char* key,
    i32 sourceX,
    i32 maxPanOffsetPx,
    i32 fullPanOffsetPx
) {
    CWorldMgr* level = GetWorld()->GetLevel();
    if (level != NULL && level->m_mainPlane != NULL && !m_silentMode) {
        CSound* cue = GetSound(key);
        if (cue != NULL) {
            return cue
                ->PlaySpatialized(sourceX, SPATIALIZE_NO_LISTENER, maxPanOffsetPx, fullPanOffsetPx);
        }
    }
    return false;
}

RVA(0x00158210, 0xaa)
CSound* CSoundMgr::GetFirstSound() {
    if (m_silentMode) {
        return NULL;
    }
    POSITION pos = m_sounds.GetStartPosition();
    if (pos == NULL) {
        return NULL;
    }
    CSound* cue = NULL;
    CString key;
    MapGetNext(m_sounds, pos, key, cue);
    return cue;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001582c0, 0xf6)
CSound* CSoundMgr::GetNextSound(CSound* target) {
    if (target == NULL) {
        return NULL;
    }
    if (m_silentMode) {
        return NULL;
    }
    POSITION pos = m_sounds.GetStartPosition();
    if (pos == NULL) {
        return NULL;
    }
    CSound* cue = NULL;
    CString key;
    while (pos != NULL) {
        MapGetNext(m_sounds, pos, key, cue);
        if (cue == target) {
            if (pos == NULL) {
                return NULL;
            }
            cue = NULL;
            MapGetNext(m_sounds, pos, key, cue);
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
    POSITION pos = m_sounds.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_sounds, pos, key, cue);
        if (strncmp(key, prefix, prefixLength) == 0) {
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001584a0, 0x43)
b32 CSoundMgr::ConfigurePrimaryFromFirstSound(b32 startPrimary) {
    if (m_soundStream == NULL) {
        return false;
    }
    CSound* cue = GetFirstSound();
    if (cue == NULL) {
        return false;
    }

    if (cue->GetSound() == NULL) {
        return false;
    }
    return ConfigurePrimaryFromSound(cue, startPrimary) != false;
}

RVA(0x001584f0, 0x80)
b32 CSoundMgr::ConfigurePrimaryFromSound(CSound* cue, b32 startPrimary) {
    if (cue == NULL) {
        return false;
    }
    if (m_soundStream == NULL) {
        return false;
    }

    WAVEFORMATEX fmt;
    if (!cue->GetSound()->GetFormat(&fmt, sizeof(fmt), NULL)) {
        TRACE("could not get the format of the sound\n");
        return false;
    }
    if (!m_soundStream->SetPrimaryFormat(&fmt)) {
        TRACE("could not set the format of the primary buffer\n");
        return false;
    }
    if (startPrimary) {
        if (!m_soundStream->StartPrimaryBuffer()) {
            TRACE("could not start the primary buffer\n");
            return false;
        }
    }
    return true;
}

RVA(0x00158570, 0xd4)
CString CSoundMgr::FindSoundKey(CSound* target) {
    CString key;
    if (target == NULL) {
        return key;
    }
    CSound* cue = NULL;
    POSITION pos = m_sounds.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_sounds, pos, key, cue);
        if (cue == target) {
            return key;
        }
    }
    key.Empty();
    return key;
}

RVA_COMPGEN(0x00158660, 0x1e, ??_GCSound@@UAEPAXI@Z)
