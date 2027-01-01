#ifndef GRUNTZ_SOUNDMGR_H
#define GRUNTZ_SOUNDMGR_H

#include <rva.h>

#include <Dsndmgr/SoundStream.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundState.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObj.h>

class CRezDir;
class CRezItm;

class CSoundMgr : public CWapObj {
public:
    CSoundMgr(CWap* owner);

    virtual b32 IsValid() OVERRIDE;

    virtual void Unload() OVERRIDE;

    SoundStream* GetSoundStream() const {
        return m_soundStream;
    }

    b32 IsSilent() const {
        return m_silentMode;
    }

    RVA(0x00114120, 0x70)
    b32 PlaySound(const char* key) {
        if (!m_silentMode) {
            CSound* cue = GetSound(key);
            if (cue != NULL) {
                return cue->Play(g_soundVolumePercent, 0, 0, false);
            }
        }
        return false;
    }

    b32 PlaySound(const char* key, i32 volumePercent, b32 looping = false) {
        if (!m_silentMode) {
            CSound* cue = GetSound(key);
            if (cue != NULL) {
                return cue->Play(volumePercent, 0, 0, looping);
            }
        }
        return false;
    }

    void StopAllStreams() {
        if (m_soundStream != NULL) {
            m_soundStream->StopAllStreams();
        }
    }

    void TickVolumeRamps() {
        if (m_soundStream != NULL) {
            m_soundStream->TickVolumeRamps(-1);
        }
    }

    CSound* LoadCueFromSource(const char* key, CRezItm* source);
    CSound* LoadCueFromFile(const char* key, char* path);
    CSound* LoadNamedCue(CRezItm* source);
    void AddCue(CSound* cue, const char* key);

    i32 LoadFromTree(CRezDir* tree, const char* prefix, const char* separator);

    RVA(0x0005b7e0, 0x23)
    CSound* GetSound(const char* key) {
        void* value = NULL;
        m_cues.Lookup(key, value);
        CSound* sound = static_cast<CSound*>(value);
        return sound;
    }
    i32 RemoveWithPrefix(const char* prefix, const char* separator);
    i32 SumAudioBytes(const char* prefix);
    CSound* GetFirstCue();
    CSound* GetNextCueAfter(CSound* target);
    b32 ConfigurePrimaryFromFirstCue(b32 startPrimary);
    b32 HasWithPrefix(const char* prefix);
    CString FindCueKey(CSound* target);
    b32 ConfigurePrimaryFromCue(CSound* cue, b32 startPrimary);

    i32 CueCount() const {
        return m_cues.GetCount();
    }

    void ClearCues();

    void RemoveCue(class CSound* cue);

    virtual ~CSoundMgr() OVERRIDE;

    b32 PlaySpatializedCue(const char* key, i32 sourceX, i32 maxPanOffsetPx, i32 fullPanOffsetPx);

    b32 BindSoundStream(b32 allowUnavailable);

    CMapStringToPtr m_cues;
    SoundStream* m_soundStream;

    b32 m_silentMode;
    i32 m_defaultReplayDelayMs;
};

#define ADD_SOUND_CUE_ENTRY(cue, key)                                                              \
    m_cues[key] = cue;                                                                             \
    cue->m_replayDelayMs = m_defaultReplayDelayMs

#endif // GRUNTZ_SOUNDMGR_H
