#include <StdAfx.h>

#include <rva.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundDevice.h>
#include <Dsndmgr/StreamFeeder.h>

#include <dsound.h>
#include <string.h>

RVA(0x00137cd0, 0x1a)
CDirectSoundMgrStream::CDirectSoundMgrStream() {

    m_buffer = NULL;
    m_initialized = false;
    m_writeCursor = 0;
    m_playing = false;
    m_lastTickMs = 0;
}

RVA(0x00137cf0, 0x20)
CDirectSoundMgrStream::~CDirectSoundMgrStream() {
    if (m_initialized != false) {
        Term(1);
    }
    m_buffer = NULL;
}

RVA(0x00137d10, 0xab)
i32 CDirectSoundMgrStream::Init(
    CDirectSoundMgr* owner,
    WAVEFORMATEX* format,
    u32 bufferBytes,
    u32 refillThresholdBytes,
    CDirectSoundBuffer* buffer,
    i32 initialTickMs
) {
    m_owner = owner;
    m_bufferBytes = bufferBytes;
    m_refillThresholdBytes = refillThresholdBytes;
    m_playing = false;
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
        return 0;
    }
    m_initialized = true;
    if (ResetSource() == 0) {
        Term(1);
        return 0;
    }
    if (PrimeBuffer(initialTickMs) == 0) {
        Term(1);
        return 0;
    }
    return 1;
}

RVA(0x00137dc0, 0x43)
void CDirectSoundMgrStream::Term(i32 destroyBuffer) {
    if (!m_initialized) {
        return;
    }
    if (m_playing) {
        Pause();
    }
    OnReset();
    if (destroyBuffer) {
        m_owner->DestroyBuffer(m_buffer);
    }
    m_buffer = NULL;
    m_initialized = false;
}

RVA(0x00137e10, 0x6)
i32 CDirectSoundMgrStream::ResetSource() {
    return 1;
}

RVA(0x00137e20, 0x1)
void CDirectSoundMgrStream::OnReset() {}

RVA(0x00137e30, 0x98)
i32 CDirectSoundMgrStream::Tick(i32 timestampMs) {
    if (!m_playing) {
        return 1;
    }
    if (timestampMs == -1) {
        timestampMs = static_cast<i32>(timeGetTime());
    }
    if (static_cast<u32>(timestampMs) <= static_cast<u32>((m_lastTickMs + 0x64))) {
        return 1;
    }
    m_lastTickMs = timestampMs;
    DWORD playCursor, writeCursor;
    if (!m_buffer->GetCurrentPosition(&playCursor, &writeCursor)) {
        return 0;
    }
    i32 consumedBytes;
    if (static_cast<u32>(playCursor) >= static_cast<u32>(m_writeCursor)) {
        if (playCursor == m_writeCursor) {
            consumedBytes = m_bufferBytes;
        } else {
            consumedBytes = playCursor - m_writeCursor;
        }
    } else {
        consumedBytes = m_bufferBytes - m_writeCursor + playCursor;
    }
    if (static_cast<u32>(consumedBytes) < static_cast<u32>(m_refillThresholdBytes)) {
        return 1;
    }
    if (!FillBuffer(m_writeCursor, consumedBytes)) {
        return 0;
    }
    return 1;
}

RVA(0x00137ed0, 0x30)
i32 CDirectSoundMgrStream::Resume() {
    if (m_playing != false) {
        return 1;
    }
    m_buffer->SetLooping(true);
    i32 result = m_buffer->Play();
    if (result != 0) {
        m_playing = true;
    }
    return result;
}

RVA(0x00137f00, 0x26)
i32 CDirectSoundMgrStream::Pause() {
    if (m_playing == false) {
        return 1;
    }
    i32 result = m_buffer->Stop();
    if (result != 0) {
        m_playing = false;
    }
    return result;
}

RVA(0x00137f30, 0x197)
i32 CDirectSoundMgrStream::FillBuffer(u32 writePos, u32 bytes) {
    u8* audioPtr1;
    DWORD audioBytes1;
    u8* audioPtr2;
    DWORD audioBytes2;
    if (m_buffer->Lock(writePos, bytes, &audioPtr1, &audioBytes1, &audioPtr2, &audioBytes2, 0)
        == 0) {
        return 0;
    }
    u32 filled1 = 0;
    u32 filled2 = 0;
    if (m_silenceBytes == 0) {
        if (Feed(audioPtr1, audioBytes1, &filled1, audioPtr2, audioBytes2, &filled2) == 0) {
            m_buffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
            return 0;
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
    return 1;
}

RVA(0x001380d0, 0x4e)
i32 CDirectSoundMgrStream::PrimeBuffer(i32 timestampMs) {
    if (timestampMs == -1) {
        m_lastTickMs = timeGetTime();
    } else {
        m_lastTickMs = timestampMs;
    }
    m_writeCursor = 0;
    if (!m_buffer->SetCurrentPosition(0)) {
        return 0;
    }
    m_silenceBytes = 0;
    if (!FillBuffer(m_writeCursor, m_bufferBytes)) {
        return 0;
    }
    return 1;
}
