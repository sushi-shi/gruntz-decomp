#ifndef GRUNTZ_CTOYPEEK_H
#define GRUNTZ_CTOYPEEK_H

#include <rva.h>

#include <Gruntz/ClockInterval.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CToyPeek : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual i32 SerializeDispatch(CArchiver*, SerialMode, LogicTypeId, CDynamic*) OVERRIDE;

    RVA(0x00011bf0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TOYPEEK;
    }

    virtual void ProcessState(u32 id) OVERRIDE;

public:
    CToyPeek() {}
    CToyPeek(CDynamic* obj);

    i32 Idle();

    CTimer m_countdownTiming;
};

#endif // GRUNTZ_CTOYPEEK_H
