#ifndef GRUNTZ_GRUNTZ_OBJECTDROPPER_H
#define GRUNTZ_GRUNTZ_OBJECTDROPPER_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/Timer.h>
#include <Logic/UserLogic.h>

GZ_ENUM_BEGIN(ObjectDropScope)
    OBJECT_DROP_ALL_PLAYERS = 0,
    OBJECT_DROP_PLAYER_ZERO_ONLY = 1
GZ_ENUM_END(ObjectDropScope)

#define LOGIC_OBJECTDROPPER 1039

class CObjectDropper : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;

public:
    RVA(0x000124a0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_OBJECTDROPPER;
    }
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    CObjectDropper() {}
    CObjectDropper(CDynamic* obj);

    i32 Idle();
    virtual void ProcessState(u32 id) OVERRIDE;

    static void BuildStateMap();

    double m_speed;
    double m_posX;
    double m_posY;
    i32 m_travelDx;
    i32 m_travelDy;
    i32 m_lastDropPlayerIndex;
    i32 m_lastDropUnitIndex;
    ObjectDropScope m_dropScope;
    CTimer m_dropTiming;
};

#define LOGIC_DROPPEDOBJECT 1044

class CDroppedObject : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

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

#define LOGIC_DROPPEDOBJECTSHADOW 1045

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

i32 ObjectDropper(CDynamic*);
i32 DroppedObject(CDynamic*);
i32 DroppedObjectShadow(CDynamic*);

#endif // GRUNTZ_GRUNTZ_OBJECTDROPPER_H
