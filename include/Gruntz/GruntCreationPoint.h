#ifndef GRUNTZ_CGRUNTCREATIONPOINT_H
#define GRUNTZ_CGRUNTCREATIONPOINT_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CGruntCreationPoint : public CUserLogic, public CWapX {
public:
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;
    RVA(0x000106e0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTCREATIONPOINT;
    }

public:
    CGruntCreationPoint() {}
    CGruntCreationPoint(CDynamic* obj);

    static void BuildStateMap();

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 AdvanceAnim();
};

#endif // GRUNTZ_CGRUNTCREATIONPOINT_H
