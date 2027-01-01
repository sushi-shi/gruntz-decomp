#ifndef GRUNTZ_CGRUNTHEALTHSPRITE_H
#define GRUNTZ_CGRUNTHEALTHSPRITE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntIndicatorSprite.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CGrunt;

class CGruntHealthSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x00011f60, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTHEALTHSPRITE;
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Idle();
    i32 Init(CPoint identity, i32 displayedValue);

protected:
    virtual i32 GetValue(CGrunt* grunt);

public:
    CGruntHealthSprite();
    CGruntHealthSprite(CUserLogic::EInlineBase) {}
    CGruntHealthSprite(CDynamic* obj);

    GruntIdentity m_gruntIdentity;
    i32 m_displayedValue;
    i32 m_yOffset;
};

#endif // GRUNTZ_CGRUNTHEALTHSPRITE_H
