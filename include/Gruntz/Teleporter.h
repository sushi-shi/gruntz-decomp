#ifndef GRUNTZ_CTELEPORTER_H
#define GRUNTZ_CTELEPORTER_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

GZ_ENUM_BEGIN(TeleporterKind)
    TELEPORTER_NORMAL = 0,
    TELEPORTER_SINGLE_USE = 1,
    TELEPORTER_SECRET = 2
GZ_ENUM_END(TeleporterKind)

class CTeleporter : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    CTeleporter() {}
    CTeleporter(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    void SetColor();
    b32 SetOpen();
    i32 Open();
    i32 Idle();

    RVA(0x00010d80, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TELEPORTER;
    }
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;

    b32 m_armed;
    CTimer m_openTimer;
    b32 m_closing;
};

#endif // GRUNTZ_CTELEPORTER_H
