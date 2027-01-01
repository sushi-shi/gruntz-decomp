#include <StdAfx.h>

#include <rva.h>

#include <ComOutRef.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/DSndErr.h>
#include <Dsndmgr/SoundDevice.h>
#include <Dsndmgr/SoundVolumeRamp.h>
#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>
#include <Lith/baselist.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <Utils/MillisPer.h>
#include <Wap32/Wap32.h>

#include <dsound.h>
#include <io.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define DSNDMGR_FILE "C:\\Proj\\Dsndmgr\\DSNDMGR.CPP"

DATA(0x00253ab8)
i32 g_volumeTable[VOLUME_PCT_MAX + 1];

#pragma optimize("", off)

RVA(0x001350b0, 0x5d)
i32 CDirectSoundMgr::VolumeToAttenuation(i32 volumePct) {
    if (volumePct == VOLUME_PCT_MAX) {
        return DSBVOLUME_MAX;
    }
    if (volumePct == 0) {
        return DSBVOLUME_MIN;
    }

    double ratio = log(pow(1.0 / (volumePct / 100.0), 10.0)) / log(2.0);
    return static_cast<i32>((-(ratio * 100.0)));
}

RVA(0x00135110, 0x8e)
i32 ConvertVolumeToPercent(i32 attenuation) {
    if (attenuation == 0) {
        return VOLUME_PCT_MAX;
    }
    double decibels;
    if (attenuation < 0) {
        decibels = static_cast<double>((-attenuation / 100));
    } else {
        decibels = static_cast<double>((attenuation / 100));
    }
    double volume = 100.0 - (1.0 - pow(2.0, -decibels / 10.0)) * 100.0;
    if (attenuation < 0) {
        return static_cast<i32>(volume);
    }
    return static_cast<i32>((-volume));
}

#pragma optimize("", on)

RVA(0x001351a0, 0x23)
void CDirectSoundMgr::BuildVolumeTable() {
    for (i32 i = 0; i <= VOLUME_PCT_MAX; i++) {
        g_volumeTable[i] = VolumeToAttenuation(i);
    }
}

RVA(0x001351d0, 0x109)
CDirectSoundBuffer::CDirectSoundBuffer(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner) {

    m_pDSBuffer = buffer;
    m_owner = owner;
    m_dwPlayFlags = 0;
    m_durationMs = 0;
    m_reacquireCb = NULL;
    m_reacquireArg = 0;
    m_baseSampleRate = 0;
    m_sampleRate = 0;
    if (m_pDSBuffer != NULL) {
        HRESULT hResult;
        DSBCAPS caps;
        caps.dwSize = sizeof(DSBCAPS);
        if (buffer->GetCaps(&caps) == 0) {
            m_caps = caps.dwFlags;
        } else {
            m_caps = 0;
        }

        if ((m_caps & DSBCAPS_CTRLFREQUENCY) == DSBCAPS_CTRLFREQUENCY) {
            if (hResult = buffer->GetFrequency(&m_baseFrequency) != DS_OK) {
                ReportSoundError(DSNDMGR_FILE, 88, hResult);
            }
        }
        m_frequency = m_baseFrequency;

        if ((m_caps & DSBCAPS_CTRLPAN) == DSBCAPS_CTRLPAN) {
            if (hResult = buffer->GetPan(&m_pan) != DS_OK) {
                ReportSoundError(DSNDMGR_FILE, 96, hResult);
            }
        } else {
            m_pan = DSBPAN_CENTER;
        }

        if ((m_caps & DSBCAPS_CTRLVOLUME) == DSBCAPS_CTRLVOLUME) {
            if (hResult = buffer->GetVolume(&m_volume) != DS_OK) {
                ReportSoundError(DSNDMGR_FILE, 104, hResult);
            }
        } else {
            m_volume = DSBVOLUME_MAX;
        }
    }
}

RVA_COMPGEN(0x001352e0, 0x1e, ??_GCDirectSoundBuffer@@UAEPAXI@Z)

RVA(0x00135300, 0x7)
CDirectSoundBuffer::~CDirectSoundBuffer() {}

RVA(0x00135310, 0x2a)
i32 CDirectSoundBuffer::Restore() {
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Restore() != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 123, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00135340, 0x37)
i32 CDirectSoundBuffer::ReacquireBuffer() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if (m_reacquireCb != NULL) {
        if (m_reacquireCb(this, m_reacquireArg) != 0) {
            return 1;
        }
    }
    return m_owner->ReacquireViaCallback();
}

RVA(0x00135380, 0x66)
i32 CDirectSoundBuffer::Stop() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Stop() != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 153, hResult);
        return 0;
    }
    if (hResult = m_pDSBuffer->SetCurrentPosition(0) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 158, hResult);
    }
    return 1;
}

RVA(0x001353f0, 0x4b)
i32 CDirectSoundBuffer::IsPlaying() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    DWORD status;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetStatus(&status) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 172, hResult);
        return 0;
    }
    if ((status & DSBSTATUS_PLAYING) == DSBSTATUS_PLAYING) {
        return 1;
    }
    return 0;
}

RVA(0x00135440, 0x4d)
i32 CDirectSoundBuffer::IsBufferLost() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    DWORD status;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetStatus(&status) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 187, hResult);
        return 0;
    }
    if ((status & DSBSTATUS_BUFFERLOST) == DSBSTATUS_BUFFERLOST) {
        return 1;
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135490, 0x73)
i32 CDirectSoundBuffer::IsInHardware() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    DSBCAPS caps;
    memset(&caps, 0, sizeof(caps));
    caps.dwSize = sizeof(DSBCAPS);
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetCaps(&caps) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 204, hResult);
        return 0;
    }
    if ((caps.dwFlags & DSBCAPS_LOCHARDWARE) == DSBCAPS_LOCHARDWARE) {
        return 1;
    }
    return 0;
}

RVA(0x00135510, 0x25)
void CDirectSoundBuffer::SetLooping(b32 enabled) {
    if (!m_owner->IsInitialized()) {
        return;
    }
    if (enabled) {
        m_dwPlayFlags |= DSBPLAY_LOOPING;
    } else {
        m_dwPlayFlags &= ~DSBPLAY_LOOPING;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135540, 0x1a)
i32 CDirectSoundBuffer::IsLoopingEnabled() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if ((m_dwPlayFlags & DSBPLAY_LOOPING) == DSBPLAY_LOOPING) {
        return 1;
    }
    return 0;
}

RVA(0x00135560, 0x58)
i32 CDirectSoundBuffer::SetVolume(i32 attenuation) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if ((m_caps & DSBCAPS_CTRLVOLUME) != DSBCAPS_CTRLVOLUME) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->SetVolume(attenuation) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 246, hResult);
        return 0;
    }
    return 1;
}

RVA(0x001355c0, 0x23)
i32 CDirectSoundBuffer::SetVolumePercent(i32 volumePct) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return SetVolume(g_volumeTable[volumePct]);
}

RVA(0x001355f0, 0x42)
i32 CDirectSoundBuffer::GetVolume() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    long attenuation;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetVolume(&attenuation) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 270, hResult);
        return 0;
    }
    return attenuation;
}

RVA(0x00135640, 0x1c)
i32 CDirectSoundBuffer::GetVolumePercent() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return ConvertVolumeToPercent(GetVolume());
}

RVA(0x00135660, 0xe0)
i32 CDirectSoundBuffer::RampVolumeTo(i32 targetVolumePct, i32 durationMs, b32 stopAndRewind) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    m_owner->m_volumeRamps.RemoveMatching(this, SOUND_TASK_TAG_VOLUME_RAMP);

    if (durationMs == 0) {
        SetVolumePercent(targetVolumePct);
        return 1;
    }

    SoundVolumeRamp* ramp = new SoundVolumeRamp(
        targetVolumePct,
        GetVolumePercent(),
        durationMs,
        this,
        stopAndRewind,
        -1
    );
    if (ramp == NULL) {
        return 0;
    }
    m_owner->m_volumeRamps.InsertFirst(ramp);
    return 1;
}

RVA(0x00135740, 0x55)
i32 CDirectSoundBuffer::SetPan(i32 pan) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if ((m_caps & DSBCAPS_CTRLPAN) != DSBCAPS_CTRLPAN) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->SetPan(pan) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 321, hResult);
        return 0;
    }
    return 1;
}

RVA(0x001357a0, 0x42)
i32 CDirectSoundBuffer::SetPanPercent(i32 panPct) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if (panPct >= 0) {
        return SetPan(-g_volumeTable[VOLUME_PCT_MAX - panPct]);
    }
    return SetPan(g_volumeTable[VOLUME_PCT_MAX + panPct]);
}

RVA(0x001357f0, 0x42)
i32 CDirectSoundBuffer::GetPan() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    long pan;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetPan(&pan) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 350, hResult);
        return 0;
    }
    return pan;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135840, 0x3b)
i32 CDirectSoundBuffer::GetPanPercent() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    i32 pan = GetPan();
    if (pan == 0) {
        return 0;
    }
    if (pan > 0) {
        return VOLUME_PCT_MAX - ConvertVolumeToPercent(-pan);
    }
    return ConvertVolumeToPercent(pan) - VOLUME_PCT_MAX;
}

RVA(0x00135880, 0x60)
i32 CDirectSoundBuffer::SetFrequency(u32 frequency) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if ((m_caps & DSBCAPS_CTRLFREQUENCY) != DSBCAPS_CTRLFREQUENCY) {
        return 0;
    }
    HRESULT hResult = m_pDSBuffer->SetFrequency(frequency);
    if (hResult != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 384, hResult);
        return 0;
    }
    m_frequency = frequency;
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001358e0, 0x11)
u32 CDirectSoundBuffer::GetFrequency() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return m_frequency;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135900, 0x11)
u32 CDirectSoundBuffer::GetBaseFrequency() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return m_baseFrequency;
}

RVA(0x00135920, 0x80)
i32 CDirectSoundBuffer::SetFrequencyOffsetPercent(i32 percentOffset) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    i32 frequency =
        static_cast<i32>(m_baseFrequency) * percentOffset / 100 + static_cast<i32>(m_baseFrequency);
    if (static_cast<u32>(frequency) >= DSBFREQUENCY_MAX) {
        frequency = DSBFREQUENCY_MAX - 1;
    }
    if (static_cast<u32>(frequency) <= DSBFREQUENCY_MIN) {
        frequency = DSBFREQUENCY_MIN + 1;
    }
    i32 result = SetFrequency(frequency);
    SetSampleRate(m_baseSampleRate * percentOffset / 100 + m_baseSampleRate);
    UpdateDuration();
    return result;
}

RVA(0x001359a0, 0x18)
void CDirectSoundBuffer::UpdateDuration() {
    m_durationMs = m_sampleCount * MILLIS_PER_SECOND / m_sampleRate;
}

RVA(0x001359c0, 0x54)
i32 CDirectSoundBuffer::Unlock(u8* audioPtr1, u32 audioBytes1, u8* audioPtr2, u32 audioBytes2) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 443, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00135a20, 0x4a)
i32 CDirectSoundBuffer::GetCurrentPosition(DWORD* playCursor, DWORD* writeCursor) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetCurrentPosition(playCursor, writeCursor) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 456, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00135a70, 0x45)
i32 CDirectSoundBuffer::SetCurrentPosition(u32 position) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->SetCurrentPosition(position) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 469, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00135ac0, 0x4f)
i32 CDirectSoundBuffer::GetFormat(WAVEFORMATEX* outFormat, u32 formatBytes, DWORD* writtenBytes) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetFormat(outFormat, formatBytes, writtenBytes) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 482, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00135b10, 0x6b)
SoundSample::SoundSample(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner)
    : SoundBufferInstance(buffer, owner) {

    m_instances.InsertFirst(&m_instanceNode);
    SetReusable(true);
}

RVA_COMPGEN(0x00135b80, 0x1e, ??_GSoundSample@@UAEPAXI@Z)

RVA_COMPGEN(0x00135ba0, 0x1, ??1?$CLTList@USoundBufferNode@@@@QAE@XZ)
RVA(0x00135bb0, 0x63)
SoundSample::~SoundSample() {
    SoundBufferNode* node = m_instances.GetFirst();
    while (node) {
        DestroyInstance(node->m_buffer);
        node = m_instances.GetFirst();
    }
}

RVA(0x00135c20, 0xf6)
CDirectSoundBuffer* SoundSample::CreateInstance(b32 reusable) {
    if (!m_owner->IsInitialized()) {
        return NULL;
    }
    SoundBufferInstance* instance = new SoundBufferInstance(m_pDSBuffer, m_owner, this);
    if (instance == NULL) {
        return NULL;
    }
    HRESULT hResult;
    if (hResult =
            m_owner->m_device->DuplicateSoundBuffer(m_pDSBuffer, &instance->m_pDSBuffer) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 535, hResult);
        return NULL;
    }
    m_instances.InsertFirst(&instance->m_instanceNode);
    instance->SetReusable(reusable);
    return instance;
}

RVA(0x00135d20, 0x47)
void SoundSample::DestroyInstance(CDirectSoundBuffer* instance) {
    if (!m_owner->IsInitialized()) {
        return;
    }
    if (instance != this) {
        instance->m_pDSBuffer->Release();
        instance->m_pDSBuffer = NULL;
    }
    m_instances.Delete(&instance->m_instanceNode);
    if (instance != this) {
        delete instance;
    }
}

RVA(0x00135d70, 0x92)
CDirectSoundBuffer* SoundSample::AcquireInstance() {
    if (!m_owner->IsInitialized()) {
        return NULL;
    }
    SoundBufferNode* node = m_instances.GetFirst();
    while (node) {
        if (node->m_buffer->IsAvailable()) {
            break;
        }
        node = node->Next();
    }
    CDirectSoundBuffer* instance;
    if (!node) {
        instance = NULL;
    } else {
        instance = node->m_buffer;
    }
    if (instance) {
        instance->SetVolume(m_volume);
        instance->SetPan(m_pan);
        instance->SetFrequency(m_baseFrequency);
    }
    if (!instance) {
        instance = CreateInstance(true);
    }
    if (instance) {
        m_instances.Delete(&instance->m_instanceNode);
        m_instances.InsertLast(&instance->m_instanceNode);
    }
    return instance;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135e10, 0x124)
i32 CDirectSoundBuffer::LoadFromFile(FILE* file, u32 bytes, i32 offset) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    if (offset != -1) {
        if (fseek(file, offset, SEEK_SET) != 0) {
            return 0;
        }
    }

    u8* audioPtr1;
    DWORD audioBytes1;
    u8* audioPtr2;
    DWORD audioBytes2;
    HRESULT hResult = m_pDSBuffer->Lock(
        0,
        bytes,
        PtrOut(&audioPtr1),
        &audioBytes1,
        PtrOut(&audioPtr2),
        &audioBytes2,
        DSBLOCK_FROMWRITECURSOR
    );
    if (hResult != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 636, hResult);
        return 0;
    }

    if (audioBytes1 > 0) {
        if (fread(audioPtr1, audioBytes1, 1, file) != 1) {
            return 0;
        }
    }
    if (audioBytes2 > 0) {
        if (fread(audioPtr2, audioBytes2, 1, file) != 1) {
            return 0;
        }
    }

    hResult = m_pDSBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
    if (hResult != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 661, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00135f40, 0x169)
i32 CDirectSoundBuffer::LockConvert(u8* sourceAudio, u32 lockBytes, b32 convert16To8) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }

    u8* audioPtr1;
    u8* audioPtr2;
    DWORD audioBytes1;
    DWORD audioBytes2;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Lock(
                      0,
                      lockBytes,
                      PtrOut(&audioPtr1),
                      &audioBytes1,
                      PtrOut(&audioPtr2),
                      &audioBytes2,
                      DSBLOCK_ENTIREBUFFER
                  )
                  != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 701, hResult);
        return 0;
    }

    if (convert16To8 == false) {

        if (audioBytes1 > 0) {
            memcpy(audioPtr1, sourceAudio, audioBytes1);
        }
        if (audioBytes2 > 0) {
            memcpy(audioPtr2, sourceAudio + audioBytes1, audioBytes2);
        }
    } else {

        if (audioBytes1 > 0) {
            u8* dst = audioPtr1;
            Pix16Ptr samples;
            samples.m_bytes = sourceAudio;
            i16* srcSample = samples.m_swords;
            u8* end = audioPtr1 + audioBytes1;
            while (dst < end) {
                *dst = static_cast<u8>((static_cast<u32>((*srcSample + 0x8000)) >> 8));
                ++srcSample;
                ++dst;
            }
        }
        if (audioBytes2 > 0) {
            u8* dst = audioPtr2;

            Pix16Ptr samples;
            samples.m_bytes = sourceAudio + audioBytes1;
            i16* srcSample = samples.m_swords;
            u8* end = audioPtr2 + audioBytes2;
            while (dst < end) {
                *dst = static_cast<u8>((static_cast<u32>((*srcSample + 0x8000)) >> 8));
                ++srcSample;
                ++dst;
            }
        }
    }

    if (hResult = m_pDSBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 737, hResult);
        return 0;
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001360b0, 0x1e)
i32 SoundSample::Play() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    CDirectSoundBuffer* item = AcquireInstance();
    if (item == NULL) {
        return 0;
    }
    return item->Play();
}

RVA(0x001360d0, 0x7e)
i32 SoundSample::AcquireAndPlay(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, b32 looping) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    CDirectSoundBuffer* instance = AcquireInstance();
    if (!instance) {
        return 0;
    }
    b32 ok = true;
    if (!instance->SetVolumePercent(volumePct)) {
        ok = false;
    }
    if (!instance->SetPanPercent(panPct)) {
        ok = false;
    }
    if (!instance->SetFrequencyOffsetPercent(frequencyOffsetPct)) {
        ok = false;
    }
    instance->SetLooping(looping);
    if (!instance->Play()) {
        ok = false;
    }
    return ok;
}

RVA(0x00136150, 0x22)
void SoundSample::StopAllInstances() {
    if (!m_owner->IsInitialized()) {
        return;
    }
    SoundBufferNode* node = m_instances.GetFirst();
    while (node) {
        node->m_buffer->Stop();
        node = node->Next();
    }
}

RVA(0x00136180, 0x86)
SoundBufferInstance::SoundBufferInstance(
    IDirectSoundBuffer* buffer,
    CDirectSoundMgr* owner,
    CDirectSoundBuffer* original
)
    : CDirectSoundBuffer(buffer, owner) {
    m_instanceNode.m_buffer = this;
    m_restoreSource = original;
    m_reusable = true;
    SetSampleCount(original->GetSampleCount());
    SetReacquireCallback(original->GetReacquireCallback());
    SetReacquireArg(original->GetReacquireArg());
    SetSampleRate(original->GetSampleRate());
    SetBaseSampleRate(original->GetBaseSampleRate());
    UpdateDuration();
}

RVA_COMPGEN(0x00136210, 0x1e, ??_GSoundBufferInstance@@UAEPAXI@Z)

RVA(0x00136230, 0x2d)
SoundBufferInstance::SoundBufferInstance(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner)
    : CDirectSoundBuffer(buffer, owner) {

    m_instanceNode.m_buffer = this;
    m_restoreSource = this;
    m_reusable = true;
}

RVA(0x00136260, 0xb)
SoundBufferInstance::~SoundBufferInstance() {}

RVA(0x00136270, 0x8b)
i32 CDirectSoundBuffer::Play() {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Play(0, 0, m_dwPlayFlags) != DS_OK) {
        if (hResult == DSERR_BUFFERLOST) {
            if (m_restoreSource->ReacquireBuffer()) {
                if (hResult = m_pDSBuffer->Play(0, 0, m_dwPlayFlags) != DS_OK) {
                    ReportSoundError(DSNDMGR_FILE, 844, hResult);
                    return 0;
                }
                return 1;
            }
            return 0;
        }
        ReportSoundError(DSNDMGR_FILE, 854, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00136300, 0x6f)
i32 CDirectSoundBuffer::ApplyAndPlay(
    i32 volumePct,
    i32 panPct,
    i32 frequencyOffsetPct,
    b32 looping
) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    b32 ok = true;
    if (SetVolumePercent(volumePct) == 0) {
        ok = false;
    }
    if (SetPanPercent(panPct) == 0) {
        ok = false;
    }
    if (SetFrequencyOffsetPercent(frequencyOffsetPct) == 0) {
        ok = false;
    }
    SetLooping(looping);
    if (Play() == 0) {
        ok = false;
    }
    return ok;
}

RVA(0x00136370, 0xcc)
i32 CDirectSoundBuffer::Lock(
    u32 offset,
    u32 bytes,
    u8** audioPtr1,
    DWORD* audioBytes1,
    u8** audioPtr2,
    DWORD* audioBytes2,
    u32 flags
) {
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Lock(
                      offset,
                      bytes,
                      PtrOut(audioPtr1),
                      audioBytes1,
                      PtrOut(audioPtr2),
                      audioBytes2,
                      flags
                  )
                  != DS_OK) {
        if (hResult == DSERR_BUFFERLOST) {
            if (m_restoreSource->ReacquireBuffer()) {
                if (hResult = m_pDSBuffer->Lock(
                                  offset,
                                  bytes,
                                  PtrOut(audioPtr1),
                                  audioBytes1,
                                  PtrOut(audioPtr2),
                                  audioBytes2,
                                  flags
                              )
                              != DS_OK) {
                    ReportSoundError(DSNDMGR_FILE, 892, hResult);
                    return 0;
                }
                return 1;
            }
            return 0;
        }
        ReportSoundError(DSNDMGR_FILE, 902, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00136440, 0x74)
CDirectSoundMgr::CDirectSoundMgr() {

    m_initialized = false;
    BuildVolumeTable();
    m_reacquireProc = NULL;
    m_primaryBuffer = NULL;
    m_cooperativeLevel = 0;
    m_bufferFlags = 0;
    m_force8Bit = false;
}

RVA_COMPGEN(0x001364c0, 0x1e, ??_GCDirectSoundMgr@@UAEPAXI@Z)

RVA_COMPGEN(0x001364e0, 0x1, ??1?$CLTList@VSoundSample@@@@QAE@XZ)
RVA_COMPGEN(0x001364f0, 0x1, ??1SoundTaskList@@QAE@XZ)
RVA(0x00136500, 0x43)
CDirectSoundMgr::~CDirectSoundMgr() {

    if (m_initialized) {
        Shutdown();
    }
}

RVA(0x00136550, 0x8c)
i32 CDirectSoundMgr::Initialize(HWND hwnd, u32 cooperativeLevel, u32 bufferFlags) {
    HRESULT hResult;
    if (hResult = DirectSoundCreate(NULL, &m_device, NULL) != DS_OK) {
        return 0;
    }
    if (hResult = m_device->SetCooperativeLevel(hwnd, cooperativeLevel) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 944, hResult);
        m_device->Release();
        return 0;
    }
    m_cooperativeLevel = cooperativeLevel;
    m_bufferFlags = bufferFlags;
    m_lastRampTickMs = 0;
    m_initialized = true;
    return 1;
}

RVA(0x001365e0, 0xf)
i32 CDirectSoundMgr::ReacquireViaCallback() {
    if (m_reacquireProc != NULL) {
        return m_reacquireProc();
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001365f0, 0x57)
i32 CDirectSoundMgr::SetCooperativeLevel(HWND hwnd, u32 cooperativeLevel) {
    if (!IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_device->SetCooperativeLevel(hwnd, cooperativeLevel) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 975, hResult);
        return 0;
    }
    m_cooperativeLevel = cooperativeLevel;
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136650, 0x37)
i32 CDirectSoundMgr::Compact() {
    if (!IsInitialized()) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_device->Compact() != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 988, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00136690, 0x58)
void CDirectSoundMgr::Shutdown() {
    if (m_initialized) {
        SoundSample* node = m_samples.GetFirst();
        while (node) {
            DestroyBuffer(node);
            node = m_samples.GetFirst();
        }
        if (m_primaryBuffer) {
            m_primaryBuffer->Release();
        }
        m_device->Release();
    }
    m_initialized = false;
}

RVA(0x001366f0, 0x168)
SoundSample* CDirectSoundMgr::CreateBuffer(WAVEFORMATEX* format, u32 bytes, u32 flags) {
    if (!IsInitialized()) {
        return NULL;
    }
    if (bytes == 0) {
        return NULL;
    }
    if (format == NULL) {
        return NULL;
    }
    if (format->wFormatTag != WAVE_FORMAT_PCM) {
        return NULL;
    }

    WAVEFORMATEX bufferFormat;
    memcpy(&bufferFormat, format, sizeof(WAVEFORMATEX));
    bufferFormat.cbSize = 0;

    DSBUFFERDESC bufferDesc;
    memset(&bufferDesc, 0, sizeof(DSBUFFERDESC));
    bufferDesc.dwSize = sizeof(bufferDesc);
    bufferDesc.dwFlags = flags;
    bufferDesc.dwBufferBytes = bytes;
    bufferDesc.lpwfxFormat = &bufferFormat;

    IDirectSoundBuffer* directSoundBuffer;
    HRESULT hResult;
    if (hResult = m_device->CreateSoundBuffer(&bufferDesc, &directSoundBuffer, NULL) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1058, hResult);
        return NULL;
    }
    if (directSoundBuffer == NULL) {
        return NULL;
    }

    SoundSample* sample = new SoundSample(directSoundBuffer, this);
    sample->m_baseFrequency = bufferFormat.nSamplesPerSec;
    m_samples.InsertFirst(sample);
    sample->SetBaseSampleRate(format->nAvgBytesPerSec);
    sample->SetSampleRate(format->nAvgBytesPerSec);
    sample->SetSampleCount(bytes);
    sample->UpdateDuration();
    return sample;
}

RVA(0x00136860, 0xa9)
SoundSample* CDirectSoundMgr::LoadSampleFile(char* path, u32 flags, u32 loadOptions) {
    if (!IsInitialized()) {
        return NULL;
    }
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    u32 size = _filelength(file->_file);
    u8* bytes = new u8[size];
    if (fread(bytes, size, 1, file) != 1) {
        fclose(file);
        delete[] bytes;
        return NULL;
    }
    fclose(file);
    RecordBytes<RiffWaveHeader> riff;
    riff.m_bytes = bytes;
    SoundSample* sample = LoadSample(riff.m_rec, flags, loadOptions);
    delete[] bytes;
    return sample;
}

RVA(0x00136910, 0x119)
SoundSample* CDirectSoundMgr::LoadSample(RiffWaveHeader* riff, u32 flags, u32 loadOptions) {
    if (!IsInitialized()) {
        return NULL;
    }
    if (riff == NULL) {
        return NULL;
    }

    u8* data;
    u32 dataBytes;
    WAVEFORMATEX* format;
    format = NULL;
    data = NULL;
    dataBytes = 0;
    if (ParseWaveChunks(riff, &format, &data, &dataBytes) == 0) {
        return NULL;
    }

    b32 convert16To8 = false;
    if (m_force8Bit != false || (loadOptions & 1) == 1) {
        convert16To8 = true;
    }
    if (format->wBitsPerSample != sizeof(i16) * 8 || format->wFormatTag != WAVE_FORMAT_PCM) {
        convert16To8 = false;
    }
    if (convert16To8) {
        dataBytes >>= 1;
        format->wBitsPerSample = 8;
        format->nAvgBytesPerSec >>= 1;
        format->nBlockAlign >>= 1;
    }

    SoundSample* sample = CreateBuffer(format, dataBytes, flags);
    if (sample == NULL) {
        return NULL;
    }
    if (sample->LockConvert(data, dataBytes, convert16To8) == 0) {
        DestroyBuffer(sample);
        return NULL;
    }
    return sample;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136a30, 0x76)
SoundSample* CDirectSoundMgr::LoadSampleResource(const char* name, u32 flags, u32 loadOptions) {
    if (!IsInitialized()) {
        return NULL;
    }

    HINSTANCE mod1 = AfxGetInstanceHandle();
    HRSRC hRsrc = FindResourceA(mod1, name, "WAVE");
    if (!hRsrc) {
        return NULL;
    }
    HINSTANCE mod2 = AfxGetInstanceHandle();
    HGLOBAL hRes = LoadResource(mod2, hRsrc);
    if (!hRes) {
        return NULL;
    }
    RiffWaveHeader* data = static_cast<RiffWaveHeader*>(LockResource(hRes));
    if (!data) {
        return NULL;
    }
    return LoadSample(data, flags, loadOptions);
}

RVA(0x00136ab0, 0x41)
i32 CDirectSoundMgr::ValidateRestore(
    CDirectSoundBuffer* buffer,
    WAVEFORMATEX* format,
    u32 formatBytes
) {
    if (!IsInitialized()) {
        return 0;
    }
    if (formatBytes == 0) {
        return 0;
    }
    if (format == NULL) {
        return 0;
    }
    if (format->wFormatTag != WAVE_FORMAT_PCM) {
        return 0;
    }
    if (!buffer->Restore()) {
        return 0;
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136b00, 0xc2)
i32 CDirectSoundMgr::ReloadFile(CDirectSoundBuffer* buffer, char* path, u32 loadOptions) {
    if (!IsInitialized()) {
        return 0;
    }
    if (buffer->IsBufferLost() == 0) {
        return 1;
    }
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) {
        return 0;
    }
    u32 size = _filelength(fp->_file);
    u8* data = new u8[size];
    if (fread(data, size, 1, fp) != 1) {
        fclose(fp);
        delete[] data;
        return 0;
    }
    fclose(fp);
    RecordBytes<RiffWaveHeader> riff;
    riff.m_bytes = data;
    i32 result = ReloadRiff(buffer, riff.m_rec, loadOptions);
    delete[] data;
    return result;
}

RVA(0x00136bd0, 0x110)
i32 CDirectSoundMgr::ReloadRiff(CDirectSoundBuffer* buffer, RiffWaveHeader* riff, u32 loadOptions) {
    if (!IsInitialized()) {
        return 0;
    }
    if (riff == NULL) {
        return 0;
    }
    if (buffer->IsBufferLost() == 0) {
        return 1;
    }

    u8* data;
    u32 dataBytes;
    WAVEFORMATEX* format;
    format = NULL;
    data = NULL;
    dataBytes = 0;
    if (ParseWaveChunks(riff, &format, &data, &dataBytes) == 0) {
        return 0;
    }

    b32 convert16To8 = false;
    if (m_force8Bit != false || (loadOptions & 1) == 1) {
        convert16To8 = true;
    }
    if (format->wBitsPerSample != sizeof(i16) * 8 || format->wFormatTag != WAVE_FORMAT_PCM) {
        convert16To8 = false;
    }
    if (convert16To8) {
        dataBytes >>= 1;
        format->wBitsPerSample = 8;
        format->nAvgBytesPerSec >>= 1;
        format->nBlockAlign >>= 1;
    }

    if (ValidateRestore(buffer, format, dataBytes) == 0) {
        return 0;
    }
    if (buffer->LockConvert(data, dataBytes, convert16To8) == 0) {
        return 0;
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136ce0, 0x92)
i32 CDirectSoundMgr::ReloadResource(CDirectSoundBuffer* buffer, const char* name, u32 loadOptions) {
    if (!IsInitialized()) {
        return 0;
    }
    if (buffer->IsBufferLost() == 0) {
        return 1;
    }

    HINSTANCE mod1 = AfxGetInstanceHandle();
    HRSRC hRsrc = FindResourceA(mod1, name, "WAVE");
    if (!hRsrc) {
        return 0;
    }
    HINSTANCE mod2 = AfxGetInstanceHandle();
    HGLOBAL hRes = LoadResource(mod2, hRsrc);
    if (!hRes) {
        return 0;
    }
    RiffWaveHeader* data = static_cast<RiffWaveHeader*>(LockResource(hRes));
    if (!data) {
        return 0;
    }
    return ReloadRiff(buffer, data, loadOptions);
}

RVA(0x00136d80, 0x56)
void CDirectSoundMgr::DestroyBuffer(CDirectSoundBuffer* buffer) {
    if (!IsInitialized()) {
        return;
    }
    m_volumeRamps.RemoveMatching(buffer, SOUND_TASK_TAG_ALL);
    SAFE_RELEASE(buffer->m_pDSBuffer);
    m_samples.Delete(buffer);
    delete buffer;
}

RVA(0x00136de0, 0x3c)
void CDirectSoundMgr::StopAllBuffers() {
    if (!IsInitialized()) {
        return;
    }
    SoundSample* node = m_samples.GetFirst();
    while (node) {
        node->Stop();
        node->StopAllInstances();
        node = static_cast<SoundSample*>(node->Next());
    }
}

RVA(0x00136e20, 0xa8)
i32 CDirectSoundMgr::TickVolumeRamps(i32 timestampMs) {
    if (!IsInitialized()) {
        return 0;
    }
    SoundTask* ramp = m_volumeRamps.GetFirst();
    if (ramp == NULL) {
        return 0;
    }
    if (timestampMs == -1) {
        timestampMs = static_cast<i32>(timeGetTime());
    }
    if (static_cast<u32>(timestampMs) <= static_cast<u32>(m_lastRampTickMs)) {
        return 1;
    }
    m_lastRampTickMs = timestampMs;
    do {
        SoundTask* next = ramp->Next();
        if (ramp->Tick(timestampMs) == 0) {
            m_volumeRamps.Delete(ramp);
            delete ramp;
            ramp = NULL;
        }
        ramp = next;
    } while (ramp);
    return 1;
}

RVA(0x00136ed0, 0x72)
i32 CDirectSoundMgr::ClearVolumeRamps() {
    if (!IsInitialized()) {
        return 0;
    }
    SoundTask* node = m_volumeRamps.GetFirst();
    if (node == NULL) {
        return 1;
    }
    do {
        SoundTask* next = node->Next();
        node->Stop();
        m_volumeRamps.Delete(node);
        delete node;
        node = next;
    } while (node);
    return 1;
}

// @identity-TODO The owner is proven: the unoptimized softsound.dll build of
// this function tests the manager's initialized flag through this. Its purpose
// is not: it returns false on both paths and nothing calls it.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136f50, 0x3)
i32 CDirectSoundMgr::ReturnFalse() {
    if (!IsInitialized()) {
        return 0;
    }
    return 0;
}

RVA(0x00136f60, 0x74)
void SoundTaskList::RemoveMatching(CDirectSoundBuffer* buffer, u32 tag) {
    SoundTask* task = GetFirst();
    while (task) {
        SoundTask* next = task->Next();
        if (tag != SOUND_TASK_TAG_ALL && task->GetTag() != tag) {
            continue;
        }
        if (task->GetBuffer() == buffer) {
            Delete(task);
            delete task;
            task = NULL;
        }
        task = next;
    }
}

RVA(0x00136fe0, 0x7b)
SoundVolumeRamp::SoundVolumeRamp(
    i32 targetVolumePct,
    i32 initialVolumePct,
    i32 durationMs,
    CDirectSoundBuffer* buffer,
    b32 stopAndRewind,
    i32 startTime
)
    : SoundTask(SOUND_TASK_TAG_VOLUME_RAMP, buffer, stopAndRewind) {
    m_targetVolumePct = targetVolumePct;
    m_initialVolumePct = initialVolumePct;
    m_rampDurationMs = durationMs;
    if (startTime == -1) {
        m_rampStartTime = timeGetTime();
    } else {
        m_rampStartTime = startTime;
    }
}

RVA(0x00137060, 0x6b)
i32 SoundVolumeRamp::Tick(i32 timestampMs) {
    b32 done = false;
    timestampMs -= m_rampStartTime;
    if (static_cast<u32>(timestampMs) >= static_cast<u32>(m_rampDurationMs)) {
        timestampMs = m_rampDurationMs;
        done = true;
    }
    if (!GetBuffer()->IsPlaying()) {
        done = true;
    } else {
        GetBuffer()->SetVolumePercent(
            m_initialVolumePct
            + (m_targetVolumePct - m_initialVolumePct) * timestampMs / m_rampDurationMs
        );
    }
    if (done && GetStopAndRewind()) {
        GetBuffer()->Stop();
    }
    if (done) {
        return 0;
    }
    return 1;
}

RVA(0x001370d0, 0x38)
i32 SoundVolumeRamp::Stop() {
    if (!GetBuffer()->IsPlaying()) {
        return 1;
    }
    if (GetStopAndRewind()) {
        GetBuffer()->Stop();
    } else {
        GetBuffer()->SetVolumePercent(m_targetVolumePct);
    }
    return 1;
}

RVA(0x00137110, 0x8d)
i32 ParseWaveChunks(
    RiffWaveHeader* riff,
    WAVEFORMATEX** outFormat,
    u8** outData,
    u32* outDataBytes
) {
    RecordBytes<RiffWaveHeader> cursor;
    cursor.m_rec = riff;
    u32 riffTag = static_cast<u32>(*cursor.m_dwords);
    cursor.m_bytes += 4;
    u32 length = static_cast<u32>(*cursor.m_dwords);
    cursor.m_bytes += 4;
    u32 type = static_cast<u32>(*cursor.m_dwords);
    cursor.m_bytes += 4;
    u8* end = cursor.m_bytes + length - 4;
    if (riffTag != mmioFOURCC('R', 'I', 'F', 'F')) {
        return 0;
    }
    if (type != mmioFOURCC('W', 'A', 'V', 'E')) {
        return 0;
    }
    *outFormat = NULL;
    *outData = NULL;
    while (cursor.m_bytes < end) {
        type = static_cast<u32>(*cursor.m_dwords);
        cursor.m_bytes += 4;
        length = static_cast<u32>(*cursor.m_dwords);
        cursor.m_bytes += 4;
        if (type == mmioFOURCC('f', 'm', 't', ' ')) {
            RecordBytes<WAVEFORMATEX> fmtView;
            fmtView.m_bytes = cursor.m_bytes;
            *outFormat = fmtView.m_rec;
        } else if (type == mmioFOURCC('d', 'a', 't', 'a')) {
            *outData = cursor.m_bytes;
            *outDataBytes = length;
            if (*outFormat == NULL) {
                return 0;
            }
            return 1;
        }
        cursor.m_bytes += (length + 1) & ~1;
    }
    return 0;
}

RVA(0x001371a0, 0x5a)
i32 CDirectSoundMgr::SetPrimaryFormat(WAVEFORMATEX* format) {
    if (!IsInitialized()) {
        return 0;
    }
    if (CreatePrimaryBuffer() == 0) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_primaryBuffer->SetFormat(format) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1656, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00137200, 0x53)
i32 CDirectSoundMgr::StartPrimaryBuffer() {
    if (!IsInitialized()) {
        return 0;
    }
    if (CreatePrimaryBuffer() == 0) {
        return 0;
    }
    HRESULT hResult;
    if (hResult = m_primaryBuffer->Play(0, 0, DSBPLAY_LOOPING) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1675, hResult);
        return 0;
    }
    return 1;
}

RVA(0x00137260, 0x95)
i32 CDirectSoundMgr::CreatePrimaryBuffer() {
    if (!IsInitialized()) {
        return 0;
    }

    if (m_cooperativeLevel == DSSCL_NORMAL) {
        return 0;
    }
    if (m_primaryBuffer != NULL) {
        return 1;
    }
    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(DSBUFFERDESC);
    desc.dwFlags = m_bufferFlags | DSBCAPS_PRIMARYBUFFER;
    HRESULT hResult;
    if (hResult = m_device->CreateSoundBuffer(&desc, &m_primaryBuffer, NULL) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1707, hResult);
        return 0;
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00137300, 0x23)
IDirectSoundBuffer* CDirectSoundMgr::GetPrimary() {
    if (!IsInitialized()) {
        return NULL;
    }
    if (CreatePrimaryBuffer() == 0) {
        return NULL;
    }
    return m_primaryBuffer;
}
