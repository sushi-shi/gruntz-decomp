#ifndef GRUNTZ_GRUNTZ_FORTRESSLOGIC_H
#define GRUNTZ_GRUNTZ_FORTRESSLOGIC_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Timer.h>
#include <Gruntz/UnsetCoord.h>
#include <Logic/UserLogic.h>

#define LOGIC_GRUNTSTARTINGPOINT 1014

class CGruntStartingPoint : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    RVA(0x000105b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTSTARTINGPOINT;
    }
    RVA(0x000105d0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CGruntStartingPoint() {}
    CGruntStartingPoint(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 Idle();
};

#define LOGIC_GRUNTCREATIONPOINT 1016

class CGruntCreationPoint : public CUserLogic, public CWapX {
public:
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000106e0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTCREATIONPOINT;
    }

public:
    CGruntCreationPoint() {}
    CGruntCreationPoint(CDynamic* obj);

    static void BuildStateMap();

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 Idle();
};

#define LOGIC_WARLORD 1058

class CWarlord : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000107a0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WARLORD;
    }

public:
    CWarlord() {}
    CWarlord(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 Idle();
    i32 Moving();
    i32 Death();
    i32 Panic();
    i32 Joy();
    i32 BattleCry();

    b32 SetPanic();

    b32 SetMoving();
    b32 SetDeath();
    b32 SetJoy();
    b32 SetIdle();
    b32 SetBattleCry();

    CString m_warlordName;

    CAni* m_idleAnims[4];
    CAni* m_battlecryAnims[3];
    CAni* m_animJoy;
    CAni* m_animDeath;
    CAni* m_animMoving;
    CAni* m_animPanic;

    CTimer m_cooldownTimer;
    CTimer m_notifyTimer;
    b32 m_deathStarted;
    i32 m_deathVoice;
};

#define LOGIC_EXITTRIGGER 1015

class CExitTrigger : public CUserLogic, public CWapX {
public:
    CExitTrigger() {}
    CExitTrigger(CDynamic* obj);

    RVA(0x00010870, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_EXITTRIGGER;
    }
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    static void BuildStateMap();
    i32 Idle();

    CWarlord* m_warlordLogic;
    b32 m_active;
};

#define LOGIC_WORMHOLE 1018

// The smarts of a wormhole are its light table, or this for the one of the attributes file.
GZ_ENUM_CONST_BEGIN(WormholeColor)
    WORMHOLE_ENTRANCE_COLOR = -1
GZ_ENUM_CONST_END(WormholeColor)

class CWormhole : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00010930, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WORMHOLE;
    }

public:
    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    CWormhole() {}
    CWormhole(CDynamic* obj);
    i32 Idle();
};

#define LOGIC_SECRETTELEPORTERTRIGGER 1054

class CSecretTeleporterTrigger : public CUserLogic, public CWapX {
public:
    RVA(0x000109f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SECRETTELEPORTERTRIGGER;
    }
    RVA(0x00010a10, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSecretTeleporterTrigger() {}
    CSecretTeleporterTrigger(CDynamic* obj);

    static void BuildStateMap();

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 Idle();
};

#define LOGIC_SECRETLEVELTRIGGER 1068

class CSecretLevelTrigger : public CUserLogic, public CWapX {
public:
    RVA(0x00010b90, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SECRETLEVELTRIGGER;
    }
    RVA(0x00010bb0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    RVA(0x00010b20, 0x4b)
    CSecretLevelTrigger() {}
    CSecretLevelTrigger(CDynamic* obj);
    static void BuildStateMap();
    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 Idle();
};

#define LOGIC_GRUNTPUDDLE 1019

class CGruntPuddle : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00010cc0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTPUDDLE;
    }

public:
    CGruntPuddle() {}
    CGruntPuddle(CDynamic* obj);

    i32 GetPlayerIndex() const {
        return m_playerIndex;
    }

    i32 GetColorIndex() const {
        return m_colorIndex;
    }

    CPoint GetTile() const {
        return m_tile;
    }
    i32 GetTileX() const {
        return m_tile.x;
    }
    i32 GetTileY() const {
        return m_tile.y;
    }
    b32 IsPending() const {
        return m_pending;
    }
    i32 GetGaugePoints() const {
        return m_gaugePoints;
    }

    i32 Wait();
    b32 Init(i32 playerIndex, i32 colorIndex, b32 animatePlacement, i32 gaugePoints);
    i32 Idle();
    void SetBute(char* key);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    CPoint m_tile;
    b32 m_pending;

    b32 m_placed;
    i32 m_gaugePoints;
    i32 m_playerIndex;

    i32 m_colorIndex;
};

b32 IsPuddleAt(i32 tileX, i32 tileY);

GZ_ENUM_BEGIN(TeleporterKind)
    TELEPORTER_NORMAL = 0,
    TELEPORTER_SINGLE_USE = 1,
    TELEPORTER_SECRET = 2
GZ_ENUM_END(TeleporterKind)

#define LOGIC_TELEPORTER 1020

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
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    b32 m_armed;
    CTimer m_openTimer;
    b32 m_closing;
};

#define LOGIC_FORTRESSFLAG 1063

class CFortressFlag : public CUserLogic, public CWapX {
public:
    CFortressFlag() {}
    CFortressFlag(CDynamic* obj);

    static void BuildStateMap();
    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 Idle();

    RVA(0x00010e40, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_FORTRESSFLAG;
    }
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
};

i32 GruntStartingPoint(CDynamic*);
i32 GruntCreationPoint(CDynamic*);
i32 Warlord(CDynamic*);
i32 ExitTrigger(CDynamic*);
i32 Wormhole(CDynamic*);
i32 SecretTeleporterTrigger(CDynamic*);
i32 SecretLevelTrigger(CDynamic*);
i32 GruntPuddle(CDynamic*);
i32 Teleporter(CDynamic*);
i32 FortressFlag(CDynamic*);

#endif // GRUNTZ_GRUNTZ_FORTRESSLOGIC_H
