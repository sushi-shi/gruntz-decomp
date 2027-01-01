#ifndef GRUNTZ_CGRUNTHEALTHSPRITE_H
#define GRUNTZ_CGRUNTHEALTHSPRITE_H

#include <rva.h>

#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntIndicatorSprite.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CGrunt;

class CGruntHealthSprite : public CUserLogic, public CWapX {
public:
    virtual i32 SerializeDispatch(CArchiver*, SerialMode, LogicTypeId, CDynamic*) OVERRIDE;
    RVA(0x00011f60, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTHEALTHSPRITE;
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 HealthUpdate();
    i32 BindToGrunt(GruntIdentity identity, i32 displayedValue);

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
