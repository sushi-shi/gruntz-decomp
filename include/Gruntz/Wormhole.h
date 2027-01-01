#ifndef GRUNTZ_CWORMHOLE_H
#define GRUNTZ_CWORMHOLE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicFnTable.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CWormhole : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;
    RVA(0x00010930, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WORMHOLE;
    }

public:
    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    CWormhole() {}
    CWormhole(CDynamic* obj);
    i32 Idle();
};

#endif // GRUNTZ_CWORMHOLE_H
