#ifndef GRUNTZ_CFORTRESSFLAG_H
#define GRUNTZ_CFORTRESSFLAG_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CFortressFlag : public CUserLogic, public CWapX {
public:
    CFortressFlag() {}
    CFortressFlag(CDynamic* obj);

    static void BuildStateMap();
    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 AdvanceAnim();

    RVA(0x00010e40, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_FORTRESSFLAG;
    }
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;
};

#endif // GRUNTZ_CFORTRESSFLAG_H
