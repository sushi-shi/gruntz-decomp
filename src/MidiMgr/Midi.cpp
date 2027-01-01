#include <StdAfx.h>

#include <rva.h>

#include <MidiMgr/Midi.h>

#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>
#include <SafeDelete.h>

#include <mss.h>
#include <stdio.h>
#include <string.h>

// The loop counts of the Miles Sound System.
const i32 MIDI_LOOP_FOREVER = 0;
const i32 MIDI_PLAY_ONCE = 1;

// Names the sequences that come without a name.
DATA(0x00253c60)
static i32 s_sequenceCounter = 0;
DATA(0x00253c64)
HINSTANCE g_midiResourceModule = NULL;

RVA(0x00138aa0, 0x175)
b32 CMidi::Init(const char* path, const char* name) {
    if (strstr(path, ".") == NULL) {
        return InitRes(path, name);
    }
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }
    u32 length = file.GetLength();
    if (length < 4) {
        return false;
    }
    m_ownedData = new char[length];
    if (m_ownedData == NULL) {
        return false;
    }
    if (file.Read(m_ownedData, length) != length) {
        return false;
    }
    return Init(m_ownedData, length, name);
}

RVA(0x00138c20, 0x122)
b32 CMidi::Init(const void* data, u32 dataBytes, const char* name) {
    if (data == NULL) {
        return false;
    }
    if (dataBytes < 4) {
        return false;
    }
    if (g_ailMidiDriver == NULL) {
        return false;
    }
    ++s_sequenceCounter;
    m_looping = false;
    m_tempoPct = 100;
    m_volumePct = VOLUME_PCT_MAX;
    if (name != NULL) {
        strcpy(m_name, name);
    } else {
        sprintf(m_name, "MIDI%i", s_sequenceCounter);
    }
    if (m_ownedData == NULL) {
        m_ownedData = new char[dataBytes];
        if (m_ownedData == NULL) {
            return false;
        }
        memcpy(m_ownedData, data, dataBytes);
    }
    m_sequenceHandle = AIL_allocate_sequence_handle(g_ailMidiDriver);
    if (m_sequenceHandle == NULL) {
        return false;
    }
    if (AIL_init_sequence(m_sequenceHandle, m_ownedData, 0) == 0) {
        AIL_release_sequence_handle(m_sequenceHandle);
        m_sequenceHandle = NULL;
        return false;
    }
    return true;
}

RVA(0x00138d50, 0x74)
b32 CMidi::InitRes(const char* resourceName, const char* name) {
    HRSRC resourceInfo = FindResourceA(g_midiResourceModule, resourceName, "MIDI");
    if (resourceInfo == NULL) {
        return false;
    }
    HGLOBAL resourceData = LoadResource(g_midiResourceModule, resourceInfo);
    if (resourceData == NULL) {
        return false;
    }
    const u8* data = static_cast<const u8*>(LockResource(resourceData));
    if (data == NULL) {
        return false;
    }
    u32 dataBytes = SizeofResource(g_midiResourceModule, resourceInfo);
    return Init(data, dataBytes, name);
}

RVA(0x00138dd0, 0x36)
void CMidi::Term() {
    End();
    if (m_sequenceHandle != NULL) {
        AIL_release_sequence_handle(m_sequenceHandle);
        m_sequenceHandle = NULL;
    }
    SAFE_DELETE_ARRAY(m_ownedData);
}

RVA(0x00138e10, 0x4a)
b32 CMidi::Play(HWND ownerWindow, b32 looping) {
    if (!IsValid()) {
        return false;
    }
    m_ownerWindow = ownerWindow;
    m_looping = looping;
    AIL_start_sequence(m_sequenceHandle);
    // Retail bug: nothing sets the loop count back, so a sequence that was once looped goes on
    // forever when it is played to be heard once. SetLooping gives both counts.
    if (looping) {
        AIL_set_sequence_loop_count(m_sequenceHandle, MIDI_LOOP_FOREVER);
    }
    m_pauseDepth = 0;
    return true;
}

RVA(0x00138e60, 0x26)
b32 CMidi::End() {
    if (!IsValid()) {
        return false;
    }
    AIL_end_sequence(m_sequenceHandle);
    m_pauseDepth = 0;
    return true;
}

RVA(0x00138e90, 0x3a)
b32 CMidi::Pause() {
    if (!IsValid()) {
        return false;
    }
    // Retail bug: a paused sequence does not play, so the second Pause leaves here and is not
    // counted. The first Resume then starts the music although somebody else still wants it silent.
    if (!IsPlaying()) {
        return false;
    }
    if (m_pauseDepth == 0) {
        AIL_stop_sequence(m_sequenceHandle);
    }
    m_pauseDepth++;
    return true;
}

RVA(0x00138ed0, 0x4f)
b32 CMidi::Resume(b32 resumeAll) {
    if (!IsValid()) {
        return false;
    }
    if (IsPlaying()) {
        return true;
    }
    if (m_pauseDepth > 0) {
        m_pauseDepth--;
        if (resumeAll) {
            m_pauseDepth = 0;
        }
        if (m_pauseDepth <= 0) {
            AIL_resume_sequence(m_sequenceHandle);
        }
    }
    return true;
}

RVA(0x00138f20, 0x3a)
b32 CMidi::RestartIfIdle() {
    if (!IsValid()) {
        return false;
    }
    if (IsPlaying()) {
        return false;
    }
    m_pauseDepth = 0;
    Play(m_ownerWindow, m_looping);
    return true;
}

RVA(0x00138f60, 0x2d)
b32 CMidi::IsPlaying() {
    if (!IsValid()) {
        return false;
    }
    i32 status = AIL_sequence_status(m_sequenceHandle);
    if (status == SEQ_PLAYING || status == SEQ_PLAYINGBUTRELEASED) {
        return true;
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00138f90, 0x32)
b32 CMidi::SetTempoPercent(i32 tempoPct, i32 durationMs) {
    if (!IsValid()) {
        return false;
    }
    AIL_set_sequence_tempo(m_sequenceHandle, tempoPct, durationMs);
    m_tempoPct = tempoPct;
    return true;
}

RVA(0x00138fd0, 0x5e)
b32 CMidi::SetVolumePercent(i32 volumePct, i32 durationMs) {
    if (!IsValid()) {
        return false;
    }
    AIL_set_sequence_volume(m_sequenceHandle, PercentToMidiVolume(volumePct), durationMs);
    m_volumePct = volumePct;
    return true;
}

RVA(0x00139030, 0x4c)
b32 CMidi::SetLooping(b32 looping) {
    if (!IsValid()) {
        return false;
    }
    if (m_looping != looping) {
        m_looping = looping;
        if (looping) {
            AIL_set_sequence_loop_count(m_sequenceHandle, MIDI_LOOP_FOREVER);
        } else {
            AIL_set_sequence_loop_count(m_sequenceHandle, MIDI_PLAY_ONCE);
        }
    }
    return true;
}
