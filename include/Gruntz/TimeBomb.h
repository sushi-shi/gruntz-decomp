#ifndef GRUNTZ_CTIMEBOMB_H
#define GRUNTZ_CTIMEBOMB_H

#include <rva.h>

#include <Gruntz/ClockInterval.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/UserLogic.h>

class CTimeBomb : public CUserLogic, public CWapX {
public:
    virtual i32 SerializeDispatch(CArchiver*, SerialMode, LogicTypeId, CDynamic*) OVERRIDE;
    RVA(0x00012a20, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TIMEBOMB;
    }

public:
    CTimeBomb() {}
    CTimeBomb(CDynamic* obj);
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 UpdateCountdown();

    b32 m_fastPhase;
    CTimer m_phaseTimer;
};

#endif // GRUNTZ_CTIMEBOMB_H
