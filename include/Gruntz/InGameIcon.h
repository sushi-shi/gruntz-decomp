#ifndef GRUNTZ_GRUNTZ_CINGAMEICON_H
#define GRUNTZ_GRUNTZ_CINGAMEICON_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/LogicFnTable.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/UserLogic.h>

class CSound;

GZ_ENUM_BEGIN(InGameIconGlitter)
    ICON_GLITTER_NONE = 0,
    ICON_GLITTER_CURSE_GREEN = 1,
    ICON_GLITTER_POWERUP_RED = 2
GZ_ENUM_END(InGameIconGlitter)

GZ_ENUM_BEGIN(InGameTextVisibility)
    INGAME_TEXT_ALWAYS = 0,
    INGAME_TEXT_EASY_ONLY = 1,
    INGAME_TEXT_NORMAL_ONLY = 2
GZ_ENUM_END(InGameTextVisibility)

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

    PickupType GetPickupType() const {
        return static_cast<PickupType>(m_object->GetSmarts());
    }

    PickupType GetToyType() const {
        return static_cast<PickupType>(m_object->GetPoints());
    }

    i32 GetPlayerIndex() const {
        return m_object->GetScore();
    }

    void SetPlayerIndex(i32 playerIndex) {
        m_object->SetScore(playerIndex);
    }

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

#endif // GRUNTZ_GRUNTZ_CINGAMEICON_H
