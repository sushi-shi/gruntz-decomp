#ifndef GRUNTZ_CWARLORD_H
#define GRUNTZ_CWARLORD_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CWarlord : public CUserLogic, public CWapX {
public:
    virtual b32
    SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, CDynamic* object)
        OVERRIDE;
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

    b32 NotifyFortUnderAttack();

    b32 SetMoving();
    b32 ResolveDeathAnimation();
    b32 ResolveJoyAnimation();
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

#endif // GRUNTZ_CWARLORD_H
