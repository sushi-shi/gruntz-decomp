#ifndef GRUNTZ_CDROPPEDOBJECT_H
#define GRUNTZ_CDROPPEDOBJECT_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

class CDroppedObject : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    i32 AdvanceImpactAnimation();
    RVA(0x00012560, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_DROPPEDOBJECT;
    }
    virtual i32 Hit() OVERRIDE;

    CDroppedObject() {}
    CDroppedObject(CDynamic* obj);
    static void BuildStateMap();
    virtual void ProcessState(u32 id) OVERRIDE;
    i32 Dropping();

    double m_fallSpeed;
    double m_fallY;
    i32 m_landY;
};

#endif // GRUNTZ_CDROPPEDOBJECT_H
