#ifndef GRUNTZ_CGRUNTTOYSPRITE_H
#define GRUNTZ_CGRUNTTOYSPRITE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntIndicatorSprite.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>

class CGruntToySprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x00012260, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTTOYSPRITE;
    }
    CGruntToySprite() {}
    CGruntToySprite(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Init(CPoint identity);
    i32 Idle();

    GruntIdentity m_gruntIdentity;
    PickupType m_lastLayer;
};

#endif // GRUNTZ_CGRUNTTOYSPRITE_H
