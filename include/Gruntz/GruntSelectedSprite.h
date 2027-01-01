#ifndef GRUNTZ_CGRUNTSELECTEDSPRITE_H
#define GRUNTZ_CGRUNTSELECTEDSPRITE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntIndicatorSprite.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>

class CGruntSelectedSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x00011e30, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTSELECTEDSPRITE;
    }
    CGruntSelectedSprite() {}
    CGruntSelectedSprite(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Init(CPoint identity);
    i32 Idle();
    GruntIdentity m_gruntIdentity;
};

#endif // GRUNTZ_CGRUNTSELECTEDSPRITE_H
