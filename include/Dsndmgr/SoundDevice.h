#ifndef DSNDMGR_SOUNDDEVICE_H
#define DSNDMGR_SOUNDDEVICE_H

#include <rva.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/RiffWave.h>
#include <Dsndmgr/SoundTask.h>
#include <Enums.h>

class CDirectSoundMgr;

class SoundSample;

struct StreamVoice;

class CDirectSoundMgr {
public:
    CDirectSoundMgr();
    virtual ~CDirectSoundMgr();

    IDirectSound* GetDirectSound() const {
        return m_device;
    }
    b32 IsInitialized() const {
        return m_initialized;
    }

    void Term();
    void DestroyBuffer(CDirectSoundBuffer* buffer);
    void StopAllBuffers();
    i32 ClearVolumeRamps();
    i32 SetPrimaryFormat(WAVEFORMATEX* format);

    i32 StartPrimaryBuffer();
    i32 CreatePrimaryBuffer();
    IDirectSoundBuffer* GetPrimary();
    SoundSample* CreateBuffer(WAVEFORMATEX* pWaveFormat, DWORD dwBufferSize, DWORD dwFlags);
    SoundSample* LoadSampleFile(char* path, u32 flags, u32 loadOptions);
    SoundSample* LoadSample(RiffWaveHeader* riff, u32 flags, u32 loadOptions);
    SoundSample* LoadSampleResource(const char* name, u32 flags, u32 loadOptions);
    i32 ReloadResource(CDirectSoundBuffer* buffer, const char* name, u32 loadOptions);
    i32 RestoreBuffer(CDirectSoundBuffer* buffer, WAVEFORMATEX* format, u32 formatBytes);
    i32 ReloadRiff(CDirectSoundBuffer* buffer, RiffWaveHeader* riff, u32 loadOptions);
    i32 ReloadFile(CDirectSoundBuffer* buffer, char* path, u32 loadOptions);

    i32 Init(HWND hwnd, u32 cooperativeLevel, u32 bufferFlags);
    i32 Compact();
    i32 ReacquireViaCallback();
    i32 ReturnFalse();
    i32 SetCooperativeLevel(HWND hwnd, u32 cooperativeLevel);

    i32 TickVolumeRamps(i32 timestampMs);

    static i32 VolumeToAttenuation(i32 volumePct);
    static void BuildVolumeTable();

    CLTList<SoundSample> m_samples;
    SoundTaskList m_volumeRamps;
    IDirectSound* m_device;

    // @identity-TODO: m_initialized's retail offset requires this unaccessed span;
    // no capabilities call or whole-object use proves a DSCAPS member here.
    char m_reserved[0x78 - 0x18];
    b32 m_initialized;
    i32 m_lastRampTickMs;

    i32(__cdecl* m_reacquireProc)();
    IDirectSoundBuffer* m_primaryBuffer;
    i32 m_cooperativeLevel;
    u32 m_bufferFlags;
    b32 m_force8Bit;
};

#endif // DSNDMGR_SOUNDDEVICE_H
