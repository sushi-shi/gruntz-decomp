#include <StdAfx.h>

#include <rva.h>

#include <MidiMgr/MidiMgr.h>

#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>

#include <mss.h>

DATA(0x00253c5c)
HMDIDRIVER g_ailMidiDriver = NULL;

RVA(0x00138490, 0x5e)
b32 CMidiMgr::Initialize(HINSTANCE instanceHandle, HWND ownerWindow, b32 disableMidi) {
    m_instanceHandle = instanceHandle;
    m_ownerWindow = ownerWindow;
    m_currentSequence = NULL;
    m_midiAvailable = true;
    SetMidiResourceModule(instanceHandle);
    if (disableMidi) {
        m_midiAvailable = false;
    } else {
        AIL_startup();
        if (AIL_midiOutOpen(&g_ailMidiDriver, NULL, static_cast<i32>(MIDI_MAPPER)) != AIL_NO_ERROR
            || g_ailMidiDriver == NULL) {
            m_midiAvailable = false;
        }
    }
    return true;
}

RVA(0x001384f0, 0x3b)
void CMidiMgr::Shutdown() {
    ClearSequences();
    if (m_currentSequence != NULL) {
        m_currentSequence->End();
    }
    ClearSequences();
    m_ownerWindow = NULL;
    m_currentSequence = NULL;
    g_ailMidiDriver = NULL;
    AIL_shutdown();
}

RVA(0x00138530, 0xa2)
void CMidiMgr::ClearSequences() {
    if (m_currentSequence != NULL) {
        m_currentSequence->End();
    }
    POSITION pos = m_sequences.GetStartPosition();
    while (pos != NULL) {
        CString key;
        CObject* sequenceObject = NULL;
        m_sequences.GetNextAssoc(pos, key, sequenceObject);
        if (sequenceObject != NULL) {
            delete static_cast<MidiSequence*>(sequenceObject);
        }
    }
    m_sequences.RemoveAll();
    m_currentSequence = NULL;
}

RVA(0x001385e0, 0x85)
MidiSequence* CMidiMgr::LoadFile(const char* path, const char* name) {
    if (!m_midiAvailable) {
        return NULL;
    }
    MidiSequence* sequence = new MidiSequence();
    if (!sequence->Init(path, name)) {
        delete sequence;
        return NULL;
    }
    RegisterSequence(sequence);
    return sequence;
}

RVA(0x00138670, 0x8a)
MidiSequence* CMidiMgr::LoadBuffer(const void* data, u32 dataBytes, const char* name) {
    if (!m_midiAvailable) {
        return NULL;
    }
    MidiSequence* sequence = new MidiSequence();
    if (!sequence->Init(data, dataBytes, name)) {
        delete sequence;
        return NULL;
    }
    RegisterSequence(sequence);
    return sequence;
}

RVA(0x00138700, 0x2d)
void CMidiMgr::RegisterSequence(MidiSequence* sequence) {
    if (sequence == NULL) {
        return;
    }
    if (!m_midiAvailable) {
        return;
    }
    m_sequences.SetAt(sequence->GetName(), sequence);
    if (m_currentSequence == NULL) {
        m_currentSequence = sequence;
    }
}

RVA(0x00138730, 0x41)
MidiSequence* CMidiMgr::FindSequence(const char* name) {
    if (!IsValid()) {
        return NULL;
    }
    if (name == NULL) {
        return NULL;
    }
    if (*name == 0) {
        return NULL;
    }
    CObject* sequenceObject = NULL;
    return m_sequences.Lookup(name, sequenceObject) ? static_cast<MidiSequence*>(sequenceObject)
                                                    : NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00138780, 0x5b)
b32 CMidiMgr::LoadAndPlayFile(const char* path, b32 looping, const char* name) {
    if (!m_midiAvailable) {
        return false;
    }
    MidiSequence* sequence = LoadFile(path, name);
    if (sequence == NULL) {
        return false;
    }
    EndAndClearCurrent();
    if (!sequence->Play(m_ownerWindow, looping)) {
        return false;
    }
    m_currentSequence = sequence;
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001387e0, 0x60)
b32 CMidiMgr::LoadAndPlayBuffer(const void* data, u32 dataBytes, b32 looping, const char* name) {
    if (!m_midiAvailable) {
        return false;
    }
    MidiSequence* sequence = LoadBuffer(data, dataBytes, name);
    if (sequence == NULL) {
        return false;
    }
    EndAndClearCurrent();
    if (!sequence->Play(m_ownerWindow, looping)) {
        return false;
    }
    m_currentSequence = sequence;
    return true;
}

RVA(0x00138840, 0x56)
b32 CMidiMgr::PlaySequence(const char* name, b32 looping) {
    if (!m_midiAvailable) {
        return false;
    }
    MidiSequence* sequence = FindSequence(name);
    if (sequence == NULL) {
        return false;
    }
    EndAndClearCurrent();
    if (!sequence->Play(m_ownerWindow, looping)) {
        return false;
    }
    m_currentSequence = sequence;
    return true;
}

RVA(0x001388a0, 0x18)
void CMidiMgr::EndAndClearCurrent() {
    if (m_currentSequence != NULL) {
        m_currentSequence->End();
        m_currentSequence = NULL;
    }
}

RVA(0x001388c0, 0x2a)
b32 CMidiMgr::RestartCurrent(b32 looping) {
    if (m_currentSequence == NULL) {
        return false;
    }
    m_currentSequence->End();
    return m_currentSequence->Play(m_ownerWindow, looping);
}

RVA(0x001388f0, 0xf)
b32 CMidiMgr::PauseCurrent() {
    if (m_currentSequence == NULL) {
        return false;
    }
    return m_currentSequence->Pause();
}

RVA(0x00138900, 0x19)
b32 CMidiMgr::ResumeCurrent(b32 resumeAll) {
    if (m_currentSequence == NULL) {
        return false;
    }
    return m_currentSequence->Resume(resumeAll);
}

RVA(0x00138920, 0xf)
b32 CMidiMgr::EndCurrent() {
    if (m_currentSequence == NULL) {
        return false;
    }
    return m_currentSequence->End();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00138930, 0xf)
b32 CMidiMgr::RestartCurrentIfIdle() {
    if (m_currentSequence == NULL) {
        return false;
    }
    return m_currentSequence->RestartIfIdle();
}

RVA(0x00138940, 0x3)
void CMidiMgr::HandleMciNotify(WPARAM notifyCode, LPARAM deviceId) {}

RVA(0x00138950, 0x70)
b32 CMidiMgr::SetMasterVolume(i32 volumePct) {
    if (g_ailMidiDriver == NULL) {
        return false;
    }
    AIL_set_XMIDI_master_volume(g_ailMidiDriver, PercentToMidiVolume(volumePct));
    return true;
}

RVA(0x001389c0, 0x47)
i32 CMidiMgr::GetMasterVolume() {
    if (g_ailMidiDriver == NULL) {
        return VOLUME_PCT_MAX;
    }
    return MidiVolumeToPercent(AIL_XMIDI_master_volume(g_ailMidiDriver));
}

RVA_COMPGEN(0x00138a30, 0x1e, ??_GMidiSequence@@UAEPAXI@Z)
