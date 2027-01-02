#ifndef GRUNTZ_GRUNTZ_CGRUNTVOICE_H
#define GRUNTZ_GRUNTZ_CGRUNTVOICE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/Timer.h>
#include <Logic/UserLogic.h>

struct StreamVoice;

enum {
    VOICE_INDICATOR_AT_LOGIC_OBJECT = 0,
    VOICE_INDICATOR_AT_IMAGE_ORIGIN = 1
};

class CGruntVoice : public CUserLogic, public CWapX {
    inline b32 PositionIndicatorAtLogicObject();
    inline b32 PositionIndicatorAtSourceObject();

public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    CGruntVoice(CDynamic* obj);

    virtual void ProcessState(u32 actionId) OVERRIDE;
    b32 BeginPlayback(i32 sourceObjectId, StreamVoice* stream, i32 priority, i32 positionMode);
    void Stop();

    i32 Idle();
    i32 Play();

    i32 GetSourceObjectId() const {
        return m_sourceObjectId;
    }
    i32 GetPriority() const {
        return m_priority;
    }

    StreamVoice* m_stream;

    CTimer m_playbackTiming;
    i32 m_sourceObjectId;
    i32 m_priority;
    i32 m_positionMode;
};

i32 GruntVoice(CDynamic*);

#endif // GRUNTZ_GRUNTZ_CGRUNTVOICE_H
