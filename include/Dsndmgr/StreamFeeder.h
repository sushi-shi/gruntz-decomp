#ifndef DSNDMGR_STREAMFEEDER_H
#define DSNDMGR_STREAMFEEDER_H

#include <rva.h>

#include <Ints.h>

#include <mmsystem.h>

class CDirectSoundMgr;

class CDirectSoundBuffer;

class CDirectSoundMgrStream {
public:
    virtual i32 Feed(u8* dst1, u32 bytes1, u32* filled1, u8* dst2, u32 bytes2, u32* filled2) = 0;

    virtual i32 ResetSource();
    virtual void OnReset();

    CDirectSoundMgr* m_owner;
    CDirectSoundBuffer* m_buffer;
    u32 m_writeCursor;
    u32 m_bufferBytes;
    u32 m_refillThresholdBytes;
    b32 m_initialized;
    b32 m_playing;
    u32 m_silenceBytes;
    u8 m_silenceByte;
    u32 m_lastTickMs;

    CDirectSoundMgrStream();

    ~CDirectSoundMgrStream();
    i32 Init(
        CDirectSoundMgr* owner,
        WAVEFORMATEX* format,
        u32 bufferBytes,
        u32 refillThresholdBytes,
        CDirectSoundBuffer* buffer,
        u32 initialTickMs
    );
    void Term(i32 destroyBuffer);
    i32 Resume();
    i32 Pause();
    i32 FillBuffer(u32 writePos, u32 bytes);

    i32 Tick(u32 timestampMs);

    i32 PrimeBuffer(u32 timestampMs);
};

#endif // DSNDMGR_STREAMFEEDER_H
