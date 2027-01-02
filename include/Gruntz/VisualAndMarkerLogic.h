#ifndef GRUNTZ_GRUNTZ_VISUALANDMARKERLOGIC_H
#define GRUNTZ_GRUNTZ_VISUALANDMARKERLOGIC_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

#define LOGIC_ANICYCLE 1002

class CAniCycle : public CUserLogic, public CWapX {
public:
    CAniCycle() {}
    CAniCycle(CDynamic* obj);

    RVA(0x0000f450, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_ANICYCLE;
    }
    RVA(0x0000f470, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();

    i32 Wait();
};

#define LOGIC_SINGLEFRAMEMESSAGE 1003

class CSingleFrameMessage : public CUserLogic, public CWapX {
public:
    CSingleFrameMessage() {}
    CSingleFrameMessage(CDynamic* obj);

    RVA(0x0000f580, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SINGLEFRAMEMESSAGE;
    }
    RVA(0x0000f5a0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();

    i32 Wait();
};

#define LOGIC_DONOTHING 1004

class CDoNothing : public CUserLogic, public CWapX {
public:
    CDoNothing() {}
    CDoNothing(CDynamic* obj);

    RVA(0x0000f6b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_DONOTHING;
    }
    RVA(0x0000f6d0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_DONOTHINGNORMAL 1005

class CDoNothingNormal : public CUserLogic, public CWapX {
public:
    CDoNothingNormal() {}

    CDoNothingNormal(CDynamic* owner) : CUserLogic(owner), CWapX(owner) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    }
    RVA(0x0000f7e0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_DONOTHINGNORMAL;
    }
    RVA(0x0000f800, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_SIMPLEANIMATION 1006

class CSimpleAnimation : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    RVA(0x0000f910, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SIMPLEANIMATION;
    }
    RVA(0x0000f930, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSimpleAnimation() {}
    CSimpleAnimation(CDynamic* obj);
    i32 Wait();

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
};

#define LOGIC_FRONTCANDY 1007

class CFrontCandy : public CUserLogic, public CWapX {
public:
    CFrontCandy() {}
    CFrontCandy(CDynamic* obj);

    RVA(0x0000fa40, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_FRONTCANDY;
    }
    RVA(0x0000fa60, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_BEHINDCANDY 1008

class CBehindCandy : public CUserLogic, public CWapX {
public:
    CBehindCandy() {}
    CBehindCandy(CDynamic* obj);

    RVA(0x0000fb70, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BEHINDCANDY;
    }
    RVA(0x0000fb90, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_EYECANDY 1009

class CEyeCandy : public CUserLogic, public CWapX {
public:
    CEyeCandy() {}
    CEyeCandy(CDynamic* obj);

    RVA(0x0000fca0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_EYECANDY;
    }
    RVA(0x0000fcc0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_FRONTCANDYANI 1010

class CFrontCandyAni : public CUserLogic, public CWapX {
public:
    RVA(0x0000fdd0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_FRONTCANDYANI;
    }
    RVA(0x0000fdf0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CFrontCandyAni() {}
    CFrontCandyAni(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();
    i32 Wait();
};

#define LOGIC_EYECANDYANI 1012

class CEyeCandyAni : public CUserLogic, public CWapX {
public:
    CEyeCandyAni() {}
    CEyeCandyAni(CDynamic* obj);

    RVA(0x0000ff00, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_EYECANDYANI;
    }
    RVA(0x0000ff20, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();

    i32 Wait();
};

#define LOGIC_BEHINDCANDYANI 1011

class CBehindCandyAni : public CUserLogic, public CWapX {
public:
    CBehindCandyAni() {}
    CBehindCandyAni(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void BuildStateMap();
    i32 Wait();

    RVA(0x00010030, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BEHINDCANDYANI;
    }
    RVA(0x00010050, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_MENUSPARKLE 1013

class CMenuSparkle : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00010160, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_MENUSPARKLE;
    }

public:
    CMenuSparkle() {}
    CMenuSparkle(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 Wait();
};

i32 GameIconFlashEffect(CDynamic*);

#define LOGIC_WAYPOINT 1056

class CWayPoint : public CUserLogic, public CWapX {
public:
    CWayPoint() {}
    CWayPoint(CDynamic* obj);

    RVA(0x00010220, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_WAYPOINT;
    }
    RVA(0x00010240, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_GUARDPOINT 1066

class CGuardPoint : public CUserLogic, public CWapX {
public:
    CGuardPoint() {}
    CGuardPoint(CDynamic* obj);

    RVA(0x00010350, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GUARDPOINT;
    }
    RVA(0x00010370, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
};

#define LOGIC_SINGLEANIMATION 1057

class CSingleAnimation : public CUserLogic, public CWapX {
public:
    RVA(0x00010480, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_SINGLEANIMATION;
    }
    RVA(0x000104a0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSingleAnimation() {}
    CSingleAnimation(CDynamic* obj);
    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;
    static void BuildStateMap();

    i32 Idle();
};

i32 AniCycle(CDynamic*);
i32 SingleFrameMessage(CDynamic*);
i32 DoNothing(CDynamic*);
i32 DoNothingNormal(CDynamic*);
i32 SimpleAnimation(CDynamic*);
i32 FrontCandy(CDynamic*);
i32 BehindCandy(CDynamic*);
i32 EyeCandy(CDynamic*);
i32 FrontCandyAni(CDynamic*);
i32 EyeCandyAni(CDynamic*);
i32 BehindCandyAni(CDynamic*);
i32 MenuSparkle(CDynamic*);
i32 WayPoint(CDynamic*);
i32 GuardPoint(CDynamic*);
i32 SingleAnimation(CDynamic*);

#endif // GRUNTZ_GRUNTZ_VISUALANDMARKERLOGIC_H
