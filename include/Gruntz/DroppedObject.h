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
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;

    i32 AdvanceImpactAnimation();
    RVA(0x00012560, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_DROPPEDOBJECT;
    }
    virtual i32 AdvanceAnimation() OVERRIDE;

    CDroppedObject() {}
    CDroppedObject(CDynamic* obj);
    static void RegisterActs();
    virtual void FireActivation(i32 id) OVERRIDE;
    i32 Dropping();

    double m_fallSpeed;
    double m_fallY;
    i32 m_landY;
};

#endif // GRUNTZ_CDROPPEDOBJECT_H
