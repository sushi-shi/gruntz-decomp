#ifndef DSNDMGR_DIRECTSOUNDBUFFER_H
#define DSNDMGR_DIRECTSOUNDBUFFER_H

#include <rva.h>

#include <Lith/TypedList.h>

#include <mmsystem.h>
#include <stdio.h>

struct IDirectSound;
struct IDirectSoundBuffer;
class CDirectSoundMgr;
class CDirectSoundBuffer;
struct RiffWaveHeader;

struct SoundBufferNode : public CBaseListItem {
    SoundBufferNode* Next() {
        return static_cast<SoundBufferNode*>(CBaseListItem::Next());
    }

    CDirectSoundBuffer* m_buffer;
};

class SoundSample;

typedef i32(__cdecl* SoundReacquireCallback)(CDirectSoundBuffer*, i32);

class CDirectSoundBuffer : public CBaseListItem {
public:
    CDirectSoundBuffer(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner);
    virtual ~CDirectSoundBuffer();

    i32 Restore();
    i32 ReacquireBuffer();
    i32 Stop();
    i32 IsPlaying();
    i32 IsBufferLost();
    i32 IsInHardware();
    void SetLooping(b32 enabled);
    void SetReusable(b32 reusable) {
        m_reusable = reusable;
    }
    SoundBufferNode* GetInstanceNode() {
        return &m_instanceNode;
    }
    b32 IsAvailable() {
        return m_reusable && !IsPlaying();
    }
    i32 IsLoopingEnabled();
    i32 SetVolume(i32 attenuation);
    i32 SetVolumePercent(i32 volumePct);
    i32 GetVolume();
    i32 GetVolumePercent();
    i32 GetPanPercent();
    i32 RampVolumeTo(i32 targetVolumePct, i32 durationMs, b32 stopAndRewind);
    i32 SetPan(i32 pan);
    i32 SetPanPercent(i32 panPct);
    i32 GetPan();
    i32 SetFrequency(u32 frequency);
    u32 GetFrequency();
    u32 GetBaseFrequency();
    u32 GetDurationMs() const {
        return m_durationMs;
    }
    i32 SetFrequencyOffsetPercent(i32 percentOffset);
    void SetReacquireCallback(SoundReacquireCallback callback) {
        m_reacquireCb = callback;
    }
    SoundReacquireCallback GetReacquireCallback() const {
        return m_reacquireCb;
    }
    void SetReacquireArg(i32 arg) {
        m_reacquireArg = arg;
    }
    i32 GetReacquireArg() const {
        return m_reacquireArg;
    }
    void SetBufferBytes(u32 sampleCount) {
        m_bufferBytes = sampleCount;
    }
    u32 GetBufferBytes() const {
        return m_bufferBytes;
    }
    void SetBaseBytesPerSecond(i32 sampleRate) {
        m_baseBytesPerSecond = sampleRate;
    }
    i32 GetBaseBytesPerSecond() const {
        return m_baseBytesPerSecond;
    }
    void SetBytesPerSecond(u32 sampleRate) {
        m_bytesPerSecond = sampleRate;
    }
    u32 GetBytesPerSecond() const {
        return m_bytesPerSecond;
    }
    void UpdateDuration();
    i32 Unlock(void* pChunk1, DWORD dwChunkSize1, void* pChunk2, DWORD dwChunkSize2);

    i32 GetCurrentPosition(unsigned long* playCursor, unsigned long* writeCursor);
    i32 SetCurrentPosition(DWORD dwStartOffset);
    i32 GetFormat(WAVEFORMATEX* outFormat, u32 formatBytes, unsigned long* writtenBytes);
    i32 LoadFromFile(FILE* file, u32 bytes, i32 offset);
    i32 LoadFromMemory(u8* sourceAudio, u32 lockBytes, b32 convert16To8);
    i32 Play();
    i32 ApplyAndPlay(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, b32 looping);
    i32 Lock(
        DWORD dwStartOffset,
        DWORD dwLockAmount,
        void** ppChunk1,
        DWORD* pdwChunkSize1,
        void** ppChunk2,
        DWORD* pdwChunkSize2,
        DWORD dwFlags
    );

    IDirectSoundBuffer* m_pDSBuffer;
    CDirectSoundMgr* m_owner;
    u32 m_dwPlayFlags;
    unsigned long m_baseFrequency;
    long m_pan;

    long m_volume;
    u32 m_frequency;
    u32 m_durationMs;
    u32 m_bufferBytes;

    SoundReacquireCallback m_reacquireCb;
    i32 m_reacquireArg;
    i32 m_baseBytesPerSecond;
    u32 m_bytesPerSecond;
    u32 m_caps;
    SoundBufferNode m_instanceNode;
    b32 m_reusable;
    CDirectSoundBuffer* m_restoreSource;
};

class SoundBufferInstance : public CDirectSoundBuffer {
public:
    SoundBufferInstance(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner);

    SoundBufferInstance(
        IDirectSoundBuffer* buffer,
        CDirectSoundMgr* owner,
        CDirectSoundBuffer* original
    );
    virtual ~SoundBufferInstance() OVERRIDE;
};

class SoundInstanceList : public CBaseList {
public:
    SoundBufferNode* GetFirst() {
        return static_cast<SoundBufferNode*>(CBaseList::GetFirst());
    }
    void InsertFirst(CDirectSoundBuffer* buffer) {
        CBaseList::InsertFirst(buffer->GetInstanceNode());
    }
    void InsertLast(CDirectSoundBuffer* buffer) {
        CBaseList::InsertLast(buffer->GetInstanceNode());
    }
    void Delete(CDirectSoundBuffer* buffer) {
        CBaseList::Delete(buffer->GetInstanceNode());
    }
};

class SoundSample : public SoundBufferInstance {
public:
    SoundSample(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner);
    virtual ~SoundSample() OVERRIDE;

    CDirectSoundBuffer* CreateInstance(b32 reusable);
    void DestroyInstance(CDirectSoundBuffer* instance);
    void StopAllInstances();

    CDirectSoundBuffer* AcquireInstance();
    i32 Play();
    i32 AcquireAndPlay(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, b32 looping);

    SoundInstanceList m_instances;
};

i32 ParseWaveChunks(void* data, WAVEFORMATEX** outFormat, u8** outData, u32* outDataBytes);

#endif // DSNDMGR_DIRECTSOUNDBUFFER_H
