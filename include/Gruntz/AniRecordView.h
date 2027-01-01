#ifndef GRUNTZ_CANIRECORDVIEW_H
#define GRUNTZ_CANIRECORDVIEW_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundState.h>
#include <Ints.h>
#include <Wwd/WwdAnimStepMode.h>

class CSoundMgr;
class CWap;
class CSound;

struct CDDPalette; // The class key is ABI-significant in MSVC mangling.

GZ_ENUM_FLAGS_BEGIN(AniRecordFlags, u16)
    ANI_RECORD_FLAG_FRAME_COUNT = 0x01,
    ANI_RECORD_FLAG_HAS_CUES = 0x02,
    ANI_RECORD_FLAG_POSITIONAL_CUE = 0x04,
    ANI_RECORD_FLAG_CULL_CUE_WHEN_NOT_DRAWN = 0x08
GZ_ENUM_FLAGS_END(AniRecordFlags, u16)
GZ_ENUM_FLAGS_OPS(AniRecordFlags)

GZ_ENUM_CONST_BEGIN(AniRecordTiming)
    ANI_FRAME_QUANTUM_MS = 22
GZ_ENUM_CONST_END(AniRecordTiming)

// @identity-TODO: original class spelling is unavailable; retail vtable has no RTTI.
struct CAniFrameRecord : public CObject {
    virtual ~CAniFrameRecord() OVERRIDE {
        CAniFrameRecord* r = this;
        if (r->m_cues != NULL) {
            delete[] r->m_cues;
        }
        r->m_loopMode = WWDLOOP_INVALID;
        r->m_cueCount = 0;
        r->m_cues = NULL;
    }

    i32 Parse(CSoundMgr* soundRegistry, const i16* recordWords);
    i32 GetDurationMs();
    void ResolveSoundCues(CSoundMgr* soundRegistry, const char* cueNames);

    i32 GetFrameParameter() const {
        return m_frameParameter;
    }

    RVA(0x0015cbe0, 0x46)
    i32 GetRandomNumber() {
        static long s_holdrand = timeGetTime();
        return (((s_holdrand = s_holdrand * 214013L + 2531011L) >> 16) & 0x7fff);
    }

    CSound* PickCue() {
        if (m_cueCount == 0) {
            return NULL;
        }
        return m_cues[GetRandomNumber() % m_cueCount];
    }

    void PlayCueAt(i32 x) {
        CSound* cue = PickCue();
        if (cue != NULL) {
            cue->PlaySpatialized(x, 0, 0, 0);
        }
    }

    void PlayCue() {
        CSound* cue = PickCue();
        if (cue != NULL) {
            cue->Play(g_soundVolumePercent, 0, 0, false);
        }
    }

    inline CAniFrameRecord() {
        m_cueCount = 0;
        m_cues = NULL;
        m_loopMode = WWDLOOP_INVALID;
    }

    GZ_ENUM_STORAGE(AniRecordFlags, u16) m_flags;
    WwdAnimStepMode m_stepMode;
    WwdAnimLoopMode m_loopMode;
    WwdAnimPositionMode m_positionMode;
    i32 m_frameParameter;
    i32 m_duration;
    i32 m_eventCode;
    // m_positionMode selects plot offsets, relative motion, or absolute position.
    i32 m_positionParameterX;
    i32 m_positionParameterY;
    u16 m_reserved28; // parsed from ANI frame record; never read
    i32 m_cueCount;
    CSound** m_cues;
};

#endif // GRUNTZ_CANIRECORDVIEW_H
