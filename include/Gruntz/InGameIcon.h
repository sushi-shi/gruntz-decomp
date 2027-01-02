#ifndef GRUNTZ_GRUNTZ_INGAMEICON_H
#define GRUNTZ_GRUNTZ_INGAMEICON_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/Timer.h>
#include <Logic/UserLogic.h>
#include <Wap/SoundState.h>

class CSound;

i32 ToyPeek(CDynamic*);
i32 InGameIcon(CDynamic*);
i32 InGameText(CDynamic*);

#define LOGIC_TOYPEEK 1064

class CToyPeek : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    RVA(0x00011bf0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TOYPEEK;
    }

    virtual void ProcessState(u32 id) OVERRIDE;

public:
    CToyPeek() {}
    CToyPeek(CDynamic* obj);

    i32 Idle();

    CTimer m_countdownTiming;
};

#define LOGIC_INGAMEICON 1031

class CInGameIcon : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00011cb0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_INGAMEICON;
    }

    CInGameIcon() {}
    CInGameIcon(CDynamic* obj);

    void SetPickupSoundCue(const char* soundKey);

    b32 SetColor();
    virtual void ProcessState(u32 id) OVERRIDE;

    i32 Idle();
    b32 GiveToGrunt(i32 playerIndex, i32 unitIndex);
    inline void PlayPickupSound();
    i32 WaitingToRespawn();

    CSound* m_pickupSoundCue;
    CTimer m_respawnTimer;
    CTimer m_colorCycleTimer;
    CSprite* m_glitterSprite;
};

#define LOGIC_INGAMETEXT 1032

class CInGameText : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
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

#endif // GRUNTZ_GRUNTZ_INGAMEICON_H
