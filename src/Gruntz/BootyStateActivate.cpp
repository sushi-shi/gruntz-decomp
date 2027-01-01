#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BootyStateActivate.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSubMgrPagesInline.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Font/FontSel.h>
#include <Globals.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/BattleStatRow.h>
#include <Gruntz/BootyCheatState.h>
#include <Gruntz/BootyMessages.h>
#include <Gruntz/BootySeqPhase.h>
#include <Gruntz/BootyState.h>
#include <Gruntz/BootyStateMacros.h>
#include <Gruntz/BootyStatRow.h>
#include <Gruntz/BootyStatsInline.h>
#include <Gruntz/BootyWalkAnim.h>
#include <Gruntz/BzState.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/DirectionRingIndex.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GameText.h>
#include <Gruntz/GlyphStringDraw.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LightMgr.h>
#include <Gruntz/MgrAutoScroll.h>
#include <Gruntz/MovieEntryId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundMgrInline.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/String.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WarlordOwner.h>
#include <Gruntz/WarpLetter.h>
#include <Gruntz/WwdGameReg.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap32/ScreenGeometry.h>

#include <ddraw.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// @identity-TODO: current consumers use the first four coordinates for WarpStone pieces;
// the role of the remaining entries is not established.
DATA(0x001e8fe8)
const Coord g_bootyLetterCoords[16] = {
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
const i32 g_bootyWarpLetterX[4] = {420, 475, 530, 585};
DATA(0x001e9078)
const Coord g_bootyCursePos[4] = {{190, 437}, {306, 437}, {422, 437}, {538, 437}};
DATA(0x001e9098)
const Coord g_bootyTimedPowerupPos[4] = {{190, 394}, {306, 394}, {422, 394}, {538, 394}};
DATA(0x001e90b8)
const Coord g_bootyToyPos[4] = {{190, 351}, {306, 351}, {422, 351}, {538, 351}};
DATA(0x001e90d8)
const Coord g_bootyToolPos[4] = {{190, 308}, {306, 308}, {422, 308}, {538, 308}};
DATA(0x001e90f8)
const Coord g_bootyGruntPos[4] = {{190, 265}, {306, 265}, {422, 265}, {538, 265}};
DATA(0x001e9118)
const Coord g_bootyPuddlePos[4] = {{190, 222}, {306, 222}, {422, 222}, {538, 222}};
DATA(0x001e9138)
const Coord g_bootyFlagPos[4] = {{218, 180}, {334, 180}, {450, 180}, {566, 180}};
DATA(0x001e9158)
const Coord g_bootyTabPos[4] = {{218, 138}, {334, 138}, {450, 138}, {566, 138}};
DATA(0x001e9178)
const RECT s_curseCountRects[4] =
    {{200, 415, 284, 465}, {316, 415, 400, 465}, {432, 415, 516, 465}, {548, 415, 632, 465}};
DATA(0x001e91b8)
const RECT s_powerupCountRects[4] =
    {{200, 372, 284, 422}, {316, 372, 400, 422}, {432, 372, 516, 422}, {548, 372, 632, 422}};
DATA(0x001e91f8)
const RECT s_toyCountRects[4] =
    {{200, 329, 284, 379}, {316, 329, 400, 379}, {432, 329, 516, 379}, {548, 329, 632, 379}};
DATA(0x001e9238)
const RECT s_toolCountRects[4] =
    {{200, 286, 284, 336}, {316, 286, 400, 336}, {432, 286, 516, 336}, {548, 286, 632, 336}};
DATA(0x001e9278)
const RECT s_gruntCountRects[4] =
    {{200, 243, 284, 293}, {316, 243, 400, 293}, {432, 243, 516, 293}, {548, 243, 632, 293}};
DATA(0x001e92b8)
const RECT s_killCountRects[4] =
    {{200, 200, 284, 250}, {316, 200, 400, 250}, {432, 200, 516, 250}, {548, 200, 632, 250}};
DATA(0x001e92f8)
const RECT s_playerNameRects[4] =
    {{50, 87, 390, 115}, {166, 87, 506, 115}, {282, 87, 622, 115}, {398, 87, 738, 115}};
DATA(0x001e9338)
const RECT s_battleStatLabelRects[7] = {
    {45, 155, 175, 215},
    {50, 198, 180, 258},
    {34, 241, 172, 301},
    {55, 284, 172, 344},
    {66, 327, 174, 387},
    {0, 370, 172, 430},
    {38, 413, 172, 473}
};

DATA(0x001e93a8)
const char g_bootyWarpLetterCharacters[] = "WARP";

DATA(0x0020b838)
RECT g_bootyStatLabelRects[8] = {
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
Coord g_bootyStatIconPositions[8] = {
    {0xea, 0x80},
    {0xec, 0xae},
    {0xeb, 0xe3},
    {0xe9, 0x10b},
    {0xe9, 0x12f},
    {0xe7, 0x159},
    {0xe8, 0x17c},
    {0xe9, 0x1a8},
};

DATA(0x0020b8f8)
RECT g_bootyStatValueRects[8] = {
    {245, 92, 417, 162},
    {245, 135, 417, 205},
    {245, 180, 417, 250},
    {245, 227, 417, 297},
    {245, 266, 417, 340},
    {245, 310, 417, 380},
    {245, 351, 417, 421},
    {245, 392, 417, 462}
};

RVA_DYNINIT(0x00018720, 0xa, g_bootyStatLabels)
RVA_DYNINIT(0x00018740, 0x79, g_bootyStatLabels)
RVA_DYNINIT(0x000187e0, 0xe, g_bootyStatLabels)
RVA_DYNINIT(0x00018800, 0x14, g_bootyStatLabels)
DATA(0x00229ef8)
CString g_bootyStatLabels[8] = {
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
BootyCheatMessage g_bootyCheatMessages[25];

DATA(0x0022af10)
b32 g_bootyCheatMessagesLoaded = false;

RVA(0x00018830, 0x380)
b32 CBootyState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }

    if (g_bootyCheatMessagesLoaded == false) {
        CString bootyCheatz("BootyCheatz");
        CString empty("");
        CString key;
        CString text;
        CString desc;
        for (i32 i = 0; i < 25; i++) {
            key.Format("A%dC%d", i / 3 + 1, i % 3 + 1);
            i32 id = g_buteMgr.GetInt(bootyCheatz, key, 1);
            key.Format("Cheat%i", id);
            text = g_buteMgr.GetString(key, "Text", empty);
            desc = g_buteMgr.GetString(key, "Desc", empty);
            strcpy(g_bootyCheatMessages[i].m_encodedCode, text);
            strcpy(g_bootyCheatMessages[i].m_description, desc);
        }
        g_bootyCheatMessagesLoaded = true;
    }

    m_mgr->EnsureStandardVideoMode(false);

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

    m_world->ChildGroup()->ClearChildren();

    CRezDir* soundz = StateResources()->GetDir("SOUNDZ");
    if (soundz == NULL) {
        return false;
    }
    m_world->SoundRegistry()->LoadFromTree(soundz, "BOOTY", "_");

    CRezDir* wandSoundz = m_gruntResources->GetDirFromPath("SOUNDZ_WANDGRUNT");
    if (wandSoundz == NULL) {
        return false;
    }
    m_world->SoundRegistry()->LoadFromTree(wandSoundz, "GRUNTZ_WANDGRUNT", "_");

    CRezDir* imagez = StateResources()->GetDir("IMAGEZ");
    if (imagez == NULL) {
        return false;
    }
    m_world->GetImageRegistry()->LoadImageSetsFromTree(imagez, "BOOTY", "_");

    while (ShowCursor(false) >= 0) {
    }

    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 0x40);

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

    m_frameTiming.Start(0x21);
    return true;
}

// @early-stop
RVA(0x00018c90, 0x72)
void CBootyState::Term() {
    CSoundMgr* registry = m_world->SoundRegistry();
    if (registry->GetSoundStream() != NULL) {
        registry->GetSoundStream()->StopAllStreams();
    }
    m_world->SoundRegistry()->RemoveWithPrefix("BOOTY", "_");
    m_world->SoundRegistry()->RemoveWithPrefix("GRUNTZ_WANDGRUNT", "_");
    m_world->GetImageRegistry()->RemoveWithPrefix("BOOTY", "_");
    m_world->GetImageRegistry()->RemoveWithPrefix("GRUNTZ_GOKARTGRUNT", "_");
    CState::Term();
}

inline void PlayCueAtVolume(CSoundMgr* registry, const char* key, i32 volumePercent, b32 looping) {
    if (!registry->IsSilent()) {
        CSound* cue = registry->FindCue(key);
        if (cue != NULL) {
            PlaySoundCueIfElapsed(cue, volumePercent, 0, 0, looping);
        }
    }
}

RVA(0x00018d30, 0xcd)
i32 CBootyState::OnEnter(i32 previousState) {
    while (ShowCursor(false) >= 0)
        ;
    if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
        return 0;
    }
    m_world->GetDisplayBuffers()->CopyOverlayToBack();
    FadeSineToBuffer(0x50, 0x3e8, 0, true);

    PlayCueAtVolume(
        g_gameReg->World()->SoundRegistry(),
        "BOOTY_LOOP",
        g_gameReg->GetSoundVolume(),
        true
    );
    return 1;
}

RVA(0x00018e40, 0x81)
i32 CBootyState::OnExit(i32 nextState) {
    CSound* found = m_world->SoundRegistry()->FindCue("BOOTY_LOOP");
    if (found && found->IsPlaying()) {
        found->GetSound()->RampVolumeTo(0, 0x1f4, true);
        while (found->IsPlaying()) {
            m_world->SoundRegistry()->TickVolumeRamps();
        }
    }
    return 1;
}

RVA(0x00018f00, 0x4fb)
b32 CBootyState::ShowSecretBonusMessage() {
    if (m_showCampaignSecret && g_gameReg->GetGameStats()->IsGamePerfect()) {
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

        CString code(g_bootyCheatMessages[24].m_encodedCode);
        CString description(g_bootyCheatMessages[24].m_description);
        for (i32 i = 0; i < code.GetLength(); i++) {
            code.SetAt(i, static_cast<char>(code[i] - 0x3d));
        }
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
            static_cast<i32>(g_gameReg->GetGameStats()->CurrentAreaCoinRatio() * 100.0f);
        i32 area = (g_gameReg->GetGameStats()->GetLevelNumber() - 1) / 4;
        i32 cheatCount = (coinPercent >= 100) ? 3 : ((coinPercent >= 50) ? 2 : 1);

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
            } else if (cheatCount == 2) {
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
            i32 index = area * 3 + cheat;
            CString code(g_bootyCheatMessages[index].m_encodedCode);
            CString description(g_bootyCheatMessages[index].m_description);
            for (i32 i = 0; i < code.GetLength(); i++) {
                code.SetAt(i, static_cast<char>(code[i] - 0x3d));
            }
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
    m_warpStonePieceIndex = (g_gameReg->GetGameStats()->GetLevelNumber() - 1) % 4;
    m_pieceOrbitRadius = 200;
    m_pieceOrbitAngle = 0;
    m_pieceOrbitX = 0;
    m_pieceOrbitY = 0;
    for (i = 0; i < 4; i++) {
        m_warpStonePieceSprites[i] = g_gameReg->World()->ChildGroup()->CreateSprite(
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

// @early-stop
RVA(0x000196c0, 0x1d3)
b32 CBootyState::UpdateWarpstonez() {
    i32 i;
    if (m_skipAnimations) {
        for (i = 0; i <= m_warpStonePieceIndex; i++) {
            SetScreenX(m_warpStonePieceSprites[i], g_bootyLetterCoords[i].m_x);
            SetScreenY(m_warpStonePieceSprites[i], g_bootyLetterCoords[i].m_y);
            m_warpStonePieceSprites[i]->SetSortKey(1);
        }
        SetScreenX(m_warpStoneGlitterSprite, g_bootyLetterCoords[m_warpStonePieceIndex].m_x);
        SetScreenY(m_warpStoneGlitterSprite, g_bootyLetterCoords[m_warpStonePieceIndex].m_y);
        return true;
    }

    double angle = (m_pieceOrbitAngle + 225.0f) * 0.017453292;
    m_pieceOrbitX = static_cast<i32>(
        sin(angle) * m_pieceOrbitRadius + g_bootyLetterCoords[m_warpStonePieceIndex].m_x
    );
    m_pieceOrbitY = static_cast<i32>(
        cos(angle) * m_pieceOrbitRadius + g_bootyLetterCoords[m_warpStonePieceIndex].m_y
    );
    m_pieceOrbitAngle += 5;
    double progress = m_pieceOrbitAngle * 0.002;
    m_pieceOrbitRadius = static_cast<i32>(350.0 - progress * 350.0);

    for (i = 0; i < m_warpStonePieceIndex; i++) {
        SetScreenX(m_warpStonePieceSprites[i], g_bootyLetterCoords[i].m_x);
        SetScreenY(m_warpStonePieceSprites[i], g_bootyLetterCoords[i].m_y);
    }

    SetScreenX(m_warpStoneGlitterSprite, m_pieceOrbitX);
    SetScreenY(m_warpStoneGlitterSprite, m_pieceOrbitY);
    SetScreenX(m_warpStonePieceSprites[i], m_pieceOrbitX);
    SetScreenY(m_warpStonePieceSprites[i], m_pieceOrbitY);

    UpdateRunningGruntz();

    if (m_pieceOrbitRadius == 0) {
        m_warpStonePieceSprites[i]->SetSortKey(1);
        return true;
    }
    return false;
}

// @early-stop
RVA(0x00019920, 0x1f0)
b32 CBootyState::InitRunningGruntz() {
    CShadeTable* shadeTable = g_gameReg->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), false);
    if (shadeTable == NULL) {
        return false;
    }

    for (i32 i = 0; i < 8; i++) {
        m_sprintSprites[i] = CreateSimpleAnimationSprite(2);
        if (m_sprintSprites[i] == NULL) {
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

        m_sprintSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_" + direction + "_WALK");
        m_sprintSprites[i]->SetAnimationByName("GAME_GRUNTSPRINT", false);
        m_sprintSprites[i]->SetDrawFill(SHADE_PAL_16, shadeTable);

        i32 x, y;
        PickGruntSprintStartPosition(static_cast<GruntDirection>(i + 1), &x, &y);
        SetScreenX(m_sprintSprites[i], x);
        SetScreenY(m_sprintSprites[i], y);
    }
    return true;
}

RVA(0x00019b90, 0xf8)
b32 CBootyState::UpdateRunningGruntz() {
    i32 i;
    if (m_skipAnimations) {
        for (i = 0; i < 8; i++) {
            m_sprintSprites[i]->Hide();
        }
        return true;
    }
    for (i = 0; i < 8; i++) {
        i32 x = m_sprintSprites[i]->m_screenX;
        i32 y = m_sprintSprites[i]->m_screenY;
        if (x < 0 || x > SCREEN_W_PX || y < 0 || y > SCREEN_H_PX) {
            m_sprintSprites[i]->Hide();
        } else {
            switch (i + 1) {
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
            SetScreenX(m_sprintSprites[i], x);
            SetScreenY(m_sprintSprites[i], y);
        }
    }
    return true;
}

// @early-stop
RVA(0x00019cd0, 0x200)
void CBootyState::PickGruntSprintStartPosition(GruntDirection direction, i32* outX, i32* outY) {
    if (!outX || !outY) {
        return;
    }
    i32 flip;
    switch (direction) {
        case DIR_NORTH:
            *outX = g_gameReg->GetRandomNumber() % 0x281;
            *outY = SCREEN_H_PX;
            return;
        case DIR_SOUTH:
            *outX = g_gameReg->GetRandomNumber() % 0x281;
            *outY = 0;
            return;
        case DIR_EAST:
            *outX = 0;
            *outY = g_gameReg->GetRandomNumber() % 0x1e1;
            return;
        case DIR_WEST:
            *outX = SCREEN_W_PX;
            *outY = g_gameReg->GetRandomNumber() % 0x1e1;
            return;
        case DIR_NORTHEAST:
            flip = g_gameReg->GetRandomNumber() % 2;
            if (flip) {
                *outX = 0;
                *outY = g_gameReg->GetRandomNumber() % 0xf1 + SCREEN_HALF_H_PX;
                return;
            }
            *outX = g_gameReg->GetRandomNumber() % 0x141;
            *outY = SCREEN_H_PX;
            return;
        case DIR_NORTHWEST:
            flip = g_gameReg->GetRandomNumber() % 2;
            if (flip) {
                *outX = SCREEN_W_PX;
                *outY = g_gameReg->GetRandomNumber() % 0xf1 + SCREEN_HALF_H_PX;
                return;
            }
            *outX = g_gameReg->GetRandomNumber() % 0x141 + SCREEN_HALF_W_PX;
            *outY = SCREEN_H_PX;
            return;
        case DIR_SOUTHEAST:
            flip = g_gameReg->GetRandomNumber() % 2;
            if (flip) {
                *outX = g_gameReg->GetRandomNumber(0, SCREEN_HALF_W_PX);
                *outY = 0;
                return;
            }
            *outX = 0;
            *outY = g_gameReg->GetRandomNumber(0, SCREEN_HALF_H_PX);
            return;
        case DIR_SOUTHWEST:
            if (g_gameReg->GetRandomNumber(0, 1)) {
                *outX = g_gameReg->GetRandomNumber(0, SCREEN_HALF_W_PX) + SCREEN_HALF_W_PX;
                *outY = 0;
                return;
            }
            *outX = SCREEN_W_PX;
            *outY = g_gameReg->GetRandomNumber(0, SCREEN_HALF_H_PX);
            return;
    }
}

RVA(0x00019f50, 0xb2)
i32 CGruntzMgr::GetRandomNumber(i32 lo, i32 hi) {
    if ((hi - lo + 1) == 0) {
        if (::GetRandomNumber() & 1) {
            return lo;
        } else {
            return hi;
        }
    }
    return (::GetRandomNumber() % (hi - lo + 1)) + lo;
}

// @early-stop
RVA(0x0001a040, 0x55e)
b32 CBootyState::InitScores() {
    CShadeTable* shadeTable = g_gameReg->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), false);
    if (shadeTable == NULL) {
        return false;
    }
    CShadeTable* toyShadeTable = g_gameReg->GruntPalettes()->GetShadeTable(IDX(TINT_ORANGE), true);

    CRezDir* goKartImagez = m_gruntResources->GetDirFromPath("IMAGEZ_GOKARTGRUNT");
    if (goKartImagez == NULL) {
        return false;
    }
    m_world->GetImageRegistry()->LoadImageSetsFromTree(goKartImagez, "GRUNTZ_GOKARTGRUNT", "_");

    m_statIcons[IDX(BOOTYSTAT_TIME)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_TIME)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_TIME)]->SetImageSetByName("GAME_INGAMEICONZ_POWERUPZ_STOPWATCH");
    m_statIcons[IDX(BOOTYSTAT_TIME)]->SetAnimationByName("GAME_CYCLE100", false);
    m_statIcons[IDX(BOOTYSTAT_TIME)]->Hide();

    m_statIcons[IDX(BOOTYSTAT_SECRETZ)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_SECRETZ)] == NULL) {
        return false;
    }
    CLightMgr* lightMgr = g_gameReg->GetLightFxMgr();
    CShadeTable* secretShadeTable =
        lightMgr->GetShadeTable(g_buteMgr.GetInt("Wormhole", "SecretColor", LMCT_RED));
    m_statIcons[IDX(BOOTYSTAT_SECRETZ)]->SetImageSetByName("GAME_WORMHOLE");
    m_statIcons[IDX(BOOTYSTAT_SECRETZ)]->SetAnimationByName("GAME_TELEPORTER", false);
    m_statIcons[IDX(BOOTYSTAT_SECRETZ)]->Hide();
    m_statIcons[IDX(BOOTYSTAT_SECRETZ)]->SetDrawFill(SHADE_DST_BY_SRC_16, secretShadeTable);

    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->SetImageSetByName("GRUNTZ_EXITZ");
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->SetAnimationByName("GAME_GRUNTFLEX", false);
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->SetDrawFill(SHADE_PAL_16, shadeTable);
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_EXITED)]->Hide();

    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->SetImageSetByName("GRUNTZ_NORMALGRUNT_DEATH");
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->SetAnimationByName("GAME_GRUNTTWITCH", false);
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->SetDrawFill(SHADE_PAL_16, shadeTable);
    m_statIcons[IDX(BOOTYSTAT_GRUNTZ_LOST)]->Hide();

    m_statIcons[IDX(BOOTYSTAT_TOOLZ)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_TOOLZ)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_TOOLZ)]->SetImageSetByName("GAME_INGAMEICONZ_TOOLZ_GAUNTLETZ");
    m_statIcons[IDX(BOOTYSTAT_TOOLZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_statIcons[IDX(BOOTYSTAT_TOOLZ)]->SetDrawFill(SHADE_PAL_16, shadeTable);
    m_statIcons[IDX(BOOTYSTAT_TOOLZ)]->Hide();

    m_statIcons[IDX(BOOTYSTAT_TOYZ)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_TOYZ)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_TOYZ)]->SetImageSetByName("GAME_INGAMEICONZ_TOYZ_BEACHBALLZ");
    m_statIcons[IDX(BOOTYSTAT_TOYZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_statIcons[IDX(BOOTYSTAT_TOYZ)]->SetDrawFill(SHADE_PAL_16, shadeTable);
    m_statIcons[IDX(BOOTYSTAT_TOYZ)]->Hide();

    m_statIcons[IDX(BOOTYSTAT_POWERUPZ)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_POWERUPZ)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_POWERUPZ)]->SetImageSetByName("GAME_INGAMEICONZ_POWERUPZ_ROIDZ");
    m_statIcons[IDX(BOOTYSTAT_POWERUPZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_statIcons[IDX(BOOTYSTAT_POWERUPZ)]->SetDrawFill(SHADE_PAL_16, shadeTable);
    m_statIcons[IDX(BOOTYSTAT_POWERUPZ)]->Hide();

    m_statIcons[IDX(BOOTYSTAT_COINZ)] = CreateSimpleAnimationSprite(0);
    if (m_statIcons[IDX(BOOTYSTAT_COINZ)] == NULL) {
        return false;
    }
    m_statIcons[IDX(BOOTYSTAT_COINZ)]->SetImageSetByName("GAME_INGAMEICONZ_POWERUPZ_COIN");
    m_statIcons[IDX(BOOTYSTAT_COINZ)]->SetAnimationByName("GAME_CYCLE100", false);
    m_statIcons[IDX(BOOTYSTAT_COINZ)]->SetDrawFill(SHADE_PAL_16, shadeTable);
    m_statIcons[IDX(BOOTYSTAT_COINZ)]->Hide();

    for (i32 i = 0; i < IDX(BOOTYSTAT_COUNT); i++) {
        m_bombSprites[i] = CreateSimpleAnimationSprite(2);
        if (m_bombSprites[i] == NULL) {
            return false;
        }
        m_bombSprites[i]->SetImageSetByName("GRUNTZ_BOMBGRUNT_WEST_ITEM");
        m_bombSprites[i]->SetAnimationByName("GAME_GRUNTBOMBSPRINT", false);
        m_bombSprites[i]->SetDrawFill(SHADE_PAL_16, shadeTable);
        SetScreenX(m_bombSprites[i], SCREEN_W_PX + 70);
        SetScreenY(
            m_bombSprites[i],
            (g_bootyStatValueRects[i].top + g_bootyStatValueRects[i].bottom) / 2
        );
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
        m_goKartSprites[i]->SetDrawFill(SHADE_PAL_16, toyShadeTable);
        SetScreenX(m_goKartSprites[i], -70);
        SetScreenY(
            m_goKartSprites[i],
            (g_bootyStatValueRects[i].top + g_bootyStatValueRects[i].bottom) / 2
        );
        m_goKartSprites[i]->Hide();
    }
    return true;
}

RVA(0x0001a700, 0x6b6)
b32 CBootyState::UpdateScores() {
    i32 i;
    if (m_skipAnimations) {
        if (m_statRowIndex == IDX(BOOTYSTAT_COUNT)) {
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
            m_statIcons[i]->Show();
            SetScreenX(m_statIcons[i], g_bootyStatIconPositions[i].m_x);
            SetScreenY(m_statIcons[i], g_bootyStatIconPositions[i].m_y);

            CRect rect(g_bootyStatLabelRects[i]);
            CString text = g_bootyStatLabels[i];
            m_statLabelVisible[i] = true;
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
            rect = g_bootyStatValueRects[i];
            FormatStatValue(&text, static_cast<BootyStatRow>(i));
            m_readyFlags[i] = true;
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
            if (i < m_statRowIndex) {
                continue;
            }
            if (i != m_statRowIndex
                || m_explosionSprites[i]->GetAnimationCursor().GetAnimation() == NULL) {
                m_explosionSprites[i]->Show();
                m_explosionSprites[i]->SetAnimationByName("GAME_EXPLOSION1", false);
                SetScreenX(
                    m_explosionSprites[i],
                    (g_bootyStatValueRects[i].left + g_bootyStatValueRects[i].right) / 2
                );
                SetScreenY(
                    m_explosionSprites[i],
                    (g_bootyStatValueRects[i].top + g_bootyStatValueRects[i].bottom) / 2 - 16
                );
                if (!explosionHeard) {
                    g_gameReg->World()->SoundRegistry()->PlayCue("GAME_EXPLOSION1");
                    explosionHeard = true;
                }
            }
        }
        m_statRowIndex = IDX(BOOTYSTAT_COUNT);
        return true;
    }

    if (m_statRowIndex < IDX(BOOTYSTAT_COUNT)) {
        if (m_statRowIndex == 0
            && (m_bombSprites[0]->IsHidden() || m_goKartSprites[0]->IsHidden())) {
            m_bombSprites[0]->Show();
            m_goKartSprites[0]->Show();
        }
        SetScreenX(m_bombSprites[m_statRowIndex], GetScreenX(m_bombSprites[m_statRowIndex]) - 10);
        i32 goKartX = m_goKartSprites[m_statRowIndex]->m_screenX + 10;
        m_goKartSprites[m_statRowIndex]->m_screenX = goKartX;

        if (!m_statLabelVisible[m_statRowIndex]
            && goKartX >= (g_bootyStatLabelRects[m_statRowIndex].right
                           + g_bootyStatLabelRects[m_statRowIndex].left)
                              / 2) {
            m_statLabelVisible[m_statRowIndex] = true;
            CRect rect(g_bootyStatLabelRects[m_statRowIndex]);
            CString text = g_bootyStatLabels[m_statRowIndex];
            m_statLabelVisible[m_statRowIndex] = true;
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
        if (!m_readyFlags[m_statRowIndex]
            && goKartX >= g_bootyStatIconPositions[m_statRowIndex].m_x) {
            m_readyFlags[m_statRowIndex] = true;
            m_statIcons[m_statRowIndex]->Show();
            SetScreenX(m_statIcons[m_statRowIndex], g_bootyStatIconPositions[m_statRowIndex].m_x);
            SetScreenY(m_statIcons[m_statRowIndex], g_bootyStatIconPositions[m_statRowIndex].m_y);
        }
    }

    for (i = 0; i < m_statRowIndex; i++) {
        if (m_explosionSprites[i]->GetAnimationCursor().IsComplete()) {
            m_explosionSprites[i]->Hide();
        }
    }

    for (i = m_statRowIndex; i < IDX(BOOTYSTAT_COUNT); i++) {
        if (GetScreenX(m_goKartSprites[i]) >= GetScreenX(m_bombSprites[i])) {
            CString text;
            CRect rect(g_bootyStatValueRects[i]);
            FormatStatValue(&text, static_cast<BootyStatRow>(i));
            m_readyFlags[i] = true;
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
            SetScreenX(
                m_explosionSprites[i],
                (g_bootyStatValueRects[i].left + g_bootyStatValueRects[i].right) / 2
            );
            SetScreenY(
                m_explosionSprites[i],
                (g_bootyStatValueRects[i].top + g_bootyStatValueRects[i].bottom) / 2 - 16
            );
            m_bombSprites[i]->Hide();
            m_goKartSprites[i]->Hide();
            m_statRowIndex++;
            PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), "GAME_EXPLOSION1");
            if (m_statRowIndex >= IDX(BOOTYSTAT_COUNT)) {
                return true;
            }
            m_bombSprites[m_statRowIndex]->Show();
            m_goKartSprites[m_statRowIndex]->Show();
        }
    }
    return false;
}

RVA(0x0001af70, 0x3e0)
void CBootyState::FormatStatValue(CString* text, BootyStatRow row) {
    switch (row) {
        case BOOTYSTAT_TIME: {
            u32 seconds = STAT(SumElapsedTimeForCurrentArea, m_elapsedTimeMs) / MILLIS_PER_SECOND;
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

// @early-stop
RVA(0x0001b450, 0x1ac)
i32 CBootyState::InitWarp() {
    if (g_gameReg->GetGameStats()->IsCustomLevel() != false) {
        return 1;
    }
    if (g_gameReg->GetGameStats()->GetLevelNumber() > IDX(QUESTLEVEL_LAST)) {
        return 1;
    }
    CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(0, 0);
    if (sel == NULL) {
        return 0;
    }
    for (i32 i = 0; i < WARPLETTER_COUNT; i++) {
        m_letterRevealSprites[i] = CreateSimpleAnimationSprite(1);
        if (m_letterRevealSprites[i] == NULL) {
            return 0;
        }
        m_letterRevealSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_NORTH_WALK");
        m_letterRevealSprites[i]->SetAnimationByName("GRUNTZ_NORMALGRUNT_WALK", 0);
        m_letterRevealSprites[i]->Hide();
        CSprite* anim = m_letterRevealSprites[i];
        anim->SetDrawFill(SHADE_PAL_16, sel);
        m_letterPlaceholderSprites[i] = CreateSimpleAnimationSprite(1);
        if (m_letterPlaceholderSprites[i] == NULL) {
            return 0;
        }
        RVA_DYNINIT(0x0001b670, 0xa, s_buf)
        DATA(0x0022af0c)
        static CString s_buf;
        const char* prefix = (i < (g_gameReg->GetGameStats()->GetLevelNumber() - 1) % 4 + 1)
                                 ? "GAME_INGAMEICONZ_"
                                 : "BOOTY_DIM";
        s_buf.Format("%sSECRET%c", prefix, g_bootyWarpLetterCharacters[i]);
        m_letterPlaceholderSprites[i]->SetImageSetByName(s_buf);
        m_letterPlaceholderSprites[i]->SetAnimationByName("GAME_CYCLE100", 0);
        SetScreenX(m_letterPlaceholderSprites[i], g_bootyWarpLetterX[i] + 0xfa);
        SetScreenY(m_letterPlaceholderSprites[i], 0xdc);
    }
    return 1;
}

// @early-stop
RVA(0x0001b690, 0x7e0)
i32 CBootyState::UpdateWarp() {
    CStatsMgr* gameStats = g_gameReg->GetGameStats();
    if (gameStats->IsCustomLevel() != false) {
        return 1;
    }
    i32 levelNumber = gameStats->GetLevelNumber();
    if (levelNumber > 0x24) {
        return 1;
    }
    if (m_warpLetterIndex >= WARPLETTER_COUNT) {
        return 1;
    }

    if (m_skipAnimations != false) {

        if (levelNumber < 0x24) {
            for (i32 i = 0; i < WARPLETTER_COUNT; i++) {
                if (i <= (g_gameReg->GetGameStats()->GetLevelNumber() - 1) % 4) {
                    m_letterPlaceholderSprites[i]->Hide();
                    SetScreenX(m_letterRevealSprites[i], g_bootyWarpLetterX[i]);
                    SetScreenY(m_letterRevealSprites[i], 0xdc);
                    m_letterRevealSprites[i]->Show();
                    if ((g_gameReg->GetGameStats())->GotWarpLetter(i) == 0) {
                        m_letterRevealSprites[i]->SetImageSetByName(
                            "GRUNTZ_NORMALGRUNT_SOUTH_IDLE"
                        );
                        m_letterRevealSprites[i]->SetAnimationByName("GRUNTZ_NORMALGRUNT_IDLE4", 0);
                    } else {
                        CString letter;
                        switch (static_cast<WarpLetter>(i)) {
                            case WARPLETTER_W:
                                letter = "W";
                                break;
                            case WARPLETTER_A:
                                letter = "A";
                                break;
                            case WARPLETTER_R:
                                letter = "R";
                                break;
                            case WARPLETTER_P:
                                letter = "P";
                                break;
                        }
                        m_letterRevealSprites[i]->SetImageSetByName("GRUNTZ_PICKUPS");
                        m_letterRevealSprites[i]->SetAnimationByName("GRUNTZ_PICKUPS_" + letter, 0);
                    }
                } else {
                    SetScreenX(m_letterPlaceholderSprites[i], g_bootyWarpLetterX[i]);
                    SetScreenY(m_letterPlaceholderSprites[i], 0xdc);
                    m_letterPlaceholderSprites[i]->Show();
                    m_letterRevealSprites[i]->Hide();
                }
            }
        }
        m_warpLetterIndex = 4;
        return 1;
    }

    if (m_letterPlaceholderSprites[0]->m_screenX != g_bootyWarpLetterX[0]) {
        for (i32 k = 0; k < 4; k++) {
            m_letterPlaceholderSprites[k]->m_screenX -= 10;
        }
    }
    if (m_warpLetterIndex == 0 && m_letterRevealSprites[0]->IsHidden()) {
        m_letterRevealSprites[0]->Show();
        SetScreenX(m_letterRevealSprites[0], g_bootyWarpLetterX[0]);
        SetScreenY(m_letterRevealSprites[0], 0x1f4);
    }

    if (m_missingLetterSoundStarted == false
        && m_letterRevealSprites[m_warpLetterIndex]->m_screenY <= 0x195) {
        if ((g_gameReg->GetGameStats())->GotWarpLetter(m_warpLetterIndex) == 0) {
            m_missingLetterSoundStarted = true;
            CSoundMgr* ss = g_gameReg->World()->SoundRegistry();
            ss->PlayCue("GRUNTZ_WANDGRUNT_WANDZGRUNTUI1D");
        }
    }

    if (m_missingLetterSoundStarted != false) {
        CSoundMgr* ss = g_gameReg->World()->SoundRegistry();
        CSound* res = ss->FindCue("GRUNTZ_WANDGRUNT_WANDZGRUNTUI1D");
        if (res == NULL) {
            return 1;
        }
        if (res->IsPlaying() != 0) {
            m_letterPlaceholderSprites[m_warpLetterIndex]->m_stateFlags ^= SPRITE_STATE_NO_DRAW;
        } else {
            m_letterPlaceholderSprites[m_warpLetterIndex]->Hide();
        }
    }

    if (m_letterRevealStarted == false
        && m_letterRevealSprites[m_warpLetterIndex]->m_screenY <= 0xdc) {
        {
            CString letter;
            switch (static_cast<WarpLetter>(m_warpLetterIndex)) {
                case WARPLETTER_W:
                    letter = "W";
                    break;
                case WARPLETTER_A:
                    letter = "A";
                    break;
                case WARPLETTER_R:
                    letter = "R";
                    break;
                case WARPLETTER_P:
                    letter = "P";
                    break;
            }
            CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(0, 0);
            if (sel != NULL) {
                if ((g_gameReg->GetGameStats())->GotWarpLetter(m_warpLetterIndex) != 0) {
                    PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), "GAME_FLAGRISE");
                    m_letterRevealSprites[m_warpLetterIndex]->SetImageSetByName("GRUNTZ_PICKUPS");
                    m_letterRevealSprites[m_warpLetterIndex]->SetAnimationByName(
                        "GRUNTZ_PICKUPS_" + letter,
                        0
                    );
                    CSprite* g = m_letterRevealSprites[m_warpLetterIndex];
                    g->SetDrawFill(SHADE_PAL_16, sel);
                    m_letterPlaceholderSprites[m_warpLetterIndex]->Hide();
                    g_gameReg->VoiceMgr()
                        ->PlayVoice(NULL, 0x3bf, GetRandomNumber() % 0x11, 1, -1, -1);
                    m_letterRevealStarted = true;
                } else {
                    m_letterRevealSprites[m_warpLetterIndex]->SetImageSetByName(
                        "GRUNTZ_NORMALGRUNT_SOUTH_IDLE"
                    );
                    m_letterRevealSprites[m_warpLetterIndex]->SetAnimationByName(
                        "GRUNTZ_NORMALGRUNT_IDLE4",
                        0
                    );
                    CSprite* g = m_letterRevealSprites[m_warpLetterIndex];
                    g->SetDrawFill(SHADE_PAL_16, sel);
                    m_letterPlaceholderSprites[m_warpLetterIndex]->Hide();
                    m_warpLetterIndex++;
                    g_gameReg->VoiceMgr()->PlayVoice(NULL, 0x441, 0, 1, -1, -1);
                    if (m_warpLetterIndex == g_gameReg->GetGameStats()->GetLevelNumber() % 4) {
                        m_warpLetterIndex = 4;
                        return 1;
                    }
                    if (m_warpLetterIndex < 4) {
                        m_letterRevealSprites[m_warpLetterIndex]->Show();
                        SetScreenX(
                            m_letterRevealSprites[m_warpLetterIndex],
                            g_bootyWarpLetterX[m_warpLetterIndex]
                        );
                        SetScreenY(m_letterRevealSprites[m_warpLetterIndex], 0x1f4);
                        m_missingLetterSoundStarted = false;
                        m_letterRevealStarted = false;
                    }
                }
            }
        }
    } else if (m_letterRevealStarted != false) {

        CAniAdvanceCursor* cursor = &m_letterRevealSprites[m_warpLetterIndex]->GetAnimationCursor();
        if (cursor->IsComplete()) {
            m_warpLetterIndex++;
            if (m_warpLetterIndex == g_gameReg->GetGameStats()->GetLevelNumber() % 4) {
                m_warpLetterIndex = 4;
                return 1;
            }
            if (m_warpLetterIndex < 4) {
                m_letterRevealSprites[m_warpLetterIndex]->Show();
                SetScreenX(
                    m_letterRevealSprites[m_warpLetterIndex],
                    g_bootyWarpLetterX[m_warpLetterIndex]
                );
                SetScreenY(m_letterRevealSprites[m_warpLetterIndex], 0x1f4);
                m_letterRevealStarted = false;
                m_missingLetterSoundStarted = false;
            }
        }
    } else {
        i32 nextY = m_letterRevealSprites[m_warpLetterIndex]->m_screenY;
        nextY -= 3;
        m_letterRevealSprites[m_warpLetterIndex]->m_screenY = nextY;
    }
    return 0;
}

RVA(0x0001c070, 0x59)
i32 CBootyState::InitPerfect() {
    CSprite* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        static_cast<i32>(0xffffff7e),
        0xf0,
        0x64,
        "SimpleAnimation",
        WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE
    );
    m_bootyPerfectSprite = spr;
    if (!spr) {
        return 0;
    }
    spr->SetImageSetByName("BOOTY_PERFECT");
    m_bootyPerfectSprite->SetAnimationByName("GAME_CYCLE100", 0);
    return 1;
}

RVA(0x0001c0f0, 0xd5)
i32 CBootyState::UpdatePerfect() {
    if (!g_gameReg->GetGameStats()->IsLevelPerfect(-1)) {
        return 1;
    }
    CSprite* st = m_bootyPerfectSprite;
    i32 phase = st->m_screenX;
    if (phase == static_cast<i32>(0xffffff7e)) {
        PlayCueAtVolume(
            g_gameReg->World()->SoundRegistry(),
            "BOOTY_PERFECT",
            g_gameReg->GetSoundVolume(),
            false
        );
    }
    if (phase >= 0x302) {
        m_bootyPerfectSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return 1;
    }
    m_bootyPerfectSprite->m_screenX = phase + 0xa;
    return 1;
}

RVA(0x0001c210, 0x540)
i32 CBootyState::OnUpdate() {
    IDirectDrawSurface* frameSurf =
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frameSurf == NULL || frameSurf->IsLost() != 0) {
        if (OnRestore() == 0) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 0x459);
            return 0;
        }
    }
    SoundStream* snd = m_world->GetSoundStream();
    if (snd != NULL) {
        i32 now = static_cast<i32>(timeGetTime());
        snd->TickVolumeRamps(now);
        snd->TickStreams(now);
    }

    i64 elapsed = static_cast<i64>(g_frameTime) - m_frameTiming.GetStartTime();
    if (elapsed < m_frameTiming.GetInterval()) {
        return 0;
    }
    m_frameTiming.Start(0x21);

    switch (m_sequencePhase) {
        case BOOTYSEQ_START: {
            m_sequencePhase = BOOTYSEQ_WARPSTONEZ;
            CSoundMgr* set = g_gameReg->World()->SoundRegistry();
            set->PlayCue("BOOTY_WARP");
        }
            // FALL THROUGH

        case BOOTYSEQ_WARPSTONEZ: {
            if (UpdateWarpstonez() == 0) {
                break;
            }
            m_sequencePhase = BOOTYSEQ_SCORES;
            CSoundMgr* set = g_gameReg->World()->SoundRegistry();
            set->PlayCue("BOOTY_BOOM");
            if (m_showAreaSummary != false
                && g_gameReg->GetGameStats()->IsCurrentAreaComplete() != false
                && g_levelBias100 == false) {
                RECT rc;
                SET_RECT_COMPONENTS(rc, 0, 0x24, 0x1ea, 0x64);
                CString s("World Completed!");
                m_completionTitleVisible = true;
                DrawTextToOverlaySurface(m_world, &s, &rc, 0x82, 1, 0xff, 0xff, 0, 1);
            } else {
                RECT rc;
                SET_RECT_COMPONENTS(rc, 0, 0x24, 0x1ea, 0x64);
                CString s("Level Completed!");
                m_completionTitleVisible = true;
                DrawTextToOverlaySurface(m_world, &s, &rc, 0x82, 1, 0xff, 0xff, 0, 1);
            }
        }
        // FALL THROUGH
        case BOOTYSEQ_SCORES:
            UpdateRunningGruntz();
            if (UpdateScores() == 0) {
                break;
            }
            m_sequencePhase = BOOTYSEQ_WARP;
        // FALL THROUGH
        case BOOTYSEQ_WARP:
            UpdateScores();
            if (UpdateWarp() == 0) {
                break;
            }
            m_sequencePhase = BOOTYSEQ_FINISHED;
            break;
        case BOOTYSEQ_FINISHED: {
            UpdateScores();
            UpdateWarp();
            UpdatePerfect();
            if (m_completionHintHandled == false
                && g_gameReg->GetGameStats()->IsCustomLevel() == false) {
                CString s;
                RECT rc;
                CStatsMgr* gameStats = g_gameReg->GetGameStats();
                if (gameStats->GetLevelNumber() > IDX(QUESTLEVEL_LAST)) {

                    if (gameStats->IsCurrentAreaComplete() != false) {
                        s = "You have completed training! Now, grab the pebble from my hand.";
                    } else {
                        s = "You are closer to achieving mastery! Keep training!";
                    }
                    SetRect(&rc, 0x194, 0xaa, 0x263, SCREEN_H_PX);
                } else {
                    if (gameStats->IsCurrentAreaComplete() != false) {
                        if (gameStats->GotAllWarpLetters()) {
                            s.Format(
                                "WARP letterz recovered! Prepare to receive your cheat codez!"
                            );
                        } else {
                            s = "WARP letterz not recovered! No cheatz for you.";
                        }
                    } else if (gameStats->m_warpLetterFound != false) {
                        s = "Keep finding those WARP letterz!";
                    } else {
                        s = "Collect all four WARP letterz to receive secret bonus!";
                    }
                    SetRect(&rc, 0x194, 0xe6, 0x263, SCREEN_H_PX);
                }
                m_completionHintVisible = true;
                DrawTextToOverlaySurface(m_world, &s, &rc, 0x6e, 1, 0xff, 0xff, 0, 1);
                m_completionHintHandled = true;
            } else if (g_gameReg->GetGameStats()->IsCustomLevel() != false) {
                m_completionHintHandled = true;
            }
            break;
        }
        case BOOTYSEQ_SECRET_BONUS:
            return 1;
    }

    m_world->ChildGroup()->UpdateObjects(1);
    m_world->ChildGroup()->RenderChildren(m_world->GetDisplayBuffers()->GetBackBuffer());
    CDisplayBuffers* dt = m_world->GetDisplayBuffers();
    FlipFrontAndRestoreOverlay(dt);
    m_world->SoundRegistry()->TickVolumeRamps();
    return 1;
}

RVA(0x0001c8a0, 0xec)
i32 CBootyState::OnRestore() {
    if (CState::OnRestore() == 0) {
        return 0;
    }
    while (ShowCursor(false) >= 0) {
    }
    CRezDir* booty = StateResources()->GetDirFromPath("IMAGEZ");
    if (booty == NULL) {
        return 0;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(booty, "BOOTY", "_") == -1) {
        return 0;
    }
    CRezDir* gruntz = m_gruntResources->GetDirFromPath("IMAGEZ");
    if (gruntz == NULL) {
        return 0;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(gruntz, "GRUNTZ", "_") == -1) {
        return 0;
    }
    if (m_sequencePhase != BOOTYSEQ_SECRET_BONUS) {
        if (LoadScreen("bg", 0, 0, 0, 0, true) == 0) {
            return 0;
        }
        UpdateText();
    } else {
        ShowSecretBonusMessage();
    }
    m_world->GetDisplayBuffers()->CopyOverlayToBack();
    FadeSineToBuffer(0x50, 0x3e8, 0, true);
    return 1;
}

RVA(0x0001c9d0, 0x351)
void CBootyState::UpdateText() {
    for (i32 i = 0; i < 8; i++) {
        if (m_statLabelVisible[i]) {
            CRect r1(g_bootyStatLabelRects[i]);
            CString t(g_bootyStatLabels[i]);
            DrawTextToOverlaySurface(m_world, &t, &r1, 0x78, 1, 0xff, 0xff, 0, 1);
        }
        if (m_readyFlags[i]) {
            CRect r2(g_bootyStatValueRects[i]);
            CString t2;
            FormatStatValue(&t2, static_cast<BootyStatRow>(i));
            DrawTextToOverlaySurface(m_world, &t2, &r2, 0x78, 1, 0xff, 0xff, 0, 1);
        }
    }

    if (m_completionTitleVisible) {
        if (g_gameReg->GetGameStats()->IsCurrentAreaComplete() != false) {
            RECT r = {0, 0x24, 0x1ea, 0x64};
            CString s("World Completed!");
            DrawTextToOverlaySurface(m_world, &s, &r, 0x82, 1, 0xff, 0xff, 0, 1);
        } else {
            RECT r = {0, 0x24, 0x1ea, 0x64};
            CString s("Level Completed!");
            DrawTextToOverlaySurface(m_world, &s, &r, 0x82, 1, 0xff, 0xff, 0, 1);
        }
    }

    if (g_gameReg->GetGameStats()->IsCustomLevel() == false && m_completionHintVisible != false) {
        CString s;
        RECT r;
        CStatsMgr* gameStats = g_gameReg->GetGameStats();
        if (gameStats->GetLevelNumber() > IDX(QUESTLEVEL_LAST)) {
            if (gameStats->IsCurrentAreaComplete() != false) {
                s = "You have completed training! Now, grab the pebble from my hand.";
            } else {
                s = "You are closer to achieving mastery! Keep training!";
            }
            SetRect(&r, 0x194, 0xaa, 0x263, SCREEN_H_PX);
        } else {
            if (gameStats->IsCurrentAreaComplete() != false) {
                if ((gameStats)->GotAllWarpLetters()) {
                    s.Format("WARP letterz recovered! Prepare to receive your cheat codez!");
                } else {
                    s = "WARP letterz not recovered! No cheatz for you.";
                }
            } else {
                if (gameStats->m_warpLetterFound != false) {
                    s = "Keep finding those WARP letterz!";
                } else {
                    s = "Collect all four WARP letterz to receive secret bonus!";
                }
            }
            SetRect(&r, 0x194, 0xe6, 0x263, SCREEN_H_PX);
        }
        DrawTextToOverlaySurface(m_world, &s, &r, 0x6e, 1, 0xff, 0xff, 0, 1);
    }
}

RVA(0x0001ce10, 0xc)
i32 CBootyState::OnRebuild() {
    return IsValid() != 0;
}

RVA(0x0001ce30, 0x1d)
i32 CBootyState::OnPaint() {
    if (IsValid() == 0) {
        return 0;
    }
    return CState::OnPaint() != 0;
}

// @early-stop
RVA(0x0001ce60, 0x460)
b32 CBootyState::HandleContinueInput() {
    i32 i;
    if (m_sequencePhase != BOOTYSEQ_FINISHED && m_sequencePhase != BOOTYSEQ_SECRET_BONUS) {
        m_skipAnimations = true;
        return true;
    }
    if (g_gameReg->GetGameStats()->IsCustomLevel()) {
        PostMessage(g_gameReg->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    } else {
        if (!m_showAreaSummary && g_gameReg->GetGameStats()->IsCurrentAreaComplete()) {
            m_showAreaSummary = true;
            g_gameReg->World()->SoundRegistry()->PlayCue("GRUNTZ_WANDGRUNT_WANDZGRUNTI3A");
            if (g_gameReg->GetGameStats()->GetLevelNumber() < IDX(QUESTLEVEL_LAST)) {
                for (i = 0; i < WARPLETTER_COUNT; i++) {
                    m_letterPlaceholderSprites[i]->Hide();
                    SetScreenX(m_letterRevealSprites[i], g_bootyWarpLetterX[i]);
                    SetScreenY(m_letterRevealSprites[i], 220);
                    m_letterRevealSprites[i]->Show();
                    if (!g_gameReg->GetGameStats()->GotWarpLetter(i)) {
                        m_letterRevealSprites[i]->SetImageSetByName(
                            "GRUNTZ_NORMALGRUNT_SOUTH_IDLE"
                        );
                        m_letterRevealSprites[i]->SetAnimationByName(
                            "GRUNTZ_NORMALGRUNT_IDLE4",
                            false
                        );
                    } else {
                        CString letter;
                        switch (static_cast<WarpLetter>(i)) {
                            case WARPLETTER_W:
                                letter = "W";
                                break;
                            case WARPLETTER_A:
                                letter = "A";
                                break;
                            case WARPLETTER_R:
                                letter = "R";
                                break;
                            case WARPLETTER_P:
                                letter = "P";
                                break;
                        }
                        m_letterRevealSprites[i]->SetImageSetByName("GRUNTZ_PICKUPS");
                        m_letterRevealSprites[i]->SetAnimationByName(
                            "GRUNTZ_PICKUPS_" + letter,
                            false
                        );
                    }
                }
            }
            for (i = 0; i < 4; i++) {
                SetScreenX(m_warpStonePieceSprites[i], g_bootyLetterCoords[i].m_x);
                SetScreenY(m_warpStonePieceSprites[i], g_bootyLetterCoords[i].m_y);
                m_warpStonePieceSprites[i]->Show();
            }
            if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
                return false;
            }
            UpdateText();
            m_world->GetDisplayBuffers()->CopyOverlayToBack();
            m_world->ChildGroup()->RenderChildren(m_world->GetDisplayBuffers()->GetBackBuffer());
            m_world->GetDisplayBuffers()->CopyBackToOverlay();
            FadeSineToBuffer(80, 1000, 0, true);
            if (!LoadScreen("bg", 0, 0, 0, 0, true)) {
                return false;
            }
            UpdateText();
            return true;
        }
        if (m_showAreaSummary && g_gameReg->GetGameStats()->IsCurrentAreaComplete()
            && g_gameReg->GetGameStats()->GetLevelNumber() < IDX(QUESTLEVEL_LAST)
            && m_sequencePhase == BOOTYSEQ_FINISHED
            && g_gameReg->GetGameStats()->GotAllWarpLetters()) {
            if (!ShowSecretBonusMessage()) {
                return false;
            }
            m_world->GetDisplayBuffers()->CopyOverlayToBack();
            FadeSineToBuffer(80, 1000, 0, true);
            m_sequencePhase = BOOTYSEQ_SECRET_BONUS;
            return true;
        }
        if (m_sequencePhase == BOOTYSEQ_SECRET_BONUS && g_gameReg->GetGameStats()->IsGamePerfect()
            && !m_showCampaignSecret) {
            m_showCampaignSecret = true;
            if (!ShowSecretBonusMessage()) {
                return false;
            }
            m_world->GetDisplayBuffers()->CopyOverlayToBack();
            FadeSineToBuffer(80, 1000, 0, true);
            return true;
        }
        if (g_gameReg->GetGameStats()->GetLevelNumber() == IDX(QUESTLEVEL_CAMPAIGN_LAST)) {
            CSoundMgr* registry = m_world->SoundRegistry();
            if (registry->GetSoundStream() != NULL) {
                registry->GetSoundStream()->StopAllStreams();
            }
            g_gameReg->PlayMovie(IDX(MOVIE_ENTRY_ENDING));
            PostMessage(g_gameReg->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_SHOW_HELP), 0);
        } else {
            g_gameReg->SetGameLevel(
                g_gameReg->GetGameStats()->GetLevelNumber() % IDX(QUESTLEVEL_TRAINING_LAST) + 1,
                false,
                1
            );
        }
    }
    return true;
}

RVA(0x0001d3e0, 0x8)
i32 CBootyState::OnLButtonDown(u16, i32, i32) {
    return HandleContinueInput();
}

RVA(0x0001d400, 0x8)
i32 CBootyState::OnRButtonDown(u16, i32, i32) {
    return HandleContinueInput();
}

RVA(0x0001d420, 0x8)
i32 CBootyState::OnKeyDown(i32, long) {
    return HandleContinueInput();
}

RVA(0x0001d440, 0xd7d)
i32 CMultiBootyState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return 0;
    }
    m_mgr->EnsureStandardVideoMode(false);
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_BOOTY");
    if (!m_stateResources) {
        return 0;
    }
    m_gameResources = m_resourceArchive->GetDirFromPath("GAME");
    if (!m_gameResources) {
        return 0;
    }
    m_gruntResources = m_resourceArchive->GetDirFromPath("GRUNTZ");
    if (!m_gruntResources) {
        return 0;
    }
    {
        char area[128];
        sprintf(
            area,
            "AREA%i",
            IDX(LevelAreaForLevel(g_gameReg->GetGameStats()->GetLevelNumber()))
        );
        m_levelResources = m_resourceArchive->GetDirFromPath(area);
    }
    if (!m_levelResources) {
        return 0;
    }
    m_world->ChildGroup()->ClearChildren();
    {
        CRezDir* soundz = m_stateResources->GetDir("SOUNDZ");
        if (!soundz) {
            return 0;
        }
        m_world->SoundRegistry()->LoadFromTree(static_cast<CRezDir*>(soundz), "BOOTY", "_");
    }
    while (ShowCursor(false) >= 0) {
    }
    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 0x40);

    m_reserved1b4 = 0;
    for (i32 i = 0; i < 4; i++) {
        if (g_gameReg->GetPlayer(i).HasJoinedRound() == false) {
            continue;
        }
        CShadeTable* tint =
            g_gameReg->GruntPalettes()->GetShadeTable(IDX(g_gameReg->GetPlayer(i).GetColor()), 0);
        if (tint == NULL) {
            return 0;
        }
        CString key;

        m_puddleSprites[i] = CreateSimpleAnimationSprite(0);
        if (m_puddleSprites[i] == NULL) {
            return 0;
        }
        m_puddleSprites[i]->SetImageSetByName("GRUNTZ_GRUNTPUDDLE");
        m_puddleSprites[i]->SetAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2", 0);
        (m_puddleSprites[i])->SetDrawFill(SHADE_PAL_16, tint);
        m_puddleSprites[i]->Hide();

        if (i == GetWinningPlayerIndex()) {
            m_gruntSprites[i] = CreateSimpleAnimationSprite(0);
            if (m_gruntSprites[i] == NULL) {
                return 0;
            }
            m_gruntSprites[i]->SetImageSetByName("GRUNTZ_EXITZ");
            m_gruntSprites[i]->SetAnimationByName("GAME_GRUNTFLEX", 0);
            (m_gruntSprites[i])->SetDrawFillReversed(SHADE_PAL_16, tint);
            m_gruntSprites[i]->Hide();
        } else {
            key.Format(
                "GRUNTZ_NORMALGRUNT_IDLE%d",
                (g_gameReg->GetRandomNumber() % 2 != 0) ? 1 : 4
            );
            m_gruntSprites[i] = CreateSimpleAnimationSprite(0);
            if (m_gruntSprites[i] == NULL) {
                return 0;
            }
            m_gruntSprites[i]->SetImageSetByName("GRUNTZ_NORMALGRUNT_SOUTH_IDLE");
            m_gruntSprites[i]->SetAnimationByName(key, 0);
            (m_gruntSprites[i])->SetDrawFill(SHADE_PAL_16, tint);
            m_gruntSprites[i]->Hide();
        }

        BuildPickupIconKey(&key, IDX(g_gameReg->GetGameStats()->GetMostCollectedTool(i)));
        m_toolIcons[i] = CreateSimpleAnimationSprite(0);
        if (m_toolIcons[i] == NULL) {
            return 0;
        }
        m_toolIcons[i]->SetImageSetByName(key);
        m_toolIcons[i]->SetAnimationByName("GAME_CYCLE100", 0);
        (m_toolIcons[i])->SetDrawFill(SHADE_PAL_16, tint);
        m_toolIcons[i]->Hide();

        {
            CShadeTable* iconTint = g_gameReg->GruntPalettes()->GetShadeTable(0x10, 0);
            if (iconTint == NULL) {
                return 0;
            }
            BuildPickupIconKey(&key, IDX(g_gameReg->GetGameStats()->GetMostCollectedToy(i)));
            m_toyIcons[i] = CreateSimpleAnimationSprite(0);
            if (m_toyIcons[i] == NULL) {
                return 0;
            }
            m_toyIcons[i]->SetImageSetByName(key);
            m_toyIcons[i]->SetAnimationByName("GAME_CYCLE100", 0);
            (m_toyIcons[i])->SetDrawFill(SHADE_PAL_16, iconTint);
            m_toyIcons[i]->Hide();

            BuildPickupIconKey(
                &key,
                IDX(g_gameReg->GetGameStats()->GetMostCollectedTimedPowerup(i))
            );
            m_timedPowerupIcons[i] = CreateSimpleAnimationSprite(0);
            if (m_timedPowerupIcons[i] == NULL) {
                return 0;
            }
            m_timedPowerupIcons[i]->SetImageSetByName(key);
            m_timedPowerupIcons[i]->SetAnimationByName("GAME_CYCLE100", 0);
            (m_timedPowerupIcons[i])->SetDrawFill(SHADE_PAL_16, iconTint);
            m_timedPowerupIcons[i]->Hide();

            BuildPickupIconKey(&key, IDX(g_gameReg->GetGameStats()->GetMostCollectedCurse(i)));
            m_curseIcons[i] = CreateSimpleAnimationSprite(0);
            if (m_curseIcons[i] == NULL) {
                return 0;
            }
            m_curseIcons[i]->SetImageSetByName(key);
            m_curseIcons[i]->SetAnimationByName("GAME_CYCLE100", 0);
            (m_curseIcons[i])->SetDrawFill(SHADE_PAL_16, iconTint);
            m_curseIcons[i]->Hide();
        }

        SetScreenX(m_puddleSprites[i], g_bootyPuddlePos[i].m_x);
        SetScreenY(m_puddleSprites[i], g_bootyPuddlePos[i].m_y);
        m_puddleSprites[i]->Show();
        SetScreenX(m_gruntSprites[i], g_bootyGruntPos[i].m_x);
        SetScreenY(m_gruntSprites[i], g_bootyGruntPos[i].m_y);
        m_gruntSprites[i]->Show();
        SetScreenX(m_toolIcons[i], g_bootyToolPos[i].m_x);
        SetScreenY(m_toolIcons[i], g_bootyToolPos[i].m_y);
        m_toolIcons[i]->Show();
        SetScreenX(m_toyIcons[i], g_bootyToyPos[i].m_x);
        SetScreenY(m_toyIcons[i], g_bootyToyPos[i].m_y);
        m_toyIcons[i]->Show();
        SetScreenX(m_timedPowerupIcons[i], g_bootyTimedPowerupPos[i].m_x);
        SetScreenY(m_timedPowerupIcons[i], g_bootyTimedPowerupPos[i].m_y);
        m_timedPowerupIcons[i]->Show();
        SetScreenX(m_curseIcons[i], g_bootyCursePos[i].m_x);
        SetScreenY(m_curseIcons[i], g_bootyCursePos[i].m_y);
        m_curseIcons[i]->Show();
    }

    for (i32 t = 0; t < 4; t++) {
        CString tabKey;
        CString flagKey;
        CPlayerSlot* pl = &g_gameReg->GetPlayer(t);
        CShadeTable* tint = g_gameReg->GruntPalettes()->GetShadeTable(IDX(pl->GetColor()), 0);
        if (tint == NULL) {
            return 0;
        }
        tabKey.Format("GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_HEAD%d", t + 1);
        flagKey.Format("GAME_FORTRESSFLAGZ_%s", static_cast<const char*>(GetWarlordName(t)));

        m_tabSprites[t] =
            g_gameReg->World()
                ->ChildGroup()
                ->CreateSprite(0, 0, 0, 0, "DoNothing", WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE);
        if (m_tabSprites[t] == NULL) {
            return 0;
        }
        m_tabSprites[t]->SetImageSetByName(tabKey);
        m_tabSprites[t]->SetAnimationByName("GAME_CYCLE100", 0);
        (m_tabSprites[t])->SetDrawFill(SHADE_PAL_16, tint);
        m_tabSprites[t]->Hide();

        m_flagSprites[t] =
            g_gameReg->World()
                ->ChildGroup()
                ->CreateSprite(0, 0, 0, 0, "DoNothing", WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE);
        if (m_flagSprites[t] == NULL) {
            return 0;
        }
        m_flagSprites[t]->SetImageSetByName(flagKey);
        m_flagSprites[t]->SetAnimationByName("GAME_CYCLE100", 0);
        (m_flagSprites[t])->SetDrawFill(SHADE_PAL_16, tint);
        m_flagSprites[t]->Hide();

        SetScreenX(m_tabSprites[t], g_bootyTabPos[t].m_x);
        SetScreenY(m_tabSprites[t], g_bootyTabPos[t].m_y);
        m_tabSprites[t]->SetImageFrame((pl->HasJoinedRound() != false) ? 1 : 2);
        m_tabSprites[t]->Show();
    }

    CShadeTable* tint = g_gameReg->GruntPalettes()->GetShadeTable(
        IDX(g_gameReg->GetPlayer(GetWinningPlayerIndex()).GetColor()),
        0
    );
    if (tint == NULL) {
        return 0;
    }
    m_winnerFortSprite = CreateSimpleAnimationSprite(0);
    if (m_winnerFortSprite == NULL) {
        return 0;
    }
    m_winnerFortSprite->SetImageSetByName("LEVEL_FORT");
    m_winnerFortSprite->SetAnimationByName("GAME_CYCLE100", 0);
    m_winnerFortSprite->SetDrawFill(SHADE_PAL_16, tint);
    m_winnerFortSprite->Hide();
    SetScreenX(m_winnerFortSprite, 0x64);
    SetScreenY(m_winnerFortSprite, 0x64);
    m_winnerFortSprite->Show();

    CString joyKey;
    CString bootyKey;
    joyKey.Format(
        "GRUNTZ_WARLORDZ_%s_JOY",
        static_cast<const char*>(GetWarlordName(GetWinningPlayerIndex()))
    );
    bootyKey.Format(
        "GRUNTZ_WARLORDZ_%s_BOOTY",
        static_cast<const char*>(GetWarlordName(GetWinningPlayerIndex()))
    );
    m_winnerWarlordSprite = CreateSimpleAnimationSprite(0);
    if (m_winnerWarlordSprite == NULL) {
        return 0;
    }
    m_winnerWarlordSprite->SetImageSetByName(joyKey);
    m_winnerWarlordSprite->SetAnimationByName(bootyKey, 0);
    m_winnerWarlordSprite->SetDrawFill(SHADE_PAL_16, tint);
    m_winnerWarlordSprite->Hide();
    SetScreenX(m_winnerWarlordSprite, 0x64);
    SetScreenY(m_winnerWarlordSprite, 0x64);
    CSprite* sorted = m_winnerWarlordSprite;
    sorted->SetSortKey(SORTKEY_BOOTY_WARLORD);
    m_winnerWarlordSprite->Show();

    const Coord* flagPos = g_bootyFlagPos;
    i32 w = 0;
    do {
        i32 held = g_gameReg->GetGameStats()->CountAllFlagCaptures(w);
        i32 placed = 0;
        for (i32 c = 0; c < 4; c++) {
            if (g_gameReg->GetGameStats()->GetFlagCapture(w, c) != 0) {
                i32 spread[3][3];
                spread[0][0] = 0;
                spread[0][1] = 0;
                spread[0][2] = 0;
                spread[1][0] = -1;
                spread[1][1] = 1;
                spread[1][2] = 0;
                spread[2][0] = -2;
                spread[2][1] = 0;
                spread[2][2] = 2;
                SetScreenX(m_flagSprites[c], (spread[held - 1][placed] << 4) + flagPos->m_x);
                SetScreenY(m_flagSprites[c], flagPos->m_y);
                m_flagSprites[c]->Show();
                placed++;
            }
        }
        w++;
        flagPos++;
    } while (flagPos != g_bootyFlagPos + 4);
    return 1;
}

RVA(0x0001e520, 0x3e)
void CMultiBootyState::Term() {

    CSoundMgr* reg = m_world->SoundRegistry();
    if (reg->GetSoundStream()) {
        reg->GetSoundStream()->StopAllStreams();
    }
    m_world->SoundRegistry()->RemoveWithPrefix("BOOTY", "_");

    m_mgr->VoiceMgr()->StopAll();
    CState::Term();
}

RVA(0x0001e570, 0xb4)
i32 CMultiBootyState::OnEnter(i32 previousState) {
    i32 ok = LoadScreen("multi", 0, 0, 0, 0, true);
    if (!ok) {
        return ok;
    }
    m_world->GetDisplayBuffers()->CopyOverlayToBack();
    FadeSineToBuffer(0x50, 0x3e8, 0, true);

    PlayCueAtVolume(
        g_gameReg->World()->SoundRegistry(),
        "BOOTY_LOOP",
        g_gameReg->GetSoundVolume(),
        true
    );
    return 1;
}

RVA(0x0001e660, 0x81)
i32 CMultiBootyState::OnExit(i32 nextState) {
    CSound* found = m_world->SoundRegistry()->FindCue("BOOTY_LOOP");
    if (found && found->IsPlaying()) {
        found->GetSound()->RampVolumeTo(0, 0x1f4, true);
        while (found->IsPlaying()) {
            m_world->SoundRegistry()->TickVolumeRamps();
        }
    }
    return 1;
}

RVA(0x0001e720, 0x400)
void CMultiBootyState::BuildPickupIconKey(CString* imageSetName, i32 pickupType) {
    *imageSetName = "GAME_INGAMEICONZ_";
    switch (static_cast<PickupType>(pickupType)) {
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
CString CMultiBootyState::GetWarlordName(i32 id) {
    switch (static_cast<WarlordOwner>(id)) {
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
    i32 playerIndex = 0;
    while (playerIndex < 4) {
        CPlayerSlot* player = &g_gameReg->GetPlayer(playerIndex);
        if (player->HasJoinedRound() != false && player->IsEliminated() == false) {
            return player->GetPlayerIndex();
        }
        playerIndex++;
    }
    return 0;
}

// @early-stop
RVA(0x0001ed30, 0x5ac)
void CMultiBootyState::DrawBattleStats() {
    CString s;
    CRect rc;
    i32 i;
    i32 c;

    for (i = 0; i < 4; i++) {
        if (g_gameReg->GetPlayer(i).HasJoinedRound() != false) {
            s.Format("%d", sumRun(g_gameReg->GetGameStats()->GetCursePickupCounts(i), 4));
            rc.CopyRect(&s_curseCountRects[i]);
            DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);

            s.Format("%d", sumRun(g_gameReg->GetGameStats()->GetTimedPowerupPickupCounts(i), 7));
            rc.CopyRect(&s_powerupCountRects[i]);
            DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);

            s.Format("%d", sumRun(g_gameReg->GetGameStats()->GetToyPickupCounts(i), 10));
            rc.CopyRect(&s_toyCountRects[i]);
            DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);

            s.Format("%d", sumRun(g_gameReg->GetGameStats()->GetToolPickupCounts(i), 22));
            rc.CopyRect(&s_toolCountRects[i]);
            DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);

            s.Format("%d", g_gameReg->GetGameStats()->m_gruntzSpawnedByPlayer[i]);
            rc.CopyRect(&s_gruntCountRects[i]);
            DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);

            s.Format("%d", (g_gameReg->GetGameStats())->GetKillz(i));
            rc.CopyRect(&s_killCountRects[i]);
            DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);
        }
    }

    for (c = 0; c < IDX(BATTLEROW_COUNT); c++) {
        BattleStatRow row = static_cast<BattleStatRow>(c);
        switch (row) {
            case BATTLEROW_FORTZ:
                s = "Fortz:";
                break;
            case BATTLEROW_KILLZ:
                s = "Killz:";
                break;
            case BATTLEROW_GRUNTZ:
                s = "Gruntz:";
                break;
            case BATTLEROW_TOOLZ:
                s = "Toolz:";
                break;
            case BATTLEROW_TOYZ:
                s = "Toyz:";
                break;
            case BATTLEROW_POWERUPZ:
                s = "Powerupz:";
                break;
            case BATTLEROW_CURSEZ:
                s = "Cursez:";
                break;
        }
        rc.CopyRect(&s_battleStatLabelRects[c]);
        DrawTextToOverlaySurface(m_world, &s, &rc, 0x78, 1, 0xff, 0xff, 0, 1);
    }

    for (i = 0; i < 4; i++) {
        CPlayerSlot* player = &g_gameReg->GetPlayer(i);
        if (player->HasJoinedRound() != false) {
            i32 color;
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
            s.Format("%s", static_cast<const char*>(player->GetName()));
            rc.CopyRect(&s_playerNameRects[i]);
            DrawTextToOverlaySurface(
                m_world,
                &s,
                &rc,
                0x64,
                0,
                color & 0xff,
                (color >> 8) & 0xff,
                (color >> 0x10) & 0xff,
                1
            );
        }
    }

    s.Format("BATTLE STATZ");
    rc.top = 0xf;
    rc.bottom = 0x73;
    rc.left = 0x96;
    rc.right = SCREEN_W_PX;
    DrawTextToOverlaySurface(m_world, &s, &rc, 0x82, 1, 0xff, 0xff, 0, 1);
}

RVA(0x0001f480, 0x1e9)
i32 CMultiBootyState::OnUpdate() {
    IDirectDrawSurface* frameSurf =
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frameSurf == NULL || frameSurf->IsLost() != 0) {
        if (OnRestore() == 0) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 0x459);
            return 0;
        }
    }
    if (m_sequenceState == BOOTYSEQ_START) {
        DrawBattleStats();
        m_sequenceState = BOOTYSEQ_FINISHED;
    }
    m_world->ChildGroup()->UpdateObjects(1);
    m_world->ChildGroup()->RenderChildren(m_world->GetDisplayBuffers()->GetBackBuffer());

    u32 secs = g_gameReg->GetGameStats()->m_elapsedTimeMs / MILLIS_PER_SECOND;
    CString s;
    RECT rc;
    SetRect(&rc, 8, 0x41, 0xcb, 0xae);
    if (secs / 3600 != 0) {
        s.Format("%d:%2.2d:%2.2d", secs / 3600, (secs / 60) % 60, secs % 60);
    } else {
        s.Format("%d:%2.2d", secs / 60, secs % 60);
    }
    DrawTextToBackSurface(m_world, &s, &rc, 0x6e, 1, 0xff, 0xff, 0, 1);

    CDisplayBuffers* dt = m_world->GetDisplayBuffers();
    FlipFrontAndRestoreOverlay(dt);
    m_world->SoundRegistry()->TickVolumeRamps();
    return 1;
}

RVA(0x0001f6f0, 0x10b)
i32 CMultiBootyState::OnRestore() {
    if (!CState::OnRestore()) {
        return 0;
    }

    while (ShowCursor(false) >= 0)
        ;

    CRezDir* tree = StateResources()->GetDirFromPath("IMAGEZ");
    if (!tree) {
        return 0;
    }
    CImageSetRegistry* reg = m_world->GetImageRegistry();
    if (reg->ReloadImageSetsFromTree(tree, "BOOTY", "_") == -1) {
        return 0;
    }

    tree = m_gruntResources->GetDirFromPath("IMAGEZ");
    if (!tree) {
        return 0;
    }
    reg = m_world->GetImageRegistry();
    if (reg->ReloadImageSetsFromTree(tree, "GRUNTZ", "_") == -1) {
        return 0;
    }

    tree = m_levelResources->GetDirFromPath("IMAGEZ");
    if (!tree) {
        return 0;
    }
    reg = m_world->GetImageRegistry();
    if (reg->ReloadImageSetsFromTree(tree, "LEVEL", "_") == -1) {
        return 0;
    }

    if (!LoadScreen("multi", 0, 0, 0, 0, true)) {
        return 0;
    }

    DrawBattleStats();
    m_world->GetDisplayBuffers()->CopyOverlayToBack();
    FadeSineToBuffer(0x50, 0x3e8, 0, true);
    return 1;
}

RVA(0x0001f850, 0xc)
i32 CMultiBootyState::OnRebuild() {
    return IsValid() != 0;
}

RVA(0x0001f870, 0x1d)
i32 CMultiBootyState::OnPaint() {
    if (IsValid() == 0) {
        return 0;
    }
    return CState::OnPaint() != 0;
}

RVA(0x0001f8a0, 0x30)
i32 CMultiBootyState::HandleContinueInput() {
    if (m_sequenceState == BOOTYSEQ_FINISHED) {
        PostMessageA(g_gameReg->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    }
    return 1;
}

RVA(0x0001f8e0, 0x8)
i32 CMultiBootyState::OnLButtonDown(u16, i32, i32) {
    return HandleContinueInput();
}

RVA(0x0001f900, 0x8)
i32 CMultiBootyState::OnRButtonDown(u16, i32, i32) {
    return HandleContinueInput();
}

RVA(0x0001f920, 0x8)
i32 CMultiBootyState::OnKeyDown(i32, long) {
    return HandleContinueInput();
}

RVA(0x0001f940, 0x4c)
i32 CSound::Play(i32 volumePercent, i32 panPercent, i32 frequencyOffsetPercent, b32 looping) {
    return PlaySoundCueIfElapsed(this, volumePercent, panPercent, frequencyOffsetPercent, looping);
}
