#ifndef DSNDMGR_STREAMVOICE_H
#define DSNDMGR_STREAMVOICE_H

#include <rva.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/RiffWave.h>
#include <Dsndmgr/StreamFeeder.h>
#include <RezMgr/rezmgr.h>

struct IDirectSoundBuffer;

class SoundStream;

struct StreamVoiceFeeder : CDirectSoundMgrStream {
    virtual i32 Feed(u8* dst1, u32 bytes1, u32* filled1, u8* dst2, u32 bytes2, u32* filled2)
        OVERRIDE;
    virtual i32 ResetSource() OVERRIDE;
    virtual void OnReset() OVERRIDE;

    inline void ConfigureWindow(CRezItm* source, u32 offset, u32 bytes) {
        m_source = source;
        m_looping = false;
        m_sourceOffset = 0;
        m_windowStart = offset;
        m_windowLength = bytes;
    }

    i32 SeedWindow(CRezItm* source, u32 offset, u32 bytes);

    CRezItm* m_source;
    b32 m_looping;
    u32 m_sourceOffset;
    u32 m_windowStart;
    u32 m_windowLength;
    u32 m_windowEnd;
};

struct StreamVoice : public SoundSample {

    StreamVoice(
        IDirectSoundBuffer* buffer,
        SoundStream* owner,
        i32 reprimeWhenIdle,
        i32 destroyWhenIdle
    );

    virtual ~StreamVoice() OVERRIDE;

    i32 SetSource(CRezItm* source);
    i32 Configure(i32 volumePct, i32 panPct, i32 frequencyOffsetPct, b32 looping);
    u32 GetDurationMs();

    i32
    PlaySource(CRezItm* source, i32 volumePct, i32 panPct, i32 frequencyOffsetPct, b32 looping) {
        m_feeder.Pause();
        if (SetSource(source) == 0) {
            return 0;
        }
        return Configure(volumePct, panPct, frequencyOffsetPct, looping);
    }

    b32 m_reprimeWhenIdle;
    b32 m_destroyWhenIdle;
    b32 m_wasPlaying;

    StreamVoiceFeeder m_feeder;
};

#endif // DSNDMGR_STREAMVOICE_H
