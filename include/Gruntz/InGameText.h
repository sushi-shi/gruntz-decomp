#ifndef GRUNTZ_GRUNTZ_CINGAMETEXT_H
#define GRUNTZ_GRUNTZ_CINGAMETEXT_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

class CInGameText : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x00011d70, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_INGAMETEXT;
    }

public:
    CInGameText() {}
    CInGameText(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    i32 Idle();

    i32 m_lastReaderPlayerIndex;
    i32 m_lastReaderUnitIndex;
};

#endif // GRUNTZ_GRUNTZ_CINGAMETEXT_H
