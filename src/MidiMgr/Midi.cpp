#include <StdAfx.h>

#include <rva.h>

#include <MidiMgr/Midi.h>

#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>
#include <SafeDelete.h>

#include <mss.h>
#include <stdio.h>
#include <string.h>

DATA(0x00253c60)
i32 g_midiSequenceCounter = 0;
DATA(0x00253c64)
HINSTANCE g_midiResourceModule = NULL;

RVA(0x00138aa0, 0x175)
i32 MidiSequence::LoadFile(const char* path, const char* name) {
    if (strstr(path, ".") == NULL) {
        return LoadResource(path, name);
    }
    CFile file;
    if (!file.Open(path, CFile::modeRead, NULL)) {
        return 0;
    }
    u32 length = file.GetLength();
    if (length < 4) {
        return 0;
    }
    m_ownedData = new char[length];
    if (m_ownedData == NULL) {
        return 0;
    }
    if (file.Read(m_ownedData, length) != length) {
        return 0;
    }
    return LoadBuffer(m_ownedData, length, name);
}

RVA(0x00138c20, 0x122)
i32 MidiSequence::LoadBuffer(const void* data, u32 dataBytes, const char* name) {
    if (data == NULL) {
        return 0;
    }
    if (dataBytes < 4) {
        return 0;
    }
    if (g_ailMidiDriver == NULL) {
        return 0;
    }
    ++g_midiSequenceCounter;
    m_looping = false;
    m_tempoPct = 100;
    m_volumePct = VOLUME_PCT_MAX;
    if (name != NULL) {
        strcpy(m_name, name);
    } else {
        sprintf(m_name, "MIDI%i", g_midiSequenceCounter);
    }
    if (m_ownedData == NULL) {
        m_ownedData = new char[dataBytes];
        if (m_ownedData == NULL) {
            return 0;
        }
        memcpy(m_ownedData, data, dataBytes);
    }
    m_sequenceHandle = AIL_allocate_sequence_handle(g_ailMidiDriver);
    if (m_sequenceHandle == NULL) {
        return 0;
    }
    if (AIL_init_sequence(m_sequenceHandle, m_ownedData, 0) == 0) {
        AIL_release_sequence_handle(m_sequenceHandle);
        m_sequenceHandle = NULL;
        return 0;
    }
    return 1;
}

RVA(0x00138d50, 0x74)
i32 MidiSequence::LoadResource(const char* resourceName, const char* name) {
    HRSRC resourceInfo = FindResourceA(g_midiResourceModule, resourceName, "MIDI");
    if (resourceInfo == NULL) {
        return 0;
    }
    HGLOBAL resourceData = ::LoadResource(g_midiResourceModule, resourceInfo);
    if (resourceData == NULL) {
        return 0;
    }
    const u8* data = static_cast<const u8*>(LockResource(resourceData));
    if (data == NULL) {
        return 0;
    }
    u32 dataBytes = SizeofResource(g_midiResourceModule, resourceInfo);
    return LoadBuffer(data, dataBytes, name);
}

RVA(0x00138dd0, 0x36)
void MidiSequence::Unload() {
    End();
    if (m_sequenceHandle != NULL) {
        AIL_release_sequence_handle(m_sequenceHandle);
        m_sequenceHandle = NULL;
    }
    SAFE_DELETE_ARRAY(m_ownedData);
}

RVA(0x00138e10, 0x4a)
i32 MidiSequence::Play(HWND ownerWindow, b32 looping) {
    if (IsLoaded() == 0) {
        return 0;
    }
    m_ownerWindow = ownerWindow;
    m_looping = looping;
    AIL_start_sequence(m_sequenceHandle);
    if (looping != false) {
        AIL_set_sequence_loop_count(m_sequenceHandle, 0);
    }
    m_pauseDepth = 0;
    return 1;
}

RVA(0x00138e60, 0x26)
i32 MidiSequence::End() {
    if (IsLoaded() == 0) {
        return 0;
    }
    AIL_end_sequence(m_sequenceHandle);
    m_pauseDepth = 0;
    return 1;
}

RVA(0x00138e90, 0x3a)
i32 MidiSequence::Pause() {
    if (IsLoaded() == 0) {
        return 0;
    }
    if (IsPlaying() == 0) {
        return 0;
    }
    if (m_pauseDepth == 0) {
        AIL_stop_sequence(m_sequenceHandle);
    }
    m_pauseDepth++;
    return 1;
}

RVA(0x00138ed0, 0x4f)
i32 MidiSequence::Resume(i32 resumeAll) {
    if (IsLoaded() == 0) {
        return 0;
    }
    if (IsPlaying() != 0) {
        return 1;
    }
    if (m_pauseDepth > 0) {
        m_pauseDepth--;
        if (resumeAll != 0) {
            m_pauseDepth = 0;
        }
        if (m_pauseDepth <= 0) {
            AIL_resume_sequence(m_sequenceHandle);
        }
    }
    return 1;
}

RVA(0x00138f20, 0x3a)
i32 MidiSequence::RestartIfIdle() {
    if (!IsLoaded()) {
        return 0;
    }
    if (IsPlaying()) {
        return 0;
    }
    m_pauseDepth = 0;
    Play(m_ownerWindow, m_looping);
    return 1;
}

RVA(0x00138f60, 0x2d)
i32 MidiSequence::IsPlaying() {
    if (IsLoaded() == 0) {
        return 0;
    }
    i32 status = AIL_sequence_status(m_sequenceHandle);
    if (status == SEQ_PLAYING || status == SEQ_PLAYINGBUTRELEASED) {
        return 1;
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00138f90, 0x32)
i32 MidiSequence::SetTempoPercent(i32 tempoPct, i32 durationMs) {
    if (IsLoaded() == 0) {
        return 0;
    }
    AIL_set_sequence_tempo(m_sequenceHandle, tempoPct, durationMs);
    m_tempoPct = tempoPct;
    return 1;
}

RVA(0x00138fd0, 0x5e)
i32 MidiSequence::SetVolumePercent(i32 volumePct, i32 durationMs) {
    if (IsLoaded() == 0) {
        return 0;
    }
    AIL_set_sequence_volume(m_sequenceHandle, PercentToMidiVolume(volumePct), durationMs);
    m_volumePct = volumePct;
    return 1;
}

RVA(0x00139030, 0x4c)
i32 MidiSequence::SetLooping(b32 looping) {
    if (IsLoaded() == 0) {
        return 0;
    }
    if (m_looping != looping) {
        m_looping = looping;
        if (looping != false) {
            AIL_set_sequence_loop_count(m_sequenceHandle, 0);
        } else {
            AIL_set_sequence_loop_count(m_sequenceHandle, 1);
        }
    }
    return 1;
}
