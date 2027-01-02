#ifndef MIDIMGR_MIDI_H
#define MIDIMGR_MIDI_H

#include <rva.h>

#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>
#include <Wap32/Object.h>

// <mss.h>'s own handle types, for the files that do not include it.
typedef struct _SEQUENCE* HSEQUENCE;
typedef struct _MDI_DRIVER* HMDIDRIVER;

extern HMDIDRIVER g_ailMidiDriver;
extern HINSTANCE g_midiResourceModule;

inline void SetMidiResourceModule(HINSTANCE module) {
    g_midiResourceModule = module;
}

class CMidi : public CObject {
public:
    CMidi() {
        m_name[0] = 0;
        m_pauseDepth = 0;
        m_looping = false;
        m_ownerWindow = NULL;
        m_tempoPct = 100;
        m_volumePct = VOLUME_PCT_MAX;
        m_sequenceHandle = NULL;
        m_ownedData = NULL;
    }
    RVA(0x00138a50, 0x46)
    virtual ~CMidi() OVERRIDE {
        Term();
    }

    // cl 5.0 gives two overloads declared together their vtable slots in the
    // opposite order.
    virtual b32 Init(const char* path, const char* name);
    virtual b32 Init(const void* data, u32 dataBytes, const char* name);
    virtual void Term();
    RVA(0x00138a10, 0xb)
    virtual b32 IsValid() {
        return m_sequenceHandle != NULL;
    }
    virtual b32 Play(HWND ownerWindow, b32 looping);
    virtual b32 Pause();
    virtual b32 Resume(b32 resumeAll);
    virtual b32 End();
    virtual b32 RestartIfIdle();

    RVA(0x00138a20, 0x6)
    virtual b32 IsMidiSequence() {
        return true;
    }
    virtual b32 InitRes(const char* resourceName, const char* name);

    b32 IsPlaying();
    const char* GetName() const {
        return m_name;
    }

    b32 SetTempoPercent(i32 tempoPct, i32 durationMs);
    b32 SetVolumePercent(i32 volumePct, i32 durationMs);
    b32 SetLooping(b32 looping);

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
