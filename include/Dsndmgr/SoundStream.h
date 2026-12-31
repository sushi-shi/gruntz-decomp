#ifndef DSNDMGR_SOUNDSTREAM_H
#define DSNDMGR_SOUNDSTREAM_H

#include <rva.h>

#include <Dsndmgr/SoundDevice.h>
#include <Dsndmgr/StreamVoice.h>
#include <Lith/TypedList.h>
#include <RezMgr/rezmgr.h>

class SoundStream;

class SoundStream : public CDirectSoundMgr {
public:
    SoundStream();
    virtual ~SoundStream() OVERRIDE;

    StreamVoice* CreateStreamVoice(
        WAVEFORMATEX* format,
        u32 bufferBytes,
        i32 dsFlags,
        i32 reprimeWhenIdle,
        i32 destroyWhenIdle
    );

    StreamVoice* OpenStream(
        CRezItm* src,
        i32 bufferBytes,
        i32 refillThresholdBytes,
        i32 dsFlags,
        i32 reprimeWhenIdle,
        i32 destroyWhenIdle
    );
    StreamVoice*
    PlayStream(CRezItm* source, i32 bufferBytes, i32 refillThresholdBytes, i32 dsFlags);

    void DestroyVoice(StreamVoice* voice);

    void ShutdownStreams();

    void StopAllStreams();

    i32 InitializeDevice(HWND hwnd, i32 cooperativeLevel);

    i32 TickStreams(i32 timestampMs);
    i32 ParseWave(CRezItm* source, WAVEFORMATEX* outFormat, u32* outDataOffset, u32* outDataBytes);

    CLTList<StreamVoice> m_voices;
};

#endif // DSNDMGR_SOUNDSTREAM_H
