#ifndef GRUNTZ_SOUNDMGR_H
#define GRUNTZ_SOUNDMGR_H

#include <rva.h>

#include <Dsndmgr/SoundStream.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap/Sound.h>
#include <Wap/SoundState.h>
#include <Wap32/WapObj.h>

class CRezDir;
class CRezItm;

class CSoundMgr : public CWapObj {
public:
    CSoundMgr(CWap* owner);

    virtual b32 IsValid() OVERRIDE;

    virtual void Term() OVERRIDE;

    SoundStream* GetSoundStream() const {
        return m_soundStream;
    }

    b32 IsSilent() const {
        return m_silentMode;
    }

    // clang-format off: an inserted brace pair makes the body dearer in the inline budget
    RVA(0x00114120, 0x70)
    b32 PlaySound(const char* key) {
        if (!m_silentMode) {
            CSound* cue = GetSound(key);
            if (cue)
                return cue->Play(g_soundVolumePercent, 0, 0, false);
        }
        return false;
    }

    b32 PlaySound(const char* key, i32 volumePercent, b32 looping = false) {
        if (!m_silentMode) {
            CSound* cue = GetSound(key);
            if (cue)
                return cue->Play(volumePercent, 0, 0, looping);
        }
        return false;
    }
    // clang-format on

    void StopAllStreams() {
        if (m_soundStream != NULL) {
            m_soundStream->StopAllStreams();
        }
    }

    void TickVolumeRamps() {
        if (m_soundStream != NULL) {
            m_soundStream->TickVolumeRamps(SOUND_TIME_NOW);
        }
    }

    CSound* LoadSoundFromSource(const char* key, CRezItm* source);
    CSound* LoadSoundFromFile(const char* key, char* path);
    CSound* LoadNamedSound(CRezItm* source);
    void AddSound(CSound* cue, const char* key);

    i32 LoadFromTree(CRezDir* tree, const char* prefix, const char* separator);

    RVA(0x0005b7e0, 0x23)
    CSound* GetSound(const char* key) {
        void* value = NULL;
        m_sounds.Lookup(key, value);
        CSound* sound = static_cast<CSound*>(value);
        return sound;
    }
    i32 RemoveWithPrefix(const char* prefix, const char* separator);
    i32 SumAudioBytes(const char* prefix);
    CSound* GetFirstSound();
    CSound* GetNextSound(CSound* target);
    b32 ConfigurePrimaryFromFirstSound(b32 startPrimary);
    b32 HasWithPrefix(const char* prefix);
    CString FindSoundKey(CSound* target);
    b32 ConfigurePrimaryFromSound(CSound* cue, b32 startPrimary);

    i32 GetCount() const {
        return m_sounds.GetCount();
    }

    void ClearSounds();

    void RemoveSound(class CSound* cue);

    virtual ~CSoundMgr() OVERRIDE;

    b32 PlaySpatializedSound(const char* key, i32 sourceX, i32 maxPanOffsetPx, i32 fullPanOffsetPx);

    b32 BindSoundStream(b32 allowUnavailable);

    CMapStringToPtr m_sounds;
    SoundStream* m_soundStream;

    b32 m_silentMode;
    i32 m_defaultReplayDelayMs;
};

#endif // GRUNTZ_SOUNDMGR_H
