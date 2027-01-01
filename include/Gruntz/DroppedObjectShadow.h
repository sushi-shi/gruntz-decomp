#ifndef GRUNTZ_CDROPPEDOBJECTSHADOW_H
#define GRUNTZ_CDROPPEDOBJECTSHADOW_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

class CDroppedObjectShadow : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00012620, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_DROPPEDOBJECTSHADOW;
    }

    CDroppedObjectShadow() {}
    CDroppedObjectShadow(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#endif // GRUNTZ_CDROPPEDOBJECTSHADOW_H
