#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/AniFrameRecord.h>

#include <Enums.h>
#include <Gruntz/SoundMgr.h>
#include <Ints.h>
#include <Pix16.h>

#include <string.h>

DATA(0x002bf3c4)
i32 g_aniParsedCueListBytes = 0;

RVA(0x00168c60, 0xa0)
b32 CAniFrameRecord::Parse(CSoundMgr* soundRegistry, const i16* recordWords) {
    const i16* p = recordWords;
    m_flags = static_cast<u16>(*p++);
    m_stepMode = static_cast<WwdAnimStepMode>(*p++);
    m_loopMode = static_cast<WwdAnimLoopMode>(*p++);
    m_positionMode = static_cast<WwdAnimPositionMode>(*p++);
    m_frameParameter = *p++;
    m_duration = *p++;
    m_eventCode = *p++;
    m_positionParameterX = *p++;
    m_positionParameterY = *p++;
    m_reserved28 = static_cast<u16>(*p++);
    m_cues = NULL;
    m_cueCount = 0;
    g_aniParsedCueListBytes = 0;
    if (HAS(m_flags, ANI_RECORD_FLAG_HAS_CUES)) {

        Pix16CPtr cueNameBytes;
        cueNameBytes.m_swords = p;
        const char* cueNames = cueNameBytes.m_chars;
        g_aniParsedCueListBytes = strlen(cueNames) + 1;
        ResolveSoundCues(soundRegistry, cueNames);
    }
    return true;
}

RVA(0x00168d00, 0x14c)
void CAniFrameRecord::ResolveSoundCues(CSoundMgr* soundRegistry, const char* cueNames) {
    if (soundRegistry == NULL || cueNames == NULL) {
        return;
    }
    CStringArray cueNamesByIndex;
    char cueNameBuffer[0x80];
    i32 cueNameLength = 0;
    const char* cursor = cueNames;
    while (*cursor != 0) {
        char character = *cursor;
        if (character > '!') {
            cueNameBuffer[cueNameLength++] = character;
        } else {
            cueNameBuffer[cueNameLength] = 0;
            if (cueNameLength > 0) {
                cueNamesByIndex.Add(cueNameBuffer);
            }
            cueNameLength = 0;
        }
        cursor++;
    }
    cueNameBuffer[cueNameLength] = 0;
    if (cueNameLength > 0) {
        cueNamesByIndex.Add(cueNameBuffer);
    }
    m_cueCount = cueNamesByIndex.GetSize();
    if (m_cueCount > 0) {
        m_cues = new CSound*[m_cueCount];
        for (i32 i = 0; i < m_cueCount; i++) {
            m_cues[i] = soundRegistry->GetSound(cueNamesByIndex.GetAt(i));
        }
    }
}

RVA(0x00168e50, 0x1e)
i32 CAniFrameRecord::GetDurationMs() {
    i32 durationMs = ANI_FRAME_QUANTUM_MS;
    if (m_duration > 0) {
        if (HAS(m_flags, ANI_RECORD_FLAG_FRAME_COUNT)) {
            durationMs = m_duration * ANI_FRAME_QUANTUM_MS;
        } else {
            durationMs = m_duration;
        }
    }
    return durationMs;
}

RVA_COMPGEN(0x00168e70, 0x27, ?GetAt@CStringArray@@QBE?AVCString@@H@Z)
