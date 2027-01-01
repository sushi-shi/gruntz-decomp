#include <StdAfx.h>

#include <rva.h>

#include <ComOutRef.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundDevice.h>
#include <Dsndmgr/StreamFeeder.h>

#include <dsound.h>
#include <string.h>

GZ_ENUM_CONST_BEGIN(StreamTiming)
    STREAM_TICK_INTERVAL_MS = 100
GZ_ENUM_CONST_END(StreamTiming)

RVA(0x00137cd0, 0x1a)
CDirectSoundMgrStream::CDirectSoundMgrStream() {
    ASSERT(this != NULL);
    m_buffer = NULL;
    m_initialized = FALSE;
    m_writeCursor = 0;
    m_playing = FALSE;
    m_lastTickMs = 0;
}

RVA(0x00137cf0, 0x20)
CDirectSoundMgrStream::~CDirectSoundMgrStream() {
    ASSERT(this != NULL);
    if (m_initialized) {
        Term(TRUE);
    }
    m_buffer = NULL;
}

RVA(0x00137d10, 0xab)
BOOL CDirectSoundMgrStream::Init(
    CDirectSoundMgr* owner,
    WAVEFORMATEX* format,
    u32 bufferBytes,
    u32 refillThresholdBytes,
    CDirectSoundBuffer* buffer,
    u32 initialTickMs
) {
    ASSERT(this != NULL);
    ASSERT(owner != NULL);
    ASSERT(bufferBytes > 0);
    ASSERT(refillThresholdBytes > 0);
    ASSERT(!m_initialized);
    ASSERT(format != NULL);
    m_owner = owner;
    m_bufferBytes = bufferBytes;
    m_refillThresholdBytes = refillThresholdBytes;
    m_playing = FALSE;
    if (format->wBitsPerSample > 8) {
        m_silenceByte = 0;
    } else {
        m_silenceByte = 0x80;
    }
    if (buffer == NULL) {
        m_buffer = m_owner->CreateBuffer(
            format,
            m_bufferBytes,
            DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT
        );
    } else {
        m_buffer = buffer;
    }
    if (m_buffer == NULL) {
        return FALSE;
    }
    m_initialized = TRUE;
    if (!ResetSource()) {
        Term(TRUE);
        return FALSE;
    }
    if (!PrimeBuffer(initialTickMs)) {
        Term(TRUE);
        return FALSE;
    }
    return TRUE;
}

RVA(0x00137dc0, 0x43)
void CDirectSoundMgrStream::Term(BOOL destroyBuffer) {
    ASSERT(this != NULL);
    if (!m_initialized) {
        return;
    }
    ASSERT(m_owner != NULL);
    ASSERT(m_buffer != NULL);
    if (m_playing) {
        Pause();
    }
    OnReset();
    if (destroyBuffer) {
        m_owner->DestroyBuffer(m_buffer);
    }
    m_buffer = NULL;
    m_initialized = FALSE;
}

RVA(0x00137e10, 0x6)
BOOL CDirectSoundMgrStream::ResetSource() {
    return TRUE;
}

RVA(0x00137e20, 0x1)
void CDirectSoundMgrStream::OnReset() {}

RVA(0x00137e30, 0x98)
BOOL CDirectSoundMgrStream::Tick(u32 timestampMs) {
    ASSERT(this != NULL);
    ASSERT(m_initialized);
    ASSERT(m_owner != NULL);
    ASSERT(m_buffer != NULL);
    if (!m_playing) {
        return TRUE;
    }
    if (timestampMs == -1) {
        timestampMs = timeGetTime();
    }
    if (timestampMs <= m_lastTickMs + STREAM_TICK_INTERVAL_MS) {
        return TRUE;
    }
    m_lastTickMs = timestampMs;
    DWORD playCursor, writeCursor;
    if (!m_buffer->GetCurrentPosition(&playCursor, &writeCursor)) {
        return FALSE;
    }
    u32 consumedBytes;
    if (playCursor >= m_writeCursor) {
        if (playCursor == m_writeCursor) {
            consumedBytes = m_bufferBytes;
        } else {
            consumedBytes = playCursor - m_writeCursor;
        }
    } else {
        consumedBytes = m_bufferBytes - m_writeCursor + playCursor;
    }
    if (consumedBytes < m_refillThresholdBytes) {
        return TRUE;
    }
    if (!FillBuffer(m_writeCursor, consumedBytes)) {
        return FALSE;
    }
    return TRUE;
}

RVA(0x00137ed0, 0x30)
BOOL CDirectSoundMgrStream::Resume() {
    ASSERT(this != NULL);
    ASSERT(m_initialized);
    ASSERT(m_owner != NULL);
    ASSERT(m_buffer != NULL);
    if (m_playing) {
        return TRUE;
    }
    m_buffer->SetLooping(TRUE);
    BOOL result = m_buffer->Play();
    if (result) {
        m_playing = TRUE;
    }
    return result;
}

RVA(0x00137f00, 0x26)
BOOL CDirectSoundMgrStream::Pause() {
    ASSERT(this != NULL);
    ASSERT(m_initialized);
    ASSERT(m_owner != NULL);
    ASSERT(m_buffer != NULL);
    if (!m_playing) {
        return TRUE;
    }
    BOOL result = m_buffer->Stop();
    if (result) {
        m_playing = FALSE;
    }
    return result;
}

RVA(0x00137f30, 0x197)
BOOL CDirectSoundMgrStream::FillBuffer(u32 writePos, u32 bytes) {
    ASSERT(this != NULL);
    ASSERT(m_initialized);
    ASSERT(m_owner != NULL);
    ASSERT(m_buffer != NULL);
    ASSERT(writePos < m_bufferBytes);
    ASSERT(bytes <= m_bufferBytes);
    u8* audioPtr1;
    DWORD audioBytes1;
    u8* audioPtr2;
    DWORD audioBytes2;
    if (!m_buffer->Lock(
            writePos,
            bytes,
            PtrOut(&audioPtr1),
            &audioBytes1,
            PtrOut(&audioPtr2),
            &audioBytes2,
            0
        )) {
        return FALSE;
    }
    u32 filled1 = 0;
    u32 filled2 = 0;
    if (m_silenceBytes == 0) {
        if (!Feed(audioPtr1, audioBytes1, &filled1, audioPtr2, audioBytes2, &filled2)) {
            m_buffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
            return FALSE;
        }
    } else {
        filled1 = 0;
        filled2 = 0;
    }
    if (filled1 < audioBytes1) {
        m_silenceBytes += audioBytes1 - filled1;
        memset(audioPtr1 + filled1, m_silenceByte, audioBytes1 - filled1);
    }
    if (filled2 < audioBytes2) {
        m_silenceBytes += audioBytes2 - filled2;
        memset(audioPtr2 + filled2, m_silenceByte, audioBytes2 - filled2);
    }
    if (m_silenceBytes >= m_bufferBytes) {
        Pause();
    }

    if (audioBytes2 == 0) {
        m_writeCursor = writePos + audioBytes1;
    } else {
        m_writeCursor = audioBytes2;
    }
    if (m_writeCursor >= m_bufferBytes) {
        m_writeCursor = 0;
    }
    m_buffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
    return TRUE;
}

RVA(0x001380d0, 0x4e)
BOOL CDirectSoundMgrStream::PrimeBuffer(u32 timestampMs) {
    ASSERT(this != NULL);
    ASSERT(m_initialized);
    ASSERT(m_owner != NULL);
    ASSERT(m_buffer != NULL);
    if (timestampMs == -1) {
        m_lastTickMs = timeGetTime();
    } else {
        m_lastTickMs = timestampMs;
    }
    m_writeCursor = 0;
    if (!m_buffer->SetCurrentPosition(0)) {
        return FALSE;
    }
    m_silenceBytes = 0;
    if (!FillBuffer(m_writeCursor, m_bufferBytes)) {
        return FALSE;
    }
    return TRUE;
}
