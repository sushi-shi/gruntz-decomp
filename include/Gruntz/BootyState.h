#ifndef GRUNTZ_GRUNTZ_BOOTYSTATE_H
#define GRUNTZ_GRUNTZ_BOOTYSTATE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BootySeqPhase.h>
#include <Gruntz/BootyStatRow.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/State.h>
#include <Gruntz/WarpLetter.h>
#include <Ints.h>

GZ_ENUM_FORWARD(GruntDirection);

class CSprite;

extern RECT g_bootyStatValueRects[8];

class CBootyState : public CState {
public:
    CBootyState() {
        m_completionHintHandled = false;
        m_sequencePhase = BOOTYSEQ_WARP_CUE;
        m_statRowIndex = 0;
        m_warpLetterIndex = 0;
        m_letterRevealStarted = false;
        m_missingLetterSoundStarted = false;
        m_skipAnimations = false;
        m_completionHintVisible = false;
        m_completionTitleVisible = false;
        m_showAreaSummary = false;
        m_showCampaignSecret = false;
        for (i32 t = 0; t < 4; t++) {
            m_warpStonePieceSprites[t] = NULL;
        }
        for (i32 i = 0; i < 8; i++) {
            m_readyFlags[i] = 0;
            m_statLabelVisible[i] = 0;
        }
    }

    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008d440, 0x55)
    virtual ~CBootyState() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;
    RVA(0x0008d3f0, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_BOOTY;
    }
    virtual i32 OnUpdate() OVERRIDE;
    virtual i32 OnRebuild() OVERRIDE;
    virtual i32 OnPaint() OVERRIDE;
    virtual i32 OnRestore() OVERRIDE;
    virtual i32 OnEnter(i32 previousState) OVERRIDE;
    virtual i32 OnExit(i32 nextState) OVERRIDE;
    virtual i32 OnKeyDown(i32, long) OVERRIDE;
    virtual i32 OnLButtonDown(u16, i32, i32) OVERRIDE;
    virtual i32 OnRButtonDown(u16, i32, i32) OVERRIDE;

    i32 HandleContinueInput();
    i32 ShowSecretBonusMessage();
    void UpdateText();
    i32 InitWarp();
    i32 UpdateWarp();

    i32 InitScores();
    i32 UpdateScores();
    void FormatStatValue(CString* buf, BootyStatRow sel);

    i32 InitWarpstonez();

    i32 UpdateWarpstonez();
    void UpdateRunningGruntz();
    i32 InitRunningGruntz();
    i32 InitPerfect();

    i32 UpdatePerfect();

    void PickGruntSprintStartPosition(GruntDirection direction, i32* outX, i32* outY);

    b32 m_skipAnimations;
    b32 m_completionHintHandled;
    BootySeqPhase m_sequencePhase;

    CTimer m_frameTiming;
    b32 m_showAreaSummary;
    b32 m_showCampaignSecret;

    i32 m_warpStonePieceIndex;
    i32 m_pieceOrbitRadius;
    i32 m_pieceOrbitAngle;
    i32 m_pieceOrbitX;
    i32 m_pieceOrbitY;
    CSprite* m_warpStonePieceSprites[4];

    CSprite* m_warpStoneGlitterSprite;
    b32 m_completionTitleVisible;

    CSprite* m_sprintSprites[8];

    CSprite* m_bombSprites[8];
    CSprite* m_goKartSprites[8];
    CSprite* m_explosionSprites[8];

    i32 m_readyFlags[8];
    i32 m_statLabelVisible[8];
    i32 m_statRowIndex;
    CSprite* m_letterPlaceholderSprites[4];
    CSprite* m_letterRevealSprites[WARPLETTER_COUNT];
    i32 m_warpLetterIndex;
    b32 m_letterRevealStarted;
    b32 m_missingLetterSoundStarted;
    b32 m_completionHintVisible;

    CSprite* m_bootyPerfectSprite;

    CSprite* m_statIcons[8];
};

class CMultiBootyState : public CState {
public:
    CMultiBootyState() {
        m_reserved1b4 = 0;
        m_sequenceState = BOOTYSEQ_WARP_CUE;
    }

    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008d510, 0x55)
    virtual ~CMultiBootyState() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;
    RVA(0x0008d4c0, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_MULTIBOOTY;
    }
    virtual i32 OnUpdate() OVERRIDE;
    virtual i32 OnRebuild() OVERRIDE;
    virtual i32 OnPaint() OVERRIDE;
    virtual i32 OnRestore() OVERRIDE;
    virtual i32 OnEnter(i32 previousState) OVERRIDE;
    virtual i32 OnExit(i32 nextState) OVERRIDE;
    virtual i32 OnKeyDown(i32, long) OVERRIDE;
    virtual i32 OnLButtonDown(u16, i32, i32) OVERRIDE;
    virtual i32 OnRButtonDown(u16, i32, i32) OVERRIDE;

    void DrawBattleStats();

    i32 GetWinningPlayerIndex();

    void BuildPickupIconKey(CString* imageSetName, i32 pickupType);

    CString GetWarlordName(i32 id);

    i32 HandleContinueInput();

    // @identity-TODO: construction and activation zero this word; no semantic read.
    i32 m_reserved1b4;
    BootySeqPhase m_sequenceState;
    CSprite* m_puddleSprites[4];
    CSprite* m_gruntSprites[4];
    CSprite* m_toolIcons[4];
    CSprite* m_toyIcons[4];
    CSprite* m_timedPowerupIcons[4];
    CSprite* m_curseIcons[4];
    CSprite* m_tabSprites[4];
    CSprite* m_flagSprites[4];
    CSprite* m_winnerWarlordSprite;
    CSprite* m_winnerFortSprite;
};

#endif // GRUNTZ_GRUNTZ_BOOTYSTATE_H
