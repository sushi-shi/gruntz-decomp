#include <StdAfx.h>

#include <rva.h>

#include <Dsndmgr/DSndErr.h>
#include <Dsndmgr/SoundStream.h>
#include <Dsndmgr/StreamFeeder.h>
#include <Dsndmgr/StreamVoice.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MillisPer.h>

#include <dsound.h>
#include <string.h>

#define DSNDMGSR_FILE "C:\\Proj\\Dsndmgr\\DSndMgSR.cpp"

RVA(0x00137340, 0x33)
i32 StreamVoiceFeeder::SeedWindow(CRezItm* source, u32 offset, u32 bytes) {
    if (source == NULL) {
        return 0;
    }
    m_source = source;
    m_windowLength = bytes;
    m_windowStart = offset;
    m_sourceOffset = offset;
    m_windowEnd = offset + bytes;
    PrimeBuffer(-1);
    return 1;
}

RVA(0x00137380, 0x10e)
i32 StreamVoiceFeeder::Feed(
    u8* dst1,
    u32 bytes1,
    u32* filled1,
    u8* dst2,
    u32 bytes2,
    u32* filled2
) {
    if (dst1 != NULL && bytes1 > 0) {
        u32 requestedBytes = bytes1;
        if (m_sourceOffset + bytes1 > m_windowEnd) {
            requestedBytes = m_windowEnd - m_sourceOffset;
        }
        *filled1 = m_source->Read(dst1, requestedBytes, m_sourceOffset);
        m_sourceOffset += *filled1;
        while (*filled1 < bytes1 && m_looping != false) {
            m_sourceOffset = m_windowStart;
            requestedBytes = bytes1;
            if (m_windowStart + bytes1 > m_windowEnd) {
                requestedBytes = m_windowEnd - m_windowStart;
            }
            *filled1 = m_source->Read(dst1, requestedBytes, m_sourceOffset);
            m_sourceOffset += *filled1;
        }
    }
    if (dst2 != NULL && bytes2 > 0) {
        u32 requestedBytes = bytes2;
        if (m_sourceOffset + bytes2 > m_windowEnd) {
            requestedBytes = m_windowEnd - m_sourceOffset;
        }
        *filled2 = m_source->Read(dst2, requestedBytes, m_sourceOffset);
        m_sourceOffset += *filled2;
        while (*filled2 < bytes2 && m_looping != false) {
            m_sourceOffset = m_windowStart;
            requestedBytes = bytes2;
            if (m_windowStart + bytes2 > m_windowEnd) {
                requestedBytes = m_windowEnd - m_windowStart;
            }
            *filled2 = m_source->Read(dst2, requestedBytes, m_sourceOffset);
            m_sourceOffset += *filled2;
        }
    }
    return 1;
}

RVA(0x00137490, 0x14)
i32 StreamVoiceFeeder::ResetSource() {
    m_sourceOffset = m_windowStart;
    m_windowEnd = m_windowStart + m_windowLength;
    return 1;
}

RVA(0x001374b0, 0x1)
void StreamVoiceFeeder::OnReset() {}

RVA(0x001374c0, 0x5d)
i32 StreamVoice::SetSource(CRezItm* source) {
    if (source == NULL) {
        return 0;
    }
    WAVEFORMATEX format;
    u32 dataOffset;
    u32 dataBytes;

    if ((static_cast<SoundStream*>(m_owner))->ParseWave(source, &format, &dataOffset, &dataBytes)
        == 0) {
        return 0;
    }
    m_feeder.SeedWindow(source, dataOffset, dataBytes);
    return 1;
}

RVA(0x00137520, 0x6e)
i32 StreamVoice::Configure(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, b32 looping) {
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
    m_feeder.m_looping = looping;
    if (m_feeder.Resume() == 0) {
        ok = false;
    }
    return ok;
}

RVA(0x00137590, 0x18)
u32 StreamVoice::GetDurationMs() {
    return m_feeder.m_windowLength * MILLIS_PER_SECOND / m_sampleRate;
}

RVA(0x001375b0, 0x77)
StreamVoice::StreamVoice(
    IDirectSoundBuffer* buffer,
    SoundStream* owner,
    i32 reprimeWhenIdle,
    i32 destroyWhenIdle
)
    : SoundSample(buffer, owner) {

    m_reprimeWhenIdle = reprimeWhenIdle;
    m_destroyWhenIdle = destroyWhenIdle;
    m_wasPlaying = false;
}

RVA_COMPGEN(0x00137630, 0x1e, ??_GStreamVoice@@UAEPAXI@Z)

RVA(0x00137650, 0x64)
StreamVoice::~StreamVoice() {
    m_feeder.Term(0);
}

RVA_COMPGEN(0x001376c0, 0x5, ??1StreamVoiceFeeder@@QAE@XZ)

RVA(0x001376d0, 0x20)
SoundStream::SoundStream() {}

RVA_COMPGEN(0x001376f0, 0x1e, ??_GSoundStream@@UAEPAXI@Z)

RVA(0x00137710, 0xb)
SoundStream::~SoundStream() {}

RVA(0x00137720, 0x14)
i32 SoundStream::InitializeDevice(HWND hwnd, i32 cooperativeLevel) {
    return CDirectSoundMgr::Initialize(hwnd, cooperativeLevel, 0);
}

RVA(0x00137740, 0x3e)
void SoundStream::ShutdownStreams() {
    for (StreamVoice* voice = m_voices.GetFirst(); voice != NULL; voice = m_voices.GetFirst()) {
        DestroyVoice(voice);
    }
    Shutdown();
}

RVA(0x00137780, 0x171)
StreamVoice* SoundStream::CreateStreamVoice(
    WAVEFORMATEX* format,
    u32 bufferBytes,
    i32 dsFlags,
    i32 reprimeWhenIdle,
    i32 destroyWhenIdle
) {
    if (!IsInitialized()) {
        return NULL;
    }
    if (bufferBytes == 0) {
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
    bufferDesc.dwFlags = dsFlags;
    bufferDesc.dwBufferBytes = bufferBytes;
    bufferDesc.lpwfxFormat = &bufferFormat;

    IDirectSoundBuffer* directSoundBuffer;
    HRESULT hResult;
    if (hResult = m_device->CreateSoundBuffer(&bufferDesc, &directSoundBuffer, NULL) != DS_OK) {
        ReportSoundError(DSNDMGSR_FILE, 232, hResult);
        return NULL;
    }
    if (directSoundBuffer == NULL) {
        return NULL;
    }

    StreamVoice* voice = new StreamVoice(directSoundBuffer, this, reprimeWhenIdle, destroyWhenIdle);
    m_voices.InsertFirst(voice);
    voice->SetBaseSampleRate(format->nAvgBytesPerSec);
    voice->SetSampleRate(format->nAvgBytesPerSec);
    voice->SetSampleCount(bufferBytes);
    voice->UpdateDuration();
    return voice;
}

RVA(0x00137900, 0xc6)
StreamVoice* SoundStream::OpenStream(
    CRezItm* source,
    i32 bufferBytes,
    i32 refillThresholdBytes,
    i32 dsFlags,
    i32 reprimeWhenIdle,
    i32 destroyWhenIdle
) {
    if (source == NULL) {
        return NULL;
    }
    WAVEFORMATEX format;
    u32 dataOffset;
    u32 dataBytes;
    if (ParseWave(source, &format, &dataOffset, &dataBytes) == 0) {
        return NULL;
    }
    StreamVoice* voice =
        CreateStreamVoice(&format, bufferBytes, dsFlags, reprimeWhenIdle, destroyWhenIdle);
    if (voice == NULL) {
        return NULL;
    }
    StreamVoiceFeeder* feeder = &voice->m_feeder;
    feeder->ConfigureWindow(source, dataOffset, dataBytes);

    if (feeder->Init(this, &format, bufferBytes, refillThresholdBytes, voice, -1) == 0) {
        DestroyVoice(voice);
        return NULL;
    }
    return voice;
}

RVA(0x001379d0, 0x5f)
void SoundStream::DestroyVoice(StreamVoice* voice) {
    if (!IsInitialized()) {
        return;
    }
    voice->m_feeder.Term(0);
    m_volumeRamps.RemoveMatching(voice, SOUND_TASK_TAG_ALL);
    voice->m_pDSBuffer->Release();
    voice->m_pDSBuffer = NULL;
    m_voices.Delete(voice);
    delete voice;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00137a30, 0x4b)
StreamVoice*
SoundStream::PlayStream(CRezItm* source, i32 bufferBytes, i32 refillThresholdBytes, i32 dsFlags) {
    StreamVoice* voice = OpenStream(source, bufferBytes, refillThresholdBytes, dsFlags, 0, 1);
    if (voice == NULL) {
        return NULL;
    }
    if (voice->m_feeder.Resume() != 0) {
        return voice;
    }
    DestroyVoice(voice);
    return NULL;
}

RVA(0x00137a80, 0x3d)
void SoundStream::StopAllStreams() {
    StreamVoice* node = m_voices.GetFirst();
    while (node != NULL) {
        node->m_feeder.Pause();
        node = static_cast<StreamVoice*>(node->Next());
    }
    StopAllBuffers();
}

RVA(0x00137ac0, 0xa2)
i32 SoundStream::TickStreams(i32 timestampMs) {
    if (timestampMs == -1) {
        timestampMs = static_cast<i32>(timeGetTime());
    }
    StreamVoice* voice = m_voices.GetFirst();
    while (voice) {
        StreamVoice* next = static_cast<StreamVoice*>(voice->Next());
        voice->m_feeder.Tick(timestampMs);
        b32 isPlaying = voice->m_feeder.m_buffer->IsPlaying();
        if (isPlaying == false && voice->m_wasPlaying != false) {
            if (voice->m_reprimeWhenIdle != false) {
                voice->m_feeder.PrimeBuffer(-1);
            }
            if (voice->m_destroyWhenIdle != false) {
                DestroyVoice(voice);
                voice = NULL;
            }
        }
        if (voice) {
            voice->m_wasPlaying = isPlaying;
        }
        voice = next;
    }
    return 1;
}

RVA(0x00137b70, 0x159)
i32 SoundStream::ParseWave(
    CRezItm* source,
    WAVEFORMATEX* outFormat,
    u32* outDataOffset,
    u32* outDataBytes
) {
    i32 foundFormat = 0;
    i32 foundData = 0;
    source->Seek(0);

    u32 riffTag;
    u32 chunkId;
    u32 chunkSize;
    source->Read(&riffTag, sizeof(riffTag), -1);
    source->Read(&chunkSize, sizeof(chunkSize), -1);
    source->Read(&chunkId, sizeof(chunkId), -1);
    if (riffTag != mmioFOURCC('R', 'I', 'F', 'F')) {
        return 0;
    }
    if (chunkId != mmioFOURCC('W', 'A', 'V', 'E')) {
        return 0;
    }

    u32 riffEnd = source->GetSeekPos() + chunkSize - sizeof(chunkId);
    if (riffEnd > source->GetSize()) {
        riffEnd = source->GetSize();
    }
    while (source->GetSeekPos() < riffEnd) {
        source->Read(&chunkId, sizeof(chunkId), -1);
        source->Read(&chunkSize, sizeof(chunkSize), -1);
        if (chunkId == mmioFOURCC('f', 'm', 't', ' ')) {
            i32 nextChunk = source->GetSeekPos() + chunkSize;

            u32 formatBytes = sizeof(*outFormat);
            formatBytes = min(chunkSize, formatBytes);
            source->Read(outFormat, static_cast<i32>(formatBytes), -1);
            source->Seek(nextChunk);
            foundFormat = 1;
        } else if (chunkId == mmioFOURCC('d', 'a', 't', 'a')) {
            *outDataOffset = source->GetSeekPos();
            *outDataBytes = chunkSize;
            foundData = 1;
        }
        if (foundFormat && foundData) {
            return 1;
        }
        if ((source->GetSeekPos() & 1) == 1) {
            source->Seek(source->GetSeekPos() + 1);
        }
    }
    return 0;
}
