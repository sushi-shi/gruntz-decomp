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

GZ_ENUM_CONST_BEGIN(BootyCheatConstants)
    BOOTY_CHEATS_PER_AREA = 3,
    BOOTY_CHEAT_GAME_PERFECT = 24,
    BOOTY_CHEAT_COUNT = 25,
    CHEAT_CODE_SHIFT = 61
GZ_ENUM_CONST_END(BootyCheatConstants)

GZ_ENUM_CONST_BEGIN(BootyScreenConstants)
    BOOTY_FRAME_MS = 33,
    PERFECT_MARGIN_PX = 130,
    WARPLETTER_Y = 220,
    WARPLETTER_START_Y = 500
GZ_ENUM_CONST_END(BootyScreenConstants)

struct BootyCheatInfo {
    char m_encodedCode[32];
    char m_description[128];
};

GZ_ENUM_FORWARD_SPLIT(PickupType, i8);

class CSprite;

class CBootyState : public CState {
public:
    CBootyState() {
        m_completionHintHandled = false;
        m_sequencePhase = BOOTYSEQ_START;
        m_scoreIndex = 0;
        m_warpLetterIndex = 0;
        m_letterPickupStarted = false;
        m_missingLetterSoundStarted = false;
        m_skipAnimations = false;
        m_completionHintVisible = false;
        m_completionTitleVisible = false;
        m_showAreaSummary = false;
        m_showCampaignSecret = false;
        for (i32 t = 0; t < 4; t++) {
            m_warpStonePieceSprites[t] = NULL;
        }
        for (i32 i = 0; i < IDX(BOOTYSTAT_COUNT); i++) {
            m_scoreValueVisible[i] = false;
            m_scoreLabelVisible[i] = false;
        }
    }

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008d440, 0x55)
    virtual ~CBootyState() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;
    RVA(0x0008d3f0, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_BOOTY;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual b32 OnRebuild() OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 OnRestore() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32, long) OVERRIDE;
    virtual b32 OnLButtonDown(u16, i32, i32) OVERRIDE;
    virtual b32 OnRButtonDown(u16, i32, i32) OVERRIDE;

    b32 HandleContinueInput();
    b32 ShowSecretz();
    void UpdateText();
    b32 InitWarp();
    b32 UpdateWarp();

    b32 InitScores();
    b32 UpdateScores();
    void FormatStatValue(CString* text, BootyStatRow row);

    b32 InitWarpstonez();

    b32 UpdateWarpstonez();
    b32 UpdateRunningGruntz();
    b32 InitRunningGruntz();
    b32 InitPerfect();

    b32 UpdatePerfect();

private:
    void GetRandomStartPoint(i32 direction, i32* x, i32* y);

public:
    b32 m_skipAnimations;
    b32 m_completionHintHandled;
    BootySeqPhase m_sequencePhase;

    CTimer m_frameTimer;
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

    CSprite* m_runningGruntSprites[8];

    CSprite* m_bombSprites[IDX(BOOTYSTAT_COUNT)];
    CSprite* m_goKartSprites[IDX(BOOTYSTAT_COUNT)];
    CSprite* m_explosionSprites[IDX(BOOTYSTAT_COUNT)];

    b32 m_scoreValueVisible[IDX(BOOTYSTAT_COUNT)];
    b32 m_scoreLabelVisible[IDX(BOOTYSTAT_COUNT)];
    i32 m_scoreIndex;
    CSprite* m_letterIcons[WARPLETTER_COUNT];
    CSprite* m_letterGruntSprites[WARPLETTER_COUNT];
    i32 m_warpLetterIndex;
    b32 m_letterPickupStarted;
    b32 m_missingLetterSoundStarted;
    b32 m_completionHintVisible;

    CSprite* m_bootyPerfectSprite;

    CSprite* m_scoreIcons[IDX(BOOTYSTAT_COUNT)];
};

class CMultiBootyState : public CState {
public:
    CMultiBootyState() {
        m_reserved1b4 = 0;
        m_sequencePhase = BOOTYSEQ_START;
    }

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    RVA(0x0008d510, 0x55)
    virtual ~CMultiBootyState() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;
    RVA(0x0008d4c0, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_MULTIBOOTY;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual b32 OnRebuild() OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 OnRestore() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;
    virtual b32 OnKeyDown(i32, long) OVERRIDE;
    virtual b32 OnLButtonDown(u16, i32, i32) OVERRIDE;
    virtual b32 OnRButtonDown(u16, i32, i32) OVERRIDE;

    void DrawBattleStats();

    i32 GetWinningPlayerIndex();

    void BuildPickupIconKey(CString* imageSetName, PickupType pickup);

    CString GetWarlord(i32 playerIndex);

    b32 HandleContinueInput();

    // @identity-TODO: construction and activation zero this word; no semantic read.
    i32 m_reserved1b4;
    BootySeqPhase m_sequencePhase;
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
