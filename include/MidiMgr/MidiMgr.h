#ifndef MIDIMGR_MIDIMGR_H
#define MIDIMGR_MIDIMGR_H

#include <rva.h>

#include <Enums.h>
#include <MidiMgr/Midi.h>

class CMidiMgr {
public:
    CMidiMgr() {
        m_currentSequence = NULL;
        m_ownerWindow = NULL;
        g_ailMidiDriver = NULL;
    }

    ~CMidiMgr() {
        Shutdown();
    }

    b32 Initialize(HINSTANCE instanceHandle, HWND ownerWindow, b32 disableMidi);
    void Shutdown();
    void ClearSequences();

    b32 SetMasterVolume(i32 volumePct);
    void SetEnabled(b32 enabled) {
        m_midiAvailable = enabled;
    }
    b32 IsValid() const {
        return m_ownerWindow != NULL;
    }
    i32 GetMasterVolume();
    MidiSequence* LoadFile(const char* path, const char* name);
    MidiSequence* LoadBuffer(const void* data, u32 dataBytes, const char* name);
    void RegisterSequence(MidiSequence* sequence);
    MidiSequence* FindSequence(const char* name);
    b32 LoadAndPlayFile(const char* path, b32 looping, const char* name);
    b32 LoadAndPlayBuffer(const void* data, u32 dataBytes, b32 looping, const char* name);
    b32 PlaySequence(const char* name, b32 looping);
    void EndAndClearCurrent();
    b32 RestartCurrent(b32 looping);
    b32 PauseCurrent();
    b32 ResumeCurrent(b32 resumeAll);
    b32 EndCurrent();
    b32 RestartCurrentIfIdle();
    void HandleMciNotify(WPARAM notifyCode, LPARAM deviceId);

    b32 IsCurrentPlaying() {
        return m_currentSequence ? m_currentSequence->IsPlaying() : false;
    }
    void SelectSequence(const char* name) {
        MidiSequence* sequence = FindSequence(name);
        if (sequence != NULL) {
            m_currentSequence = sequence;
        }
    }
    void SetCurrentLooping(b32 looping) {
        if (m_currentSequence != NULL) {
            m_currentSequence->SetLooping(looping);
        }
    }
    void SetCurrentVolumePercent(i32 volumePct, i32 durationMs) {
        if (m_currentSequence != NULL) {
            m_currentSequence->SetVolumePercent(volumePct, durationMs);
        }
    }

    CMapStringToOb m_sequences;
    MidiSequence* m_currentSequence;
    HWND m_ownerWindow;
    HINSTANCE m_instanceHandle;
    b32 m_midiAvailable;
};

#endif // MIDIMGR_MIDIMGR_H
