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
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <Utils/MillisPer.h>
#include <Wap32/Wap32.h>

#include <dsound.h>
#include <io.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define DSNDMGR_FILE "C:\\Proj\\Dsndmgr\\DSNDMGR.CPP"

// Retail bug: throughout the library `hResult = call != DS_OK` stores the comparison and not
// the result, for want of a pair of parentheses. The reports are given 1 and the
// DSERR_BUFFERLOST branches are never taken. Retail and the debug build agree.

// The load options' one bit: convert 16-bit samples to 8 bits.
const u32 SOUND_LOAD_8BIT = 0x1;

// DirectSound's attenuation for each volume percentage.
DATA(0x00253ab8)
static i32 s_volumeTable[VOLUME_PCT_MAX + 1];

#pragma optimize("", off)

RVA(0x001350b0, 0x5d)
i32 CDirectSoundMgr::VolumeToAttenuation(i32 volumePct) {
    ASSERT(volumePct <= VOLUME_PCT_MAX);
    ASSERT(volumePct >= 0);
    if (volumePct == VOLUME_PCT_MAX) {
        return DSBVOLUME_MAX;
    }
    if (volumePct == 0) {
        return DSBVOLUME_MIN;
    }

    double ratio = log(pow(1.0 / (volumePct / 100.0), 10.0)) / log(2.0);
    return static_cast<i32>(-(ratio * 100.0));
}

RVA(0x00135110, 0x8e)
i32 CDirectSoundMgr::ConvertVolumeToPercent(i32 attenuation) {
    ASSERT(attenuation >= DSBPAN_LEFT);
    ASSERT(attenuation <= DSBPAN_RIGHT);
    if (attenuation == 0) {
        return VOLUME_PCT_MAX;
    }
    double decibels;
    // Retail bug: the division is one of integers, so the decibels lose their fraction and a volume
    // of 95 percent is read back as 100.
    if (attenuation < 0) {
        decibels = -attenuation / 100;
    } else {
        decibels = attenuation / 100;
    }
    double volume = 100.0 - (1.0 - pow(2.0, -decibels / 10.0)) * 100.0;
    if (attenuation < 0) {
        return static_cast<i32>(volume);
    }
    return static_cast<i32>(-volume);
}

#pragma optimize("", on)

RVA(0x001351a0, 0x23)
void CDirectSoundMgr::BuildVolumeTable() {
    for (i32 i = 0; i <= VOLUME_PCT_MAX; i++) {
        s_volumeTable[i] = VolumeToAttenuation(i);
    }
}

RVA(0x001351d0, 0x109)
CDirectSoundBuffer::CDirectSoundBuffer(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner) {
    ASSERT(this != NULL);
    m_pDSBuffer = buffer;
    m_owner = owner;
    m_dwPlayFlags = 0;
    m_durationMs = 0;
    m_reacquireCb = NULL;
    m_reacquireArg = 0;
    m_baseBytesPerSecond = 0;
    m_bytesPerSecond = 0;
    if (m_pDSBuffer != NULL) {
        HRESULT hResult;
        DSBCAPS caps;
        caps.dwSize = sizeof(DSBCAPS);
        if (buffer->GetCaps(&caps) == DS_OK) {
            m_caps = caps.dwFlags;
        } else {
            m_caps = 0;
        }

        if ((m_caps & DSBCAPS_CTRLFREQUENCY) == DSBCAPS_CTRLFREQUENCY) {
            if (hResult = buffer->GetFrequency(&m_baseFrequency) != DS_OK) {
                ReportSoundError(DSNDMGR_FILE, 88, hResult);
            }
        }
        // Retail bug: a buffer without frequency control leaves m_baseFrequency unset and this
        // copies whatever stands there. The pan and the volume get a default.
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
CDirectSoundBuffer::~CDirectSoundBuffer() {
    ASSERT(this != NULL);
    ASSERT(m_pDSBuffer == NULL);
}

RVA(0x00135310, 0x2a)
BOOL CDirectSoundBuffer::Restore() {
    ASSERT(this != NULL);
    ASSERT(m_pDSBuffer == NULL);
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Restore() != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 123, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00135340, 0x37)
BOOL CDirectSoundBuffer::ReacquireBuffer() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    if (m_reacquireCb != NULL) {
        if (m_reacquireCb(this, m_reacquireArg) != 0) {
            return TRUE;
        }
    }
    return m_owner->ReacquireViaCallback();
}

RVA(0x00135380, 0x66)
BOOL CDirectSoundBuffer::Stop() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Stop() != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 153, hResult);
        return FALSE;
    }
    if (hResult = m_pDSBuffer->SetCurrentPosition(0) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 158, hResult);
    }
    return TRUE;
}

RVA(0x001353f0, 0x4b)
BOOL CDirectSoundBuffer::IsPlaying() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    DWORD dwStatus;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetStatus(&dwStatus) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 172, hResult);
        return FALSE;
    }
    if ((dwStatus & DSBSTATUS_PLAYING) == DSBSTATUS_PLAYING) {
        return TRUE;
    }
    return FALSE;
}

RVA(0x00135440, 0x4d)
BOOL CDirectSoundBuffer::IsBufferLost() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    DWORD dwStatus;
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetStatus(&dwStatus) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 187, hResult);
        return FALSE;
    }
    if ((dwStatus & DSBSTATUS_BUFFERLOST) == DSBSTATUS_BUFFERLOST) {
        return TRUE;
    }
    return FALSE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135490, 0x73)
BOOL CDirectSoundBuffer::IsInHardware() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    DSBCAPS caps;
    memset(&caps, 0, sizeof(caps));
    caps.dwSize = sizeof(DSBCAPS);
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetCaps(&caps) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 204, hResult);
        return FALSE;
    }
    if ((caps.dwFlags & DSBCAPS_LOCHARDWARE) == DSBCAPS_LOCHARDWARE) {
        return TRUE;
    }
    return FALSE;
}

RVA(0x00135510, 0x25)
void CDirectSoundBuffer::SetLooping(BOOL bLoop) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return;
    }
    if (bLoop) {
        m_dwPlayFlags |= DSBPLAY_LOOPING;
    } else {
        m_dwPlayFlags &= ~DSBPLAY_LOOPING;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135540, 0x1a)
BOOL CDirectSoundBuffer::IsLoopingEnabled() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    if ((m_dwPlayFlags & DSBPLAY_LOOPING) == DSBPLAY_LOOPING) {
        return TRUE;
    }
    return FALSE;
}

RVA(0x00135560, 0x58)
BOOL CDirectSoundBuffer::SetVolume(i32 attenuation) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    ASSERT(attenuation >= DSBVOLUME_MIN);
    ASSERT(attenuation <= DSBVOLUME_MAX);
    if ((m_caps & DSBCAPS_CTRLVOLUME) != DSBCAPS_CTRLVOLUME) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->SetVolume(attenuation) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 246, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x001355c0, 0x23)
BOOL CDirectSoundBuffer::SetVolumePercent(i32 volumePct) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    ASSERT(volumePct <= VOLUME_PCT_MAX);
    ASSERT(volumePct >= 0);
    return SetVolume(s_volumeTable[volumePct]);
}

RVA(0x001355f0, 0x42)
i32 CDirectSoundBuffer::GetVolume() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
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
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return CDirectSoundMgr::ConvertVolumeToPercent(GetVolume());
}

RVA(0x00135660, 0xe0)
BOOL CDirectSoundBuffer::RampVolumeTo(i32 targetVolumePct, i32 durationMs, BOOL stopAndRewind) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    m_owner->m_volumeRamps.RemoveMatching(this, SOUND_TASK_TAG_VOLUME_RAMP);

    if (durationMs == 0) {
        // Retail bug: a change that takes no time ignores stopAndRewind, so the sound plays on at
        // the new volume. A ramp stops it when it ends.
        SetVolumePercent(targetVolumePct);
        return TRUE;
    }

    SoundVolumeRamp* ramp = new SoundVolumeRamp(
        targetVolumePct,
        GetVolumePercent(),
        durationMs,
        this,
        stopAndRewind,
        SOUND_TIME_NOW
    );
    ASSERT(ramp != NULL);
    if (ramp == NULL) {
        return FALSE;
    }
    m_owner->m_volumeRamps.InsertFirst(ramp);
    return TRUE;
}

RVA(0x00135740, 0x55)
BOOL CDirectSoundBuffer::SetPan(i32 pan) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    if ((m_caps & DSBCAPS_CTRLPAN) != DSBCAPS_CTRLPAN) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->SetPan(pan) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 321, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x001357a0, 0x42)
BOOL CDirectSoundBuffer::SetPanPercent(i32 panPct) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    ASSERT(panPct >= -VOLUME_PCT_MAX);
    ASSERT(panPct <= VOLUME_PCT_MAX);
    if (panPct >= 0) {
        return SetPan(-s_volumeTable[VOLUME_PCT_MAX - panPct]);
    }
    return SetPan(s_volumeTable[VOLUME_PCT_MAX + panPct]);
}

RVA(0x001357f0, 0x42)
i32 CDirectSoundBuffer::GetPan() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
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
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    i32 pan = GetPan();
    if (pan == 0) {
        return 0;
    }
    if (pan > 0) {
        return VOLUME_PCT_MAX - CDirectSoundMgr::ConvertVolumeToPercent(-pan);
    }
    return CDirectSoundMgr::ConvertVolumeToPercent(pan) - VOLUME_PCT_MAX;
}

RVA(0x00135880, 0x60)
BOOL CDirectSoundBuffer::SetFrequency(u32 frequency) {
    ASSERT(this != NULL);
    ASSERT(frequency > DSBFREQUENCY_MIN);
    ASSERT(frequency < DSBFREQUENCY_MAX);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    if ((m_caps & DSBCAPS_CTRLFREQUENCY) != DSBCAPS_CTRLFREQUENCY) {
        return FALSE;
    }
    HRESULT hResult = m_pDSBuffer->SetFrequency(frequency);
    if (hResult != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 384, hResult);
        return FALSE;
    }
    m_frequency = frequency;
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001358e0, 0x11)
u32 CDirectSoundBuffer::GetFrequency() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return m_frequency;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135900, 0x11)
u32 CDirectSoundBuffer::GetBaseFrequency() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return 0;
    }
    return m_baseFrequency;
}

RVA(0x00135920, 0x80)
BOOL CDirectSoundBuffer::SetFrequencyOffsetPercent(i32 percentOffset) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    u32 frequency = static_cast<i32>(m_baseFrequency) * percentOffset / 100 + m_baseFrequency;
    if (frequency >= DSBFREQUENCY_MAX) {
        frequency = DSBFREQUENCY_MAX - 1;
    }
    if (frequency <= DSBFREQUENCY_MIN) {
        frequency = DSBFREQUENCY_MIN + 1;
    }
    BOOL result = SetFrequency(frequency);
    SetBytesPerSecond(m_baseBytesPerSecond * percentOffset / 100 + m_baseBytesPerSecond);
    UpdateDuration();
    return result;
}

RVA(0x001359a0, 0x18)
void CDirectSoundBuffer::UpdateDuration() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    m_durationMs = m_bufferBytes * MILLIS_PER_SECOND / m_bytesPerSecond;
}

RVA(0x001359c0, 0x54)
BOOL CDirectSoundBuffer::Unlock(
    void* pChunk1,
    DWORD dwChunkSize1,
    void* pChunk2,
    DWORD dwChunkSize2
) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Unlock(pChunk1, dwChunkSize1, pChunk2, dwChunkSize2) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 443, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00135a20, 0x4a)
BOOL CDirectSoundBuffer::GetCurrentPosition(DWORD* pdwPlayPos, DWORD* pdwWritePos) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetCurrentPosition(pdwPlayPos, pdwWritePos) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 456, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00135a70, 0x45)
BOOL CDirectSoundBuffer::SetCurrentPosition(DWORD dwStartOffset) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->SetCurrentPosition(dwStartOffset) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 469, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00135ac0, 0x4f)
BOOL CDirectSoundBuffer::GetFormat(WAVEFORMATEX* outFormat, u32 formatBytes, DWORD* writtenBytes) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->GetFormat(outFormat, formatBytes, writtenBytes) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 482, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00135b10, 0x6b)
SoundSample::SoundSample(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner)
    : SoundBufferInstance(buffer, owner) {
    ASSERT(this != NULL);
    m_instances.InsertFirst(&m_instanceNode);
    SetReusable(TRUE);
}

RVA_COMPGEN(0x00135b80, 0x1e, ??_GSoundSample@@UAEPAXI@Z)

RVA_COMPGEN(0x00135ba0, 0x1, ??1?$CLTList@USoundBufferNode@@@@QAE@XZ)
RVA(0x00135bb0, 0x63)
SoundSample::~SoundSample() {
    ASSERT(this != NULL);
    SoundBufferNode* node = m_instances.GetFirst();
    while (node) {
        ASSERT(node->m_buffer != NULL);
        DestroyInstance(node->m_buffer);
        node = m_instances.GetFirst();
    }
}

RVA(0x00135c20, 0xf6)
CDirectSoundBuffer* SoundSample::CreateInstance(BOOL reusable) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    ASSERT(m_owner->m_device != NULL);
    if (!m_owner->IsInitialized()) {
        return NULL;
    }
    SoundBufferInstance* instance = new SoundBufferInstance(m_pDSBuffer, m_owner, this);
    if (instance == NULL) {
        ASSERT(FALSE);
        return NULL;
    }
    HRESULT hResult;
    if (hResult =
            m_owner->m_device->DuplicateSoundBuffer(m_pDSBuffer, &instance->m_pDSBuffer) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 535, hResult);
        // Retail bug: the instance made above is not deleted.
        return NULL;
    }
    ASSERT(instance->m_pDSBuffer != NULL);
    m_instances.InsertFirst(&instance->m_instanceNode);
    instance->SetReusable(reusable);
    return instance;
}

RVA(0x00135d20, 0x47)
void SoundSample::DestroyInstance(CDirectSoundBuffer* instance) {
    ASSERT(this != NULL);
    ASSERT(instance != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return;
    }
    if (instance != this) {
        // Retail bug: the volume ramps of an instance stay in the owner's list and would go on with
        // the deleted object. DestroyBuffer and DestroyVoice remove theirs first.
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
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return NULL;
    }
    SoundBufferNode* node = m_instances.GetFirst();
    while (node) {
        ASSERT(node->m_buffer != NULL);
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
        instance = CreateInstance(TRUE);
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
BOOL CDirectSoundBuffer::LoadFromFile(FILE* file, u32 bytes, i32 offset) {
    ASSERT(this != NULL);
    ASSERT(file != NULL);
    ASSERT(bytes > 0);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    if (offset != -1) {
        if (fseek(file, offset, SEEK_SET) != 0) {
            ASSERT(FALSE);
            return FALSE;
        }
    }

    u8* audioPtr1;
    DWORD audioBytes1;
    u8* audioPtr2;
    DWORD audioBytes2;
    // Retail bug: with DSBLOCK_FROMWRITECURSOR the offset 0 is ignored and the sound is laid down
    // from wherever the write cursor stands. LoadFromMemory locks the entire buffer.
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
        return FALSE;
    }

    ASSERT(audioBytes1 + audioBytes2 == bytes);
    if (audioBytes1 > 0) {
        ASSERT(audioPtr1 != NULL);
        if (fread(audioPtr1, audioBytes1, 1, file) != 1) {
            ASSERT(FALSE);
            // Retail bug: the buffer stays locked.
            return FALSE;
        }
    }
    if (audioBytes2 > 0) {
        ASSERT(audioPtr2 != NULL);
        if (fread(audioPtr2, audioBytes2, 1, file) != 1) {
            ASSERT(FALSE);
            // Retail bug: the buffer stays locked.
            return FALSE;
        }
    }

    hResult = m_pDSBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
    if (hResult != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 661, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00135f40, 0x169)
BOOL CDirectSoundBuffer::LoadFromMemory(u8* sourceAudio, u32 lockBytes, BOOL convert16To8) {
    ASSERT(this != NULL);
    ASSERT(sourceAudio != NULL);
    ASSERT(lockBytes > 0);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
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
        return FALSE;
    }

    ASSERT(audioBytes1 + audioBytes2 == lockBytes);
    if (!convert16To8) {
        if (audioBytes1 > 0) {
            ASSERT(audioPtr1 != NULL);
            memcpy(audioPtr1, sourceAudio, audioBytes1);
        }
        if (audioBytes2 > 0) {
            ASSERT(audioPtr2 != NULL);
            memcpy(audioPtr2, sourceAudio + audioBytes1, audioBytes2);
        }
    } else {
        // byte-forced: 16-bit samples in the byte stream of the wave file.
        if (audioBytes1 > 0) {
            u8* dst = audioPtr1;
            i16* srcSample = reinterpret_cast<i16*>(sourceAudio);
            u8* end = audioPtr1 + audioBytes1;
            while (dst < end) {
                *dst++ = static_cast<u8>((*srcSample++ + 0x8000u) >> 8);
            }
        }
        if (audioBytes2 > 0) {
            u8* dst = audioPtr2;
            // byte-forced: as for the first chunk.
            // Retail bug: each byte written has taken two from the source, so the second chunk
            // begins at audioBytes1 * 2.
            i16* srcSample = reinterpret_cast<i16*>(sourceAudio + audioBytes1);
            u8* end = audioPtr2 + audioBytes2;
            while (dst < end) {
                *dst++ = static_cast<u8>((*srcSample++ + 0x8000u) >> 8);
            }
        }
    }

    if (hResult = m_pDSBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 737, hResult);
        return FALSE;
    }
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001360b0, 0x1e)
BOOL SoundSample::Play() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    CDirectSoundBuffer* item = AcquireInstance();
    if (item == NULL) {
        return FALSE;
    }
    return item->Play();
}

RVA(0x001360d0, 0x7e)
BOOL SoundSample::AcquireAndPlay(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, BOOL looping) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    CDirectSoundBuffer* instance = AcquireInstance();
    if (!instance) {
        return FALSE;
    }
    BOOL ok = TRUE;
    if (!instance->SetVolumePercent(volumePct)) {
        ok = FALSE;
    }
    if (!instance->SetPanPercent(panPct)) {
        ok = FALSE;
    }
    if (!instance->SetFrequencyOffsetPercent(frequencyOffsetPct)) {
        ok = FALSE;
    }
    instance->SetLooping(looping);
    if (!instance->Play()) {
        ok = FALSE;
    }
    return ok;
}

RVA(0x00136150, 0x22)
void SoundSample::StopAllInstances() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return;
    }
    SoundBufferNode* node = m_instances.GetFirst();
    while (node) {
        ASSERT(node->m_buffer != NULL);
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
    ASSERT(this != NULL);
    m_instanceNode.m_buffer = this;
    m_restoreSource = original;
    m_reusable = TRUE;
    SetBufferBytes(original->GetBufferBytes());
    SetReacquireCallback(original->GetReacquireCallback());
    SetReacquireArg(original->GetReacquireArg());
    SetBytesPerSecond(original->GetBytesPerSecond());
    SetBaseBytesPerSecond(original->GetBaseBytesPerSecond());
    UpdateDuration();
}

RVA_COMPGEN(0x00136210, 0x1e, ??_GSoundBufferInstance@@UAEPAXI@Z)

RVA(0x00136230, 0x2d)
SoundBufferInstance::SoundBufferInstance(IDirectSoundBuffer* buffer, CDirectSoundMgr* owner)
    : CDirectSoundBuffer(buffer, owner) {
    ASSERT(this != NULL);
    m_instanceNode.m_buffer = this;
    m_restoreSource = this;
    m_reusable = TRUE;
}

RVA(0x00136260, 0xb)
SoundBufferInstance::~SoundBufferInstance() {
    ASSERT(this != NULL);
}

RVA(0x00136270, 0x8b)
BOOL CDirectSoundBuffer::Play() {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    ASSERT(m_restoreSource != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Play(0, 0, m_dwPlayFlags) != DS_OK) {
        // Retail bug: hResult is 1 here and never DSERR_BUFFERLOST, so a buffer that was lost is
        // not restored and the sound stays silent.
        if (hResult == DSERR_BUFFERLOST) {
            if (m_restoreSource->ReacquireBuffer()) {
                if (hResult = m_pDSBuffer->Play(0, 0, m_dwPlayFlags) != DS_OK) {
                    ReportSoundError(DSNDMGR_FILE, 844, hResult);
                    return FALSE;
                }
                return TRUE;
            }
            return FALSE;
        }
        ReportSoundError(DSNDMGR_FILE, 854, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00136300, 0x6f)
BOOL CDirectSoundBuffer::ApplyAndPlay(
    i32 volumePct,
    i32 panPct,
    i32 frequencyOffsetPct,
    BOOL looping
) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    BOOL ok = TRUE;
    if (!SetVolumePercent(volumePct)) {
        ok = FALSE;
    }
    if (!SetPanPercent(panPct)) {
        ok = FALSE;
    }
    if (!SetFrequencyOffsetPercent(frequencyOffsetPct)) {
        ok = FALSE;
    }
    SetLooping(looping);
    if (!Play()) {
        ok = FALSE;
    }
    return ok;
}

RVA(0x00136370, 0xcc)
BOOL CDirectSoundBuffer::Lock(
    DWORD dwStartOffset,
    DWORD dwLockAmount,
    void** ppChunk1,
    DWORD* pdwChunkSize1,
    void** ppChunk2,
    DWORD* pdwChunkSize2,
    DWORD dwFlags
) {
    ASSERT(this != NULL);
    ASSERT(m_owner != NULL);
    if (!m_owner->IsInitialized()) {
        return FALSE;
    }
    ASSERT(m_restoreSource != NULL);
    HRESULT hResult;
    if (hResult = m_pDSBuffer->Lock(
                      dwStartOffset,
                      dwLockAmount,
                      ppChunk1,
                      pdwChunkSize1,
                      ppChunk2,
                      pdwChunkSize2,
                      dwFlags
                  )
                  != DS_OK) {
        // Retail bug: hResult is 1 here and never DSERR_BUFFERLOST, so a buffer that was lost is
        // not restored.
        if (hResult == DSERR_BUFFERLOST) {
            if (m_restoreSource->ReacquireBuffer()) {
                if (hResult = m_pDSBuffer->Lock(
                                  dwStartOffset,
                                  dwLockAmount,
                                  ppChunk1,
                                  pdwChunkSize1,
                                  ppChunk2,
                                  pdwChunkSize2,
                                  dwFlags
                              )
                              != DS_OK) {
                    ReportSoundError(DSNDMGR_FILE, 892, hResult);
                    return FALSE;
                }
                return TRUE;
            }
            return FALSE;
        }
        ReportSoundError(DSNDMGR_FILE, 902, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00136440, 0x74)
CDirectSoundMgr::CDirectSoundMgr() {
    ASSERT(this != NULL);
    m_initialized = FALSE;
    BuildVolumeTable();
    m_reacquireProc = NULL;
    m_primaryBuffer = NULL;
    m_cooperativeLevel = 0;
    m_bufferFlags = 0;
    m_force8Bit = FALSE;
}

RVA_COMPGEN(0x001364c0, 0x1e, ??_GCDirectSoundMgr@@UAEPAXI@Z)

RVA_COMPGEN(0x001364e0, 0x1, ??1?$CLTList@VSoundSample@@@@QAE@XZ)
RVA_COMPGEN(0x001364f0, 0x1, ??1SoundTaskList@@QAE@XZ)
RVA(0x00136500, 0x43)
CDirectSoundMgr::~CDirectSoundMgr() {
    ASSERT(this != NULL);
    if (m_initialized) {
        Term();
    }
}

RVA(0x00136550, 0x8c)
BOOL CDirectSoundMgr::Init(HWND hwnd, u32 cooperativeLevel, u32 bufferFlags) {
    ASSERT(hwnd != NULL);
    HRESULT hResult;
    if (hResult = DirectSoundCreate(NULL, &m_device, NULL) != DS_OK) {
        return FALSE;
    }
    ASSERT(m_device != NULL);
    if (hResult = m_device->SetCooperativeLevel(hwnd, cooperativeLevel) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 944, hResult);
        m_device->Release();
        return FALSE;
    }
    m_cooperativeLevel = cooperativeLevel;
    m_bufferFlags = bufferFlags;
    m_lastRampTickMs = 0;
    m_initialized = TRUE;
    return TRUE;
}

RVA(0x001365e0, 0xf)
BOOL CDirectSoundMgr::ReacquireViaCallback() {
    ASSERT(this != NULL);
    if (m_reacquireProc != NULL) {
        return m_reacquireProc();
    }
    return FALSE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001365f0, 0x57)
BOOL CDirectSoundMgr::SetCooperativeLevel(HWND hwnd, u32 cooperativeLevel) {
    ASSERT(this != NULL);
    ASSERT(hwnd != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_device->SetCooperativeLevel(hwnd, cooperativeLevel) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 975, hResult);
        return FALSE;
    }
    m_cooperativeLevel = cooperativeLevel;
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136650, 0x37)
BOOL CDirectSoundMgr::Compact() {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    HRESULT hResult;
    if (hResult = m_device->Compact() != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 988, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00136690, 0x58)
void CDirectSoundMgr::Term() {
    ASSERT(this != NULL);
    if (m_initialized) {
        SoundSample* node = m_samples.GetFirst();
        while (node) {
            DestroyBuffer(node);
            node = m_samples.GetFirst();
        }
        if (m_primaryBuffer) {
            // Retail bug: the pointer is not cleared, so after another Init CreatePrimaryBuffer
            // takes the released buffer for a live one.
            m_primaryBuffer->Release();
        }
        m_device->Release();
    }
    m_initialized = FALSE;
}

RVA(0x001366f0, 0x168)
SoundSample*
CDirectSoundMgr::CreateBuffer(WAVEFORMATEX* pWaveFormat, DWORD dwBufferSize, DWORD dwFlags) {
    ASSERT(this != NULL);
    ASSERT(pWaveFormat != NULL);
    ASSERT(dwBufferSize > 0);
    if (!IsInitialized()) {
        return NULL;
    }
    if (dwBufferSize == 0) {
        return NULL;
    }
    if (pWaveFormat == NULL) {
        return NULL;
    }
    if (pWaveFormat->wFormatTag != WAVE_FORMAT_PCM) {
        return NULL;
    }

    WAVEFORMATEX bufferFormat;
    memcpy(&bufferFormat, pWaveFormat, sizeof(WAVEFORMATEX));
    bufferFormat.cbSize = 0;

    DSBUFFERDESC bufferDesc;
    memset(&bufferDesc, 0, sizeof(DSBUFFERDESC));
    bufferDesc.dwSize = sizeof(bufferDesc);
    bufferDesc.dwFlags = dwFlags;
    bufferDesc.dwBufferBytes = dwBufferSize;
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
    ASSERT(sample != NULL);
    sample->m_baseFrequency = bufferFormat.nSamplesPerSec;
    m_samples.InsertFirst(sample);
    sample->SetBaseBytesPerSecond(pWaveFormat->nAvgBytesPerSec);
    sample->SetBytesPerSecond(pWaveFormat->nAvgBytesPerSec);
    sample->SetBufferBytes(dwBufferSize);
    sample->UpdateDuration();
    return sample;
}

RVA(0x00136860, 0xa9)
SoundSample* CDirectSoundMgr::LoadSampleFile(char* path, u32 flags, u32 loadOptions) {
    ASSERT(this != NULL);
    ASSERT(path != NULL);
    if (!IsInitialized()) {
        return NULL;
    }
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    u32 size = _filelength(_fileno(file));
    u8* bytes = new u8[size];
    ASSERT(bytes != NULL);
    if (fread(bytes, size, 1, file) != 1) {
        ASSERT(FALSE);
        fclose(file);
        delete[] bytes;
        return NULL;
    }
    if (fclose(file) != 0) {
        ASSERT(FALSE);
    }
    // byte-forced: the whole file was read into the buffer.
    SoundSample* sample = LoadSample(reinterpret_cast<RiffWaveHeader*>(bytes), flags, loadOptions);
    delete[] bytes;
    return sample;
}

RVA(0x00136910, 0x119)
SoundSample* CDirectSoundMgr::LoadSample(RiffWaveHeader* riff, u32 flags, u32 loadOptions) {
    ASSERT(this != NULL);
    ASSERT(riff != NULL);
    if (!IsInitialized()) {
        return NULL;
    }
    if (riff == NULL) {
        return NULL;
    }

    WAVEFORMATEX* format = NULL;
    u8* data = NULL;
    u32 dataBytes = 0;
    if (!ParseWaveChunks(riff, &format, &data, &dataBytes)) {
        return NULL;
    }

    BOOL convert16To8 = FALSE;
    if (m_force8Bit || (loadOptions & SOUND_LOAD_8BIT) == SOUND_LOAD_8BIT) {
        convert16To8 = TRUE;
    }
    if (format->wBitsPerSample != sizeof(i16) * 8 || format->wFormatTag != WAVE_FORMAT_PCM) {
        convert16To8 = FALSE;
    }
    if (convert16To8) {
        dataBytes >>= 1;
        // Retail bug: this rewrites the header in the caller's file while the samples there stay 16
        // bits wide, so the same file loaded again is taken for 8-bit sound and plays as noise.
        format->wBitsPerSample = 8;
        format->nAvgBytesPerSec >>= 1;
        format->nBlockAlign >>= 1;
    }

    SoundSample* sample = CreateBuffer(format, dataBytes, flags);
    if (sample == NULL) {
        return NULL;
    }
    if (!sample->LoadFromMemory(data, dataBytes, convert16To8)) {
        DestroyBuffer(sample);
        return NULL;
    }
    return sample;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136a30, 0x76)
SoundSample* CDirectSoundMgr::LoadSampleResource(const char* name, u32 flags, u32 loadOptions) {
    ASSERT(this != NULL);
    ASSERT(name != NULL);
    if (!IsInitialized()) {
        return NULL;
    }

    HRSRC hRsrc = FindResourceA(AfxGetInstanceHandle(), name, "WAVE");
    ASSERT(hRsrc != NULL);
    if (!hRsrc) {
        return NULL;
    }
    HGLOBAL hRes = LoadResource(AfxGetInstanceHandle(), hRsrc);
    ASSERT(hRes != NULL);
    if (!hRes) {
        return NULL;
    }
    RiffWaveHeader* data = static_cast<RiffWaveHeader*>(LockResource(hRes));
    ASSERT(data != NULL);
    if (!data) {
        return NULL;
    }
    return LoadSample(data, flags, loadOptions);
}

RVA(0x00136ab0, 0x41)
BOOL CDirectSoundMgr::RestoreBuffer(
    CDirectSoundBuffer* buffer,
    WAVEFORMATEX* format,
    u32 formatBytes
) {
    ASSERT(this != NULL);
    ASSERT(format != NULL);
    ASSERT(formatBytes > 0);
    if (!IsInitialized()) {
        return FALSE;
    }
    if (formatBytes == 0) {
        return FALSE;
    }
    if (format == NULL) {
        return FALSE;
    }
    if (format->wFormatTag != WAVE_FORMAT_PCM) {
        return FALSE;
    }
    if (!buffer->Restore()) {
        return FALSE;
    }
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136b00, 0xc2)
BOOL CDirectSoundMgr::ReloadFile(CDirectSoundBuffer* buffer, char* path, u32 loadOptions) {
    ASSERT(this != NULL);
    ASSERT(path != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    if (!buffer->IsBufferLost()) {
        return TRUE;
    }
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) {
        return FALSE;
    }
    u32 size = _filelength(_fileno(fp));
    u8* data = new u8[size];
    ASSERT(data != NULL);
    if (fread(data, size, 1, fp) != 1) {
        ASSERT(FALSE);
        fclose(fp);
        delete[] data;
        return FALSE;
    }
    if (fclose(fp) != 0) {
        ASSERT(FALSE);
    }
    // byte-forced: the whole file was read into the buffer.
    BOOL result = ReloadRiff(buffer, reinterpret_cast<RiffWaveHeader*>(data), loadOptions);
    delete[] data;
    return result;
}

RVA(0x00136bd0, 0x110)
BOOL CDirectSoundMgr::ReloadRiff(
    CDirectSoundBuffer* buffer,
    RiffWaveHeader* riff,
    u32 loadOptions
) {
    ASSERT(this != NULL);
    ASSERT(riff != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    if (riff == NULL) {
        return FALSE;
    }
    if (!buffer->IsBufferLost()) {
        return TRUE;
    }

    WAVEFORMATEX* format = NULL;
    u8* data = NULL;
    u32 dataBytes = 0;
    if (!ParseWaveChunks(riff, &format, &data, &dataBytes)) {
        return FALSE;
    }

    BOOL convert16To8 = FALSE;
    if (m_force8Bit || (loadOptions & SOUND_LOAD_8BIT) == SOUND_LOAD_8BIT) {
        convert16To8 = TRUE;
    }
    if (format->wBitsPerSample != sizeof(i16) * 8 || format->wFormatTag != WAVE_FORMAT_PCM) {
        convert16To8 = FALSE;
    }
    if (convert16To8) {
        dataBytes >>= 1;
        // Retail bug: as in LoadSample, this changes the caller's file, and a second load takes it
        // for 8-bit sound.
        format->wBitsPerSample = 8;
        format->nAvgBytesPerSec >>= 1;
        format->nBlockAlign >>= 1;
    }

    if (!RestoreBuffer(buffer, format, dataBytes)) {
        return FALSE;
    }
    if (!buffer->LoadFromMemory(data, dataBytes, convert16To8)) {
        return FALSE;
    }
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136ce0, 0x92)
BOOL CDirectSoundMgr::ReloadResource(
    CDirectSoundBuffer* buffer,
    const char* name,
    u32 loadOptions
) {
    ASSERT(this != NULL);
    ASSERT(name != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    if (!buffer->IsBufferLost()) {
        return TRUE;
    }

    HRSRC hRsrc = FindResourceA(AfxGetInstanceHandle(), name, "WAVE");
    ASSERT(hRsrc != NULL);
    if (!hRsrc) {
        return FALSE;
    }
    HGLOBAL hRes = LoadResource(AfxGetInstanceHandle(), hRsrc);
    ASSERT(hRes != NULL);
    if (!hRes) {
        return FALSE;
    }
    RiffWaveHeader* data = static_cast<RiffWaveHeader*>(LockResource(hRes));
    ASSERT(data != NULL);
    if (!data) {
        return FALSE;
    }
    return ReloadRiff(buffer, data, loadOptions);
}

RVA(0x00136d80, 0x56)
void CDirectSoundMgr::DestroyBuffer(CDirectSoundBuffer* buffer) {
    ASSERT(this != NULL);
    ASSERT(buffer != NULL);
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
    ASSERT(this != NULL);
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
BOOL CDirectSoundMgr::TickVolumeRamps(i32 timestampMs) {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    SoundTask* ramp = m_volumeRamps.GetFirst();
    if (ramp == NULL) {
        return FALSE;
    }
    if (timestampMs == SOUND_TIME_NOW) {
        timestampMs = static_cast<i32>(timeGetTime());
    }
    if (static_cast<u32>(timestampMs) <= static_cast<u32>(m_lastRampTickMs)) {
        return TRUE;
    }
    m_lastRampTickMs = timestampMs;
    do {
        SoundTask* next = ramp->Next();
        if (!ramp->Tick(timestampMs)) {
            m_volumeRamps.Delete(ramp);
            delete ramp;
            ramp = NULL;
        }
        ramp = next;
    } while (ramp);
    return TRUE;
}

RVA(0x00136ed0, 0x72)
BOOL CDirectSoundMgr::ClearVolumeRamps() {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    SoundTask* node = m_volumeRamps.GetFirst();
    if (node == NULL) {
        return TRUE;
    }
    do {
        SoundTask* next = node->Next();
        node->Stop();
        m_volumeRamps.Delete(node);
        delete node;
        node = next;
    } while (node);
    return TRUE;
}

// @identity-TODO: our name. The debug build of softsound.dll shows the body: a member that
// answers FALSE whether the manager is initialized or not. Nothing calls it in Gruntz.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00136f50, 0x3)
BOOL CDirectSoundMgr::ReturnFalse() {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    return FALSE;
}

RVA(0x00136f60, 0x74)
void SoundTaskList::RemoveMatching(CDirectSoundBuffer* buffer, u32 tag) {
    ASSERT(this != NULL);
    SoundTask* task = GetFirst();
    while (task) {
        SoundTask* next = task->Next();
        if (tag == SOUND_TASK_TAG_ALL || task->GetTag() == tag) {
            if (task->GetBuffer() == buffer) {
                Delete(task);
                delete task;
                task = NULL;
            }
            // Retail bug: this stands inside the test of the tag, so a task with another tag would
            // be looked at forever. Every task has the one tag there is.
            task = next;
        }
    }
}

RVA(0x00136fe0, 0x7b)
SoundVolumeRamp::SoundVolumeRamp(
    i32 targetVolumePct,
    i32 initialVolumePct,
    u32 durationMs,
    CDirectSoundBuffer* buffer,
    BOOL stopAndRewind,
    u32 startTime
)
    : SoundTask(SOUND_TASK_TAG_VOLUME_RAMP, buffer, stopAndRewind) {
    ASSERT(this != NULL);
    ASSERT(durationMs > 0);
    m_targetVolumePct = targetVolumePct;
    m_initialVolumePct = initialVolumePct;
    m_rampDurationMs = durationMs;
    if (startTime == SOUND_TIME_NOW) {
        m_rampStartTime = timeGetTime();
    } else {
        m_rampStartTime = startTime;
    }
}

RVA(0x00137060, 0x6b)
BOOL SoundVolumeRamp::Tick(u32 timestampMs) {
    ASSERT(this != NULL);
    ASSERT(GetBuffer() != NULL);
    BOOL done = FALSE;
    timestampMs -= m_rampStartTime;
    if (timestampMs >= m_rampDurationMs) {
        timestampMs = m_rampDurationMs;
        done = TRUE;
    }
    if (!GetBuffer()->IsPlaying()) {
        done = TRUE;
    } else {
        ASSERT(m_rampDurationMs > 0);
        GetBuffer()->SetVolumePercent(
            m_initialVolumePct
            + (m_targetVolumePct - m_initialVolumePct) * static_cast<i32>(timestampMs)
                  / static_cast<i32>(m_rampDurationMs)
        );
    }
    if (done && GetStopAndRewind()) {
        GetBuffer()->Stop();
    }
    if (done) {
        return FALSE;
    }
    return TRUE;
}

RVA(0x001370d0, 0x38)
BOOL SoundVolumeRamp::Stop() {
    ASSERT(this != NULL);
    ASSERT(GetBuffer() != NULL);
    if (!GetBuffer()->IsPlaying()) {
        return TRUE;
    }
    if (GetStopAndRewind()) {
        GetBuffer()->Stop();
    } else {
        GetBuffer()->SetVolumePercent(m_targetVolumePct);
    }
    return TRUE;
}

RVA(0x00137110, 0x8d)
BOOL ParseWaveChunks(void* data, WAVEFORMATEX** outFormat, u8** outData, u32* outDataBytes) {
    ASSERT(data != NULL);
    ASSERT(outFormat != NULL);
    ASSERT(outData != NULL);
    ASSERT(outDataBytes != NULL);
    DWORD* pdw = static_cast<DWORD*>(data);
    DWORD dwRiff = *pdw++;
    DWORD dwLength = *pdw++;
    DWORD dwType = *pdw++;
    // byte-forced: a RIFF length counts bytes, the tags and lengths are words.
    DWORD* pdwEnd =
        reinterpret_cast<DWORD*>(reinterpret_cast<u8*>(pdw) + dwLength - sizeof(dwType));
    if (dwRiff != mmioFOURCC('R', 'I', 'F', 'F')) {
        return FALSE;
    }
    if (dwType != mmioFOURCC('W', 'A', 'V', 'E')) {
        return FALSE;
    }
    *outFormat = NULL;
    *outData = NULL;
    while (pdw < pdwEnd) {
        dwType = *pdw++;
        dwLength = *pdw++;
        // byte-forced: what stands here now is the chunk's own data.
        if (dwType == mmioFOURCC('f', 'm', 't', ' ')) {
            *outFormat = reinterpret_cast<WAVEFORMATEX*>(pdw);
        } else if (dwType == mmioFOURCC('d', 'a', 't', 'a')) {
            // byte-forced: samples of either size.
            *outData = reinterpret_cast<u8*>(pdw);
            *outDataBytes = dwLength;
            if (*outFormat == NULL) {
                return FALSE;
            }
            return TRUE;
        }
        // byte-forced: over the data and its padding byte.
        pdw = reinterpret_cast<DWORD*>(reinterpret_cast<u8*>(pdw) + ((dwLength + 1) & ~1));
    }
    return FALSE;
}

RVA(0x001371a0, 0x5a)
BOOL CDirectSoundMgr::SetPrimaryFormat(WAVEFORMATEX* format) {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    if (!CreatePrimaryBuffer()) {
        return FALSE;
    }
    ASSERT(m_primaryBuffer != NULL);
    HRESULT hResult;
    if (hResult = m_primaryBuffer->SetFormat(format) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1656, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00137200, 0x53)
BOOL CDirectSoundMgr::StartPrimaryBuffer() {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }
    if (!CreatePrimaryBuffer()) {
        return FALSE;
    }
    ASSERT(m_primaryBuffer != NULL);
    HRESULT hResult;
    if (hResult = m_primaryBuffer->Play(0, 0, DSBPLAY_LOOPING) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1675, hResult);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00137260, 0x95)
BOOL CDirectSoundMgr::CreatePrimaryBuffer() {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return FALSE;
    }

    if (m_cooperativeLevel == DSSCL_NORMAL) {
        TRACE(
            "WARNING!!!!!!!! Failed to set up primary buffer because cooperative level was set to "
            "DSSCL_NORMAL.\n"
        );
        return FALSE;
    }
    if (m_primaryBuffer != NULL) {
        return TRUE;
    }
    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(DSBUFFERDESC);
    desc.dwFlags = m_bufferFlags | DSBCAPS_PRIMARYBUFFER;
    HRESULT hResult;
    if (hResult = m_device->CreateSoundBuffer(&desc, &m_primaryBuffer, NULL) != DS_OK) {
        ReportSoundError(DSNDMGR_FILE, 1707, hResult);
        return FALSE;
    }
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00137300, 0x23)
IDirectSoundBuffer* CDirectSoundMgr::GetPrimary() {
    ASSERT(this != NULL);
    if (!IsInitialized()) {
        return NULL;
    }
    if (!CreatePrimaryBuffer()) {
        return NULL;
    }
    ASSERT(m_primaryBuffer != NULL);
    return m_primaryBuffer;
}
