#ifndef GRUNTZ_GRUNTZ_STATICHAZARD_H
#define GRUNTZ_GRUNTZ_STATICHAZARD_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

#define LOGIC_STATICHAZARD 1046

class CStaticHazard : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00012ae0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_STATICHAZARD;
    }
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    CStaticHazard() {}
    CStaticHazard(CDynamic* obj);
    static void BuildStateMap();
    i32 Idle();
    i32 UpdateActiveState();
    virtual void ProcessState(u32 id) OVERRIDE;

    u32 m_pulseEpoch;
    i32 m_activeWindow;
    i32 m_idleWindow;
    b32 m_fired;
    i32 m_tileCol;
    i32 m_tileRow;
};

i32 StaticHazard(CDynamic*);

#endif // GRUNTZ_GRUNTZ_STATICHAZARD_H
