#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BootyState.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDSurface.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Font/FontSel.h>
#include <Globals.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/BattleStatRow.h>
#include <Gruntz/BootySeqPhase.h>
#include <Gruntz/BootyStatRow.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/DrawText.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LightMgr.h>
#include <Gruntz/MgrAutoScroll.h>
#include <Gruntz/MovieEntryId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/String.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WarlordOwner.h>
#include <Gruntz/WarpLetter.h>
#include <Gruntz/WwdGameReg.h>
#include <Ints.h>
#include <Logic/UserLogic.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/ScreenGeometry.h>
#include <Wwd/AniAdvanceCursor.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/PageMgr.h>
#include <Wwd/PageMgrInline.h>
#include <Wwd/RenderStateInline.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WwdGameObjectFlags.h>

#include <ddraw.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAT(getter, field)                                                                        \
    ((m_showAreaSummary && g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete())                   \
         ? g_pGruntzMgr->GetStatsMgr()->getter()                                                   \
         : g_pGruntzMgr->GetStatsMgr()->field)

static inline CSprite* CreateSimpleAnimationSprite(i32 sortKey) {
    return g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        0,
        0,
        sortKey,
        "SimpleAnimation",
        WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE
    );
}

static inline void DecodeCheatCode(CString* code) {
    for (i32 i = 0; i < code->GetLength(); i++) {
        code->SetAt(i, static_cast<char>((*code)[i] - CHEAT_CODE_SHIFT));
    }
}

static inline void GetWarpLetterName(CString* letter, i32 index) {
    switch (static_cast<WarpLetter>(index)) {
        case WARPLETTER_W:
            *letter = "W";
            break;
        case WARPLETTER_A:
            *letter = "A";
            break;
        case WARPLETTER_R:
            *letter = "R";
            break;
        case WARPLETTER_P:
            *letter = "P";
            break;
    }
}

DATA(0x001e8fe8)
const POINT s_warpStonePos[16] = {
    {472, 101},
    {525, 98},
    {474, 146},
    {525, 144},
    {127, 170},
    {215, 262},
    {301, 345},
    {386, 427},
    {127, 170},
    {215, 262},
    {301, 345},
    {386, 427},
    {127, 170},
    {215, 262},
    {301, 345},
    {386, 427},
};

DATA(0x001e9068)
const i32 s_warpLetterX[WARPLETTER_COUNT] = {420, 475, 530, 585};
DATA(0x001e9078)
const POINT s_cursePos[PLAYER_SLOT_COUNT] = {{190, 437}, {306, 437}, {422, 437}, {538, 437}};
DATA(0x001e9098)
const POINT s_powerupPos[PLAYER_SLOT_COUNT] = {{190, 394}, {306, 394}, {422, 394}, {538, 394}};
DATA(0x001e90b8)
const POINT s_toyPos[PLAYER_SLOT_COUNT] = {{190, 351}, {306, 351}, {422, 351}, {538, 351}};
DATA(0x001e90d8)
const POINT s_toolPos[PLAYER_SLOT_COUNT] = {{190, 308}, {306, 308}, {422, 308}, {538, 308}};
DATA(0x001e90f8)
const POINT s_gruntPos[PLAYER_SLOT_COUNT] = {{190, 265}, {306, 265}, {422, 265}, {538, 265}};
DATA(0x001e9118)
const POINT s_puddlePos[PLAYER_SLOT_COUNT] = {{190, 222}, {306, 222}, {422, 222}, {538, 222}};
DATA(0x001e9138)
const POINT s_flagPos[PLAYER_SLOT_COUNT] = {{218, 180}, {334, 180}, {450, 180}, {566, 180}};
DATA(0x001e9158)
const POINT s_tabPos[PLAYER_SLOT_COUNT] = {{218, 138}, {334, 138}, {450, 138}, {566, 138}};
DATA(0x001e9178)
const RECT s_curseCountRects[PLAYER_SLOT_COUNT] =
    {{200, 415, 284, 465}, {316, 415, 400, 465}, {432, 415, 516, 465}, {548, 415, 632, 465}};
DATA(0x001e91b8)
const RECT s_powerupCountRects[PLAYER_SLOT_COUNT] =
    {{200, 372, 284, 422}, {316, 372, 400, 422}, {432, 372, 516, 422}, {548, 372, 632, 422}};
DATA(0x001e91f8)
const RECT s_toyCountRects[PLAYER_SLOT_COUNT] =
    {{200, 329, 284, 379}, {316, 329, 400, 379}, {432, 329, 516, 379}, {548, 329, 632, 379}};
DATA(0x001e9238)
const RECT s_toolCountRects[PLAYER_SLOT_COUNT] =
    {{200, 286, 284, 336}, {316, 286, 400, 336}, {432, 286, 516, 336}, {548, 286, 632, 336}};
DATA(0x001e9278)
const RECT s_gruntCountRects[PLAYER_SLOT_COUNT] =
    {{200, 243, 284, 293}, {316, 243, 400, 293}, {432, 243, 516, 293}, {548, 243, 632, 293}};
DATA(0x001e92b8)
const RECT s_killCountRects[PLAYER_SLOT_COUNT] =
    {{200, 200, 284, 250}, {316, 200, 400, 250}, {432, 200, 516, 250}, {548, 200, 632, 250}};
DATA(0x001e92f8)
const RECT s_playerNameRects[PLAYER_SLOT_COUNT] =
    {{50, 87, 390, 115}, {166, 87, 506, 115}, {282, 87, 622, 115}, {398, 87, 738, 115}};
DATA(0x001e9338)
const RECT s_battleStatLabelRects[IDX(BATTLEROW_COUNT)] = {
    {45, 155, 175, 215},
    {50, 198, 180, 258},
    {34, 241, 172, 301},
    {55, 284, 172, 344},
    {66, 327, 174, 387},
    {0, 370, 172, 430},
    {38, 413, 172, 473}
};

DATA(0x001e93a8)
const char s_warpLetters[] = "WARP";

DATA(0x0020b838)
static RECT s_scoreLabelRects[IDX(BOOTYSTAT_COUNT)] = {
    {105, 106, 190, 155},
    {26, 149, 182, 199},
    {72, 192, 187, 240},
    {87, 238, 185, 288},
    {94, 281, 185, 332},
    {31, 324, 182, 374},
    {89, 360, 181, 411},
    {59, 400, 180, 449}
};

DATA(0x0020b8b8)
static POINT s_scoreIconPos[IDX(BOOTYSTAT_COUNT)] = {
    {234, 128},
    {236, 174},
    {235, 227},
    {233, 267},
    {233, 303},
    {231, 345},
    {232, 380},
    {233, 424},
};

DATA(0x0020b8f8)
static RECT s_scoreValueRects[IDX(BOOTYSTAT_COUNT)] = {
    {245, 92, 417, 162},
    {245, 135, 417, 205},
    {245, 180, 417, 250},
    {245, 227, 417, 297},
    {245, 266, 417, 340},
    {245, 310, 417, 380},
    {245, 351, 417, 421},
    {245, 392, 417, 462}
};

RVA_DYNINIT(0x00018720, 0xa, s_scoreLabels)
RVA_DYNINIT(0x00018740, 0x79, s_scoreLabels)
RVA_DYNINIT(0x000187e0, 0xe, s_scoreLabels)
RVA_DYNINIT(0x00018800, 0x14, s_scoreLabels)
DATA(0x00229ef8)
static CString s_scoreLabels[IDX(BOOTYSTAT_COUNT)] = {
    "Time:",
    "Survivorz:",
    "Deathz:",
    "Toolz:",
    "Toyz:",
    "Powerupz:",
    "Coinz:",
    "Secretz:",
};

DATA(0x00229f30)
static BootyCheatInfo s_cheatInfo[BOOTY_CHEAT_COUNT];

DATA(0x0022af10)
static b32 s_cheatInfoLoaded = false;

RVA(0x00018830, 0x380)
b32 CBootyState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }

    if (!s_cheatInfoLoaded) {
        CString bootyCheatz("BootyCheatz");
        CString empty("");
        CString key;
        CString text;
        CString desc;
        for (i32 i = 0; i < BOOTY_CHEAT_COUNT; i++) {
            key.Format("A%dC%d", i / BOOTY_CHEATS_PER_AREA + 1, i % BOOTY_CHEATS_PER_AREA + 1);
            i32 id = g_ButeMgr.GetInt(bootyCheatz, key, 1);
            key.Format("Cheat%i", id);
            text = g_ButeMgr.GetString(key, "Text", empty);
            desc = g_ButeMgr.GetString(key, "Desc", empty);
            strcpy(s_cheatInfo[i].m_encodedCode, text);
            strcpy(s_cheatInfo[i].m_description, desc);
        }
        s_cheatInfoLoaded = true;
    }

    m_mgr->DefVideoResolution(false);

    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_BOOTY");
    if (m_stateResources == NULL) {
        return false;
    }
    m_gameResources = m_resourceArchive->GetDirFromPath("GAME");
    if (m_gameResources == NULL) {
        return false;
    }
    m_gruntResources = m_resourceArchive->GetDirFromPath("GRUNTZ");
    if (m_gruntResources == NULL) {
        return false;
    }

    m_world->GetDynamicMgr()->ClearChildren();

    CRezDir* soundz = StateResources()->GetDir("SOUNDZ");
    if (soundz == NULL) {
        return false;
    }
    m_world->GetSoundMgr()->LoadFromTree(soundz, "BOOTY", "_");

    CRezDir* wandSoundz = m_gruntResources->GetDirFromPath("SOUNDZ_WANDGRUNT");
    if (wandSoundz == NULL) {
        return false;
    }
    m_world->GetSoundMgr()->LoadFromTree(wandSoundz, "GRUNTZ_WANDGRUNT", "_");

    CRezDir* imagez = StateResources()->GetDir("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    m_world->GetImageRegistry()->LoadImageSetsFromTree(imagez, "BOOTY", "_");

    while (ShowCursor(false) >= 0) {
    }

    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 64);

    m_completionHintHandled = false;

    if (!InitWarpstonez()) {
        return false;
    }
    if (!InitRunningGruntz()) {
        return false;
    }
    if (!InitScores()) {
        return false;
    }
    if (!InitWarp()) {
        return false;
    }
    if (!InitPerfect()) {
        return false;
    }

    m_frameTimer.Start(BOOTY_FRAME_MS);
    return true;
}

RVA(0x00018c90, 0x72)
void CBootyState::Term() {
    m_world->GetSoundMgr()->StopAllStreams();
    m_world->GetSoundMgr()->RemoveWithPrefix("BOOTY", "_");
    m_world->GetSoundMgr()->RemoveWithPrefix("GRUNTZ_WANDGRUNT", "_");
    m_world->GetImageRegistry()->RemoveWithPrefix("BOOTY", "_");
    m_world->GetImageRegistry()->RemoveWithPrefix("GRUNTZ_GOKARTGRUNT", "_");
    CState::Term();
}

RVA(0x00018d30, 0xcd)
b32 CBootyState::OnEnter(i32 previousState) {
    while (ShowCursor(false) >= 0) {
    }
    if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
        return false;
    }
    m_world->GetPageMgr()->CopyOverlayToBack();
    DissolveFadeIn(80, 1000, 0, true);

    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound(
        "BOOTY_LOOP",
        g_pGruntzMgr->GetSoundVolume(),
        true
    );
    return true;
}

RVA(0x00018e40, 0x81)
b32 CBootyState::OnExit(i32 nextState) {
    CSound* loop = m_world->GetSoundMgr()->GetSound("BOOTY_LOOP");
    if (loop != NULL && loop->IsPlaying()) {
        loop->GetSound()->RampVolumeTo(0, 500, true);
        while (loop->IsPlaying()) {
            m_world->GetSoundMgr()->TickVolumeRamps();
        }
    }
    return true;
}

RVA(0x00018f00, 0x4fb)
b32 CBootyState::ShowSecretz() {
    if (m_showCampaignSecret && g_pGruntzMgr->GetStatsMgr()->IsGamePerfect()) {
        CString title;
        if (!LoadScreen("multi", 0, 0, 0, 0, true)) {
            return false;
        }
        RECT codeRect, descriptionRect, titleRect;
        SetRect(&codeRect, 0, -15, SCREEN_W_PX, 465);
        SetRect(&descriptionRect, 0, 25, SCREEN_W_PX, 505);
        SetRect(&titleRect, 0, 56, SCREEN_W_PX, 120);
        title.Format("The Secret of Secretz:");
        DrawTextToOverlaySurface(
            m_world,
            &title,
            &titleRect,
            IDX(FONTSEL_LARGE),
            true,
            255,
            255,
            0,
            true
        );

        CString code(s_cheatInfo[BOOTY_CHEAT_GAME_PERFECT].m_encodedCode);
        CString description(s_cheatInfo[BOOTY_CHEAT_GAME_PERFECT].m_description);
        DecodeCheatCode(&code);
        DrawTextToOverlaySurface(
            m_world,
            &code,
            &codeRect,
            IDX(FONTSEL_MEDIUM),
            true,
            255,
            255,
            0,
            true
        );
        DrawTextToOverlaySurface(
            m_world,
            &description,
            &descriptionRect,
            IDX(FONTSEL_SMALL),
            true,
            255,
            255,
            0,
            true
        );
        return true;
    } else {
        i32 coinPercent =
            static_cast<i32>(g_pGruntzMgr->GetStatsMgr()->GetAreaCoinPercentage() * 100.0f);
        i32 area = (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() - 1) / QUESTLEVEL_PER_AREA;
        i32 cheatCount =
            (coinPercent >= 100) ? BOOTY_CHEATS_PER_AREA : ((coinPercent >= 50) ? 2 : 1);

        if (!LoadScreen("multi", 0, 0, 0, 0, true)) {
            return false;
        }
        CString title;
        RECT titleRect;
        SetRect(&titleRect, 0, 56, SCREEN_W_PX, 120);
        if (cheatCount == 1) {
            title.Format("Secret Bonus Acquired:");
        } else {
            title.Format("Secret Bonus Acquired:");
        }
        DrawTextToOverlaySurface(
            m_world,
            &title,
            &titleRect,
            IDX(FONTSEL_LARGE),
            true,
            255,
            255,
            0,
            true
        );

        for (i32 cheat = 0; cheat < cheatCount; cheat++) {
            RECT codeRect, descriptionRect;
            if (cheatCount == 1) {
                SetRect(&codeRect, 0, -15, SCREEN_W_PX, 465);
                SetRect(&descriptionRect, 0, 25, SCREEN_W_PX, 505);
            } else if (cheatCount == BOOTY_CHEATS_PER_AREA - 1) {
                if (cheat == 0) {
                    SetRect(&codeRect, 0, -20, SCREEN_W_PX, 460);
                    SetRect(&descriptionRect, 0, 20, SCREEN_W_PX, 500);
                } else {
                    SetRect(&codeRect, 0, 70, SCREEN_W_PX, 550);
                    SetRect(&descriptionRect, 0, 110, SCREEN_W_PX, 590);
                }
            } else {
                if (cheat == 0) {
                    SetRect(&codeRect, 0, -60, SCREEN_W_PX, 420);
                    SetRect(&descriptionRect, 0, -20, SCREEN_W_PX, 460);
                } else if (cheat == 1) {
                    SetRect(&codeRect, 0, 30, SCREEN_W_PX, 510);
                    SetRect(&descriptionRect, 0, 70, SCREEN_W_PX, 550);
                } else {
                    SetRect(&codeRect, 0, 120, SCREEN_W_PX, 590);
                    SetRect(&descriptionRect, 0, 160, SCREEN_W_PX, 630);
                }
            }
            i32 index = area * BOOTY_CHEATS_PER_AREA + cheat;
            CString code(s_cheatInfo[index].m_encodedCode);
            CString description(s_cheatInfo[index].m_description);
            DecodeCheatCode(&code);
            DrawTextToOverlaySurface(
                m_world,
                &code,
                &codeRect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
            DrawTextToOverlaySurface(
                m_world,
                &description,
                &descriptionRect,
                IDX(FONTSEL_SMALL),
                true,
                255,
                255,
                0,
                true
            );
        }
        return true;
    }
}

RVA(0x00019540, 0x12a)
b32 CBootyState::InitWarpstonez() {
    i32 i;
    m_warpStonePieceIndex =
        (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() - 1) % QUESTLEVEL_PER_AREA;
    m_pieceOrbitRadius = 200;
    m_pieceOrbitAngle = 0;
    m_pieceOrbitX = 0;
    m_pieceOrbitY = 0;
    for (i = 0; i < 4; i++) {
        m_warpStonePieceSprites[i] = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            0,
            0,
            (i != m_warpStonePieceIndex) ? 1 : 3,
            "DoNothing",
            WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE
        );
        if (m_warpStonePieceSprites[i] == NULL) {
            return false;
        }
        m_warpStonePieceSprites[i]->SetImageFrameByName(
            "GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE",
            i + 2
        );
        m_warpStonePieceSprites[i]->Hide();
    }
    for (i = 0; i <= m_warpStonePieceIndex; i++) {
        m_warpStonePieceSprites[i]->Show();
    }
    m_warpStoneGlitterSprite = CreateSimpleAnimationSprite(4);
    if (m_warpStoneGlitterSprite == NULL) {
        return false;
    }
    m_warpStoneGlitterSprite->SetImageSetByName("GAME_GLITTERGOLD");
    m_warpStoneGlitterSprite->SetAnimationByName("GAME_CYCLE100", false);
    return true;
}

RVA(0x000196c0, 0x1d3)
b32 CBootyState::UpdateWarpstonez() {
    i32 i;
    if (m_skipAnimations) {
        for (i = 0; i <= m_warpStonePieceIndex; i++) {
            m_warpStonePieceSprites[i]->SetScreenX(s_warpStonePos[i].x);
            m_warpStonePieceSprites[i]->SetScreenY(s_warpStonePos[i].y);
            m_warpStonePieceSprites[i]->SetSortKey(1);
        }
        m_warpStoneGlitterSprite->SetScreenX(s_warpStonePos[m_warpStonePieceIndex].x);
        m_warpStoneGlitterSprite->SetScreenY(s_warpStonePos[m_warpStonePieceIndex].y);
        return true;
    }

    double angle = (m_pieceOrbitAngle + 225.0f) * 0.017453292;
    m_pieceOrbitX =
        static_cast<i32>(sin(angle) * m_pieceOrbitRadius + s_warpStonePos[m_warpStonePieceIndex].x);
    m_pieceOrbitY =
        static_cast<i32>(cos(angle) * m_pieceOrbitRadius + s_warpStonePos[m_warpStonePieceIndex].y);
    m_pieceOrbitAngle += 5;
    double progress = m_pieceOrbitAngle * 0.002;
    m_pieceOrbitRadius = static_cast<i32>(350.0 - progress * 350.0);

    for (i = 0; i < m_warpStonePieceIndex; i++) {
        m_warpStonePieceSprites[i]->SetScreenX(s_warpStonePos[i].x);
        m_warpStonePieceSprites[i]->SetScreenY(s_warpStonePos[i].y);
    }

    m_warpStoneGlitterSprite->SetScreenX(m_pieceOrbitX);
    m_warpStoneGlitterSprite->SetScreenY(m_pieceOrbitY);
    m_warpStonePieceSprites[i]->SetScreenX(m_pieceOrbitX);
    m_warpStonePieceSprites[i]->SetScreenY(m_pieceOrbitY);

    UpdateRunningGruntz();

    if (m_pieceOrbitRadius == 0) {
        m_warpStonePieceSprites[i]->SetSortKey(1);
        return true;
    }
    return false;
}

RVA(0x00019920, 0x1f0)
b32 CBootyState::InitRunningGruntz() {
    CShadeTable* shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), false);
    if (shadeTable == NULL) {
        return false;
    }

    for (i32 i = 0; i < IDX(DIR_RING_COUNT); i++) {
        m_runningGruntSprites[i] = CreateSimpleAnimationSprite(2);
        if (m_runningGruntSprites[i] == NULL) {
            return false;
        }

        CString direction;
        switch (static_cast<GruntDirection>(i + 1)) {
            case DIR_NORTH:
                direction = "NORTH";
                break;
            case DIR_NORTHEAST:
                direction = "NORTHEAST";
                break;
            case DIR_EAST:
                direction = "EAST";
                break;
            case DIR_SOUTHEAST:
                direction = "SOUTHEAST";
                break;
            case DIR_SOUTH:
                direction = "SOUTH";
                break;
            case DIR_SOUTHWEST:
                direction = "SOUTHWEST";
                break;
            case DIR_WEST:
                direction = "WEST";
                break;
            case DIR_NORTHWEST:
                direction = "NORTHWEST";
                break;
        }

        m_runningGruntSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_" + direction + "_WALK");
        m_runningGruntSprites[i]->SetAnimationByName("GAME_GRUNTSPRINT", false);
        m_runningGruntSprites[i]->SetShadeOverride(SHADE_PAL_16, shadeTable);

        i32 x, y;
        GetRandomStartPoint(i + 1, &x, &y);
        m_runningGruntSprites[i]->SetScreenX(x);
        m_runningGruntSprites[i]->SetScreenY(y);
    }
    return true;
}

RVA(0x00019b90, 0xf8)
b32 CBootyState::UpdateRunningGruntz() {
    i32 i;
    if (m_skipAnimations) {
        for (i = 0; i < IDX(DIR_RING_COUNT); i++) {
            m_runningGruntSprites[i]->Hide();
        }
        return true;
    }
    for (i = 0; i < IDX(DIR_RING_COUNT); i++) {
        i32 x = m_runningGruntSprites[i]->m_screenX;
        i32 y = m_runningGruntSprites[i]->m_screenY;
        if (x < 0 || x > SCREEN_W_PX || y < 0 || y > SCREEN_H_PX) {
            m_runningGruntSprites[i]->Hide();
        } else {
            switch (static_cast<GruntDirection>(i + 1)) {
                case DIR_NORTH:
                    y -= 4;
                    break;
                case DIR_NORTHEAST:
                    y -= 4;
                    x += 4;
                    break;
                case DIR_EAST:
                    x += 4;
                    break;
                case DIR_SOUTHEAST:
                    y += 4;
                    x += 4;
                    break;
                case DIR_SOUTH:
                    y += 4;
                    break;
                case DIR_SOUTHWEST:
                    y += 4;
                    x -= 4;
                    break;
                case DIR_WEST:
                    x -= 4;
                    break;
                case DIR_NORTHWEST:
                    y -= 4;
                    x -= 4;
                    break;
            }
            m_runningGruntSprites[i]->SetScreenX(x);
            m_runningGruntSprites[i]->SetScreenY(y);
        }
    }
    return true;
}

RVA(0x00019cd0, 0x200)
void CBootyState::GetRandomStartPoint(i32 direction, i32* x, i32* y) {
    if (x == NULL || y == NULL) {
        return;
    }
    switch (static_cast<GruntDirection>(direction)) {
        case DIR_NORTH:
            *x = g_pGruntzMgr->GetRandomNumber(0, SCREEN_W_PX);
            *y = SCREEN_H_PX;
            return;
        case DIR_SOUTH:
            *x = g_pGruntzMgr->GetRandomNumber(0, SCREEN_W_PX);
            *y = 0;
            return;
        case DIR_EAST:
            *x = 0;
            *y = g_pGruntzMgr->GetRandomNumber(0, SCREEN_H_PX);
            return;
        case DIR_WEST:
            *x = SCREEN_W_PX;
            *y = g_pGruntzMgr->GetRandomNumber(0, SCREEN_H_PX);
            return;
        case DIR_NORTHEAST:
            if (g_pGruntzMgr->GetRandomNumber(0, 1)) {
                *x = 0;
                *y = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_H_PX) + SCREEN_HALF_H_PX;
                return;
            }
            *x = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_W_PX);
            *y = SCREEN_H_PX;
            return;
        case DIR_NORTHWEST:
            if (g_pGruntzMgr->GetRandomNumber(0, 1)) {
                *x = SCREEN_W_PX;
                *y = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_H_PX) + SCREEN_HALF_H_PX;
                return;
            }
            *x = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_W_PX) + SCREEN_HALF_W_PX;
            *y = SCREEN_H_PX;
            return;
        case DIR_SOUTHEAST:
            if (g_pGruntzMgr->GetRandomNumber(0, 1)) {
                *x = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_W_PX);
                *y = 0;
                return;
            }
            *x = 0;
            *y = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_H_PX);
            return;
        case DIR_SOUTHWEST:
            if (g_pGruntzMgr->GetRandomNumber(0, 1)) {
                *x = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_W_PX) + SCREEN_HALF_W_PX;
                *y = 0;
                return;
            }
            *x = SCREEN_W_PX;
            *y = g_pGruntzMgr->GetRandomNumber(0, SCREEN_HALF_H_PX);
            return;
    }
}

RVA(0x0001a040, 0x55e)
b32 CBootyState::InitScores() {
    CShadeTable* shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), false);
    if (shadeTable == NULL) {
        return false;
    }
    CShadeTable* toyShadeTable =
        g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), true);

    CRezDir* goKartImagez = m_gruntResources->GetDirFromPath("IMAGEZ_GOKARTGRUNT");
    if (goKartImagez == NULL) {
        return false;
    }
    m_world->GetImageRegistry()->LoadImageSetsFromTree(goKartImagez, "GRUNTZ_GOKARTGRUNT", "_");

    m_scoreIcons[IDX(BOOTYSTAT_TIME)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_TIME)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_TIME)]->SetImageSetByName("GAME_INGAMEICONZ_POWERUPZ_STOPWATCH");
    m_scoreIcons[IDX(BOOTYSTAT_TIME)]->SetAnimationByName("GAME_CYCLE100", false);
    m_scoreIcons[IDX(BOOTYSTAT_TIME)]->Hide();

    m_scoreIcons[IDX(BOOTYSTAT_SECRETZ)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_SECRETZ)] == NULL) {
        return false;
    }
    CLightMgr* lightMgr = g_pGruntzMgr->GetLightMgr();
    CShadeTable* secretShadeTable =
        lightMgr->GetShadeTable(g_ButeMgr.GetInt("Wormhole", "SecretColor", LMCT_RED));
    m_scoreIcons[IDX(BOOTYSTAT_SECRETZ)]->SetImageSetByName("GAME_WORMHOLE");
    m_scoreIcons[IDX(BOOTYSTAT_SECRETZ)]->SetAnimationByName("GAME_TELEPORTER", false);
    m_scoreIcons[IDX(BOOTYSTAT_SECRETZ)]->Hide();
    m_scoreIcons[IDX(BOOTYSTAT_SECRETZ)]->SetShadeOverride(SHADE_DST_BY_SRC_16, secretShadeTable);

    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->SetImageSetByName("GRUNTZ_EXITZ");
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->SetAnimationByName("GAME_GRUNTFLEX", false);
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->SetShadeOverride(SHADE_PAL_16, shadeTable);
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->Hide();

    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->SetImageSetByName("GRUNTZ_NORMALGRUNT_DEATH");
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->SetAnimationByName("GAME_GRUNTTWITCH", false);
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->SetShadeOverride(SHADE_PAL_16, shadeTable);
    m_scoreIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->Hide();

    m_scoreIcons[IDX(BOOTYSTAT_TOOLZ)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_TOOLZ)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_TOOLZ)]->SetImageSetByName("GAME_INGAMEICONZ_TOOLZ_GAUNTLETZ");
    m_scoreIcons[IDX(BOOTYSTAT_TOOLZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_scoreIcons[IDX(BOOTYSTAT_TOOLZ)]->SetShadeOverride(SHADE_PAL_16, shadeTable);
    m_scoreIcons[IDX(BOOTYSTAT_TOOLZ)]->Hide();

    m_scoreIcons[IDX(BOOTYSTAT_TOYZ)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_TOYZ)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_TOYZ)]->SetImageSetByName("GAME_INGAMEICONZ_TOYZ_BEACHBALLZ");
    m_scoreIcons[IDX(BOOTYSTAT_TOYZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_scoreIcons[IDX(BOOTYSTAT_TOYZ)]->SetShadeOverride(SHADE_PAL_16, shadeTable);
    m_scoreIcons[IDX(BOOTYSTAT_TOYZ)]->Hide();

    m_scoreIcons[IDX(BOOTYSTAT_POWERUPZ)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_POWERUPZ)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_POWERUPZ)]->SetImageSetByName("GAME_INGAMEICONZ_POWERUPZ_ROIDZ");
    m_scoreIcons[IDX(BOOTYSTAT_POWERUPZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_scoreIcons[IDX(BOOTYSTAT_POWERUPZ)]->SetShadeOverride(SHADE_PAL_16, shadeTable);
    m_scoreIcons[IDX(BOOTYSTAT_POWERUPZ)]->Hide();

    m_scoreIcons[IDX(BOOTYSTAT_COINZ)] = CreateSimpleAnimationSprite(0);
    if (m_scoreIcons[IDX(BOOTYSTAT_COINZ)] == NULL) {
        return false;
    }
    m_scoreIcons[IDX(BOOTYSTAT_COINZ)]->SetImageSetByName("GAME_INGAMEICONZ_POWERUPZ_COIN");
    m_scoreIcons[IDX(BOOTYSTAT_COINZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_scoreIcons[IDX(BOOTYSTAT_COINZ)]->SetShadeOverride(SHADE_PAL_16, shadeTable);
    m_scoreIcons[IDX(BOOTYSTAT_COINZ)]->Hide();

    for (i32 i = 0; i < IDX(BOOTYSTAT_COUNT); i++) {
        m_bombSprites[i] = CreateSimpleAnimationSprite(2);
        if (m_bombSprites[i] == NULL) {
            return false;
        }
        m_bombSprites[i]->SetImageSetByName("GRUNTZ_BOMBGRUNT_WEST_ITEM");
        m_bombSprites[i]->SetAnimationByName("GAME_GRUNTBOMBSPRINT", false);
        m_bombSprites[i]->SetShadeOverride(SHADE_PAL_16, shadeTable);
        m_bombSprites[i]->SetScreenX(SCREEN_W_PX + 70);
        m_bombSprites[i]->SetScreenY((s_scoreValueRects[i].top + s_scoreValueRects[i].bottom) / 2);
        m_bombSprites[i]->Hide();

        m_explosionSprites[i] = CreateSimpleAnimationSprite(2);
        if (m_explosionSprites[i] == NULL) {
            return false;
        }
        m_explosionSprites[i]->SetImageSetByName("GAME_EXPLOSION");
        m_explosionSprites[i]->Hide();

        m_goKartSprites[i] = CreateSimpleAnimationSprite(2);
        if (m_goKartSprites[i] == NULL) {
            return false;
        }
        m_goKartSprites[i]->SetImageSetByName("GRUNTZ_GOKARTGRUNT_EAST");
        m_goKartSprites[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_goKartSprites[i]->SetShadeOverride(SHADE_PAL_16, toyShadeTable);
        m_goKartSprites[i]->SetScreenX(-70);
        m_goKartSprites[i]->SetScreenY(
            (s_scoreValueRects[i].top + s_scoreValueRects[i].bottom) / 2
        );
        m_goKartSprites[i]->Hide();
    }
    return true;
}

RVA(0x0001a700, 0x6b6)
b32 CBootyState::UpdateScores() {
    i32 i;
    if (m_skipAnimations) {
        if (m_scoreIndex == IDX(BOOTYSTAT_COUNT)) {
            for (i = 0; i < IDX(BOOTYSTAT_COUNT); i++) {
                if (m_explosionSprites[i]->GetAnimationCursor().IsComplete()) {
                    m_explosionSprites[i]->Hide();
                }
            }
            return true;
        }

        b32 explosionHeard = false;
        for (i = 0; i < IDX(BOOTYSTAT_COUNT); i++) {
            m_bombSprites[i]->Hide();
            m_goKartSprites[i]->Hide();
            m_scoreIcons[i]->Show();
            m_scoreIcons[i]->SetScreenX(s_scoreIconPos[i].x);
            m_scoreIcons[i]->SetScreenY(s_scoreIconPos[i].y);

            CRect rect(s_scoreLabelRects[i]);
            CString text = s_scoreLabels[i];
            m_scoreLabelVisible[i] = true;
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
            rect = s_scoreValueRects[i];
            FormatStatValue(&text, static_cast<BootyStatRow>(i));
            m_scoreValueVisible[i] = true;
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
            if (i < m_scoreIndex) {
                continue;
            }
            if (i != m_scoreIndex
                || m_explosionSprites[i]->GetAnimationCursor().GetAnimation() == NULL) {
                m_explosionSprites[i]->Show();
                m_explosionSprites[i]->SetAnimationByName("GAME_EXPLOSION1", false);
                m_explosionSprites[i]->SetScreenX(
                    (s_scoreValueRects[i].left + s_scoreValueRects[i].right) / 2
                );
                m_explosionSprites[i]->SetScreenY(
                    (s_scoreValueRects[i].top + s_scoreValueRects[i].bottom) / 2 - 16
                );
                if (!explosionHeard) {
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_EXPLOSION1");
                    explosionHeard = true;
                }
            }
        }
        m_scoreIndex = IDX(BOOTYSTAT_COUNT);
        return true;
    }

    if (m_scoreIndex < IDX(BOOTYSTAT_COUNT)) {
        if (m_scoreIndex == 0 && (m_bombSprites[0]->IsHidden() || m_goKartSprites[0]->IsHidden())) {
            m_bombSprites[0]->Show();
            m_goKartSprites[0]->Show();
        }
        m_bombSprites[m_scoreIndex]->SetScreenX(m_bombSprites[m_scoreIndex]->GetScreenX() - 10);
        i32 goKartX = m_goKartSprites[m_scoreIndex]->m_screenX + 10;
        m_goKartSprites[m_scoreIndex]->m_screenX = goKartX;

        if (!m_scoreLabelVisible[m_scoreIndex]
            && goKartX
                   >= (s_scoreLabelRects[m_scoreIndex].right + s_scoreLabelRects[m_scoreIndex].left)
                          / 2) {
            m_scoreLabelVisible[m_scoreIndex] = true;
            CRect rect(s_scoreLabelRects[m_scoreIndex]);
            CString text = s_scoreLabels[m_scoreIndex];
            m_scoreLabelVisible[m_scoreIndex] = true;
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
        }
        if (!m_scoreValueVisible[m_scoreIndex] && goKartX >= s_scoreIconPos[m_scoreIndex].x) {
            m_scoreValueVisible[m_scoreIndex] = true;
            m_scoreIcons[m_scoreIndex]->Show();
            m_scoreIcons[m_scoreIndex]->SetScreenX(s_scoreIconPos[m_scoreIndex].x);
            m_scoreIcons[m_scoreIndex]->SetScreenY(s_scoreIconPos[m_scoreIndex].y);
        }
    }

    for (i = 0; i < m_scoreIndex; i++) {
        if (m_explosionSprites[i]->GetAnimationCursor().IsComplete()) {
            m_explosionSprites[i]->Hide();
        }
    }

    for (i = m_scoreIndex; i < IDX(BOOTYSTAT_COUNT); i++) {
        if (m_goKartSprites[i]->GetScreenX() >= m_bombSprites[i]->GetScreenX()) {
            CString text;
            CRect rect(s_scoreValueRects[i]);
            FormatStatValue(&text, static_cast<BootyStatRow>(i));
            m_scoreValueVisible[i] = true;
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
            m_explosionSprites[i]->Show();
            m_explosionSprites[i]->SetAnimationByName("GAME_EXPLOSION1", false);
            m_explosionSprites[i]->SetScreenX(
                (s_scoreValueRects[i].left + s_scoreValueRects[i].right) / 2
            );
            m_explosionSprites[i]->SetScreenY(
                (s_scoreValueRects[i].top + s_scoreValueRects[i].bottom) / 2 - 16
            );
            m_bombSprites[i]->Hide();
            m_goKartSprites[i]->Hide();
            m_scoreIndex++;
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_EXPLOSION1");
            if (m_scoreIndex >= IDX(BOOTYSTAT_COUNT)) {
                return true;
            }
            m_bombSprites[m_scoreIndex]->Show();
            m_goKartSprites[m_scoreIndex]->Show();
        }
    }
    return false;
}

RVA(0x0001af70, 0x3e0)
void CBootyState::FormatStatValue(CString* text, BootyStatRow row) {
    switch (row) {
        case BOOTYSTAT_TIME: {
            u32 seconds = STAT(GetCompletionTimeArea, m_elapsedTimeMs) / MILLIS_PER_SECOND;
            text->Format("%d:%2.2d", seconds / 60, seconds % 60);
            return;
        }
        case BOOTYSTAT_GRUNTZ_EXITED:
            text->Format("%d", STAT(SumGruntzExitedForCurrentArea, m_gruntzExited));
            return;
        case BOOTYSTAT_GRUNTZ_LOST:
            text->Format("%d", STAT(GetDeathzArea, m_gruntzLost));
            return;
        case BOOTYSTAT_TOOLZ:
            text->Format(
                "%d of %d",
                Min(STAT(GetToolzArea, m_toolzCollected),
                    STAT(GetPossibleToolzArea, m_toolzAvailable)),
                STAT(GetPossibleToolzArea, m_toolzAvailable)
            );
            return;
        case BOOTYSTAT_TOYZ:
            text->Format(
                "%d of %d",
                Min(STAT(GetToyzArea, m_toyzCollected), STAT(GetPossibleToyzArea, m_toyzAvailable)),
                STAT(GetPossibleToyzArea, m_toyzAvailable)
            );
            return;
        case BOOTYSTAT_POWERUPZ:
            text->Format(
                "%d of %d",
                Min(STAT(GetPowerupzArea, m_powerupzCollected),
                    STAT(GetPossiblePowerupzArea, m_powerupzAvailable)),
                STAT(GetPossiblePowerupzArea, m_powerupzAvailable)
            );
            return;
        case BOOTYSTAT_COINZ:
            text->Format(
                "%d of %d",
                Min(STAT(GetCoinzArea, m_coinsCollected),
                    STAT(GetPossibleCoinzArea, m_coinsAvailable)),
                STAT(GetPossibleCoinzArea, m_coinsAvailable)
            );
            return;
        case BOOTYSTAT_SECRETZ:
            text->Format(
                "%d of %d",
                Min(STAT(GetSecretzArea, m_secretsFound),
                    STAT(GetPossibleSecretzArea, m_secretsAvailable)),
                STAT(GetPossibleSecretzArea, m_secretsAvailable)
            );
            return;
        default:
            *text = "???";
            return;
    }
}

RVA(0x0001b450, 0x1ac)
b32 CBootyState::InitWarp() {
    if (g_pGruntzMgr->GetStatsMgr()->IsCustomLevel()) {
        return true;
    }
    if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() > IDX(QUESTLEVEL_AREA_LAST)) {
        return true;
    }
    CShadeTable* shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), false);
    if (shadeTable == NULL) {
        return false;
    }
    for (i32 i = 0; i < WARPLETTER_COUNT; i++) {
        m_letterGruntSprites[i] = CreateSimpleAnimationSprite(1);
        if (m_letterGruntSprites[i] == NULL) {
            return false;
        }
        m_letterGruntSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_NORTH_WALK");
        m_letterGruntSprites[i]->SetAnimationByName("GRUNTZ_NORMALGRUNT_WALK", false);
        m_letterGruntSprites[i]->Hide();
        m_letterGruntSprites[i]->SetShadeOverride(SHADE_PAL_16, shadeTable);

        m_letterIcons[i] = CreateSimpleAnimationSprite(1);
        if (m_letterIcons[i] == NULL) {
            return false;
        }
        RVA_DYNINIT(0x0001b670, 0xa, s_imageSetName)
        DATA(0x0022af0c)
        static CString s_imageSetName;
        const char* prefix =
            (i < (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() - 1) % QUESTLEVEL_PER_AREA + 1)
                ? "GAME_INGAMEICONZ_"
                : "BOOTY_DIM";
        s_imageSetName.Format("%sSECRET%c", prefix, s_warpLetters[i]);
        m_letterIcons[i]->SetImageSetByName(s_imageSetName);
        m_letterIcons[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_letterIcons[i]->SetScreenX(s_warpLetterX[i] + 250);
        m_letterIcons[i]->SetScreenY(WARPLETTER_Y);
    }
    return true;
}

// @early-stop
RVA(0x0001b690, 0x7e0)
b32 CBootyState::UpdateWarp() {
    if (g_pGruntzMgr->GetStatsMgr()->IsCustomLevel()) {
        return true;
    }
    if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() > IDX(QUESTLEVEL_AREA_LAST)) {
        return true;
    }
    if (m_warpLetterIndex >= WARPLETTER_COUNT) {
        return true;
    }

    if (m_skipAnimations) {
        if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() < IDX(QUESTLEVEL_AREA_LAST)) {
            for (i32 i = 0; i < WARPLETTER_COUNT; i++) {
                if (i
                    <= (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() - 1) % QUESTLEVEL_PER_AREA) {
                    m_letterIcons[i]->Hide();
                    m_letterGruntSprites[i]->SetScreenX(s_warpLetterX[i]);
                    m_letterGruntSprites[i]->SetScreenY(WARPLETTER_Y);
                    m_letterGruntSprites[i]->Show();
                    if (!g_pGruntzMgr->GetStatsMgr()->GotWarpLetter(i)) {
                        m_letterGruntSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_SOUTH_IDLE");
                        m_letterGruntSprites[i]->SetAnimationByName(
                            "GRUNTZ_NORMALGRUNT_IDLE4",
                            false
                        );
                    } else {
                        CString letter;
                        GetWarpLetterName(&letter, i);

                        m_letterGruntSprites[i]->SetImageSetByName("GRUNTZ_PICKUPS");
                        m_letterGruntSprites[i]->SetAnimationByName(
                            "GRUNTZ_PICKUPS_" + letter,
                            false
                        );
                    }
                } else {
                    m_letterIcons[i]->SetScreenX(s_warpLetterX[i]);
                    m_letterIcons[i]->SetScreenY(WARPLETTER_Y);
                    m_letterIcons[i]->Show();
                    m_letterGruntSprites[i]->Hide();
                }
            }
        }
        m_warpLetterIndex = WARPLETTER_COUNT;
        return true;
    }

    if (m_letterIcons[0]->GetScreenX() != s_warpLetterX[0]) {
        for (i32 i = 0; i < WARPLETTER_COUNT; i++) {
            m_letterIcons[i]->SetScreenX(m_letterIcons[i]->GetScreenX() - 10);
        }
    }
    if (m_warpLetterIndex == 0 && m_letterGruntSprites[0]->IsHidden()) {
        m_letterGruntSprites[0]->Show();
        m_letterGruntSprites[0]->SetScreenX(s_warpLetterX[0]);
        m_letterGruntSprites[0]->SetScreenY(WARPLETTER_START_Y);
    }

    if (!m_missingLetterSoundStarted && m_letterGruntSprites[m_warpLetterIndex]->GetScreenY() <= 405
        && !g_pGruntzMgr->GetStatsMgr()->GotWarpLetter(m_warpLetterIndex)) {
        m_missingLetterSoundStarted = true;
        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GRUNTZ_WANDGRUNT_WANDZGRUNTUI1D");
    }

    if (m_missingLetterSoundStarted) {
        CSound* cue =
            g_pGruntzMgr->World()->GetSoundMgr()->GetSound("GRUNTZ_WANDGRUNT_WANDZGRUNTUI1D");
        if (cue == NULL) {
            return true;
        }
        if (cue->IsPlaying()) {
            m_letterIcons[m_warpLetterIndex]->m_stateFlags ^= SPRITE_STATE_NO_DRAW;
        } else {
            m_letterIcons[m_warpLetterIndex]->Hide();
        }
    }

    if (!m_letterPickupStarted
        && m_letterGruntSprites[m_warpLetterIndex]->GetScreenY() <= WARPLETTER_Y) {
        CString letter;
        GetWarpLetterName(&letter, m_warpLetterIndex);

        CShadeTable* shadeTable =
            g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), false);
        if (shadeTable != NULL) {
            if (g_pGruntzMgr->GetStatsMgr()->GotWarpLetter(m_warpLetterIndex)) {
                g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_FLAGRISE");
                m_letterGruntSprites[m_warpLetterIndex]->SetImageSetByName("GRUNTZ_PICKUPS");
                m_letterGruntSprites[m_warpLetterIndex]->SetAnimationByName(
                    "GRUNTZ_PICKUPS_" + letter,
                    false
                );
                m_letterGruntSprites[m_warpLetterIndex]->SetShadeOverride(SHADE_PAL_16, shadeTable);
                m_letterIcons[m_warpLetterIndex]->Hide();
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    NULL,
                    VOICE_PICKUPZ_GENERIC,
                    g_pGruntzMgr->GetRandomNumber(0, 16),
                    true,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
                m_letterPickupStarted = true;
            } else {
                m_letterGruntSprites[m_warpLetterIndex]->SetImageSetByName(
                    "GRUNTZ_NORMALGRUNT_SOUTH_IDLE"
                );
                m_letterGruntSprites[m_warpLetterIndex]->SetAnimationByName(
                    "GRUNTZ_NORMALGRUNT_IDLE4",
                    false
                );
                m_letterGruntSprites[m_warpLetterIndex]->SetShadeOverride(SHADE_PAL_16, shadeTable);
                m_letterIcons[m_warpLetterIndex]->Hide();
                m_warpLetterIndex++;
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    NULL,
                    VOICE_BOOTY_SOUNDZ,
                    0,
                    true,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
                if (m_warpLetterIndex
                    == g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() % QUESTLEVEL_PER_AREA) {
                    m_warpLetterIndex = WARPLETTER_COUNT;
                    return true;
                }
                if (m_warpLetterIndex < WARPLETTER_COUNT) {
                    m_letterGruntSprites[m_warpLetterIndex]->Show();
                    m_letterGruntSprites[m_warpLetterIndex]->SetScreenX(
                        s_warpLetterX[m_warpLetterIndex]
                    );
                    m_letterGruntSprites[m_warpLetterIndex]->SetScreenY(WARPLETTER_START_Y);
                    m_missingLetterSoundStarted = false;
                    m_letterPickupStarted = false;
                }
            }
        }
    } else if (m_letterPickupStarted) {
        if (m_letterGruntSprites[m_warpLetterIndex]->GetAnimationCursor().IsComplete()) {
            m_warpLetterIndex++;
            if (m_warpLetterIndex
                == g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() % QUESTLEVEL_PER_AREA) {
                m_warpLetterIndex = WARPLETTER_COUNT;
                return true;
            }
            if (m_warpLetterIndex < WARPLETTER_COUNT) {
                m_letterGruntSprites[m_warpLetterIndex]->Show();
                m_letterGruntSprites[m_warpLetterIndex]->SetScreenX(
                    s_warpLetterX[m_warpLetterIndex]
                );
                m_letterGruntSprites[m_warpLetterIndex]->SetScreenY(WARPLETTER_START_Y);
                m_letterPickupStarted = false;
                m_missingLetterSoundStarted = false;
            }
        }
    } else {
        m_letterGruntSprites[m_warpLetterIndex]->SetScreenY(
            m_letterGruntSprites[m_warpLetterIndex]->GetScreenY() - 3
        );
    }
    return false;
}

RVA(0x0001c070, 0x59)
b32 CBootyState::InitPerfect() {
    m_bootyPerfectSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        -PERFECT_MARGIN_PX,
        240,
        100,
        "SimpleAnimation",
        WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE
    );
    if (m_bootyPerfectSprite == NULL) {
        return false;
    }
    m_bootyPerfectSprite->SetImageSetByName("BOOTY_PERFECT");
    m_bootyPerfectSprite->SetAnimationByName("GAME_CYCLE100", false);
    return true;
}

RVA(0x0001c0f0, 0xd5)
b32 CBootyState::UpdatePerfect() {
    if (!g_pGruntzMgr->GetStatsMgr()->IsLevelPerfect(-1)) {
        return true;
    }
    i32 x = m_bootyPerfectSprite->GetScreenX();
    if (x == -PERFECT_MARGIN_PX) {
        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound(
            "BOOTY_PERFECT",
            g_pGruntzMgr->GetSoundVolume(),
            false
        );
    }
    if (x >= SCREEN_W_PX + PERFECT_MARGIN_PX) {
        m_bootyPerfectSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return true;
    }
    m_bootyPerfectSprite->SetScreenX(x + 10);
    return true;
}

RVA(0x0001c210, 0x540)
b32 CBootyState::OnUpdate() {
    if (IsFrontPageLost()) {
        if (!OnRestore()) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 1113);
            return false;
        }
    }
    SoundStream* stream = m_world->GetSoundStream();
    if (stream != NULL) {
        i32 now = static_cast<i32>(timeGetTime());
        stream->TickVolumeRamps(now);
        stream->TickStreams(now);
    }

    if (!m_frameTimer.Expired()) {
        return false;
    }
    m_frameTimer.Start(BOOTY_FRAME_MS);

    switch (m_sequencePhase) {
        case BOOTYSEQ_START:
            m_sequencePhase = BOOTYSEQ_WARPSTONEZ;
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("BOOTY_WARP");
            // FALL THROUGH
        case BOOTYSEQ_WARPSTONEZ:
            if (!UpdateWarpstonez()) {
                break;
            }
            m_sequencePhase = BOOTYSEQ_SCORES;
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("BOOTY_BOOM");
            if (m_showAreaSummary && g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()
                && !g_isSecretLevel) {
                RECT rect = {0, 36, 490, 100};
                CString text("World Completed!");
                m_completionTitleVisible = true;
                DrawTextToOverlaySurface(
                    m_world,
                    &text,
                    &rect,
                    IDX(FONTSEL_LARGE),
                    true,
                    255,
                    255,
                    0,
                    true
                );
            } else {
                RECT rect = {0, 36, 490, 100};
                CString text("Level Completed!");
                m_completionTitleVisible = true;
                DrawTextToOverlaySurface(
                    m_world,
                    &text,
                    &rect,
                    IDX(FONTSEL_LARGE),
                    true,
                    255,
                    255,
                    0,
                    true
                );
            }
            // FALL THROUGH
        case BOOTYSEQ_SCORES:
            UpdateRunningGruntz();
            if (!UpdateScores()) {
                break;
            }
            m_sequencePhase = BOOTYSEQ_WARP;
            // FALL THROUGH
        case BOOTYSEQ_WARP:
            UpdateScores();
            if (!UpdateWarp()) {
                break;
            }
            m_sequencePhase = BOOTYSEQ_FINISHED;
            break;
        case BOOTYSEQ_FINISHED:
            UpdateScores();
            UpdateWarp();
            UpdatePerfect();
            if (!m_completionHintHandled && !g_pGruntzMgr->GetStatsMgr()->IsCustomLevel()) {
                CString text;
                RECT rect;
                if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() > IDX(QUESTLEVEL_AREA_LAST)) {
                    if (g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()) {
                        text = "You have completed training! Now, grab the pebble from my hand.";
                    } else {
                        text = "You are closer to achieving mastery! Keep training!";
                    }
                    SetRect(&rect, 404, 170, 611, SCREEN_H_PX);
                } else {
                    if (g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()) {
                        if (g_pGruntzMgr->GetStatsMgr()->GotAllWarpLetters()) {
                            text.Format(
                                "WARP letterz recovered! Prepare to receive your cheat codez!"
                            );
                        } else {
                            text = "WARP letterz not recovered! No cheatz for you.";
                        }
                    } else if (g_pGruntzMgr->GetStatsMgr()->IsWarpLetterFound()) {
                        text = "Keep finding those WARP letterz!";
                    } else {
                        text = "Collect all four WARP letterz to receive secret bonus!";
                    }
                    SetRect(&rect, 404, 230, 611, SCREEN_H_PX);
                }
                m_completionHintVisible = true;
                DrawTextToOverlaySurface(
                    m_world,
                    &text,
                    &rect,
                    IDX(FONTSEL_SMALL),
                    true,
                    255,
                    255,
                    0,
                    true
                );
                m_completionHintHandled = true;
            } else if (g_pGruntzMgr->GetStatsMgr()->IsCustomLevel()) {
                m_completionHintHandled = true;
            }
            break;
        case BOOTYSEQ_SECRET_BONUS:
            return true;
    }

    m_world->GetDynamicMgr()->UpdateObjects(true);
    m_world->GetDynamicMgr()->RenderChildren(m_world->GetPageMgr()->GetBackPage());
    FlipPages(m_world->GetPageMgr());
    m_world->GetSoundMgr()->TickVolumeRamps();
    return true;
}

RVA(0x0001c8a0, 0xec)
b32 CBootyState::OnRestore() {
    if (!CState::OnRestore()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    CRezDir* imagez = StateResources()->GetDirFromPath("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imagez, "BOOTY", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }
    imagez = m_gruntResources->GetDirFromPath("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imagez, "GRUNTZ", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }
    if (m_sequencePhase != BOOTYSEQ_SECRET_BONUS) {
        if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
            return false;
        }
        UpdateText();
    } else {
        ShowSecretz();
    }
    m_world->GetPageMgr()->CopyOverlayToBack();
    DissolveFadeIn(80, 1000, 0, true);
    return true;
}

RVA(0x0001c9d0, 0x351)
void CBootyState::UpdateText() {
    for (i32 i = 0; i < IDX(BOOTYSTAT_COUNT); i++) {
        if (m_scoreLabelVisible[i]) {
            CRect rect(s_scoreLabelRects[i]);
            CString text(s_scoreLabels[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
        }
        if (m_scoreValueVisible[i]) {
            CRect rect(s_scoreValueRects[i]);
            CString text;
            FormatStatValue(&text, static_cast<BootyStatRow>(i));
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
        }
    }

    // Retail bug: OnUpdate also asks for m_showAreaSummary and for a secret level. Here both are
    // left out, so a player who switches back to the game reads "World Completed!" where "Level
    // Completed!" stood.
    if (m_completionTitleVisible) {
        if (g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()) {
            RECT rect = {0, 36, 490, 100};
            CString text("World Completed!");
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_LARGE),
                true,
                255,
                255,
                0,
                true
            );
        } else {
            RECT rect = {0, 36, 490, 100};
            CString text("Level Completed!");
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_LARGE),
                true,
                255,
                255,
                0,
                true
            );
        }
    }

    if (!g_pGruntzMgr->GetStatsMgr()->IsCustomLevel() && m_completionHintVisible) {
        CString text;
        RECT rect;
        if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() > IDX(QUESTLEVEL_AREA_LAST)) {
            if (g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()) {
                text = "You have completed training! Now, grab the pebble from my hand.";
            } else {
                text = "You are closer to achieving mastery! Keep training!";
            }
            SetRect(&rect, 404, 170, 611, SCREEN_H_PX);
        } else {
            if (g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()) {
                if (g_pGruntzMgr->GetStatsMgr()->GotAllWarpLetters()) {
                    text.Format("WARP letterz recovered! Prepare to receive your cheat codez!");
                } else {
                    text = "WARP letterz not recovered! No cheatz for you.";
                }
            } else if (g_pGruntzMgr->GetStatsMgr()->IsWarpLetterFound()) {
                text = "Keep finding those WARP letterz!";
            } else {
                text = "Collect all four WARP letterz to receive secret bonus!";
            }
            SetRect(&rect, 404, 230, 611, SCREEN_H_PX);
        }
        DrawTextToOverlaySurface(
            m_world,
            &text,
            &rect,
            IDX(FONTSEL_SMALL),
            true,
            255,
            255,
            0,
            true
        );
    }
}

RVA(0x0001ce10, 0xc)
b32 CBootyState::OnRebuild() {
    return IsValid() != false;
}

RVA(0x0001ce30, 0x1d)
b32 CBootyState::OnPaint() {
    if (!IsValid()) {
        return false;
    }
    return CState::OnPaint() != false;
}

RVA(0x0001ce60, 0x460)
b32 CBootyState::HandleContinueInput() {
    i32 i;
    if (m_sequencePhase != BOOTYSEQ_FINISHED && m_sequencePhase != BOOTYSEQ_SECRET_BONUS) {
        m_skipAnimations = true;
        return true;
    }
    if (g_pGruntzMgr->GetStatsMgr()->IsCustomLevel()) {
        PostMessage(g_pGruntzMgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    } else {
        if (!m_showAreaSummary && g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()) {
            m_showAreaSummary = true;
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GRUNTZ_WANDGRUNT_WANDZGRUNTI3A");
            if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() < IDX(QUESTLEVEL_AREA_LAST)) {
                for (i = 0; i < WARPLETTER_COUNT; i++) {
                    m_letterIcons[i]->Hide();
                    m_letterGruntSprites[i]->SetScreenX(s_warpLetterX[i]);
                    m_letterGruntSprites[i]->SetScreenY(WARPLETTER_Y);
                    m_letterGruntSprites[i]->Show();
                    if (!g_pGruntzMgr->GetStatsMgr()->GotWarpLetter(i)) {
                        m_letterGruntSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_SOUTH_IDLE");
                        m_letterGruntSprites[i]->SetAnimationByName(
                            "GRUNTZ_NORMALGRUNT_IDLE4",
                            false
                        );
                    } else {
                        CString letter;
                        GetWarpLetterName(&letter, i);
                        m_letterGruntSprites[i]->SetImageSetByName("GRUNTZ_PICKUPS");
                        m_letterGruntSprites[i]->SetAnimationByName(
                            "GRUNTZ_PICKUPS_" + letter,
                            false
                        );
                    }
                }
            }
            for (i = 0; i < 4; i++) {
                m_warpStonePieceSprites[i]->SetScreenX(s_warpStonePos[i].x);
                m_warpStonePieceSprites[i]->SetScreenY(s_warpStonePos[i].y);
                m_warpStonePieceSprites[i]->Show();
            }
            if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
                return false;
            }
            UpdateText();
            m_world->GetPageMgr()->CopyOverlayToBack();
            m_world->GetDynamicMgr()->RenderChildren(m_world->GetPageMgr()->GetBackPage());
            m_world->GetPageMgr()->CopyBackToOverlay();
            DissolveFadeIn(80, 1000, 0, true);
            if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
                return false;
            }
            UpdateText();
            return true;
        }
        if (m_showAreaSummary && g_pGruntzMgr->GetStatsMgr()->IsCurrentAreaComplete()
            && g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() < IDX(QUESTLEVEL_AREA_LAST)
            && m_sequencePhase == BOOTYSEQ_FINISHED
            && g_pGruntzMgr->GetStatsMgr()->GotAllWarpLetters()) {
            if (!ShowSecretz()) {
                return false;
            }
            m_world->GetPageMgr()->CopyOverlayToBack();
            DissolveFadeIn(80, 1000, 0, true);
            m_sequencePhase = BOOTYSEQ_SECRET_BONUS;
            return true;
        }
        if (m_sequencePhase == BOOTYSEQ_SECRET_BONUS && g_pGruntzMgr->GetStatsMgr()->IsGamePerfect()
            && !m_showCampaignSecret) {
            m_showCampaignSecret = true;
            if (!ShowSecretz()) {
                return false;
            }
            m_world->GetPageMgr()->CopyOverlayToBack();
            DissolveFadeIn(80, 1000, 0, true);
            return true;
        }
        if (g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() == IDX(QUESTLEVEL_CAMPAIGN_LAST)) {
            m_world->GetSoundMgr()->StopAllStreams();
            g_pGruntzMgr->PlayMovie(IDX(MOVIE_ENTRY_ENDING));
            PostMessage(g_pGruntzMgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_CREDITS), 0);
        } else {
            g_pGruntzMgr->SetGameLevel(
                g_pGruntzMgr->GetStatsMgr()->GetLevelNumber() % IDX(QUESTLEVEL_TRAINING_LAST) + 1,
                false,
                1
            );
        }
    }
    return true;
}

RVA(0x0001d3e0, 0x8)
b32 CBootyState::OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
    return HandleContinueInput();
}

RVA(0x0001d400, 0x8)
b32 CBootyState::OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
    return HandleContinueInput();
}

RVA(0x0001d420, 0x8)
b32 CBootyState::OnKeyDown(i32 virtualKey, long keyData) {
    return HandleContinueInput();
}

RVA(0x0001d440, 0xd7d)
b32 CMultiBootyState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    i32 i;
    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    m_mgr->DefVideoResolution(false);
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_BOOTY");
    if (m_stateResources == NULL) {
        return false;
    }
    m_gameResources = m_resourceArchive->GetDirFromPath("GAME");
    if (m_gameResources == NULL) {
        return false;
    }
    m_gruntResources = m_resourceArchive->GetDirFromPath("GRUNTZ");
    if (m_gruntResources == NULL) {
        return false;
    }
    char area[128];
    sprintf(area, "AREA%i", IDX(LevelAreaForLevel(g_pGruntzMgr->GetStatsMgr()->GetLevelNumber())));
    m_levelResources = m_resourceArchive->GetDirFromPath(area);
    if (m_levelResources == NULL) {
        return false;
    }
    m_world->GetDynamicMgr()->ClearChildren();
    CRezDir* soundz = m_stateResources->GetDir("SOUNDZ");
    if (soundz == NULL) {
        return false;
    }
    m_world->GetSoundMgr()->LoadFromTree(soundz, "BOOTY", "_");
    while (ShowCursor(false) >= 0) {
    }
    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 64);

    m_unused = 0;
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        if (!g_pGruntzMgr->GetPlayer(i).HasJoinedRound()) {
            continue;
        }
        CShadeTable* playerShadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
            IDX(g_pGruntzMgr->GetPlayer(i).GetColor()),
            false
        );
        if (playerShadeTable == NULL) {
            return false;
        }
        CString key;

        m_puddleSprites[i] = CreateSimpleAnimationSprite(0);
        if (m_puddleSprites[i] == NULL) {
            return false;
        }
        m_puddleSprites[i]->SetImageSetByName("GRUNTZ_GRUNTPUDDLE");
        m_puddleSprites[i]->SetAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2", false);
        m_puddleSprites[i]->SetShadeOverride(SHADE_PAL_16, playerShadeTable);
        m_puddleSprites[i]->Hide();

        if (i == GetWinningPlayerIndex()) {
            m_gruntSprites[i] = CreateSimpleAnimationSprite(0);
            if (m_gruntSprites[i] == NULL) {
                return false;
            }
            m_gruntSprites[i]->SetImageSetByName("GRUNTZ_EXITZ");
            m_gruntSprites[i]->SetAnimationByName("GAME_GRUNTFLEX", false);
            m_gruntSprites[i]->SetShadeOverride(SHADE_PAL_16, playerShadeTable);
            m_gruntSprites[i]->Hide();
        } else {
            key.Format("GRUNTZ_NORMALGRUNT_IDLE%d", g_pGruntzMgr->GetRandomNumber(0, 1) ? 1 : 4);
            m_gruntSprites[i] = CreateSimpleAnimationSprite(0);
            if (m_gruntSprites[i] == NULL) {
                return false;
            }
            m_gruntSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_SOUTH_IDLE");
            m_gruntSprites[i]->SetAnimationByName(key, false);
            m_gruntSprites[i]->SetShadeOverride(SHADE_PAL_16, playerShadeTable);
            m_gruntSprites[i]->Hide();
        }

        BuildPickupIconKey(&key, g_pGruntzMgr->GetStatsMgr()->GetMostCollectedTool(i));
        m_toolIcons[i] = CreateSimpleAnimationSprite(0);
        if (m_toolIcons[i] == NULL) {
            return false;
        }
        m_toolIcons[i]->SetImageSetByName(key);
        m_toolIcons[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_toolIcons[i]->SetShadeOverride(SHADE_PAL_16, playerShadeTable);
        m_toolIcons[i]->Hide();

        CShadeTable* whiteShadeTable =
            g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_WHITE), false);
        if (whiteShadeTable == NULL) {
            return false;
        }
        BuildPickupIconKey(&key, g_pGruntzMgr->GetStatsMgr()->GetMostCollectedToy(i));
        m_toyIcons[i] = CreateSimpleAnimationSprite(0);
        if (m_toyIcons[i] == NULL) {
            return false;
        }
        m_toyIcons[i]->SetImageSetByName(key);
        m_toyIcons[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_toyIcons[i]->SetShadeOverride(SHADE_PAL_16, whiteShadeTable);
        m_toyIcons[i]->Hide();

        BuildPickupIconKey(&key, g_pGruntzMgr->GetStatsMgr()->GetMostCollectedTimedPowerup(i));
        m_timedPowerupIcons[i] = CreateSimpleAnimationSprite(0);
        if (m_timedPowerupIcons[i] == NULL) {
            return false;
        }
        m_timedPowerupIcons[i]->SetImageSetByName(key);
        m_timedPowerupIcons[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_timedPowerupIcons[i]->SetShadeOverride(SHADE_PAL_16, whiteShadeTable);
        m_timedPowerupIcons[i]->Hide();

        BuildPickupIconKey(&key, g_pGruntzMgr->GetStatsMgr()->GetMostCollectedCurse(i));
        m_curseIcons[i] = CreateSimpleAnimationSprite(0);
        if (m_curseIcons[i] == NULL) {
            return false;
        }
        m_curseIcons[i]->SetImageSetByName(key);
        m_curseIcons[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_curseIcons[i]->SetShadeOverride(SHADE_PAL_16, whiteShadeTable);
        m_curseIcons[i]->Hide();

        m_puddleSprites[i]->SetScreenX(s_puddlePos[i].x);
        m_puddleSprites[i]->SetScreenY(s_puddlePos[i].y);
        m_puddleSprites[i]->Show();
        m_gruntSprites[i]->SetScreenX(s_gruntPos[i].x);
        m_gruntSprites[i]->SetScreenY(s_gruntPos[i].y);
        m_gruntSprites[i]->Show();
        m_toolIcons[i]->SetScreenX(s_toolPos[i].x);
        m_toolIcons[i]->SetScreenY(s_toolPos[i].y);
        m_toolIcons[i]->Show();
        m_toyIcons[i]->SetScreenX(s_toyPos[i].x);
        m_toyIcons[i]->SetScreenY(s_toyPos[i].y);
        m_toyIcons[i]->Show();
        m_timedPowerupIcons[i]->SetScreenX(s_powerupPos[i].x);
        m_timedPowerupIcons[i]->SetScreenY(s_powerupPos[i].y);
        m_timedPowerupIcons[i]->Show();
        m_curseIcons[i]->SetScreenX(s_cursePos[i].x);
        m_curseIcons[i]->SetScreenY(s_cursePos[i].y);
        m_curseIcons[i]->Show();
    }

    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CString tabKey;
        CString flagKey;
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(i);
        CShadeTable* playerShadeTable =
            g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(player->GetColor()), false);
        if (playerShadeTable == NULL) {
            return false;
        }
        tabKey.Format("GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_HEAD%d", i + 1);
        flagKey.Format("GAME_FORTRESSFLAGZ_%s", static_cast<const char*>(GetWarlord(i)));

        m_tabSprites[i] =
            g_pGruntzMgr->World()
                ->GetDynamicMgr()
                ->CreateSprite(0, 0, 0, 0, "DoNothing", WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE);
        if (m_tabSprites[i] == NULL) {
            return false;
        }
        m_tabSprites[i]->SetImageSetByName(tabKey);
        m_tabSprites[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_tabSprites[i]->SetShadeOverride(SHADE_PAL_16, playerShadeTable);
        m_tabSprites[i]->Hide();

        m_flagSprites[i] =
            g_pGruntzMgr->World()
                ->GetDynamicMgr()
                ->CreateSprite(0, 0, 0, 0, "DoNothing", WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE);
        if (m_flagSprites[i] == NULL) {
            return false;
        }
        m_flagSprites[i]->SetImageSetByName(flagKey);
        m_flagSprites[i]->SetAnimationByName("GAME_CYCLE100", false);
        m_flagSprites[i]->SetShadeOverride(SHADE_PAL_16, playerShadeTable);
        m_flagSprites[i]->Hide();

        m_tabSprites[i]->SetScreenX(s_tabPos[i].x);
        m_tabSprites[i]->SetScreenY(s_tabPos[i].y);
        m_tabSprites[i]->SetImageFrame(player->HasJoinedRound() ? 1 : 2);
        m_tabSprites[i]->Show();
    }

    CShadeTable* winnerShadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
        IDX(g_pGruntzMgr->GetPlayer(GetWinningPlayerIndex()).GetColor()),
        false
    );
    if (winnerShadeTable == NULL) {
        return false;
    }
    m_winnerFortSprite = CreateSimpleAnimationSprite(0);
    if (m_winnerFortSprite == NULL) {
        return false;
    }
    m_winnerFortSprite->SetImageSetByName("LEVEL_FORT");
    m_winnerFortSprite->SetAnimationByName("GAME_CYCLE100", false);
    m_winnerFortSprite->SetShadeOverride(SHADE_PAL_16, winnerShadeTable);
    m_winnerFortSprite->Hide();
    m_winnerFortSprite->SetScreenX(100);
    m_winnerFortSprite->SetScreenY(100);
    m_winnerFortSprite->Show();

    CString joyKey;
    CString bootyKey;
    joyKey.Format(
        "GRUNTZ_WARLORDZ_%s_JOY",
        static_cast<const char*>(GetWarlord(GetWinningPlayerIndex()))
    );
    bootyKey.Format(
        "GRUNTZ_WARLORDZ_%s_BOOTY",
        static_cast<const char*>(GetWarlord(GetWinningPlayerIndex()))
    );
    m_winnerWarlordSprite = CreateSimpleAnimationSprite(0);
    if (m_winnerWarlordSprite == NULL) {
        return false;
    }
    m_winnerWarlordSprite->SetImageSetByName(joyKey);
    m_winnerWarlordSprite->SetAnimationByName(bootyKey, false);
    m_winnerWarlordSprite->SetShadeOverride(SHADE_PAL_16, winnerShadeTable);
    m_winnerWarlordSprite->Hide();
    m_winnerWarlordSprite->SetScreenX(100);
    m_winnerWarlordSprite->SetScreenY(100);
    m_winnerWarlordSprite->SetSortKey(SORTKEY_BOOTY_WARLORD);
    m_winnerWarlordSprite->Show();

    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        i32 captureCount = g_pGruntzMgr->GetStatsMgr()->CountAllFlagCaptures(i);
        i32 placed = 0;
        for (i32 owner = 0; owner < PLAYER_SLOT_COUNT; owner++) {
            i32 captured = g_pGruntzMgr->GetStatsMgr()->GetFlagCapture(i, owner);
            if (captured != 0) {
                i32 x = s_flagPos[i].x;
                i32 y = s_flagPos[i].y;
                i32 spread[3][3] = {{0, 0, 0}, {-1, 1, 0}, {-2, 0, 2}};
                x += spread[captureCount - 1][placed] * 16;
                m_flagSprites[owner]->SetScreenX(x);
                m_flagSprites[owner]->SetScreenY(y);
                m_flagSprites[owner]->Show();
                placed++;
            }
        }
    }
    return true;
}

RVA(0x0001e520, 0x3e)
void CMultiBootyState::Term() {
    m_world->GetSoundMgr()->StopAllStreams();
    m_world->GetSoundMgr()->RemoveWithPrefix("BOOTY", "_");

    m_mgr->GetVoiceMgr()->StopAll();
    CState::Term();
}

RVA(0x0001e570, 0xb4)
b32 CMultiBootyState::OnEnter(i32 previousState) {
    b32 loaded = LoadScreen("multi", 0, 0, 0, 0, true);
    if (!loaded) {
        return loaded;
    }
    m_world->GetPageMgr()->CopyOverlayToBack();
    DissolveFadeIn(80, 1000, 0, true);

    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound(
        "BOOTY_LOOP",
        g_pGruntzMgr->GetSoundVolume(),
        true
    );
    return true;
}

RVA(0x0001e660, 0x81)
b32 CMultiBootyState::OnExit(i32 nextState) {
    CSound* loop = m_world->GetSoundMgr()->GetSound("BOOTY_LOOP");
    if (loop != NULL && loop->IsPlaying()) {
        loop->GetSound()->RampVolumeTo(0, 500, true);
        while (loop->IsPlaying()) {
            m_world->GetSoundMgr()->TickVolumeRamps();
        }
    }
    return true;
}

RVA(0x0001e720, 0x400)
void CMultiBootyState::BuildPickupIconKey(CString* imageSetName, PickupType pickup) {
    *imageSetName = "GAME_INGAMEICONZ_";
    switch (pickup) {
        case PICKUP_BOMB:
            *imageSetName += "TOOLZ_BOMBZ";
            return;
        case PICKUP_BOOMERANG:
            *imageSetName += "TOOLZ_BOOMERANGZ";
            return;
        case PICKUP_BRICK:
            *imageSetName += "TOOLZ_BRICKZ";
            return;
        case PICKUP_CLUB:
            *imageSetName += "TOOLZ_CLUBZ";
            return;
        case PICKUP_GAUNTLETZ:
            *imageSetName += "TOOLZ_GAUNTLETZ";
            return;
        case PICKUP_GLOVEZ:
            *imageSetName += "TOOLZ_GLOVEZ";
            return;
        case PICKUP_GOOBER:
            *imageSetName += "TOOLZ_GOOBERZ";
            return;
        case PICKUP_GRAVITYBOOTZ:
            *imageSetName += "TOOLZ_GRAVITYBOOTZ";
            return;
        case PICKUP_GUNHAT:
            *imageSetName += "TOOLZ_GUNHATZ";
            return;
        case PICKUP_NERFGUN:
            *imageSetName += "TOOLZ_NERFGUNZ";
            return;
        case PICKUP_ROCK:
            *imageSetName += "TOOLZ_ROCKZ";
            return;
        case PICKUP_SHIELD:
            *imageSetName += "TOOLZ_SHIELDZ";
            return;
        case PICKUP_SHOVEL:
            *imageSetName += "TOOLZ_SHOVELZ";
            return;
        case PICKUP_SPRING:
            *imageSetName += "TOOLZ_SPRINGZ";
            return;
        case PICKUP_SPY:
            *imageSetName += "TOOLZ_SPYZ";
            return;
        case PICKUP_SWORD:
            *imageSetName += "TOOLZ_SWORDZ";
            return;
        case PICKUP_TIMEBOMB:
            *imageSetName += "TOOLZ_TIMEBOMBZ";
            return;
        case PICKUP_TOOB:
            *imageSetName += "TOOLZ_TOOBZ";
            return;
        case PICKUP_WAND:
            *imageSetName += "TOOLZ_WANDZ";
            return;
        case PICKUP_WARPSTONE:
            *imageSetName += "TOOLZ_WARPSTONEZ1";
            return;
        case PICKUP_WELDER:
            *imageSetName += "TOOLZ_WELDERZ";
            return;
        case PICKUP_WINGZ:
            *imageSetName += "TOOLZ_WINGZ";
            return;
        case PICKUP_BABYWALKER:
            *imageSetName += "TOYZ_BABYWALKERZ";
            return;
        case PICKUP_BEACHBALL:
            *imageSetName += "TOYZ_BEACHBALLZ";
            return;
        case PICKUP_BIGWHEEL:
            *imageSetName += "TOYZ_BIGWHEELZ";
            return;
        case PICKUP_GOKART:
            *imageSetName += "TOYZ_GOKARTZ";
            return;
        case PICKUP_JACKINTHEBOX:
            *imageSetName += "TOYZ_JACKINTHEBOXZ";
            return;
        case PICKUP_JUMPROPE:
            *imageSetName += "TOYZ_JUMPROPEZ";
            return;
        case PICKUP_POGOSTICK:
            *imageSetName += "TOYZ_POGOSTICKZ";
            return;
        case PICKUP_SCROLL:
            *imageSetName += "TOYZ_SCROLLZ";
            return;
        case PICKUP_SQUEAKTOY:
            *imageSetName += "TOYZ_SQUEAKTOYZ";
            return;
        case PICKUP_YOYO:
            *imageSetName += "TOYZ_YOYOZ";
            return;
        case PICKUP_MEGAPHONE:
            *imageSetName += "POWERUPZ_MEGAPHONEZ";
            return;
        case PICKUP_GHOST:
            *imageSetName += "POWERUPZ_GHOST";
            return;
        case PICKUP_SUPERSPEED:
            *imageSetName += "POWERUPZ_SUPERSPEED";
            return;
        case PICKUP_INVULNERABILITY:
            *imageSetName += "POWERUPZ_INVULNERABILITY";
            return;
        case PICKUP_CONVERSION:
            *imageSetName += "POWERUPZ_CONVERSION";
            return;
        case PICKUP_DEATHTOUCH:
            *imageSetName += "POWERUPZ_DEATHTOUCH";
            return;
        case PICKUP_ROIDZ:
            *imageSetName += "POWERUPZ_ROIDZ";
            return;
        case PICKUP_REACTIVEARMOR:
            *imageSetName += "POWERUPZ_REACTIVEARMOR";
            return;
        case PICKUP_RANDOMCOLORZ:
            *imageSetName += "POWERUPZ_RANDOMCOLORZ";
            return;
        case PICKUP_SCREENSHAKE:
            *imageSetName += "POWERUPZ_SCREENSHAKE";
            return;
        case PICKUP_BLACKSCREEN:
            *imageSetName += "POWERUPZ_BLACKSCREEN";
            return;
        case PICKUP_MINICAM:
            *imageSetName += "POWERUPZ_MINICAM";
            return;
        default:
            *imageSetName += "POWERUPZ_COIN";
            return;
    }
}

RVA(0x0001ec20, 0xa0)
CString CMultiBootyState::GetWarlord(i32 playerIndex) {
    switch (static_cast<WarlordOwner>(playerIndex)) {
        case WARLORDZ_KING:
            return CString("KING");
        case WARLORDZ_NAPOLEAN:
            return CString("NAPOLEAN");
        case WARLORDZ_PATTON:
            return CString("PATTON");
        case WARLORDZ_VIKING:
            return CString("VIKING");
        default:
            return CString("");
    }
}

RVA(0x0001ecf0, 0x2a)
i32 CMultiBootyState::GetWinningPlayerIndex() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(i);
        if (player->HasJoinedRound() && !player->IsEliminated()) {
            return player->GetPlayerIndex();
        }
    }
    return 0;
}

RVA(0x0001ed30, 0x5ac)
void CMultiBootyState::DrawBattleStats() {
    CString text;
    CRect rect;
    i32 i;
    i32 row;

    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        if (g_pGruntzMgr->GetPlayer(i).HasJoinedRound()) {
            text.Format("%d", g_pGruntzMgr->GetStatsMgr()->GetCursePickupCount(i));
            rect.CopyRect(&s_curseCountRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );

            text.Format("%d", g_pGruntzMgr->GetStatsMgr()->GetTimedPowerupPickupCount(i));
            rect.CopyRect(&s_powerupCountRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );

            text.Format("%d", g_pGruntzMgr->GetStatsMgr()->GetToyPickupCount(i));
            rect.CopyRect(&s_toyCountRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );

            text.Format("%d", g_pGruntzMgr->GetStatsMgr()->GetToolPickupCount(i));
            rect.CopyRect(&s_toolCountRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );

            text.Format("%d", g_pGruntzMgr->GetStatsMgr()->m_gruntzSpawnedByPlayer[i]);
            rect.CopyRect(&s_gruntCountRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );

            text.Format("%d", g_pGruntzMgr->GetStatsMgr()->GetKillz(i));
            rect.CopyRect(&s_killCountRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
        }
    }

    for (row = 0; row < IDX(BATTLEROW_COUNT); row++) {
        switch (static_cast<BattleStatRow>(row)) {
            case BATTLEROW_FORTZ:
                text = "Fortz:";
                break;
            case BATTLEROW_KILLZ:
                text = "Killz:";
                break;
            case BATTLEROW_GRUNTZ:
                text = "Gruntz:";
                break;
            case BATTLEROW_TOOLZ:
                text = "Toolz:";
                break;
            case BATTLEROW_TOYZ:
                text = "Toyz:";
                break;
            case BATTLEROW_POWERUPZ:
                text = "Powerupz:";
                break;
            case BATTLEROW_CURSEZ:
                text = "Cursez:";
                break;
        }
        rect.CopyRect(&s_battleStatLabelRects[row]);
        DrawTextToOverlaySurface(
            m_world,
            &text,
            &rect,
            IDX(FONTSEL_MEDIUM),
            true,
            255,
            255,
            0,
            true
        );
    }

    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(i);
        if (player->HasJoinedRound()) {
            COLORREF color;
            switch (player->GetColor()) {
                case TINT_DKBLUE:
                    color = RGB(0, 0, 128);
                    break;
                case TINT_DKGREEN:
                    color = RGB(0, 128, 0);
                    break;
                case TINT_TURQ:
                    color = RGB(0, 128, 128);
                    break;
                case TINT_DKRED:
                    color = RGB(128, 0, 0);
                    break;
                case TINT_PURPLE:
                    color = RGB(128, 0, 128);
                    break;
                case TINT_DKYELLOW:
                    color = RGB(128, 128, 0);
                    break;
                case TINT_GREY:
                    color = RGB(128, 128, 128);
                    break;
                case TINT_BLUE:
                    color = RGB(0, 0, 255);
                    break;
                case TINT_GREEN:
                    color = RGB(0, 255, 0);
                    break;
                case TINT_CYAN:
                    color = RGB(0, 255, 255);
                    break;
                case TINT_RED:
                    color = RGB(255, 0, 0);
                    break;
                case TINT_PINK:
                    color = RGB(255, 0, 255);
                    break;
                case TINT_YELLOW:
                    color = RGB(255, 255, 0);
                    break;
                case TINT_WHITE:
                    color = RGB(255, 255, 255);
                    break;
                case TINT_ORANGE:
                    color = RGB(255, 128, 0);
                    break;
                case TINT_HOTPINK:
                    color = RGB(255, 0, 128);
                    break;
                default:
                    color = RGB(0, 0, 0);
                    break;
            }
            text.Format("%s", static_cast<const char*>(player->GetName()));
            rect.CopyRect(&s_playerNameRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &text,
                &rect,
                IDX(FONTSEL_TINY),
                false,
                color & 0xff,
                (color >> 8) & 0xff,
                (color >> 16) & 0xff,
                true
            );
        }
    }

    text.Format("BATTLE STATZ");
    rect.top = 15;
    rect.bottom = 115;
    rect.left = 150;
    rect.right = SCREEN_W_PX;
    DrawTextToOverlaySurface(m_world, &text, &rect, IDX(FONTSEL_LARGE), true, 255, 255, 0, true);
}

RVA(0x0001f480, 0x1e9)
b32 CMultiBootyState::OnUpdate() {
    if (IsFrontPageLost()) {
        if (!OnRestore()) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 1113);
            return false;
        }
    }
    if (m_sequencePhase == BOOTYSEQ_START) {
        DrawBattleStats();
        m_sequencePhase = BOOTYSEQ_FINISHED;
    }
    m_world->GetDynamicMgr()->UpdateObjects(true);
    m_world->GetDynamicMgr()->RenderChildren(m_world->GetPageMgr()->GetBackPage());

    u32 seconds = g_pGruntzMgr->GetStatsMgr()->GetElapsedTimeMs() / MILLIS_PER_SECOND;
    CString text;
    RECT rect;
    SetRect(&rect, 8, 65, 203, 174);
    if (seconds / 3600 != 0) {
        text.Format("%d:%2.2d:%2.2d", seconds / 3600, (seconds / 60) % 60, seconds % 60);
    } else {
        text.Format("%d:%2.2d", seconds / 60, seconds % 60);
    }
    DrawTextToBackSurface(m_world, &text, &rect, IDX(FONTSEL_SMALL), true, 255, 255, 0, true);

    FlipPages(m_world->GetPageMgr());
    m_world->GetSoundMgr()->TickVolumeRamps();
    return true;
}

RVA(0x0001f6f0, 0x10b)
b32 CMultiBootyState::OnRestore() {
    if (!CState::OnRestore()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    CRezDir* imagez = StateResources()->GetDirFromPath("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imagez, "BOOTY", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }
    imagez = m_gruntResources->GetDirFromPath("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imagez, "GRUNTZ", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }
    imagez = m_levelResources->GetDirFromPath("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imagez, "LEVEL", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }
    if (!LoadScreen("multi", 0, 0, 0, 0, true)) {
        return false;
    }
    DrawBattleStats();
    m_world->GetPageMgr()->CopyOverlayToBack();
    DissolveFadeIn(80, 1000, 0, true);
    return true;
}

RVA(0x0001f850, 0xc)
b32 CMultiBootyState::OnRebuild() {
    return IsValid() != false;
}

RVA(0x0001f870, 0x1d)
b32 CMultiBootyState::OnPaint() {
    if (!IsValid()) {
        return false;
    }
    return CState::OnPaint() != false;
}

RVA(0x0001f8a0, 0x30)
b32 CMultiBootyState::HandleContinueInput() {
    if (m_sequencePhase == BOOTYSEQ_FINISHED) {
        PostMessage(g_pGruntzMgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    }
    return true;
}

RVA(0x0001f8e0, 0x8)
b32 CMultiBootyState::OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
    return HandleContinueInput();
}

RVA(0x0001f900, 0x8)
b32 CMultiBootyState::OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
    return HandleContinueInput();
}

RVA(0x0001f920, 0x8)
b32 CMultiBootyState::OnKeyDown(i32 virtualKey, long keyData) {
    return HandleContinueInput();
}
