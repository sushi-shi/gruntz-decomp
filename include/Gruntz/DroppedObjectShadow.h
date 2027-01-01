#ifndef GRUNTZ_CDROPPEDOBJECTSHADOW_H
#define GRUNTZ_CDROPPEDOBJECTSHADOW_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

class CDroppedObjectShadow : public CUserLogic, public CWapX {
public:
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;
    RVA(0x00012620, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_DROPPEDOBJECTSHADOW;
    }

    CDroppedObjectShadow() {}
    CDroppedObjectShadow(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Advance();
};

#endif // GRUNTZ_CDROPPEDOBJECTSHADOW_H
