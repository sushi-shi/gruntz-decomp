#ifndef GRUNTZ_GRUNTZ_GRUNTINDICATORLOGIC_H
#define GRUNTZ_GRUNTZ_GRUNTINDICATORLOGIC_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

class CGrunt;

i32 GruntSelectedSprite(CDynamic*);
i32 GruntHealthSprite(CDynamic*);
i32 GruntStaminaSprite(CDynamic*);
i32 GruntToyTimeSprite(CDynamic*);
i32 GruntWingzTimeSprite(CDynamic*);
i32 GruntToySprite(CDynamic*);
i32 GruntPowerupSprite(CDynamic*);

#define LOGIC_GRUNTSELECTEDSPRITE 1034

class CGruntSelectedSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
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

#define METER_FRAME_FULL 1
#define METER_FRAME_EMPTY 21

#define LOGIC_GRUNTHEALTHSPRITE 1035

class CGruntHealthSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00011ef0, 0x4b)
    CGruntHealthSprite() {}
    RVA(0x00011f60, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTHEALTHSPRITE;
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Idle();
    i32 Init(CPoint identity, i32 displayedValue);

protected:
    static i32 MeterFrame(i32 percent) {
        return METER_FRAME_EMPTY - ROUND(static_cast<double>(percent) * 0.2);
    }

    virtual i32 GetValue(CGrunt* grunt);

public:
    CGruntHealthSprite(CDynamic* obj);

    GruntIdentity m_gruntIdentity;
    i32 m_displayedValue;
    i32 m_yOffset;
};

#define LOGIC_GRUNTSTAMINASPRITE 1040

class CGruntStaminaSprite : public CGruntHealthSprite {
public:
    CGruntStaminaSprite() {}
    CGruntStaminaSprite(CDynamic* obj);

    RVA(0x00012020, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTSTAMINASPRITE;
    }

protected:
    virtual i32 GetValue(CGrunt* grunt) OVERRIDE;
};

#define LOGIC_GRUNTTOYTIMESPRITE 1041

class CGruntToyTimeSprite : public CGruntHealthSprite {
public:
    CGruntToyTimeSprite() {}
    CGruntToyTimeSprite(CDynamic* obj);

    RVA(0x000120e0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTTOYTIMESPRITE;
    }

protected:
    virtual i32 GetValue(CGrunt* grunt) OVERRIDE;
};

#define LOGIC_GRUNTWINGZTIMESPRITE 1047

class CGruntWingzTimeSprite : public CGruntHealthSprite {
public:
    CGruntWingzTimeSprite() {}
    CGruntWingzTimeSprite(CDynamic* obj);

    RVA(0x000121a0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTWINGZTIMESPRITE;
    }

protected:
    virtual i32 GetValue(CGrunt* grunt) OVERRIDE;
};

#define LOGIC_GRUNTTOYSPRITE 1036

class CGruntToySprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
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
    PickupType m_toyType;
};

#define LOGIC_GRUNTPOWERUPSPRITE 1050

class CGruntPowerupSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00012320, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTPOWERUPSPRITE;
    }
    CGruntPowerupSprite() {}
    CGruntPowerupSprite(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();

    i32 Init(CPoint identity, i32 powerupId);
    i32 Idle();

    GruntIdentity m_gruntIdentity;
    i32 m_powerupId;
};

#endif // GRUNTZ_GRUNTZ_GRUNTINDICATORLOGIC_H
