#ifndef GRUNTZ_GRUNTZ_TILETRIGGER_H
#define GRUNTZ_GRUNTZ_TILETRIGGER_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Logic/UserLogic.h>

#define LOGIC_WARPSTONEPAD 1065

class CWarpStonePad : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00010f00, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WARPSTONEPAD;
    }

    RVA(0x00010f20, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CWarpStonePad() {}
    CWarpStonePad(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#define LOGIC_TILETRIGGERSWITCH 1024

class CTileTriggerSwitch : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00011030, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILETRIGGERSWITCH;
    }

public:
    RVA(0x00011050, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CTileTriggerSwitch() {}
    CTileTriggerSwitch(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#define LOGIC_TILETRIGGER 1025

class CTileTrigger : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;

    RVA(0x00011160, 0x4b)
    CTileTrigger() {}
    CTileTrigger(CDynamic* obj);

    RVA(0x000111d0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILETRIGGER;
    }
    RVA(0x000111f0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#define LOGIC_BRICKZ 1033

class CBrickz : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    CBrickz() {}
    CBrickz(CDynamic* obj);

    RVA(0x00011300, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BRICKZ;
    }
    RVA(0x00011320, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#define LOGIC_CHECKPOINTTRIGGER 1026

#define CHECKPOINT_SWITCH_MAX 15

class CCheckpointTrigger : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00011430, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_CHECKPOINTTRIGGER;
    }

    CCheckpointTrigger() {}
    CCheckpointTrigger(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Unset();
    i32 Set();

    i32 m_switchKeys[CHECKPOINT_SWITCH_MAX];
    i32 m_switchCount;
};

i32 WarpStonePad(CDynamic*);
i32 TileTriggerSwitch(CDynamic*);
i32 TileTrigger(CDynamic*);
i32 Brickz(CDynamic*);
i32 CheckpointTrigger(CDynamic*);
i32 TileSecretTrigger(CDynamic*);
i32 GiantRock(CDynamic*);
i32 CoveredPowerup(CDynamic*);
i32 TileTriggerTransition(CDynamic*);

#define LOGIC_TILESECRETTRIGGER 1027

class CTileSecretTrigger : public CTileTrigger {
public:
    RVA(0x000114f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILESECRETTRIGGER;
    }
    CTileSecretTrigger() {}
    CTileSecretTrigger(CDynamic* obj);
};

#define LOGIC_GIANTROCK 1030

class CGiantRock : public CTileTrigger {
public:
    RVA(0x000115b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GIANTROCK;
    }
    CGiantRock() {}
    CGiantRock(CDynamic* obj);
};

#define LOGIC_COVEREDPOWERUP 1028

class CCoveredPowerup : public CTileTrigger {
public:
    RVA(0x00011670, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_COVEREDPOWERUP;
    }
    CCoveredPowerup() {}
    CCoveredPowerup(CDynamic* obj);
};

#define LOGIC_TILETRIGGERTRANSITION 1029

class CTileTriggerTransition : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00011730, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILETRIGGERTRANSITION;
    }

    CTileTriggerTransition() {}
    CTileTriggerTransition(CDynamic* obj);

    RVA(0x00011750, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    b32 Init(const char* imageSetName, const char* animationName);
    i32 Idle();
};

#endif // GRUNTZ_GRUNTZ_TILETRIGGER_H
