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
BOOL StreamVoiceFeeder::SeedWindow(CRezItm* source, u32 offset, u32 bytes) {
    if (source == NULL) {
        return FALSE;
    }
    m_source = source;
    m_windowLength = bytes;
    m_windowStart = offset;
    m_sourceOffset = offset;
    m_windowEnd = offset + bytes;
    PrimeBuffer(SOUND_TIME_NOW);
    return TRUE;
}

RVA(0x00137380, 0x10e)
BOOL StreamVoiceFeeder::Feed(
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
        while (*filled1 < bytes1 && m_looping) {
            m_sourceOffset = m_windowStart;
            requestedBytes = bytes1;
            if (m_windowStart + bytes1 > m_windowEnd) {
                requestedBytes = m_windowEnd - m_windowStart;
            }
            // Retail bug: the start of the sound goes to the head of the chunk, over the end that
            // was just read there, and its count replaces the other; it belongs behind it. A sound
            // shorter than the chunk never fills it and the loop does not end.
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
        while (*filled2 < bytes2 && m_looping) {
            m_sourceOffset = m_windowStart;
            requestedBytes = bytes2;
            if (m_windowStart + bytes2 > m_windowEnd) {
                requestedBytes = m_windowEnd - m_windowStart;
            }
            // Retail bug: as in the first chunk, the start of the sound overwrites its end, and a
            // sound shorter than the chunk hangs the game.
            *filled2 = m_source->Read(dst2, requestedBytes, m_sourceOffset);
            m_sourceOffset += *filled2;
        }
    }
    return TRUE;
}

RVA(0x00137490, 0x14)
BOOL StreamVoiceFeeder::ResetSource() {
    m_sourceOffset = m_windowStart;
    m_windowEnd = m_windowStart + m_windowLength;
    return TRUE;
}

RVA(0x001374b0, 0x1)
void StreamVoiceFeeder::OnReset() {}

RVA(0x001374c0, 0x5d)
BOOL StreamVoice::SetSource(CRezItm* source) {
    if (source == NULL) {
        return FALSE;
    }
    WAVEFORMATEX format;
    u32 dataOffset;
    u32 dataBytes;

    if (!static_cast<SoundStream*>(m_owner)->ParseWave(source, &format, &dataOffset, &dataBytes)) {
        return FALSE;
    }
    // Retail bug: the format just read is not compared with the one the buffer was made for, so a
    // file with another rate or sample size plays at the wrong speed or as noise.
    m_feeder.SeedWindow(source, dataOffset, dataBytes);
    return TRUE;
}

RVA(0x00137520, 0x6e)
BOOL StreamVoice::Configure(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, BOOL looping) {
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
    // Retail bug: the buffer was filled before this under the last sound's setting. A looped sound
    // shorter than the buffer has been padded with silence by then and is heard only once.
    m_feeder.m_looping = looping;
    if (!m_feeder.Resume()) {
        ok = FALSE;
    }
    return ok;
}

RVA(0x00137590, 0x18)
u32 StreamVoice::GetDurationMs() {
    return m_feeder.m_windowLength * MILLIS_PER_SECOND / m_bytesPerSecond;
}

RVA(0x001375b0, 0x77)
StreamVoice::StreamVoice(
    IDirectSoundBuffer* buffer,
    SoundStream* owner,
    BOOL reprimeWhenIdle,
    BOOL destroyWhenIdle
)
    : SoundSample(buffer, owner) {

    m_reprimeWhenIdle = reprimeWhenIdle;
    m_destroyWhenIdle = destroyWhenIdle;
    m_wasPlaying = FALSE;
}

RVA_COMPGEN(0x00137630, 0x1e, ??_GStreamVoice@@UAEPAXI@Z)

RVA(0x00137650, 0x64)
StreamVoice::~StreamVoice() {
    m_feeder.Term(FALSE);
}

RVA_COMPGEN(0x001376c0, 0x5, ??1StreamVoiceFeeder@@QAE@XZ)

RVA(0x001376d0, 0x20)
SoundStream::SoundStream() {}

RVA_COMPGEN(0x001376f0, 0x1e, ??_GSoundStream@@UAEPAXI@Z)

RVA(0x00137710, 0xb)
SoundStream::~SoundStream() {}

RVA(0x00137720, 0x14)
BOOL SoundStream::Init(HWND hwnd, i32 cooperativeLevel) {
    return CDirectSoundMgr::Init(hwnd, cooperativeLevel, 0);
}

RVA(0x00137740, 0x3e)
void SoundStream::Term() {
    for (StreamVoice* voice = m_voices.GetFirst(); voice != NULL; voice = m_voices.GetFirst()) {
        DestroyVoice(voice);
    }
    CDirectSoundMgr::Term();
}

RVA(0x00137780, 0x171)
StreamVoice* SoundStream::CreateStreamVoice(
    WAVEFORMATEX* format,
    u32 bufferBytes,
    i32 dsFlags,
    BOOL reprimeWhenIdle,
    BOOL destroyWhenIdle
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
    voice->SetBaseBytesPerSecond(format->nAvgBytesPerSec);
    voice->SetBytesPerSecond(format->nAvgBytesPerSec);
    voice->SetBufferBytes(bufferBytes);
    voice->UpdateDuration();
    return voice;
}

RVA(0x00137900, 0xc6)
StreamVoice* SoundStream::OpenStream(
    CRezItm* source,
    i32 bufferBytes,
    i32 refillThresholdBytes,
    i32 dsFlags,
    BOOL reprimeWhenIdle,
    BOOL destroyWhenIdle
) {
    if (source == NULL) {
        return NULL;
    }
    WAVEFORMATEX format;
    u32 dataOffset;
    u32 dataBytes;
    if (!ParseWave(source, &format, &dataOffset, &dataBytes)) {
        return NULL;
    }
    StreamVoice* voice =
        CreateStreamVoice(&format, bufferBytes, dsFlags, reprimeWhenIdle, destroyWhenIdle);
    if (voice == NULL) {
        return NULL;
    }
    StreamVoiceFeeder* feeder = &voice->m_feeder;
    feeder->ConfigureWindow(source, dataOffset, dataBytes);

    if (!feeder->Init(this, &format, bufferBytes, refillThresholdBytes, voice, SOUND_TIME_NOW)) {
        // Retail bug: where Init could not fill the buffer, it has already destroyed the voice, and
        // this destroys it a second time.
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
    voice->m_feeder.Term(FALSE);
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
    StreamVoice* voice =
        OpenStream(source, bufferBytes, refillThresholdBytes, dsFlags, FALSE, TRUE);
    if (voice == NULL) {
        return NULL;
    }
    if (voice->m_feeder.Resume()) {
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
BOOL SoundStream::TickStreams(i32 timestampMs) {
    if (timestampMs == SOUND_TIME_NOW) {
        timestampMs = static_cast<i32>(timeGetTime());
    }
    StreamVoice* voice = m_voices.GetFirst();
    while (voice) {
        StreamVoice* next = static_cast<StreamVoice*>(voice->Next());
        voice->m_feeder.Tick(timestampMs);
        BOOL isPlaying = voice->m_feeder.m_buffer->IsPlaying();
        if (!isPlaying && voice->m_wasPlaying) {
            if (voice->m_reprimeWhenIdle) {
                voice->m_feeder.PrimeBuffer(SOUND_TIME_NOW);
            }
            if (voice->m_destroyWhenIdle) {
                DestroyVoice(voice);
                voice = NULL;
            }
        }
        if (voice) {
            voice->m_wasPlaying = isPlaying;
        }
        voice = next;
    }
    return TRUE;
}

RVA(0x00137b70, 0x159)
BOOL SoundStream::ParseWave(
    CRezItm* source,
    WAVEFORMATEX* outFormat,
    u32* outDataOffset,
    u32* outDataBytes
) {
    BOOL foundFormat = FALSE;
    BOOL foundData = FALSE;
    source->Seek(0);

    u32 riffTag;
    u32 chunkId;
    u32 chunkSize;
    source->Read(&riffTag, sizeof(riffTag));
    source->Read(&chunkSize, sizeof(chunkSize));
    source->Read(&chunkId, sizeof(chunkId));
    if (riffTag != mmioFOURCC('R', 'I', 'F', 'F')) {
        return FALSE;
    }
    if (chunkId != mmioFOURCC('W', 'A', 'V', 'E')) {
        return FALSE;
    }

    u32 riffEnd = source->GetSeekPos() + chunkSize - sizeof(chunkId);
    if (riffEnd > source->GetSize()) {
        riffEnd = source->GetSize();
    }
    while (source->GetSeekPos() < riffEnd) {
        source->Read(&chunkId, sizeof(chunkId));
        source->Read(&chunkSize, sizeof(chunkSize));
        if (chunkId == mmioFOURCC('f', 'm', 't', ' ')) {
            u32 nextChunk = source->GetSeekPos() + chunkSize;
            u32 formatBytes = sizeof(*outFormat);
            if (chunkSize < formatBytes) {
                formatBytes = chunkSize;
            }
            source->Read(outFormat, formatBytes);
            source->Seek(nextChunk);
            foundFormat = TRUE;
        } else if (chunkId == mmioFOURCC('d', 'a', 't', 'a')) {
            *outDataOffset = source->GetSeekPos();
            *outDataBytes = chunkSize;
            foundData = TRUE;
        }
        // Retail bug: a chunk of any other kind is not skipped and its contents are read as chunks,
        // so a file with a fact or LIST chunk before the data is refused. ParseWaveChunks steps
        // over them.
        if (foundFormat && foundData) {
            return TRUE;
        }
        if ((source->GetSeekPos() & 1) == 1) {
            source->Seek(source->GetSeekPos() + 1);
        }
    }
    return FALSE;
}
