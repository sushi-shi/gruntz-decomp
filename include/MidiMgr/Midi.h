#ifndef MIDIMGR_MIDI_H
#define MIDIMGR_MIDI_H

#include <rva.h>

#include <Enums.h>
#include <Wap32/Object.h>

typedef struct _SEQUENCE* HSEQUENCE;

typedef struct _MDI_DRIVER* MidiDriverHandle;

extern MidiDriverHandle g_ailMidiDriver;
extern HINSTANCE g_midiResourceModule;

inline void SetMidiResourceModule(HINSTANCE module) {
    g_midiResourceModule = module;
}

class MidiSequence : public CObject {
public:
    MidiSequence() {
        m_name[0] = 0;
        m_pauseDepth = 0;
        m_looping = false;
        m_ownerWindow = NULL;
        m_tempoPct = 0x64;
        m_volumePct = 0x64;
        m_sequenceHandle = NULL;
        m_ownedData = NULL;
    }
    RVA(0x00138a50, 0x46)
    virtual ~MidiSequence() OVERRIDE {
        Unload();
    }

    virtual i32 LoadBuffer(const void* data, u32 dataBytes, const char* name);

    virtual i32 LoadFile(const char* path, const char* name);
    virtual void Unload();
    RVA(0x00138a10, 0xb)
    virtual i32 IsLoaded() {
        return m_sequenceHandle != NULL;
    }
    virtual i32 Play(HWND ownerWindow, b32 looping);
    virtual i32 Pause();
    virtual i32 Resume(i32 resumeAll);
    virtual i32 End();
    virtual i32 RestartIfIdle();

    RVA(0x00138a20, 0x6)
    virtual i32 IsMidiSequence() {
        return 1;
    }
    virtual i32 LoadResource(const char* resourceName, const char* name);

    i32 IsPlaying();
    const char* GetName() const {
        return m_name;
    }

    i32 SetTempoPercent(i32 tempoPct, i32 durationMs);
    i32 SetVolumePercent(i32 volumePct, i32 durationMs);
    i32 SetLooping(b32 looping);

    char m_name[0x40];
    i32 m_pauseDepth;
    b32 m_looping;
    HWND m_ownerWindow;
    i32 m_volumePct;
    i32 m_tempoPct;
    HSEQUENCE m_sequenceHandle;
    char* m_ownedData;
};

#endif // MIDIMGR_MIDI_H
