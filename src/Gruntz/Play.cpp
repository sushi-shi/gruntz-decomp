#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Play.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DDSurfaceCaps.h>
#include <DDrawMgr/DDPalette.h>
#include <Gruntz/StringId.h>
#include <Wap32/DebugTiming.h>
#include <Wwd/DynamicMgr.h>
#include <DinMgr2/DirectInputMgr.h>
#include <DinMgr2/InputMgrPtr.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Font/FontSel.h>
#include <Globals.h>
#include <Gruntz/ActionOptions.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Wap/AniMgr.h>
#include <Gruntz/BlockedMaskPreset.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/ChatBox.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/VisualAndMarkerLogic.h>
#include <Gruntz/ToobSpikez.h>
#include <Gruntz/StatusBarSprite.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/GruntIndicatorLogic.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzMgrMacros.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/InitLevel.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MgrAutoScroll.h>
#include <Gruntz/MiniMap.h>
#include <Gruntz/MovieEntryId.h>
#include <Gruntz/Multi.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/PlayHudLayoutPx.h>
#include <Gruntz/PlayInline.h>
#include <Gruntz/PlayIntervalMs.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/ScreenPos.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecordMacros.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/SortKeyLayer.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/TextBounds.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/ToolCursorId.h>
#include <Logic/UserLogic.h>
#include <Gruntz/Utils.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/FortressLogic.h>
#include <Wwd/WorldMgr.h>
#include <Wap/CImage.h>
#include <Ints.h>
#include <Wwd/Archiver.h>
#include <MidiMgr/MidiMgr.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap/Dynamic.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/EngStr.h>
#include <Wap32/ScreenGeometry.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/DynamicMgrLookupInline.h>
#include <Wwd/PageMgr.h>
#include <Wwd/Plane.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WwdFile.h>

#include <ddraw.h>
#include <minmax.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

GZ_ENUM_CONST_BEGIN(EdgeScrollLayout)
    SCROLL_BORDER_X_PX = 12,
    SCROLL_BORDER_Y_PX = 15,
    MAX_SCROLL_STEP_PX = 100
GZ_ENUM_CONST_END(EdgeScrollLayout)

DATA(0x00212610)
i32 g_warpX = WARP_UNSET;
DATA(0x00212614)
i32 g_warpY = WARP_UNSET;
DATA(0x00212618)
static i32 s_lastLevelIndex = -1;

DATA(0x0024c27c)
CPlane* g_backView = NULL;
DATA(0x0024c284)
static u32 s_deactivateProfileMs = 0;
DATA(0x0024c288)
static u32 s_flipProfileMs = 0;

DATA(0x0024c020)
static char s_szCustomText[512];

RVA(0x000c7ec0, 0x5f5)
b32 CPlay::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    if (gameManager == NULL) {
        return false;
    }
    CPlayerSlot* player = gameManager->m_players;
    if (player == NULL) {
        return false;
    }
    player->SetActive(true);
    player->SetHumanControlled(true);
    m_tinyViewportCurseActive = false;
    m_darknessCurseActive = false;
    m_monitorCurseActive = false;
    m_randomColorsCurseActive = false;
    m_viewportResizeMode = VIEW_RESIZE_IDLE;
    m_inputBlocked = true;
    m_cameraBookmarkIndex = CAMERA_BOOKMARK_NONE;
    m_defeatCountdownActive = false;
    m_scrollEdgeActive = 0;
    m_scrollKeysHeld = 0;
    m_levelTimer = NULL;

    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }

    m_chatBox = new CGruntzChatBox;
    if (!m_chatBox->Init(m_world, m_mgr->GetChatMgr())) {
        SAFE_DELETE(m_chatBox)
        return false;
    }
    m_chatBox->SetInputActive(false);
    m_chatBox->SetPos(CHATBOX_WITH_RIGHT_STATUSBAR);

    m_statusBar = new CGruntzStatusBar;
    if (!m_statusBar->Init(m_world)) {
        SAFE_DELETE(m_statusBar)
        return false;
    }

    m_tileTriggers = new CTriggerMgr;
    if (!m_tileTriggers->Init()) {
        SAFE_DELETE(m_tileTriggers)
        return false;
    }

    m_levelTimer = new CLevelTimer;
    if (m_levelTimer == NULL) {
        return false;
    }

    while (ShowCursor(FALSE) >= 0) {
    }
    SetInitialFramePending(true);
    SetReturningToMenu(false);
    SetCompletedFinalLevel(false);
    ClearSaveSlot();
    gameManager->ClearCheats();
    SetSavedGameTimeMs(0);
    m_rngSeed = timeGetTime();
    m_minimap = NULL;
    if (!m_mgr->IsLoadingSaveGame()) {
        m_mgr->SetSaveSlot(NULL);
    }
    if (!SetRezDirs()) {
        return false;
    }
    OnSharedAssetDirectoriesResolved();
    if (!SetLevel(levelIndex, 1)) {
        return false;
    }
    if (!SetCursor(CURSOR_POINTER, false)) {
        return false;
    }
    CSprite* snapSprite = m_cursorSnapSprite;
    if (snapSprite) {
        snapSprite->Hide();
    }
    return true;
}

RVA(0x000c8700, 0x1f4)
void CPlay::Term() {
    i32 i;

    CMiniMap* minimap = m_minimap;
    if (minimap) {
        minimap->Term();
        delete minimap;
        m_minimap = NULL;
    }
    TermLevel();
    if (m_mgr) {
        m_mgr->SetBuiltInBattlezLevel(false);
        m_mgr->m_strWorldFile.Empty();
    }
    m_saveSlot.m_flags = SAVESLOT_EMPTY;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        g_pGruntzMgr->GetPlayer(playerIndex).SetActive(false);
    }
    if (m_mgr && m_mgr->GetChatMgr()) {
        m_mgr->GetChatMgr()->RemoveAll();
    }
    SAFE_DELETE(m_statusBar)
    SAFE_DELETE(m_chatBox)
    SAFE_DELETE(m_tileTriggers)
    FreeLevelTimer();
    FreeStartMarkers();
    for (i32 group = 0; group < PLAYER_SLOT_COUNT; group++) {
        FreePlacedObjectCells(group);
    }
    for (i = 0; i < CameraBookmarkCount(); i++) {
        CPoint* bookmark = CameraBookmarkAt(i);
        if (bookmark != NULL) {
            g_coordPool.Push(bookmark);
        }
    }
    m_cameraBookmarkIndex = CAMERA_BOOKMARK_NONE;
    m_cameraBookmarks.RemoveAll();
    CState::Term();
}

RVA(0x000c8a10, 0x119)
b32 CPlay::OnEnter(i32 previousState) {
    POINT pt;
    GetCursorPos(&pt);
    m_cursorX = pt.x;
    m_cursorY = pt.y;
    while (ShowCursor(false) >= 0) {
    }
    if (previousState == GAMESTATE_HELP) {
        g_frameTime = m_savedGameTimeMs;
        if (!EnterMode(GAMESTATE_HELP)) {
            return false;
        }
        m_redrawFrames = 2;
    } else if (m_loadingScreenVisible == false || m_mgr->GetGameMode() == GAMEMODE_MULTIPLAYER) {
        if (!EnterMode(static_cast<GameStateId>(previousState))) {
            return false;
        }
    }
    while (ShowCursor(false) >= 0) {
    }
    m_statusBarDragActive = false;
    m_cursorOverStatusBar = false;
    m_gruntPlacementActive = false;
    m_pickupPlacementActive = false;
    m_cursorTargetValid = false;
    m_selectionDragActive = false;
    if (m_loadingScreenVisible == false) {
        if (previousState != GAMESTATE_HELP) {
            m_mgr->GetAmbientSoundMgr()->Restart();
        }
        m_mgr->GetGruntMgr()->RestartLoopingSounds();
        m_mgr->GetVoiceMgr()->StopAll();
    }
    return true;
}

RVA(0x000c8b80, 0x11b)
b32 CPlay::OnExit(i32 nextState) {
    m_mgr->GetVoiceMgr()->StopAll();
    m_savedGameTimeMs = g_frameTime;
    if (m_returningToMenu) {
        DoGameOver();
    }
    if (nextState != GAMESTATE_HELP) {
        RECT textRect;
        m_world->GetPageMgr()->GetOverlayPage()->GetSurface()->Fill(0);
        CString text;
        text.LoadString(IDS_PLEASE_WAIT);
        SIZE
        modeSize = m_mgr->GetModeSize();
        textRect.right = modeSize.cx;
        textRect.bottom = modeSize.cy;
        textRect.left = 0;
        textRect.top = 0;
        DrawTextToOverlaySurface(
            m_world,
            &text,
            &textRect,
            IDX(FONTSEL_MEDIUM),
            true,
            255,
            255,
            0,
            true
        );
        DissolveFadeIn(80, 1000, 0, true);
        if (m_mgr && m_mgr->GetGruntMgr()) {
            m_mgr->GetGruntMgr()->RemoveAllGruntz(PLAYER_SLOT_ALL);
        }
    }
    return true;
}

RVA(0x000c8cf0, 0xc14)
b32 CPlay::OnUpdate() {
    m_drewThisFrame = false;
    UpdateDrag(0, m_cursorX, m_cursorY);

    if (m_loadingScreenVisible != false) {
        return true;
    }

    if (m_waitingForStart != false) {
        RestoreCursorBackground();
        LoadScrollSpeedOptions();
        m_world->m_level->ActivateObjects();

        g_engineTimeMs = g_gameClockMs;
        g_engineFrameDelta = g_frameDelta;

        m_world->GetDynamicMgr()->UpdateObjects(false);
        DrawVisibleWorld();
        m_mgr->m_ambientSoundMgr->SetPosition(
            m_world->m_level->m_mainPlane->GetScrollPixelX(),
            m_world->m_level->m_mainPlane->GetScrollPixelY()
        );
        SoundStream* soundStream = m_world->GetSoundStream();
        if (soundStream != NULL) {
            u32 now = timeGetTime();
            soundStream->TickVolumeRamps(now);
            soundStream->TickStreams(now);
        }
        m_tileTriggers->Update(g_frameDelta);
        m_statusBar->Draw();

        if (m_messageBlinkTimer.Expired()) {
            m_messageBlinkVisible = (m_messageBlinkVisible == false);
            m_messageBlinkTimer.Start(MESSAGE_BLINK_INTERVAL_MS);
        }
        if (m_messageBlinkVisible != false) {
            DisplayTextMessage(
                IDS_CONTINUE_PROMPT,
                IDX(FONTSEL_MEDIUM),
                false,
                255,
                255,
                0,
                true,
                NULL
            );
        }

        CVirtPage* backBuffer = m_world->GetPageMgr()->GetBackPage();
        if (backBuffer == NULL) {
            return false;
        }

        m_levelTimer->Update(g_frameDelta);
        m_levelTimer->Draw(backBuffer, true);
        UpdateCursor(g_frameDelta);
        DrawCursor(backBuffer);
        m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
        ScreenPos_Update(g_pGruntzMgr, m_statusBar, m_tinyViewportCurseActive);
        m_world->m_level->DeactivateObjects();
        return true;
    }

    if (m_mgr->IsPaused() == false
        && (g_pGruntzMgr->GetGameMode() == GAMEMODE_MULTIPLAYER || m_levelOverlayOpen == false)) {
        m_levelTimer->Update(g_frameDelta);
        m_mgr->GetCommandMgr()->ProcessAllCommands(0);

        if (m_cursorId == IDX(CURSOR_FLAILINGGRUNT)) {
            if (m_carriedGruntVoiceTimer.Expired()) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    NULL,
                    VOICE_CURSOR_SCARED,
                    VOICE_ANY_VARIANT,
                    true,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
                m_carriedGruntVoiceTimer.Start(CARRIED_GRUNT_VOICE_INTERVAL_MS);
            }
        }

        RestoreCursorBackground();
        ChangeView();

        UpdateAmbientMusic();

        if (m_tinyViewportCurseActive != false) {
            m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
            m_statusBar->Redraw();
        }

        if (m_selectionDragActive == false) {
            if (m_mgr->m_gruntMgr->m_cameraTrackingActive != false) {
                m_mgr->m_gruntMgr->UpdateCameraTracking();
            }
            LoadScrollSpeedOptions();
        }

        ShowCursorSnapSprite();

        if (g_frameDelta > FIXED_SUBSTEP_MS && g_frameDelta < MAX_SUBSTEPPED_FRAME_MS) {
            UpdateLogic();
        } else {
            UpdateWorldFrame();
        }

        m_mgr->m_ambientSoundMgr->SetPosition(
            m_world->m_level->m_mainPlane->GetScrollPixelX(),
            m_world->m_level->m_mainPlane->GetScrollPixelY()
        );
        SoundStream* soundStream = m_world->GetSoundStream();
        if (soundStream != NULL) {
            u32 now = timeGetTime();
            soundStream->TickVolumeRamps(now);
            soundStream->TickStreams(now);
        }
        DrawWorldView();
        m_tileTriggers->Update(g_frameDelta);
        m_statusBar->Draw();
        m_mgr->GetMapMgr()->UpdateDiagonals(m_mgr);

        DrawMiniMap();

        m_mgr->GetChatMgr()->Update(g_frameDelta);
        CVirtPage* backBuffer = m_world->GetPageMgr()->GetBackPage();
        if (backBuffer == NULL) {
            return false;
        }

        if (m_defeatCountdownActive != false) {
            i32 secondsLeft = m_defeatCountdownTimer.Remaining() / MILLIS_PER_SECOND + 1;
            if (m_defeatCountdownTimer.Expired()) {
                if (m_statusBar->m_destructButtonLocked != false) {
                    g_pGruntzMgr->m_gruntMgr->StartPlayerDefeatSequence(IDX(PLAYER_SLOT_ALL));
                } else {
                    g_pGruntzMgr->m_gruntMgr->StartPlayerDefeatSequence(g_curPlayer);
                }

                m_levelTimer->Stop();
                m_statusBar->LockDestructButton(false);
                m_defeatCountdownActive = false;

                i32 warlordId = g_pGruntzMgr->m_players[0].m_warlordObjectId;
                if (warlordId != 0) {
                    CDynamic* warlord =
                        g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(warlordId);
                    if (warlord != NULL && warlord->m_logicRecord->UserLogic() != NULL) {
                        static_cast<CWarlord*>(warlord->m_logicRecord->UserLogic())->SetDeath();
                    }
                }
            } else {
                CString text;
                text.Format("%d", secondsLeft);
                CRect box(g_pGruntzMgr->m_world->m_level->GetViewportRect());
                DrawTextToBackSurface(
                    g_pGruntzMgr->m_world,
                    &text,
                    &box,
                    IDX(FONTSEL_LARGE),
                    true,
                    255,
                    255,
                    0,
                    true
                );
            }
        }

        m_levelTimer->Draw(backBuffer, false);
        m_chatBox->Draw(backBuffer);
        DrawDebugStats();
        m_mgr->m_gruntMgr->DrawActionOptions();

        if (m_levelTimeExpired != false && m_statusBar->m_dialogActive == false
            && m_statusBar->m_quitDialogActive == false) {
            if (m_messageBlinkTimer.Expired()) {
                m_messageBlinkVisible = (m_messageBlinkVisible == false);
                m_messageBlinkTimer.Start(MESSAGE_BLINK_INTERVAL_MS);
            }
            if (m_messageBlinkVisible != false) {
                DisplayTextMessage(
                    IDS_TIMES_UP,
                    IDX(FONTSEL_MEDIUM),
                    false,
                    255,
                    255,
                    0,
                    true,
                    NULL
                );
            }
        }

        UpdateCursor(g_frameDelta);
        DrawCursor(backBuffer);
        if (m_selectionDragActive != false) {
            backBuffer->DrawBox(&m_selectionRect, 255);
        }
        m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
        ScreenPos_Update(g_pGruntzMgr, m_statusBar, m_tinyViewportCurseActive);
        CWorldMgr* level = m_world->m_level;
        if (level->m_mainPlane != NULL) {
            level->m_mainPlane->DeactivateDistantObjects();
        }

        if (m_tinyViewportCurseActive != false) {
            if (m_tinyViewportCurseTimer.Expired()) {
                SetTinyViewportCurse(false);
            }
        }
        if (m_darknessCurseActive != false) {
            if (m_darknessCurseTimer.Expired()) {
                DoBlackScreen(false);
            }
        }
        if (m_monitorCurseActive != false) {
            if (m_monitorCurseTimer.Expired()) {
                DoScreenShake(false);
            }
        }
        if (m_randomColorsCurseActive != false) {
            if (m_randomColorsCurseTimer.Expired()) {
                DoRandomColors(false);
            }
        }
        return true;
    }

    RestoreCursorBackground();
    CVirtPage* backBuffer = m_world->GetPageMgr()->GetBackPage();
    if (backBuffer == NULL) {
        return false;
    }
    SoundStream* soundStream = m_world->GetSoundStream();
    if (soundStream != NULL) {
        u32 now = timeGetTime();
        soundStream->TickVolumeRamps(now);
        soundStream->TickStreams(now);
    }
    if (m_helpMessageActive != false) {
        if (m_redrawFrames > 0) {
            m_redrawFrames--;
            DrawVisibleWorld();
            m_statusBar->Draw();
            backBuffer->GetSurface()->ShadeRect(50, NULL);
            DisplayTextMessage(
                m_lastMessageId,
                IDX(FONTSEL_MEDIUM),
                false,
                255,
                255,
                0,
                true,
                NULL
            );
            m_levelTimer->Draw(backBuffer, true);
        }
        UpdateAmbientMusic();
    } else {
        DrawVisibleWorld();
        m_statusBar->Draw();
        if (m_statusBar->m_dialogActive == false && m_statusBar->m_quitDialogActive == false) {
            DisplayTextMessage(
                IDS_GAME_PAUSED,
                IDX(FONTSEL_MEDIUM),
                false,
                255,
                255,
                0,
                true,
                NULL
            );
        }
        m_levelTimer->Draw(backBuffer, true);
    }
    UpdateCursor(g_frameDelta);
    DrawCursor(backBuffer);
    m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
    return true;
}

RVA(0x000c9c20, 0x79)
void CPlay::UpdateWorldFrame() {
    UpdateUserInput();
    CWorldMgr* level = m_world->GetLevel();
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->ActivateVisibleObjects();
    }
    g_engineTimeMs = g_gameClockMs;
    g_engineFrameDelta = g_frameDelta;
    m_world->GetDynamicMgr()->UpdateObjects(false);
    m_mgr->GetGruntMgr()->Update(g_frameDelta);
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_BATTLEZ) {
        g_pGruntzMgr->UpdateBattlez();
    }
    m_statusBar->Update(g_frameDelta);
}

RVA(0x000c9cc0, 0x12e)
i32 CPlay::UpdateLogic() {
    u32 savedNow = g_gameClockMs;
    u32 savedDelta = g_frameDelta;
    u32 savedTime = g_frameTime;

    i32 steps = savedDelta / FIXED_SUBSTEP_MS;
    u32 remainder = savedDelta - steps * FIXED_SUBSTEP_MS;
    if (remainder > 0) {
        steps++;
    }

    u32 now = savedNow - savedDelta;
    u32 time = savedTime - savedDelta;
    for (i32 i = 0; i < steps; i++) {
        u32 delta = (i == steps - 1 && remainder > 0) ? remainder : FIXED_SUBSTEP_MS;
        now += delta;
        time += delta;
        m_mgr->SetTimes(now, delta, time);
        if (i > 0 && i < steps - 1) {
            CWorldMgr* level = m_world->GetLevel();
            if (level->m_mainPlane != NULL) {
                level->m_mainPlane->DeactivateDistantObjects();
            }
        }
        UpdateUserInput();
        CWorldMgr* level = m_world->GetLevel();
        if (level->m_mainPlane != NULL) {
            level->m_mainPlane->ActivateVisibleObjects();
        }
        m_world->GetDynamicMgr()->UpdateObjects(false);
        m_mgr->GetGruntMgr()->Update(g_frameDelta);
        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_BATTLEZ) {
            g_pGruntzMgr->UpdateBattlez();
        }
        m_statusBar->Update(g_frameDelta);
    }
    m_mgr->SetTimes(savedNow, savedDelta, savedTime);
    return steps;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c9e40, 0x1d7)
b32 CPlay::ProfileInputFrame() {
    m_mgr->GetAmbientSoundMgr()->SetPosition(
        m_world->m_level->m_mainPlane->GetScrollPixelX(),
        m_world->m_level->m_mainPlane->GetScrollPixelY()
    );
    u32 inputMs = timeGetTime();
    UpdateUserInput();
    inputMs = timeGetTime() - inputMs;

    u32 activateMs = timeGetTime();
    CWorldMgr* level = m_world->m_level;
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->ActivateVisibleObjects();
    }
    activateMs = timeGetTime() - activateMs;

    u32 updateMs = timeGetTime();
    m_world->GetDynamicMgr()->UpdateObjects(true);
    m_mgr->GetGruntMgr()->Update(g_frameDelta);
    m_statusBar->Update(g_frameDelta);
    updateMs = timeGetTime() - updateMs;

    u32 hitTestMs = timeGetTime();
    hitTestMs = timeGetTime() - hitTestMs;

    u32 drawMs = timeGetTime();
    m_world->m_level->Draw(m_world->GetPageMgr()->GetBackPage(), m_world->GetDynamicMgr());
    drawMs = timeGetTime() - drawMs;

    u32 fixedMs = timeGetTime();
    m_world->GetTransientDrawList()->RenderAndPrune(
        m_world->GetPageMgr()->GetBackPage(),
        m_world->GetPageMgr()->GetOverlayPage()
    );
    fixedMs = timeGetTime() - fixedMs;

    u32 statusBarMs = timeGetTime();
    m_statusBar->Draw();
    statusBarMs = timeGetTime() - statusBarMs;

    g_sDebug1.Format(
        "Input=%i, Activate=%i, Deact=%i, Update=%i, HitTest=%i, Draw=%i, Fixed=%i, "
        "StatusBar=%i, Flip=%i  ",
        inputMs,
        activateMs,
        s_deactivateProfileMs,
        updateMs,
        hitTestMs,
        drawMs,
        fixedMs,
        statusBarMs,
        s_flipProfileMs
    );

    DrawDebugStats();
    s_flipProfileMs = timeGetTime();
    m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
    s_flipProfileMs = timeGetTime() - s_flipProfileMs;
    s_deactivateProfileMs = timeGetTime();
    level = m_world->m_level;
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->DeactivateDistantObjects();
    }
    s_deactivateProfileMs = timeGetTime() - s_deactivateProfileMs;
    ScreenPos_Update(g_pGruntzMgr, m_statusBar, m_tinyViewportCurseActive);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000ca0a0, 0x101)
b32 CPlay::ProfileDeltaFrame() {
    i32 updateCount = 0;
    u32 updateMs = timeGetTime();
    if (g_frameDelta > FIXED_SUBSTEP_MS && g_frameDelta < MAX_SUBSTEPPED_FRAME_MS) {
        updateCount = UpdateLogic();
    } else {
        UpdateWorldFrame();
    }
    updateMs = timeGetTime() - updateMs;
    m_mgr->GetAmbientSoundMgr()->SetPosition(
        m_world->m_level->m_mainPlane->GetScrollPixelX(),
        m_world->m_level->m_mainPlane->GetScrollPixelY()
    );
    u32 drawMs = timeGetTime();
    DrawVisibleWorld();
    drawMs = timeGetTime() - drawMs;
    g_sDebug1.Format(
        "Delta=%i, Update=%i, Draw=%i, NumUpdates=%i    ",
        g_frameDelta,
        updateMs,
        drawMs,
        updateCount
    );
    DrawDebugStats();
    m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);

    CWorldMgr* level = m_world->m_level;
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->DeactivateDistantObjects();
    }
    return true;
}

RVA(0x000ca200, 0xe54)
b32 CPlay::SetLevel(i32 level, i32) {
    b32 areaChanged = false;
    b32 levelChanged = false;
    char name[32];
    // Retail bug: the last group has the number 37, so this is one too small. In Battlez and
    // multiplayer levels the flag of Patton is read and written behind the array, and so is that
    // of a golden or a black brick out of a Gruntz machine.
    b32 loadedAssetGroups[37];

    m_inputBlocked = true;
    g_frameDelta = 0;
    g_gameClockMs = 0;
    g_frameTime = 0;
    g_isSecretLevel = false;
    if (level > SECRET_LEVEL_OFFSET) {
        level -= SECRET_LEVEL_OFFSET;
        g_isSecretLevel = true;
    }

    if (m_levelTimer != NULL) {
        m_levelTimer->Stop();
    }

    m_world->GetSoundMgr()->StopAllStreams();
    m_mgr->GetMidiMgr()->ClearSequences();
    m_mgr->GetAmbientSoundMgr()->RemoveAll();
    m_mgr->GetVoiceMgr()->StopAll();
    m_mgr->GetVoiceMgr()->ClearVoiceSprites();
    m_mgr->DefVideoResolution(false);

    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_MULTIPLAYER) {
        g_curPlayer = IDX(PLAYER_SLOT_0);
        if (g_pGruntzMgr->IsPaused() != false) {
            g_pGruntzMgr->Pause(g_pGruntzMgr->TogglePause(), true);
        }
    }

    for (i32 anchor = 0; anchor < WARPSTONE_PIECE_COUNT; anchor++) {
        m_warpStonePositions[anchor].x = COORD_NONE;
        m_warpStonePositions[anchor].y = COORD_NONE;
    }

    g_engineTimeMs = g_gameClockMs;
    g_engineFrameDelta = g_frameDelta;

    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        CPlayerSlot* player = &m_mgr->GetPlayer(playerIndex);
        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
            player->Init(playerIndex);
            if (playerIndex == 0) {
                player->SetActive(true);
                player->SetJoinedRound(true);
            }
        } else {
            player->SetDropped(false);
            player->SetJoinedRound(player->IsActive());
            player->SetEliminated(false);
        }
    }

    b32 isMultiplayer = GetType() == GAMESTATE_MULTI;
    CMulti* multi = isMultiplayer ? static_cast<CMulti*>(this) : NULL;
    m_initialFramePending = true;
    m_levelIndex = level;
    m_levelArea = LevelAreaForLevel(level);

    g_frameTime = 0;
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_BATTLEZ) {
        srand(timeGetTime());
    }
    g_imagesInSystemMemory = false;
    ScreenPos_Reset();
    g_pGruntzMgr->GetStatsMgr()->Reset();
    g_pGruntzMgr->GetCommandMgr()->m_pendingLocalCommands.RemoveAll();
    g_pGruntzMgr->GetCommandMgr()->RecycleQueuedCommands();
    g_frameTicks = 0;
    m_returnToMenuOnComplete = false;
    m_mgr->SetCustomLevel(false);

    if (!m_mgr->m_strWorldFile.IsEmpty()) {
        if (m_mgr->IsBuiltInBattlezLevel() != false) {
            CRezDir* levels = m_mgr->GetRezMgr()->GetDirFromPath("GAME_BATTLEZ");
            if (levels == NULL) {
                return false;
            }
            CRezItm* item = levels->GetRez(m_mgr->GetExternalWorld(), REZ_TAG_WWD);
            if (item == NULL) {
                return false;
            }
            WwdHeader* header = static_cast<WwdHeader*>(static_cast<void*>(item->Load()));
            if (header == NULL) {
                return false;
            }
            char* digits = header->m_name;
            while (*digits && (*digits < '0' || *digits > '9')) {
                digits++;
            }
            level = atoi(digits);
            item->UnLoad();
        } else if (m_mgr->IsBuiltInMultiplayerLevel() != false) {
            CRezDir* levels = m_mgr->GetRezMgr()->GetDirFromPath("GAME_MULTI");
            if (levels == NULL) {
                return false;
            }
            CRezItm* item = levels->GetRez(m_mgr->GetExternalWorld(), REZ_TAG_WWD);
            if (item == NULL) {
                return false;
            }
            WwdHeader* header = static_cast<WwdHeader*>(static_cast<void*>(item->Load()));
            if (header == NULL) {
                return false;
            }
            char* digits = header->m_name;
            while (*digits && (*digits < '0' || *digits > '9')) {
                digits++;
            }
            level = atoi(digits);
            item->UnLoad();
        } else {
            level = Custom_GetWorldLevel(m_mgr->GetExternalWorld());
            m_returnToMenuOnComplete = true;
            m_mgr->SetCustomLevel(true);
        }

        m_levelIndex = level;
        m_levelArea = LevelAreaForLevel(level);
    }

    sprintf(name, "AREA%i", IDX(m_levelArea));
    m_levelResources = m_resourceArchive->GetDirFromPath(name);
    if (m_levelResources == NULL) {
        return false;
    }

    switch (m_levelArea) {
        case AREA_ROCKY_ROADZ:
        case AREA_GRUNTZICLEZ:
            g_nTileDeath = DEATH_SINK;
            break;
        case AREA_TROUBLE_IN_THE_TROPICZ:
            g_nTileDeath = DEATH_BURN;
            g_nHazardDeath = DEATH_BURN;
            break;
        case AREA_HIGH_ON_SWEETZ:
            g_nTileDeath = DEATH_FALL;
            g_nHazardDeath = DEATH_BURN;
            break;
        case AREA_HIGH_ROLLERZ:
            g_nTileDeath = DEATH_FALL;
            g_nHazardDeath = DEATH_QUICKFALL;
            break;
        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
            g_nTileDeath = DEATH_MELT;
            g_nHazardDeath = DEATH_ELECTROCUTE;
            break;
        case AREA_MINIATURE_MASTERZ:
            g_nTileDeath = DEATH_SINK;
            g_nHazardDeath = DEATH_EXPLODE;
            break;
        case AREA_GRUNTZ_IN_SPACE:
            g_nTileDeath = DEATH_FALL2;
            g_nHazardDeath = DEATH_EXPLODE;
            break;
        default:
            g_nTileDeath = DEATH_SINK;
            g_nHazardDeath = DEATH_REMOVE;
            break;
    }

    CRezDir* stateResources = m_stateResources;
    m_stateResources = m_levelResources;
    UpdateWindow(m_mgr->GetGameWindow()->GetHwnd());

    if (!m_mgr->m_strWorldFile.IsEmpty()) {
        if (m_mgr->IsBuiltInBattlezLevel() == false
            && m_mgr->IsBuiltInMultiplayerLevel() == false) {
            sprintf(name, "CUSTOMLEVEL");
        }
    } else if (level > IDX(QUESTLEVEL_AREA_LAST)) {
        sprintf(name, "TRAINING");
    }

    if (!LoadScreen(name, 0, 0, 0, 0, true)) {
        return false;
    }
    DissolveFadeIn(80, 1000, 0, true);
    DrawBanner();
    m_stateResources = stateResources;
    memset(loadedAssetGroups, 0, sizeof(loadedAssetGroups));
    InitProgressBar();
    UpdateProgressBar(false);
    ClearLevelState();
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!InitLevel(level)) {
        return false;
    }

    areaChanged = !g_pInitLevel->IsSameArea(s_lastLevelIndex);
    levelChanged = level != s_lastLevelIndex;
    if (g_pInitLevel == NULL) {
        return false;
    }
    s_lastLevelIndex = level;

    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadLevelTiles(levelChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (levelChanged != false && g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        UnloadGruntz(multi);
    }
    UpdateProgressBar(false);
    RemoveInputMessages();

    if (!LoadLevelImages(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadGameImages(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadGruntzImages(multi)) {
        return false;
    }
    UpdateProgressBar(false);
    RemoveInputMessages();

    if (!LoadLevelSounds(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadGameSounds(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadGruntzSounds(NULL)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    SetSoundDelays();
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadLevelAnis(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadGameAnis(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadGruntzAnis(NULL)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadWorld(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    m_mgr->RecomputeViewScale();
    CWorldMgr* gameLevel = m_world->GetLevel();
    if (gameLevel->m_mainPlane != NULL) {
        gameLevel->m_mainPlane->ActivateKeepActiveObjects();
    }
    gameLevel = m_world->GetLevel();
    if (gameLevel->m_mainPlane != NULL) {
        gameLevel->m_mainPlane->ActivateVisibleObjects();
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();
    m_mgr->GetMapMgr()->Term();

    CPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
    if (!m_mgr->GetMapMgr()->Init(mainPlane->GetTilesWide(), mainPlane->GetTilesHigh())) {
        return false;
    }
    if (!m_mgr->GetMapMgr()->UpdateDiagonals(m_mgr)) {
        return false;
    }

    if (m_minimap == NULL) {
        m_minimap = new CMiniMap;
        if (!m_minimap->Init(m_mgr, 250)) {
            return false;
        }
    }
    if (!m_minimap->SetTileSetColors(IDX(m_levelArea))) {
        return false;
    }

    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        CString trainingWorld;
        b32 randomizePlayers = true;
        if (trainingWorld.LoadString(IDS_TRAINING_WORLD_NAME)) {
            if (trainingWorld == g_pGruntzMgr->GetExternalWorld()) {
                randomizePlayers = false;
            }
        }
        if (randomizePlayers) {
            RandomizePlayerAssignments();
        }
    }

    if (m_mgr->GetGameMode() == GAMEMODE_BATTLEZ) {
        m_mgr->SetupBattlez();
    }
    m_mgr->GetSaveMgr()->InitializeLevelSlot(&m_saveSlot, m_levelIndex, m_mgr);

    CString key;
    g_pGruntzMgr->GetGruntMgr()->SetLocalWarlord(NULL);
    i32 stage = m_levelIndex - (m_levelIndex - 1) % QUESTLEVEL_PER_AREA;
    for (; stage < m_levelIndex; stage++) {
        key.Format("Level%i", stage);
        g_pGruntzMgr->GetGruntMgr()->AddWarpStonePiece(
            static_cast<WarpStonePiece>(g_ButeMgr.GetInt("WarpStone", key))
        );
    }
    m_statusBar->ResetForLevel(m_levelIndex);

    m_cursorSnapSprite = m_world->GetDynamicMgr()->CreateSprite(
        0,
        0,
        0,
        SORTKEY_CURSOR_SNAP,
        "CursorSnapSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPACE_NO_HIT
    );
    if (m_cursorSnapSprite == NULL) {
        return false;
    }
    m_world->GetDynamicMgr()->UpdateObjects(false);

    if (!isMultiplayer) {
        i32 timerX = SCREEN_W_PX - STATUSBAR_WIDTH_PX - TIMER_MARGIN_RIGHT_PX;
        if (m_statusBar->GetPos() != STATUSBAR_DOCK_RIGHT) {
            timerX = SCREEN_W_PX - TIMER_MARGIN_RIGHT_PX;
        }
        if (!m_levelTimer->Init(timerX, SCREEN_H_PX - TIMER_MARGIN_BOTTOM_PX)) {
            FreeLevelTimer();
            return false;
        }
    }

    if (!LoadRequiredCharacterAssets(multi, loadedAssetGroups)) {
        return false;
    }
    if (!LoadTriggers()) {
        return false;
    }
    if (!AddObjects()) {
        return false;
    }
    if (!AddEnemyGruntz()) {
        return false;
    }
    m_world->GetDynamicMgr()->UpdateObjects(false);
    m_statusBar->SetNextItem();
    g_inputMgr->PollKeyboardAndMouse();
    while (ShowCursor(false) >= 0) {
    }
    m_mgr->ResetGameTime();
    gameLevel = m_world->GetLevel();
    if (gameLevel->m_mainPlane != NULL) {
        gameLevel->m_mainPlane->ActivateKeepActiveObjects();
    }
    gameLevel = m_world->GetLevel();
    if (gameLevel->m_mainPlane != NULL) {
        gameLevel->m_mainPlane->ActivateVisibleObjects();
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();

    if (!LoadMusic(areaChanged)) {
        return false;
    }
    UpdateProgressBar(false);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }
    RemoveInputMessages();
    UpdateProgressBar(true);
    ActiveWait(100);
    if (isMultiplayer) {
        multi->SendKeepAliveMessage();
    }

    if (g_pGruntzMgr->IsLoadingSaveGame() == false) {
        m_world->GetPageMgr()->GetFrontPage()->GetSurface()->ShadeRect(50, NULL);
    }

    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_MULTIPLAYER
        && g_pGruntzMgr->IsLoadingSaveGame() == false) {
        m_waitingForStart = true;
        m_inputBlocked = false;
        CString text;
        RECT textRect;
        SET_RECT_COMPONENTS(textRect, 0, 0, SCREEN_W_PX, SCREEN_H_PX);
        if (text.LoadString(IDS_CONTINUE_PROMPT)) {
            DrawTextToFrontSurface(
                m_world,
                &text,
                &textRect,
                IDX(FONTSEL_MEDIUM),
                true,
                255,
                255,
                0,
                true
            );
        }
    } else {
        m_inputBlocked = true;
    }

    m_scrollKeysHeld = 0;
    m_levelOverlayOpen = false;
    m_helpMessageActive = false;
    m_playerCommandPending = false;
    m_levelTimeExpired = false;
    m_messageBlinkTimer.Start(MESSAGE_BLINK_INTERVAL_MS);
    m_messageBlinkVisible = true;
    m_messageText = "";
    m_lastMessageId = 0;
    // Retail bug: the music that a running curse has put aside is not forgotten with the curses.
    // Its sequence is deleted above, and the end of the next curse plays it all the same.
    m_tinyViewportCurseActive = false;
    m_darknessCurseActive = false;
    m_monitorCurseActive = false;
    m_randomColorsCurseActive = false;
    m_defeatCountdownActive = false;
    m_focusPlayerIndex = PLAYER_SLOT_COUNT - 1;
    m_loadingScreenVisible = true;
    g_skipNextRestoreMessage = false;
    RestoreViewport();
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_MULTIPLAYER) {
        g_skipNextRestoreMessage = true;
        m_loadingScreenVisible = false;
        m_mgr->RestoreVideoResolution();
    }
    m_mgr->GetChatMgr()->RemoveAll();
    return true;
}

#undef PTR

RVA(0x000cb400, 0x58)
void CPlay::TermLevel() {
    ForwardReady();
    ClearLevelState();
    if (m_world) {
        m_world->GetDynamicMgr()->ClearChildren();
    }
    g_pGruntzMgr->SetBuiltInBattlezLevel(false);
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_BATTLEZ) {
        g_pGruntzMgr->SetGameMode(GAMEMODE_NONE);
    }
    g_pGruntzMgr->GetMapMgr()->Term();
}

RVA(0x000cb480, 0x22c)
void CPlay::ClearLevelState() {
    i32 i;
    i32 k;
    if (m_world == NULL) {
        return;
    }
    if (m_mgr == NULL) {
        return;
    }
    if (m_mgr->GetGruntMgr() != NULL) {
        m_mgr->GetGruntMgr()->RemoveAllGruntz(PLAYER_SLOT_ALL);
    }
    ForwardReady();
    m_world->GetSoundMgr()->StopAllStreams();
    m_mgr->GetMidiMgr()->ClearSequences();
    m_mgr->GetAmbientSoundMgr()->RemoveAll();
    m_mgr->GetVoiceMgr()->ClearVoiceSprites();
    g_pGruntzMgr->GetGruntMgr()->RestartLoopingSounds();
    m_world->GetLevel()->ReleaseChildren();
    (m_world->GetDynamicMgr())->PruneList();
    if (m_statusBar != NULL) {
        m_statusBar->RemoveAllItems(false);
    }
    if (m_tileTriggers != NULL) {
        m_tileTriggers->RemoveAll();
    }
    if (m_levelTimer != NULL) {
        m_levelTimer->Term();
    }
    m_cursorSnapSprite = NULL;
    m_mgr->GetGruntMgr()->ActionOptionsOff();
    CGruntMgr* triggerManager = m_mgr->GetGruntMgr();

    triggerManager->m_collectedWarpStonePieces.RemoveAll();
    triggerManager->SetLevelWarpStoneCollected(false);
    m_mgr->GetGruntMgr()->m_puddles.RemoveAll();
    m_mgr->GetGruntMgr()->SetLocalWarlord(NULL);
    (static_cast<CTransientDrawList*>(m_world->GetTransientDrawList()))->Clear();
    FreeStartMarkers();
    for (k = 0; k < 4; k++) {
        FreePlacedObjectCells(k);
    }
    for (i = 0; i < CameraBookmarkCount(); i++) {
        CPoint* node = CameraBookmarkAt(i);
        if (node != NULL) {
            g_coordPool.Push(node);
        }
    }
    m_cameraBookmarks.RemoveAll();
    for (i = 0; i < 4; i++) {
        m_mgr->GetPlayer(i).GetCompConAI()->Term();
        m_mgr->GetPlayer(i).GetCompConAI()->Deactivate();
    }
    m_cameraBookmarkIndex = CAMERA_BOOKMARK_NONE;
}

RVA(0x000cb740, 0x8f)
void CPlay::TermLevelResources() {
    if (m_world) {
        m_world->GetSoundMgr()->StopAllStreams();
        m_world->GetSoundMgr()->ClearSounds();
    }
    if (m_mgr) {
        m_mgr->GetMidiMgr()->ClearSequences();

        m_mgr->GetAmbientSoundMgr()->RemoveAll();
    }
    if (m_world) {
        m_world->GetImageRegistry()->ClearImageSets();
    }
    if (m_world) {
        m_world->GetAniMgr()->ClearAnimations();
    }
    if (m_world) {
        m_world->GetLevel()->ReleaseChildren();
    }
    if (m_world) {
        m_world->GetDynamicMgr()->ClearChildren();
    }
    if (m_world) {
        m_world->GetTransientDrawList()->Clear();
    }
}

RVA(0x000cb800, 0x191)
b32 CPlay::OnRestore() {
    if (!CState::OnRestore()) {
        return false;
    }
    while (ShowCursor(false) >= 0)
        ;

    CRezDir* h = m_levelResources->GetDirFromPath("TILEZ");
    if (!h) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(h, "", "_") == IMAGE_RELOAD_FAILED) {
        return false;
    }

    h = m_levelResources->GetDirFromPath("IMAGEZ");
    if (!h) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(h, "LEVEL", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }

    h = m_gruntResources->GetDirFromPath("IMAGEZ");
    if (!h) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(h, "GRUNTZ", "_")
        == IMAGE_RELOAD_FAILED) {
        return false;
    }

    g_inputMgr->PollKeyboardAndMouse();
    while (ShowCursor(false) >= 0)
        ;

    m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
    ScreenPos_Update(g_pGruntzMgr, m_statusBar, m_tinyViewportCurseActive);

    DrawWorldView();

    m_statusBar->Redraw();
    m_statusBar->Draw();
    m_redrawFrames = 2;
    m_world->GetPageMgr()->CopyBackToOverlay();
    DissolveFadeIn(80, 1000, 0, true);
    return true;
}

RVA(0x000cba10, 0xb0)
b32 CPlay::OnRebuild() {
    if (IsValid() == false) {
        return false;
    }
    SIZE
    savedModeSize = m_mgr->m_savedModeSize;
    SIZE
    modeSize = m_mgr->GetModeSize();
    if (savedModeSize.cx != modeSize.cx || savedModeSize.cy != modeSize.cy) {
        if (!m_mgr->SetVideoResolution(savedModeSize.cx, savedModeSize.cy, true)) {
            return false;
        }
    }
    if (m_statusBar != NULL) {
        m_statusBar->Redraw();
        DrawWorldView();
        m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
    }
    return true;
}

RVA(0x000cbaf0, 0x16f)
b32 CPlay::OnChar(i32 charCode, long keyData) {
    if (m_inputBlocked != false) {
        return true;
    }
    if (m_loadingScreenVisible != false) {
        m_loadingScreenVisible = false;
        m_inputBlocked = true;
        EnterMode(GAMESTATE_PLAY);
        m_waitingForStart = true;
        return true;
    }
    if (m_waitingForStart != false) {

        if (StartGame() == false) {
            m_mgr->ReportError(IDX(IDS_INITIALIZE_GAME), 1110);
        }
        return true;
    }
    if (m_helpMessageActive != false) {
        m_helpMessageActive = false;
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_PAUSE_FOR_MESSAGE), 0);
        return true;
    }

    if (m_mgr->IsPaused() == false) {
        if (m_chatBox->IsInputActive() != false) {
            m_mgr->GetChatMgr()->OnChar(charCode, keyData);
            return true;
        }
        if (charCode == ']') {
            m_statusBar->GoRight();
            return true;
        }
        if (charCode == '[') {
            m_statusBar->GoLeft();
            return true;
        }
        if (charCode == '-') {
            m_statusBar->Minimize();
            return true;
        }
        if (charCode == '=' || charCode == '+') {
            m_statusBar->Restore();

            if (m_statusBar->GetPos() == STATUSBAR_DOCK_LEFT) {
                m_chatBox->SetPos(CHATBOX_WITH_LEFT_STATUSBAR);
            } else {
                m_chatBox->SetPos(CHATBOX_WITH_RIGHT_STATUSBAR);
            }
            return true;
        }
    }
    return false;
}

RVA(0x000cbcc0, 0x17c0)
b32 CPlay::OnKeyDown(i32 vk, long lparam) {
    if (m_inputBlocked) {
        return true;
    }
    if (m_loadingScreenVisible) {
        return true;
    }
    if (m_waitingForStart) {
        return true;
    }
    if (m_helpMessageActive) {
        return true;
    }
    if (m_mgr->IsPaused() == false) {
        if (GetStatusBar()->IsDialogActive() != false
            || GetStatusBar()->IsQuitDialogActive() != false) {
            if (GetStatusBar()->IsQuitDialogActive() != false) {
                if (vk == 'Y' || vk == VK_RETURN) {
                    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                        m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                            g_pGruntzMgr->UpdateStats();
                        }
                        PostMessageA(
                            m_mgr->GetGameWindow()->GetHwnd(),
                            WM_COMMAND,
                            IDX(CMD_MAIN_MENU),
                            0
                        );
                    } else {
                        m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        m_mgr->FinalizeLevelAndShowResults();
                    }
                    return true;
                }
                if (vk == 'N' || vk == VK_ESCAPE) {
                    m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    CloseLevelOverlay(0);
                    return true;
                }
            } else {
                if (vk == 'Q') {
                    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                        m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                            g_pGruntzMgr->UpdateStats();
                        }
                        PostMessageA(
                            m_mgr->GetGameWindow()->GetHwnd(),
                            WM_COMMAND,
                            IDX(CMD_MAIN_MENU),
                            0
                        );
                    }
                    return true;
                }
                if (vk == 'S' && g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                    m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    m_mgr->FinalizeLevelAndShowResults();
                }
                if (vk == 'R') {
                    if (m_mgr->GetGameMode() == GAMEMODE_QUESTZ
                        && g_pGruntzMgr->GetGruntMgr()->GetFinishState() != FINISH_STATE_VICTORY) {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        PostMessageA(
                            g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                            WM_COMMAND,
                            IDX(CMD_RELOAD_LEVEL),
                            0
                        );
                    }
                    return true;
                }
                if (vk == 'N') {
                    if (m_mgr->GetGameMode() == GAMEMODE_QUESTZ
                        && g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        g_pGruntzMgr->FinalizeLevelAndShowResults();
                    }
                    return true;
                }
                if (vk == 'O') {
                    if (m_mgr->GetGameMode() != GAMEMODE_QUESTZ
                        && GetStatusBar()->IsObserveAvailable() != false) {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        CloseLevelOverlay(0);
                    }
                    return true;
                }
            }
        }

        if (vk == VK_RETURN) {
            CGruntzChatBox* chatBox = m_chatBox;
            if (chatBox->IsInputActive() != false) {
                chatBox->OnChar('\r', lparam);
            } else {
                chatBox->m_gameText->EndInput();
                chatBox->SetInputActive(true);
                m_chatBox->OnChar('\r', lparam);
            }
            return true;
        }

        if (vk == VK_ESCAPE) {
            m_mgr->GetGruntMgr()->StopCameraTracking();
            if (m_chatBox->IsInputActive() != false) {
                ResetCursor();
                CGruntzChatBox* chatBox = m_chatBox;
                chatBox->m_gameText->EndInput();
                chatBox->SetInputActive(false);
                return true;
            }
            if (!ResetCursor()) {
                g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                if (g_pGruntzMgr->IsPaused() != false) {
                    g_pGruntzMgr->Pause(g_pGruntzMgr->TogglePause(), true);
                }
                OpenLevelOverlay(true);
            }
            return true;
        }

        if (m_chatBox->IsInputActive() != false) {
            return true;
        }
        if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
            return true;
        }

        if (vk == VK_TAB) {
            i32 next;
            CPlayerSlot* player;
            if (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON0)) {
                next = m_focusPlayerIndex - 1;
                if (next < 0) {
                    next = PLAYER_SLOT_COUNT - 1;
                }
                player = &g_pGruntzMgr->GetPlayer(next);
                while (next != m_focusPlayerIndex) {
                    if (player->HasJoinedRound() != false && player->HasDropped() == false
                        && player->IsEliminated() == false) {
                        break;
                    }
                    next--;
                    if (next < 0) {
                        next = PLAYER_SLOT_COUNT - 1;
                    }
                    player = &g_pGruntzMgr->GetPlayer(next);
                }
            } else {
                next = m_focusPlayerIndex + 1;
                if (next >= PLAYER_SLOT_COUNT) {
                    next = 0;
                }
                player = &g_pGruntzMgr->GetPlayer(next);
                while (next != m_focusPlayerIndex) {
                    if (player->HasJoinedRound() != false && player->HasDropped() == false
                        && player->IsEliminated() == false) {
                        break;
                    }
                    next++;
                    if (next >= PLAYER_SLOT_COUNT) {
                        next = 0;
                    }
                    player = &g_pGruntzMgr->GetPlayer(next);
                }
            }
            if (player->HasJoinedRound() != false && player->HasDropped() == false
                && player->IsEliminated() == false) {
                m_focusPlayerIndex = next;
                SetViewCenter(player->GetFocusX(), player->GetFocusY());
            }
        }

        if (vk == 'H') {
            CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(g_curPlayer);
            if (player == NULL) {
                return true;
            }
            SetViewCenter(player->GetFocusX(), player->GetFocusY());
            return true;
        }

        if (vk == 'Q') {
            if ((g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)) == 0) {
                return true;
            }
            if (m_mgr->IsPaused() != false) {
                m_mgr->Pause(m_mgr->TogglePause(), true);
            }
            m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            OpenLevelOverlay(true);
            return true;
        }

        if (vk == 'Z') {
            g_pGruntzMgr->GetGruntMgr()->StopSelectedGruntz();
            return true;
        }

        if (vk == 'C') {
            g_pGruntzMgr->GetGruntMgr()->CenterOnGruntz(
                g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)
            );
            return true;
        }

        if (vk == 'T') {
            ResetCursor();
            g_pGruntzMgr->GetGruntMgr()->ToggleToolTargeting();
            return true;
        }

        if (vk == 'Y') {
            ResetCursor();
            g_pGruntzMgr->GetGruntMgr()->ToggleToyTargeting();
            return true;
        }

        if (vk == VK_SPACE) {
            if (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)) {
                CPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
                i32 scrollX = mainPlane->GetScrollPixelX();
                i32 scrollY = mainPlane->GetScrollPixelY();
                CPoint* bookmark;
                if (CameraBookmarkCount() < MAX_CAMERA_BOOKMARKS) {
                    bookmark = g_coordPool.Pop();
                } else {
                    bookmark = CameraBookmarkAt(0);
                    m_cameraBookmarks.RemoveAt(0);
                    if (--m_cameraBookmarkIndex < 0) {
                        m_cameraBookmarkIndex = CameraBookmarkCount() - 1;
                    }
                }
                bookmark->x = scrollX;
                bookmark->y = scrollY;
                if (m_cameraBookmarkIndex == CameraBookmarkCount() - 1) {
                    m_cameraBookmarks.Add(bookmark);
                    m_cameraBookmarkIndex++;
                } else {
                    m_cameraBookmarks.InsertAt(m_cameraBookmarkIndex + 1, bookmark);
                    m_cameraBookmarkIndex++;
                }
                return true;
            }
            if (CameraBookmarkCount() == 0) {
                return true;
            }
            if (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON0)) {
                if (--m_cameraBookmarkIndex < 0) {
                    m_cameraBookmarkIndex = CameraBookmarkCount() - 1;
                }
            } else {
                if (++m_cameraBookmarkIndex >= CameraBookmarkCount()) {
                    m_cameraBookmarkIndex = 0;
                }
            }
            CPoint* bookmark = CameraBookmarkAt(m_cameraBookmarkIndex);
            SetViewCenter(bookmark->x, bookmark->y);
            return true;
        }

        if (vk == VK_BACK) {
            if (CameraBookmarkCount() <= 0) {
                return true;
            }
            i32 index = m_cameraBookmarkIndex;
            if (index < 0) {
                return true;
            }
            CPoint* bookmark = CameraBookmarkAt(index);
            m_cameraBookmarks.RemoveAt(index);
            g_coordPool.Push(bookmark);
            if (--m_cameraBookmarkIndex != CAMERA_BOOKMARK_NONE) {
                return true;
            }
            if (CameraBookmarkCount() == 0) {
                return true;
            }
            m_cameraBookmarkIndex = CameraBookmarkCount() - 1;
            return true;
        }

        if (vk == 'M' && (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5))) {
            g_pGruntzMgr->SetMusic(g_pGruntzMgr->IsMusicEnabled() == false);
            return true;
        }

        if (vk == 'V' && (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5))) {
            g_pGruntzMgr->SetVoiceEnabled(g_pGruntzMgr->IsVoiceEnabled() == false);
            return true;
        }

        if (vk == 'A') {
            if (GetStatusBar()->AreGameplayControlsDisabled() != false) {
                return true;
            }
            m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_statusBar->ShowTab(TAB_GRUNTZ, SBICMD_TAB_GRUNTZ);
            return true;
        }

        if (vk == 'S') {
            if (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)) {
                g_pGruntzMgr->SetSound(g_pGruntzMgr->IsSoundEnabled() == false);
                return true;
            }
            if (GetStatusBar()->AreGameplayControlsDisabled() != false) {
                return true;
            }
            m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_statusBar->ShowTab(TAB_RESOURCE, SBICMD_TAB_RESOURCE);
            return true;
        }

        if (vk == 'D') {
            if (GetStatusBar()->AreGameplayControlsDisabled() != false) {
                return true;
            }
            m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_statusBar->ShowTab(TAB_STATZ, SBICMD_TAB_STATZ);
            return true;
        }

        if (vk == 'F') {
            if (GetStatusBar()->AreGameplayControlsDisabled() != false) {
                return true;
            }
            if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                return true;
            }
            m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            GetStatusBar()->CycleMultiplayerPlayer(
                g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON0)
            );
            return true;
        }

        if (vk == 'G') {
            if (GetStatusBar()->AreGameplayControlsDisabled() != false) {
                return true;
            }
            m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            CGruntzStatusBar* statusBar = m_statusBar;
            if (statusBar->IsLayoutLocked() != false) {
                return true;
            }
            if (statusBar->GetPos() == STATUSBAR_HIDDEN) {
                statusBar->Restore();
            }
            if (statusBar->GetActiveTab() != TAB_GAME) {
                statusBar->SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
            }
            statusBar->SetGameTabContent(GAME_TAB_MENU, true);
            statusBar->Redraw();
            return true;
        }

        if (lparam & (KF_EXTENDED << 16)) {
            if (vk == VK_LEFT) {
                m_scrollKeysHeld |= SCROLL_EDGE_LEFT;
                return true;
            }
            if (vk == VK_RIGHT) {
                m_scrollKeysHeld |= SCROLL_EDGE_RIGHT;
                return true;
            }
            if (vk == VK_UP) {
                m_scrollKeysHeld |= SCROLL_EDGE_TOP;
                return true;
            }
            if (vk == VK_DOWN) {
                m_scrollKeysHeld |= SCROLL_EDGE_BOTTOM;
                return true;
            }
            if (vk == VK_INSERT || vk == VK_DELETE || vk == VK_HOME || vk == VK_END
                || vk == VK_PRIOR || vk == VK_NEXT) {
                return true;
            }
        }

        if (vk != VK_NUMPAD1 && vk != VK_NUMPAD2 && vk != VK_NUMPAD3 && vk != VK_NUMPAD4
            && vk != VK_NUMPAD5 && vk != VK_NUMPAD6 && vk != VK_NUMPAD7 && vk != VK_NUMPAD8
            && vk != VK_NUMPAD9 && vk != VK_NUMLOCK && vk != VK_DIVIDE && vk != VK_MULTIPLY
            && vk != VK_HOME && vk != VK_END && vk != VK_PRIOR && vk != VK_NEXT && vk != VK_CLEAR
            && vk != VK_UP && vk != VK_DOWN && vk != VK_LEFT && vk != VK_RIGHT && vk != VK_INSERT
            && vk != VK_DELETE && vk != VK_DECIMAL) {
            if (vk == 'I') {
                if (g_gruntCreation == false) {
                    return true;
                }
                i32 playerIndex = g_curPlayer;
                CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(playerIndex);
                if (player == NULL) {
                    return true;
                }
                if (g_pGruntzMgr->GetGruntMgr()->m_unitCountByPlayer[playerIndex]
                    >= player->GetMaxGruntz()) {
                    return true;
                }
                LevelCoordRect viewport = m_mgr->World()->GetLevel()->GetViewportRect();
                if (!::PtInRect(&viewport, m_cursorX, m_cursorY)) {
                    return true;
                }
                m_mgr->GetCommandMgr()->AddCommand(true, playerIndex, m_cursorX, m_cursorY, 0);
                return true;
            }

            if (vk == 'P') {
                if (g_gooPuddlez == false) {
                    return true;
                }
                if (g_pGruntzMgr->GetGameMode() == GAMEMODE_MULTIPLAYER) {
                    return true;
                }
                LevelCoordRect viewport = m_mgr->World()->GetLevel()->GetViewportRect();
                if (::PtInRect(&viewport, m_cursorX, m_cursorY)) {
                    CPoint point =
                        m_mgr->World()->GetLevel()->ViewportToWorld(CPoint(m_cursorX, m_cursorY));
                    m_mgr->GetGruntMgr()->AddGruntPuddle(
                        point.x,
                        point.y,
                        IDX(PLAYER_SLOT_0),
                        IDX(TINT_ORANGE),
                        true,
                        GRUNTPUDDLE_GAUGE_POINTS
                    );
                }
            }

            if (vk == VK_F9) {
                if (g_explosionz == false) {
                    return true;
                }
                CPoint point =
                    m_mgr->World()->GetLevel()->ViewportToWorld(CPoint(m_cursorX, m_cursorY));
                g_pGruntzMgr->GetGruntMgr()->MakeExplosion(
                    (point.x & ~TILE_MASK_PX) + TILE_HALF_PX,
                    (point.y & ~TILE_MASK_PX) + TILE_HALF_PX,
                    IDX(PLAYER_SLOT_NONE),
                    1
                );
                return true;
            }

            if (vk == 'K') {
                if (g_gruntDestruction == false) {
                    return true;
                }
                i32 playerIndex;
                i32 unitIndex;
                if (m_mgr->GetGruntMgr()->PickGruntAtScreenPoint(
                        m_cursorX,
                        m_cursorY,
                        &playerIndex,
                        &unitIndex,
                        PLAYER_SLOT_ALL
                    )
                    == NULL) {
                    return true;
                }
                m_mgr->GetGruntMgr()
                    ->RemoveGrunt(playerIndex, unitIndex, DEATH_REMOVE, IDX(PLAYER_SLOT_NONE));
                return true;
            }

            if (vk == '1') {
                SELECTION_GROUP_KEY(1)
                return true;
            }
            if (vk == '2') {
                SELECTION_GROUP_KEY(2)
                return true;
            }
            if (vk == '3') {
                SELECTION_GROUP_KEY(3)
                return true;
            }
            if (vk == '4') {
                SELECTION_GROUP_KEY(4)
                return true;
            }
            if (vk == '5') {
                SELECTION_GROUP_KEY(5)
                return true;
            }
            if (vk == '6') {
                SELECTION_GROUP_KEY(6)
                return true;
            }
            if (vk == '7') {
                SELECTION_GROUP_KEY(7)
                return true;
            }
            if (vk == '8') {
                SELECTION_GROUP_KEY(8)
                return true;
            }
            if (vk == '9') {
                SELECTION_GROUP_KEY(9)
                return true;
            }
        } else {
            if (m_playerCommandPending != false) {
                return true;
            }
            if (m_gruntPlacementActive != false) {
                m_gruntPlacementActive = false;
                GetStatusBar()->FinishGruntPlacement(false);
                SelectCursor(IDX(CURSOR_POINTER));
                if (vk == VK_INSERT) {
                    return true;
                }
            } else if (m_pickupPlacementActive != false) {
                i32 pickup = m_selectedCursorId;
                ResourceSlotRow row = GetStatusBar()->GetSelectedResourceRow();
                i32 column;
                if (pickup >= IDX(PICKUP_BRICKZ_FIRST)) {
                    column = 2;
                } else {
                    column = pickup >= IDX(PICKUP_TOYZ_FIRST);
                }
                m_pickupPlacementActive = false;
                if (vk == VK_DELETE || vk == VK_DECIMAL) {
                    GetStatusBar()->ShredItem(pickup);
                    SelectCursor(IDX(CURSOR_POINTER));
                    return true;
                }
                GetStatusBar()->FinishResourcePlacement(false, pickup);
                SelectCursor(IDX(CURSOR_POINTER));
                if (column == 0) {
                    if (row == RESOURCE_ROW_TOP) {
                        if (vk == VK_NUMLOCK) {
                            return true;
                        }
                    } else if (row == RESOURCE_ROW_UPPER_MIDDLE) {
                        if (vk == VK_NUMPAD7 || vk == VK_HOME) {
                            return true;
                        }
                    } else if (row == RESOURCE_ROW_LOWER_MIDDLE) {
                        if (vk == VK_NUMPAD4 || vk == VK_LEFT) {
                            return true;
                        }
                    } else {
                        if (vk == VK_NUMPAD1 || vk == VK_END) {
                            return true;
                        }
                    }
                } else if (column == 1) {
                    if (row == RESOURCE_ROW_TOP) {
                        if (vk == VK_DIVIDE) {
                            return true;
                        }
                    } else if (row == RESOURCE_ROW_UPPER_MIDDLE) {
                        if (vk == VK_NUMPAD8 || vk == VK_UP) {
                            return true;
                        }
                    } else if (row == RESOURCE_ROW_LOWER_MIDDLE) {
                        if (vk == VK_CLEAR) {
                            return true;
                        }
                    } else {
                        if (vk == VK_NUMPAD2 || vk == VK_DOWN) {
                            return true;
                        }
                    }
                } else {
                    if (row == RESOURCE_ROW_TOP) {
                        if (vk == VK_MULTIPLY) {
                            return true;
                        }
                    } else if (row == RESOURCE_ROW_UPPER_MIDDLE) {
                        if (vk == VK_NUMPAD9 || vk == VK_PRIOR) {
                            return true;
                        }
                    } else if (row == RESOURCE_ROW_LOWER_MIDDLE) {
                        if (vk == VK_NUMPAD6 || vk == VK_RIGHT) {
                            return true;
                        }
                    } else {
                        if (vk == VK_NUMPAD3 || vk == VK_NEXT) {
                            return true;
                        }
                    }
                }
            }

            g_pGruntzMgr->GetGruntMgr()->SetTargetingCursorId(IDX(CURSOR_POINTER));
            SetCursor(IDX(CURSOR_POINTER), false);
            if (GetStatusBar()->AreGameplayControlsDisabled() != false) {
                return true;
            }
            switch (vk) {
                case VK_END:
                case VK_NUMPAD1:
                    GetStatusBar()->GrabToolChip(IDX(RESOURCE_ROW_BOTTOM));
                    return true;
                case VK_DOWN:
                case VK_NUMPAD2:
                    GetStatusBar()->GrabToyChip(IDX(RESOURCE_ROW_BOTTOM));
                    return true;
                case VK_NEXT:
                case VK_NUMPAD3:
                    GetStatusBar()->GrabBrickChip(IDX(RESOURCE_ROW_BOTTOM));
                    return true;
                case VK_LEFT:
                case VK_NUMPAD4:
                    GetStatusBar()->GrabToolChip(IDX(RESOURCE_ROW_LOWER_MIDDLE));
                    return true;
                case VK_CLEAR:
                case VK_NUMPAD5:
                    GetStatusBar()->GrabToyChip(IDX(RESOURCE_ROW_LOWER_MIDDLE));
                    return true;
                case VK_RIGHT:
                case VK_NUMPAD6:
                    GetStatusBar()->GrabBrickChip(IDX(RESOURCE_ROW_LOWER_MIDDLE));
                    return true;
                case VK_HOME:
                case VK_NUMPAD7:
                    GetStatusBar()->GrabToolChip(IDX(RESOURCE_ROW_UPPER_MIDDLE));
                    return true;
                case VK_UP:
                case VK_NUMPAD8:
                    GetStatusBar()->GrabToyChip(IDX(RESOURCE_ROW_UPPER_MIDDLE));
                    return true;
                case VK_PRIOR:
                case VK_NUMPAD9:
                    GetStatusBar()->GrabBrickChip(IDX(RESOURCE_ROW_UPPER_MIDDLE));
                    return true;
                case VK_NUMLOCK:
                    GetStatusBar()->GrabToolChip(IDX(RESOURCE_ROW_TOP));
                    return true;
                case VK_DIVIDE:
                    GetStatusBar()->GrabToyChip(IDX(RESOURCE_ROW_TOP));
                    return true;
                case VK_MULTIPLY:
                    GetStatusBar()->GrabBrickChip(IDX(RESOURCE_ROW_TOP));
                    return true;
                case VK_INSERT:
                    GetStatusBar()->GrabGrunt(GRUNT_OVEN_ANY_READY);
                    return true;
            }
            return true;
        }
    }
    return true;
}

RVA(0x000cda70, 0x7a)
b32 CPlay::OnKeyUp(i32 vk, long lparam) {
    if (lparam & (KF_EXTENDED << 16)) {
        if (vk == VK_LEFT) {
            m_scrollKeysHeld &= ~SCROLL_EDGE_LEFT;
        } else if (vk == VK_RIGHT) {
            m_scrollKeysHeld &= ~SCROLL_EDGE_RIGHT;
        } else if (vk == VK_UP) {
            m_scrollKeysHeld &= ~SCROLL_EDGE_TOP;
        } else if (vk == VK_DOWN) {
            m_scrollKeysHeld &= ~SCROLL_EDGE_BOTTOM;
        }
    }
    return true;
}

RVA(0x000cdb10, 0x80c)
b32 CPlay::OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
    if (m_inputBlocked != false) {
        return true;
    }
    if (m_loadingScreenVisible != false) {
        m_inputBlocked = true;
        m_loadingScreenVisible = false;
        EnterMode(GAMESTATE_PLAY);
        m_waitingForStart = true;
        return true;
    }
    if (m_waitingForStart != false) {
        if (!StartGame()) {
            m_mgr->ReportError(IDX(IDS_INITIALIZE_GAME), 1111);
        }
        return true;
    }
    if (m_helpMessageActive != false) {
        m_helpMessageActive = false;
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_PAUSE_FOR_MESSAGE), 0);
        return true;
    }
    if (m_levelOverlayOpen != false
        || g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
        return m_statusBar->OnLButtonDown(keyFlags, x, y);
    }

    // Retail leaves both without a value while the game is paused; nothing reads them then.
    i32 worldX;
    i32 worldY;
    if (m_mgr->IsPaused() == false) {
        if (m_minimap != NULL && m_statusBar->GetPos() != STATUSBAR_HIDDEN
            && m_statusBar->GetActiveTab() != TAB_GAME) {
            if (m_minimap->OnLButtonDown(keyFlags, x, y)) {
                return true;
            }
        }
        m_mgr->World()->GetLevel()->ViewportToWorld(x, y, &worldX, &worldY);

        if (m_gruntPlacementActive != false && m_playerCommandPending == false) {
            b32 placed = false;
            if (!::PtInRect(m_statusBar->GetBarRect(), x, y)) {
                LevelCoordRect viewport = m_mgr->World()->GetLevel()->GetViewportRect();
                if (::PtInRect(&viewport, x, y)) {
                    i32 startX;
                    i32 startY;
                    if (CanCreateGrunt(worldX, worldY, &startX, &startY)) {
                        m_mgr->GetCommandMgr()->PlaceGrunt(g_curPlayer, startX, startY);
                        placed = true;
                    }
                }
            }
            if (!placed) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    NULL,
                    VOICE_CURSOR_BAD,
                    VOICE_ANY_VARIANT,
                    true,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            m_gruntPlacementActive = false;
            m_statusBar->FinishGruntPlacement(placed);
            SelectCursor(IDX(CURSOR_POINTER));
            return true;
        }

        if (m_pickupPlacementActive != false && m_playerCommandPending == false) {
            if (::PtInRect(m_statusBar->GetBarRect(), x, y)) {
                if (m_statusBar->ShredChip(x, y, m_selectedCursorId)) {
                    m_pickupPlacementActive = false;
                    SelectCursor(IDX(CURSOR_POINTER));
                    return true;
                }
            } else {
                LevelCoordRect viewport = m_mgr->World()->GetLevel()->GetViewportRect();
                if (::PtInRect(&viewport, x, y)) {
                    CPoint target = m_world->GetLevel()->ViewportToWorld(CPoint(x, y));
                    i32 playerIndex;
                    i32 unitIndex;
                    CGrunt* grunt = g_pGruntzMgr->GetGruntMgr()->PickGruntAtWorldPoint(
                        target.x,
                        target.y,
                        &playerIndex,
                        &unitIndex,
                        g_curPlayer
                    );
                    if (grunt != NULL) {
                        m_mgr->GetCommandMgr()
                            ->GiveTool(playerIndex, unitIndex, m_selectedCursorId);
                        m_playerCommandPending = true;
                        return true;
                    }

                    RECT box;
                    box.left = target.x - GRUNT_PICK_HALF_PX;
                    box.top = target.y - GRUNT_PICK_HALF_PX;
                    box.right = target.x + GRUNT_PICK_HALF_PX;
                    box.bottom = target.y + GRUNT_PICK_HALF_PX;
                    RECT tileExtents = {0, 0, 0, 0};
                    grunt = g_pGruntzMgr->GetGruntMgr()->FindGruntInArea(
                        target.x,
                        target.y,
                        &tileExtents,
                        &playerIndex,
                        &unitIndex,
                        &box
                    );
                    if (grunt != NULL && grunt->GetPlayerIndex() == g_curPlayer) {
                        // Retail bug: m_playerCommandPending is not set here as it is above. In a
                        // multiplayer game the same chip can be given to more gruntz until the
                        // command comes back.
                        m_mgr->GetCommandMgr()
                            ->GiveTool(playerIndex, unitIndex, m_selectedCursorId);
                        return true;
                    }
                }
            }
            m_pickupPlacementActive = false;
            m_statusBar->FinishResourcePlacement(false, m_selectedCursorId);
            SelectCursor(IDX(CURSOR_POINTER));
            return true;
        }
    }

    if (m_statusBar == NULL) {
        return true;
    }
    if (m_statusBar->GetPos() == STATUSBAR_HIDDEN) {
        if (m_statusBar->HitTestCollapsedSprite(x, y)) {
            m_statusBarDragActive = true;
            m_statusBarDragOffsetX = m_statusBar->GetCollapsedSprite() == NULL
                                         ? 0
                                         : m_statusBar->GetCollapsedSprite()->m_screenX - x;
            m_statusBarDragOffsetY = m_statusBar->GetCollapsedSprite() == NULL
                                         ? 0
                                         : m_statusBar->GetCollapsedSprite()->m_screenY - y;
            return true;
        }
    } else {
        if (::PtInRect(m_statusBar->GetBarRect(), x, y)) {
            ResetCursor();
            return m_statusBar->OnLButtonDown(keyFlags, x, y);
        }
        if (m_chatBox->HitTest(x, y)) {
            return true;
        }
    }

    if (m_mgr->IsPaused() == false) {
        LevelCoordRect viewport = m_mgr->World()->GetLevel()->GetViewportRect();
        if (!::PtInRect(&viewport, x, y)) {
            return true;
        }

        if (m_cursorTargetValid != false) {
            i32 tileX = (worldX & ~TILE_MASK_PX) + TILE_HALF_PX;
            i32 tileY = (worldY & ~TILE_MASK_PX) + TILE_HALF_PX;
            PickupType pickup = static_cast<PickupType>(m_cursorId - IDX(CURSOR_TOOL_FIRST));
            if (pickup <= PICKUP_TOOLZ_LAST) {
                g_pGruntzMgr->GetGruntMgr()
                    ->OnAction(tileX, tileY, 0, 0, false, TARGET_SELECTION_GRUNT, true);
            } else if (pickup >= PICKUP_TOYZ_FIRST && pickup <= PICKUP_TOYZ_LAST) {
                g_pGruntzMgr->GetGruntMgr()
                    ->OnAction(tileX, tileY, 0, 0, false, TARGET_SELECTION_TOY, true);
            }
            g_pGruntzMgr->GetGruntMgr()->SetTargetingCursorId(IDX(CURSOR_POINTER));
            SetCursor(IDX(CURSOR_POINTER), false);
            m_selectionAnchorX = x;
            m_selectionAnchorY = y;
            m_selectionRect.left = x;
            m_selectionRect.top = y;
            m_selectionRect.right = x;
            m_selectionRect.bottom = y;
            m_selectionDragActive = true;
            return true;
        }
        if (g_pGruntzMgr->GetGruntMgr()->CheckActionOptions(worldX, worldY)) {
            return true;
        }

        if (m_cursorId >= IDX(CURSOR_TOOL_FIRST)) {
            CGrunt* selected = g_pGruntzMgr->GetGruntMgr()->SoleSelectedGrunt();
            if (selected != NULL && selected->IsEntranceCommitted() != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    selected,
                    VOICE_ACKNOWLEDGE_BADCOMMAND,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
        }
        SetCursor(IDX(CURSOR_POINTER), false);
        i32 tab = m_statusBar->HitTestSideTabs(x, y);
        if (tab != TM_UNIT_NONE) {
            m_statusBar->SelectUnitAndCenterCamera(tab, false);
            return true;
        }

        i32 playerIndex;
        i32 unitIndex;
        CGrunt* grunt =
            m_mgr->GetGruntMgr()
                ->PickGruntAtScreenPoint(x, y, &playerIndex, &unitIndex, IDX(PLAYER_SLOT_ALL));
        if (grunt != NULL) {
            m_mgr->GetGruntMgr()->SelectGrunt(
                playerIndex,
                unitIndex,
                g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5),
                false
            );
            if (playerIndex == g_curPlayer) {
                if (!(g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5))) {
                    grunt->OnClicked(true);
                }
            } else {
                grunt->OnClicked(false);
            }
            return true;
        }
        m_selectionAnchorX = x;
        m_selectionAnchorY = y;
        m_selectionRect.left = x;
        m_selectionRect.right = x;
        m_selectionRect.top = y;
        m_selectionRect.bottom = y;
        m_selectionDragActive = true;
    }
    return true;
}

RVA(0x000ce530, 0xe3)
b32 CPlay::OnLButtonUp(u16 keyFlags, i32 x, i32 y) {
    if (m_inputBlocked == false) {
        if (m_minimap != NULL && m_statusBar->GetPos() != STATUSBAR_HIDDEN
            && m_statusBar->GetActiveTab() != TAB_GAME) {
            m_minimap->OnLButtonUp(keyFlags, x, y);
        }
        if (m_selectionDragActive != false) {
            m_mgr->GetGruntMgr()->SelectGruntzInRect(
                m_selectionRect,
                g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)
            );
        }
        m_selectionDragActive = false;
        m_statusBarDragActive = false;
        if (m_statusBar->GetPos() != STATUSBAR_HIDDEN) {
            LevelCoordRect viewport = m_world->GetLevel()->GetViewportRect();
            if (x < viewport.left || x > viewport.right || y < viewport.top
                || y > viewport.bottom) {
                return m_statusBar->OnLButtonUp(keyFlags, x, y);
            }
        }
    }
    return true;
}

RVA(0x000ce660, 0x362)
b32 CPlay::OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    if (m_inputBlocked != false || m_statusBar == NULL) {
        return true;
    }
    if (m_levelOverlayOpen != false
        || g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
        return m_statusBar->OnLButtonDblClick(keyFlags, x, y);
    }
    if (m_gruntPlacementActive != false || m_pickupPlacementActive != false) {
        return OnLButtonDown(keyFlags, x, y);
    }

    if (m_statusBar->GetPos() == STATUSBAR_HIDDEN && m_statusBar->HitTestCollapsedSprite(x, y)) {
        m_mgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
        m_statusBar->Restore();
        if (m_statusBar->GetPos() == STATUSBAR_DOCK_LEFT) {
            m_chatBox->SetPos(CHATBOX_WITH_LEFT_STATUSBAR);
        } else {
            m_chatBox->SetPos(CHATBOX_WITH_RIGHT_STATUSBAR);
        }
        return true;
    }

    i32 tab = m_statusBar->HitTestSideTabs(x, y);
    if (tab != TM_UNIT_NONE) {
        m_statusBar->SelectUnitAndCenterCamera(tab, true);
        return true;
    }

    LevelCoordRect viewport = m_world->GetLevel()->GetViewportRect();
    if (x >= viewport.left && x <= viewport.right && y >= viewport.top && y <= viewport.bottom) {
        i32 playerIndex;
        i32 unitIndex;
        if (m_mgr->GetGruntMgr()
                ->PickGruntAtScreenPoint(x, y, &playerIndex, &unitIndex, IDX(PLAYER_SLOT_ALL))
            && g_curPlayer == playerIndex) {
            m_statusBar->ToggleSideTab(unitIndex);
            return true;
        }

        if (m_gruntPlacementActive != false) {
            return true;
        }
        playerIndex = g_curPlayer;
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(playerIndex);
        if (player == NULL
            || g_pGruntzMgr->GetGruntMgr()->m_unitCountByPlayer[playerIndex]
                   >= player->GetMaxGruntz()) {
            return false;
        }

        CPoint point = m_mgr->World()->GetLevel()->ViewportToWorld(CPoint(x, y));
        for (i32 i = 0; i < StartMarkerCount(); i++) {
            CPoint* marker = StartMarkerAt(i);
            if (marker == NULL) {
                continue;
            }
            RECT markerRect;
            SetRect(
                &markerRect,
                marker->x - TILE_HALF_PX,
                marker->y - TILE_HALF_PX,
                marker->x + TILE_HALF_PX,
                marker->y + TILE_HALF_PX
            );
            if (::PtInRect(&markerRect, point.x, point.y)) {
                if (!m_statusBar->TakeGrunt()) {
                    return true;
                }
                m_mgr->GetCommandMgr()->PlaceGrunt(
                    g_curPlayer,
                    (point.x & ~TILE_MASK_PX) + TILE_HALF_PX,
                    (point.y & ~TILE_MASK_PX) + TILE_HALF_PX
                );
                return true;
            }
        }
        return true;
    }
    return m_statusBar->OnLButtonDblClick(keyFlags, x, y);
}

RVA(0x000ceab0, 0x17)
b32 CPlay::OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    return OnRButtonDown(keyFlags, x, y);
}

RVA(0x000ceae0, 0x268)
b32 CPlay::OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
    if (m_inputBlocked != false) {
        return true;
    }
    if (m_loadingScreenVisible != false) {
        m_inputBlocked = true;
        m_loadingScreenVisible = false;
        EnterMode(GAMESTATE_PLAY);
        m_waitingForStart = true;
        return true;
    }
    if (m_waitingForStart != false) {
        if (!StartGame()) {
            m_mgr->ReportError(IDX(IDS_INITIALIZE_GAME), 1112);
        }
        return true;
    }
    if (m_helpMessageActive != false) {
        m_helpMessageActive = false;
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_PAUSE_FOR_MESSAGE), 0);
        return true;
    }
    if (m_levelOverlayOpen != false) {
        return true;
    }
    if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
        return true;
    }

    if (m_mgr->IsPaused() == false) {
        if (m_minimap != NULL && m_statusBar->GetPos() != STATUSBAR_HIDDEN
            && m_statusBar->GetActiveTab() != TAB_GAME) {
            if (m_minimap->OnRButtonUp(keyFlags, x, y)) {
                return true;
            }
        }
        if (::PtInRect(m_statusBar->GetBarRect(), x, y)) {
            return true;
        }
        i32 tab = m_statusBar->HitTestSideTabs(x, y);
        if (tab != TM_UNIT_NONE) {
            m_statusBar->HideSideTab(tab);
            m_mgr->GetGruntMgr()->StopCameraTracking();
            return true;
        }
        if (m_mgr->GetGruntMgr()->m_selectedUnitIds.IsEmpty()) {
            return true;
        }
        LevelCoordRect viewport = m_mgr->World()->GetLevel()->GetViewportRect();
        if (::PtInRect(&viewport, x, y)) {
            CPoint point = m_world->GetLevel()->ViewportToWorld(CPoint(x, y));
            m_tileClick.x = (point.x & ~TILE_MASK_PX) + TILE_HALF_PX;
            m_tileClick.y = (point.y & ~TILE_MASK_PX) + TILE_HALF_PX;
            CGruntMgr* gruntMgr = m_mgr->GetGruntMgr();
            if (gruntMgr->GetActionOptionsMenu() != NULL
                && gruntMgr->GetActionOptionsMenu()->IsActive() != false) {
                gruntMgr->ActionOptionsOff();
                return true;
            }
            gruntMgr->OnAction(
                m_tileClick.x,
                m_tileClick.y,
                point.x,
                point.y,
                true,
                TARGET_SELECTION_AUTO,
                true
            );
        }
    }
    return true;
}

RVA(0x000cedf0, 0xf)
i32 CWorldMgr::ActivateObjects() {
    if (m_mainPlane != NULL) {
        return m_mainPlane->ActivateVisibleObjects();
    }
    return 0;
}

RVA(0x000cee10, 0xf)
i32 CWorldMgr::DeactivateObjects() {
    if (m_mainPlane != NULL) {
        return m_mainPlane->DeactivateDistantObjects();
    }
    return 0;
}

RVA(0x000cee30, 0x8)
b32 CPlay::OnRButtonUp(u16, i32, i32) {
    return true;
}

// @identity-TODO: our name, for its place behind OnRButtonUp. It is empty, nothing calls it
// in any build, and the jump table says that the original name is another one.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000cee50, 0x1)
void CPlay::ResetRightClickState() {}

RVA(0x000cee70, 0x5)
b32 CPlay::ForwardReady() {
    return IsValid();
}

RVA(0x000cee90, 0x49)
b32 CPlay::Pause() {
    ResetCursor();
    if (m_helpMessageActive) {
        m_statusBar->Pause(false);
    } else {
        m_statusBar->Pause(true);
    }
    m_selectionDragActive = false;
    m_statusBarDragActive = false;
    m_savedGameTimeMs = g_frameTime;
    return true;
}

RVA(0x000cef00, 0x39)
b32 CPlay::UnPause() {
    m_statusBar->UnPause();
    g_frameTime = m_savedGameTimeMs;
    m_helpMessageActive = false;
    if (m_statusBar != NULL) {
        m_statusBar->Redraw();
    }
    return true;
}

RVA(0x000cef50, 0x46)
b32 CPlay::DoGameOver() {
    m_mgr->m_strWorldFile.Empty();
    if (m_completedFinalLevel != false) {
        if (m_world->GetPageMgr()->HasOverlay()) {
            m_world->GetPageMgr()->CopyFrontToOverlay();
        }
        m_mgr->PlayMovie(IDX(MOVIE_ENTRY_ENDING));
    }
    return true;
}

RVA(0x000cefc0, 0xa2)
b32 CPlay::DrawWorldPresent() {
    CWorldMgr* level = m_world->GetLevel();
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->DeactivateDistantObjects();
    }
    level = m_world->GetLevel();
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->ActivateVisibleObjects();
    }
    m_world->GetDynamicMgr()->UpdateObjects(true);
    level = m_world->GetLevel();
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->DeactivateDistantObjects();
    }
    level = m_world->GetLevel();
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->ActivateVisibleObjects();
    }
    m_world->GetDynamicMgr()->UpdateObjects(true);
    DrawVisibleWorld();
    m_mgr->ResetGameTime();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000cf0a0, 0x567)
void CPlay::DisplayDebugInfo() {
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_SUPPRESS)) {
        return;
    }

    char line[512];
    char fpsText[64];
    line[0] = 0;

    sprintf(fpsText, "Fps = %i ", m_mgr->GetFps());
    strcat(line, fpsText);

    CDynamicMgr* objects = m_world->GetDynamicMgr();
    if (objects->m_flags & IDX(DYNAMIC_MGR_FLAG_DEBUG_HIT_RECT)) {
        strcat(line, " rcHit ");
    }
    if (objects->m_flags & IDX(DYNAMIC_MGR_FLAG_DEBUG_ATTACK_RECT)) {
        strcat(line, " rcAttack ");
    }
    if (objects->m_flags & IDX(DYNAMIC_MGR_FLAG_DEBUG_MOVE_RECT)) {
        strcat(line, " rcMove ");
    }
    if (objects->m_flags & IDX(DYNAMIC_MGR_FLAG_DEBUG_ORIGIN)) {
        strcat(line, " ptOrg ");
    }
    if (objects->m_flags & IDX(DYNAMIC_MGR_FLAG_DEBUG_SORT_KEY)) {
        strcat(line, " Z = On");
    }

    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_OBJECT_COUNT)) {
        char text[32];
        sprintf(text, " Sprites = %i ", m_world->GetDynamicMgr()->GetCount());
        strcat(line, text);
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_WORLD_POSITION)) {
        char text[32];
        CPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
        sprintf(text, " Pos = %i,%i", mainPlane->GetScrollPixelX(), mainPlane->GetScrollPixelY());
        strcat(line, text);
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_ELAPSED_TIME)) {
        CString time = TimeToString(g_frameTime);
        time += " ";
        strcat(line, time);
        time += " ";
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_NETWORK_COUNTERS)) {
        char text[64];
        sprintf(
            text,
            " Sent = %i, Rcvd = %i, Frame = %i Counter = %lu",
            m_packetsSent,
            m_packetsRcvd,
            GetGameFrameNumber(),
            g_frameTime
        );
        strcat(line, text);
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_FRAME_RATE_LIMIT)) {
        char text[32];
        sprintf(text, " FpsLimit = %i ", m_mgr->GetTargetFps());
        strcat(line, text);
    }

    CDirectDrawSurface* surface = m_world->GetPageMgr()->GetBackPage()->GetSurface();
    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc == NULL) {
        return;
    }
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkColor(hdc, RGB(0, 0, 0));
    DisplayChatMessages(hdc);

    RECT lineRect;
    // Retail lays the viewport over the buffers above, so it has a scope of its own.
    {
        RECT viewport = m_world->GetLevel()->GetViewportRect();
        SET_RECT_COMPONENTS(
            lineRect,
            viewport.left,
            viewport.bottom - 28,
            viewport.right,
            viewport.bottom
        );
    }
    DrawTextA(hdc, line, -1, &lineRect, DT_SINGLELINE);

    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_PROFILE_TEXT)) {
        SetBkMode(hdc, OPAQUE);
        if (!g_sDebug1.IsEmpty()) {
            TextOutA(hdc, 0, 0, g_sDebug1, g_sDebug1.GetLength());
        }
        if (!g_sDebug2.IsEmpty()) {
            TextOutA(hdc, 0, 16, g_sDebug2, g_sDebug2.GetLength());
        }
        if (!g_sDebug3.IsEmpty()) {
            TextOutA(hdc, 0, 32, g_sDebug3, g_sDebug3.GetLength());
        }
        if (!g_sDebug4.IsEmpty()) {
            TextOutA(hdc, 0, 48, g_sDebug4, g_sDebug4.GetLength());
        }
        if (!g_sDebug5.IsEmpty()) {
            TextOutA(hdc, 0, 64, g_sDebug5, g_sDebug5.GetLength());
        }
        if (!g_sDebug6.IsEmpty()) {
            TextOutA(hdc, 0, 80, g_sDebug6, g_sDebug6.GetLength());
        }
        if (!g_sDebug7.IsEmpty()) {
            TextOutA(hdc, 0, 96, g_sDebug7, g_sDebug7.GetLength());
        }
        if (!g_sDebug8.IsEmpty()) {
            TextOutA(hdc, 0, 112, g_sDebug8, g_sDebug8.GetLength());
        }
    }
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
}

RVA(0x000cf770, 0x35e)
void CPlay::DrawDebugStats() {
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_SUPPRESS)) {
        return;
    }

    char line[512];
    line[0] = 0;

    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_FRAME_RATE)) {
        char text[32];
        sprintf(text, "Fps = %i ", m_mgr->GetFps());
        strcat(line, text);
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_OBJECT_COUNT)) {
        char text[32];
        sprintf(text, " Objs = %i ", m_world->GetDynamicMgr()->GetCount());
        strcat(line, text);
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_WORLD_POSITION)) {
        char text[32];
        CPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
        sprintf(text, " Pos = %i,%i", mainPlane->GetScrollPixelX(), mainPlane->GetScrollPixelY());
        strcat(line, text);
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_TIMING)) {
        strcat(line, " Timing = On ");
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_ELAPSED_TIME)) {
        CString time = TimeToString(g_frameTime);
        time += " ";
        strcat(line, time);
        time += " ";
    }
    if (HAS(g_debugDisplayFlags, DEBUG_DISPLAY_NETWORK_COUNTERS)) {
        char text[64];
        sprintf(
            text,
            " Sent = %i, Rcvd = %i, Frame = %i Counter = %lu",
            m_packetsSent,
            m_packetsRcvd,
            GetGameFrameNumber(),
            g_frameTime
        );
        strcat(line, text);
    }

    CDirectDrawSurface* surface = m_world->GetPageMgr()->GetBackPage()->GetSurface();
    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc == NULL) {
        return;
    }
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkColor(hdc, RGB(0, 0, 0));
    DisplayChatMessages(hdc);

    if (line[0] != 0) {
        CRect view = g_pGruntzMgr->GetViewRect();
        RECT lineRect;
        SET_RECT_COMPONENTS(lineRect, view.left, view.bottom - 28, view.right, view.bottom);
        if (view.left > 0) {
            DrawTextA(hdc, line, -1, &lineRect, DT_SINGLELINE);
        } else {
            TextOutA(hdc, 0, lineRect.top, line, strlen(line));
        }
    }
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
}

RVA(0x000cfbb0, 0x8)
void CPlay::UpdateUserInput() {
    m_mgr->UpdatePlayerControls();
}

RVA(0x000cfbd0, 0x8f)
b32 CPlay::OnNextLevel() {
    if (CurrentQuestLevel() == QUESTLEVEL_CAMPAIGN_LAST) {
        m_completedFinalLevel = true;
        m_returningToMenu = true;

        m_world->GetSoundMgr()->StopAllStreams();
        m_mgr->GetMidiMgr()->ClearSequences();
        m_mgr->GetAmbientSoundMgr()->RemoveAll();
        m_mgr->GetVoiceMgr()->ClearVoiceSprites();
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
        return true;
    }
    if (m_returnToMenuOnComplete) {
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
        return true;
    }
    m_mgr->StartLevel(m_levelIndex + 1);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000cfc90, 0x1d1)
void CPlay::DrawCustomLevelBanner() {
    if (m_mgr->m_strWorldFile.IsEmpty()) {
        return;
    }
    {
        CString worldFile = m_mgr->GetExternalWorld();
        if (worldFile.IsEmpty()) {
            return;
        }
        CString levelName;
        if (m_mgr->IsBuiltInBattlezLevel() == false
            && m_mgr->IsBuiltInMultiplayerLevel() == false) {
            levelName = GetMapBaseName(worldFile);
        } else {
            levelName = worldFile;
        }
        if (levelName.IsEmpty()) {
            return;
        }
        sprintf(s_szCustomText, "Custom Level: %s", static_cast<const char*>(levelName));
    }
    CDirectDrawSurface* surface = m_world->GetPageMgr()->GetFrontPage()->GetSurface();
    if (surface == NULL) {
        return;
    }
    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc == NULL) {
        return;
    }
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0, 0, 0));
    RECT textRect;
    SET_RECT_COMPONENTS(textRect, 0, 440, SCREEN_W_PX - 1, 470);
    DrawTextA(hdc, s_szCustomText, -1, &textRect, DT_CENTER | DT_SINGLELINE);
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
}

RVA(0x000cfef0, 0xbc)
b32 CPlay::ShowPauseScreen() {
    ShadeAndPresentScreen(60);

    CImageSet* messages = m_world->FindImageSet("GAME_MESSAGEZ");
    if (messages == NULL) {
        return false;
    }

    i32 index = 3;
    if (GetType() == GAMESTATE_DEMO) {
        index = 4;
    }
    CImage* message = messages->GetAt(index);
    if (message == NULL) {
        return false;
    }

    CVirtPage* backBuffer = m_world->GetPageMgr()->GetBackPage();
    if (backBuffer == NULL) {
        return false;
    }
    message->RenderFrame(
        backBuffer,
        backBuffer->m_width / 2,
        backBuffer->m_height / 2,
        IDX(SPRITE_STATE_NONE)
    );
    m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
    return true;
}

RVA(0x000cffe0, 0x3c)
b32 CPlay::SetRezDirs() {
    if (!m_resourceArchive) {
        return false;
    }
    m_gruntResources = m_resourceArchive->GetDirFromPath("GRUNTZ");
    if (!m_gruntResources) {
        return false;
    }
    m_gameResources = m_resourceArchive->GetDirFromPath("GAME");
    return m_gameResources != NULL;
}

RVA(0x000d0030, 0x1)
void CPlay::OnSharedAssetDirectoriesResolved() {}

RVA(0x000d0050, 0x3a)
i32 CPlay::CountObjectsByCategory(WwdObjectType category) {
    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return 0;
    }
    POSITION pos = objects->GetHeadPosition();
    i32 count = 0;
    while (pos != NULL) {
        CDynamic* object = m_world->GetDynamicMgr()->GetNextObject(pos);
        if (object != NULL && object->m_objectType == category) {
            count++;
        }
    }
    return count;
}

RVA(0x000d00a0, 0x5a)
void CPlay::DisplayChatMessages(HDC dc) {
    CRect viewport(m_world->GetLevel()->GetViewportRect());
    m_mgr->GetChatMgr()->DrawMessages(8, dc, &viewport, DT_WORDBREAK);
}

RVA(0x000d0120, 0x65c)
b32 CPlay::SetCursor(i32 cursorId, b32 targetValid) {
    if (m_cursorId == cursorId && targetValid == m_cursorTargetValid) {
        return true;
    }

    if (cursorId >= IDX(CURSOR_CHIP_FIRST) && cursorId <= IDX(CURSOR_CHIP_LAST)) {
        if (!SetCursorImages("GAME_INGAMEICONZ_NORMCHIPZ", cursorId, false, 100, false)) {
            return false;
        }
        if (m_cursorSnapSprite != NULL) {
            m_cursorSnapSprite->Hide();
        }
        m_cursorOffset.x = 0;
        m_cursorOffset.y = 0;
        m_pickupPlacementActive = true;
        m_cursorTargetValid = false;
    } else if (cursorId == IDX(CURSOR_POINTER)) {
        if (!SetCursorImages("GAME_CURSORZ_POINTER", 1, true, 100, false)) {
            return false;
        }
        if (m_cursorSnapSprite != NULL) {
            m_cursorSnapSprite->Show();
        }
        m_cursorOffset.x = TILE_HALF_PX;
        m_cursorOffset.y = TILE_HALF_PX;
        m_cursorTargetValid = false;
    } else if (cursorId == IDX(CURSOR_FLAILINGGRUNT)) {
        if (!SetCursorImages("GAME_CURSORZ_FLAILINGGRUNT", 1, true, 100, true)) {
            return false;
        }
        if (m_cursorSnapSprite != NULL) {
            m_cursorSnapSprite->Hide();
        }
        m_cursorOffset.x = 0;
        m_cursorOffset.y = 0;
        m_gruntPlacementActive = true;
        m_cursorTargetValid = false;
        g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
            NULL,
            VOICE_CURSOR_SCARED,
            VOICE_ANY_VARIANT,
            true,
            VOICE_DEFAULT_PRIORITY,
            VOICE_DEFAULT_PERCENT
        );
        m_carriedGruntVoiceTimer.Start(CARRIED_GRUNT_VOICE_INTERVAL_MS);
    } else {
        if (cursorId < IDX(CURSOR_TOOL_FIRST)) {
            return false;
        }
        switch (static_cast<ToolCursorId>(cursorId)) {
            case CURSOR_TOOL_HANDZ:
                if (!SetCursorImages("GAME_CURSORZ_HANDZ", 1, targetValid, 100, true)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_BOMBZ:
                if (!SetCursorImages("GAME_CURSORZ_BOMBZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_BOOMERANGZ:
                if (!SetCursorImages("GAME_CURSORZ_BOOMERANGZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_BRICKZ:
                if (!SetCursorImages("GAME_CURSORZ_BRICKZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_CLUBZ:
                if (!SetCursorImages("GAME_CURSORZ_CLUBZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_GAUNTLETZ:
                if (!SetCursorImages("GAME_CURSORZ_GAUNTLETZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_GLOVEZ:
                if (!SetCursorImages("GAME_CURSORZ_GLOVEZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_GOOBERZ:
                if (!SetCursorImages("GAME_CURSORZ_GOOBERZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_GRAVITYBOOTZ:
                if (!SetCursorImages("GAME_CURSORZ_GRAVITYBOOTZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_GUNHATZ:
                if (!SetCursorImages("GAME_CURSORZ_GUNHATZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_NERFGUNZ:
                if (!SetCursorImages("GAME_CURSORZ_NERFGUNZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_ROCKZ:
                if (!SetCursorImages("GAME_CURSORZ_ROCKZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SHIELDZ:
                if (!SetCursorImages("GAME_CURSORZ_SHIELDZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SHOVELZ:
                if (!SetCursorImages("GAME_CURSORZ_SHOVELZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SPRINGZ:
                if (!SetCursorImages("GAME_CURSORZ_SPRINGZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SPYZ:
                if (!SetCursorImages("GAME_CURSORZ_SPYZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SWORDZ:
                if (!SetCursorImages("GAME_CURSORZ_SWORDZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_TIMEBOMBZ:
                if (!SetCursorImages("GAME_CURSORZ_TIMEBOMBZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_TOOBZ:
                if (!SetCursorImages("GAME_CURSORZ_TOOBZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_WANDZ:
                if (!SetCursorImages("GAME_CURSORZ_WANDZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_WARPSTONEZ:
                if (!SetCursorImages("GAME_CURSORZ_WARPSTONEZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_WELDERZ:
                if (!SetCursorImages("GAME_CURSORZ_WELDERZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_WINGZ:
                if (!SetCursorImages("GAME_CURSORZ_WINGZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_BABYWALKERZ:
                if (!SetCursorImages("GAME_CURSORZ_BABYWALKERZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_BEACHBALLZ:
                if (!SetCursorImages("GAME_CURSORZ_BEACHBALLZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_BIGWHEELZ:
                if (!SetCursorImages("GAME_CURSORZ_BIGWHEELZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_GOKARTZ:
                if (!SetCursorImages("GAME_CURSORZ_GOKARTZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_JACKINTHEBOXZ:
                if (!SetCursorImages("GAME_CURSORZ_JACKINTHEBOXZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_JUMPROPEZ:
                if (!SetCursorImages("GAME_CURSORZ_JUMPROPEZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_POGOSTICKZ:
                if (!SetCursorImages("GAME_CURSORZ_POGOSTICKZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SCROLLZ:
                if (!SetCursorImages("GAME_CURSORZ_SCROLLZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_SQUEAKTOYZ:
                if (!SetCursorImages("GAME_CURSORZ_SQUEAKTOYZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            case CURSOR_TOOL_YOYOZ:
                if (!SetCursorImages("GAME_CURSORZ_YOYOZ", 1, targetValid, 100, false)) {
                    return false;
                }
                break;
            default:
                return false;
        }
        if (m_cursorSnapSprite != NULL) {
            m_cursorSnapSprite->Hide();
        }
        m_cursorOffset.x = 0;
        m_cursorOffset.y = 0;
        m_cursorTargetValid = targetValid;
    }
    m_cursorId = cursorId;
    return true;
}

RVA(0x000d0920, 0xfe)
b32 CPlay::SetCursorImages(
    const char* spriteKey,
    i32 initialFrame,
    b32 animate,
    unsigned long frameDelayMs,
    b32 tintForPlayer
) {
    if (m_world == NULL) {
        return false;
    }
    m_cursorSprite = m_world->FindImageSet(spriteKey);
    if (m_cursorSprite == NULL) {
        return false;
    }
    m_cursorUsesPlayerTint = tintForPlayer;
    if (tintForPlayer != false) {
        CShadeTable* shadeTable = m_mgr->GruntPalettes()->GetShadeTable(
            IDX(m_mgr->GetPlayer(g_curPlayer).GetColor()),
            false
        );
        if (shadeTable == NULL) {
            shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
        }
        m_cursorSprite->SetAllShadeModes(SHADE_PAL_16);
        m_cursorSprite->SetAllShadeTables(shadeTable);
    }
    m_cursorImage = m_cursorSprite->GetAt(initialFrame);
    if (m_cursorImage == NULL) {
        return false;
    }
    m_cursorFrameIndex = initialFrame;
    m_cursorAnimationActive = animate;
    m_cursorFrameDelayMs = frameDelayMs;
    m_cursorFrameCountdownMs = frameDelayMs;
    return true;
}

RVA(0x000d0a60, 0x92)
b32 CPlay::UpdateCursor(unsigned long elapsedMs) {
    if (m_cursorAnimationActive == false) {
        return true;
    }
    if (static_cast<u32>(m_cursorFrameCountdownMs) > static_cast<u32>(elapsedMs)) {
        m_cursorFrameCountdownMs -= elapsedMs;
    } else {
        m_cursorFrameCountdownMs = m_cursorFrameDelayMs;
        m_cursorFrameIndex++;
        m_cursorImage = m_cursorSprite->GetAt(m_cursorFrameIndex);
        if (m_cursorImage == NULL) {
            m_cursorImage = m_cursorSprite->GetFirstFrame();
            m_cursorFrameIndex = m_cursorSprite->GetMinIndex();
        }
    }
    return true;
}

RVA(0x000d0b30, 0x200)
b32 CPlay::DrawCursor(CVirtPage* page) {
    i32 x = m_cursorX + m_cursorOffset.x;
    i32 y = m_cursorY + m_cursorOffset.y;

    CDirectDrawSurface* savedPixels;
    RECT* screenRect;
    RECT* savedRect;
    if (m_cursorBufferIndex == 0) {
        screenRect = &m_cursorScreenRects[0];
        savedPixels = m_cursorSavedSurfaces[0];
        savedRect = &m_cursorSavedRects[0];
    } else {
        screenRect = &m_cursorScreenRects[1];
        savedPixels = m_cursorSavedSurfaces[1];
        savedRect = &m_cursorSavedRects[1];
    }

    screenRect->left = x - m_cursorImage->GetAnchorX();
    screenRect->right = m_cursorImage->GetWidth() + screenRect->left;
    screenRect->top = y - m_cursorImage->GetAnchorY();
    screenRect->bottom = m_cursorImage->GetHeight() + screenRect->top;
    SIZE
    modeSize = m_mgr->GetModeSize();
    if (screenRect->left < 0) {
        screenRect->left = 0;
    }
    if (screenRect->right > modeSize.cx) {
        screenRect->right = modeSize.cx;
    }
    if (screenRect->top < 0) {
        screenRect->top = 0;
    }
    if (screenRect->bottom > modeSize.cy) {
        screenRect->bottom = modeSize.cy;
    }
    savedRect->right = screenRect->right - screenRect->left;
    savedRect->bottom = screenRect->bottom - screenRect->top;

    CDirectDrawSurface* surface = page->GetSurface();
    if (surface == NULL) {
        return false;
    }

    i32 result = savedPixels->BltFast(0, 0, surface, screenRect, DDBLTFAST_WAIT);
    if (result != DD_OK) {
        CDirectDrawMgr::ReportError(NULL, 0, result);
    }

    if (m_drewThisFrame != false) {
        CRect viewport(m_world->GetLevel()->GetViewportRect());
        surface->DrawWall(
            m_pathPreviewSource.x,
            m_pathPreviewSource.y,
            m_pathPreviewDestination.x,
            m_pathPreviewDestination.y,
            3,
            m_pathPreviewColor,
            viewport
        );
    }

    m_cursorImage->RenderFrame(page, x, y, IDX(SPRITE_STATE_NONE));

    if (!SurfaceCaps(surface, DDSCAPS_SYSTEMMEMORY)) {
        m_cursorBufferIndex = m_cursorBufferIndex == 0;
    }
    return true;
}

RVA(0x000d0db0, 0x347)
b32 CPlay::UpdateDrag(i32 keyFlags, i32 x, i32 y) {
    if (m_waitingForStart != false) {
        return true;
    }
    if (m_helpMessageActive != false) {
        return true;
    }
    if (m_minimap != NULL && m_statusBar->GetPos() != STATUSBAR_HIDDEN
        && m_statusBar->GetActiveTab() != TAB_GAME) {
        m_minimap->OnMouseMove(keyFlags, x, y);
    }

    if (m_statusBarDragActive != false) {
        if (m_statusBar == NULL) {
            return true;
        }
        m_statusBar->SetSpritePos(m_statusBarDragOffsetX + x, m_statusBarDragOffsetY + y);
        if (m_cursorSnapSprite != NULL) {
            m_cursorSnapSprite->Hide();
        }
    } else {
        if (m_levelOverlayOpen != false) {
            return m_statusBar->OnMouseMove(keyFlags, x, y);
        }

        LevelCoordRect viewport = m_world->GetLevel()->GetViewportRect();
        if (x >= viewport.left && x <= viewport.right && y >= viewport.top
            && y <= viewport.bottom) {
            if (m_cursorOverStatusBar != false) {
                m_statusBar->UnhighlightAllMenuItems(TAB_ALL);
            }
            m_cursorOverStatusBar = false;
            if (m_selectionDragActive != false) {
                i32 anchorX = m_selectionAnchorX;
                i32 cursorX = m_cursorX;
                m_selectionRect.left = min(cursorX, anchorX);
                m_selectionRect.right = max(cursorX, anchorX);
                i32 anchorY = m_selectionAnchorY;
                i32 cursorY = m_cursorY;
                m_selectionRect.top = min(cursorY, anchorY);
                m_selectionRect.bottom = max(cursorY, anchorY);
                if (m_cursorSnapSprite != NULL) {
                    m_cursorSnapSprite->Hide();
                }
            } else {
                if (m_chatBox->HitTest(x, y) || m_mgr->IsPaused() != false
                    || m_waitingForStart != false || m_gruntPlacementActive != false
                    || m_pickupPlacementActive != false) {
                    if (m_cursorSnapSprite != NULL) {
                        m_cursorSnapSprite->Hide();
                    }
                    return true;
                }
                if (m_cursorId != IDX(CURSOR_POINTER)) {
                    if (m_cursorSnapSprite != NULL) {
                        m_cursorSnapSprite->Hide();
                    }
                } else {
                    if (m_cursorSnapSprite != NULL) {
                        m_cursorSnapSprite->Show();
                    }
                }
                CPoint point = m_world->GetLevel()->ViewportToWorld(CPoint(x, y));
                m_mgr->GetGruntMgr()->OnMouseMove(point.x, point.y);
            }
        } else {
            if (m_cursorSnapSprite != NULL) {
                m_cursorSnapSprite->Hide();
            }
            m_cursorOverStatusBar = true;
            m_statusBar->OnMouseMove(keyFlags, x, y);
            if (m_selectionDragActive != false) {
                m_selectionRect.left = max(m_cursorX, viewport.left);
                m_selectionRect.left = min(m_selectionRect.left, m_selectionAnchorX);
                m_selectionRect.right = min(m_cursorX, viewport.right);
                m_selectionRect.right = max(m_selectionRect.right, m_selectionAnchorX);
                m_selectionRect.top = max(m_cursorY, viewport.top);
                m_selectionRect.top = min(m_selectionRect.top, m_selectionAnchorY);
                m_selectionRect.bottom = min(m_cursorY, viewport.bottom);
                m_selectionRect.bottom = max(m_selectionRect.bottom, m_selectionAnchorY);
            }
            if (m_cursorTargetValid != false && m_mgr->GetGruntMgr()->IsTargeting() == false) {
                ResetCursor();
            }
            return true;
        }
    }
    return true;
}

RVA(0x000d11e0, 0x9b)
b32 CPlay::RestoreCursorBackground() {
    if (m_cursorSavedSurfaceValid[0] == false) {
        m_cursorSavedSurfaceValid[0] = true;
        return true;
    }
    if (m_cursorSavedSurfaceValid[1] == false) {
        m_cursorSavedSurfaceValid[1] = true;
        return true;
    }

    CDirectDrawSurface* savedPixels;
    RECT* screenRect;
    RECT* savedRect;
    if (m_cursorBufferIndex == 0) {
        savedPixels = m_cursorSavedSurfaces[0];
        screenRect = &m_cursorScreenRects[0];
        savedRect = &m_cursorSavedRects[0];
    } else {
        savedPixels = m_cursorSavedSurfaces[1];
        screenRect = &m_cursorScreenRects[1];
        savedRect = &m_cursorSavedRects[1];
    }

    CDirectDrawSurface* backSurface = m_world->GetPageMgr()->GetBackPage()->GetSurface();
    if (backSurface == NULL) {
        return false;
    }

    i32 result =
        backSurface
            ->BltFast(screenRect->left, screenRect->top, savedPixels, savedRect, DDBLTFAST_WAIT);
    if (result != DD_OK) {
        CDirectDrawMgr::ReportError(NULL, 0, result);
    }
    return true;
}

RVA(0x000d12b0, 0x2d5)
b32 CPlay::LoadScrollSpeedOptions() {
    DATA(0x0024c274)
    static i32 s_minScrollSpeed = g_ButeMgr.GetInt("Optionz", "MinScrollSpeed");
    DATA(0x0024c270)
    static i32 s_scrollSpeedRange = g_ButeMgr.GetInt("Optionz", "MaxScrollSpeed")
                                    - g_ButeMgr.GetInt("Optionz", "MinScrollSpeed");

    b32 scrolled = false;
    CPlane* mainPlane = m_mgr->World()->GetLevel()->m_mainPlane;
    i32 scrollX = mainPlane->GetScrollPixelX();
    i32 scrollY = mainPlane->GetScrollPixelY();
    // cl keeps a node for the parentheses around the conversion; the load of the level hangs on it.
    double speedFraction = (static_cast<double>(m_mgr->GetScrollSpeed())) * 0.01;
    i32 speed = static_cast<i32>(speedFraction * s_scrollSpeedRange + s_minScrollSpeed);
    SIZE
    modeSize = m_mgr->GetModeSize();

    if (m_cursorX < SCROLL_BORDER_X_PX || (m_scrollKeysHeld & SCROLL_EDGE_LEFT)) {
        if (m_scrollEdgeActive & SCROLL_EDGE_LEFT) {
            i32 distance = (timeGetTime() - m_lastScrollTimeX) * speed / MILLIS_PER_SECOND;
            if (distance) {
                distance = min(MAX_SCROLL_STEP_PX, distance);
                scrollX -= distance;
                m_lastScrollTimeX = timeGetTime();
                scrolled = true;
            }
        } else {
            m_scrollEdgeActive |= SCROLL_EDGE_LEFT;
            m_lastScrollTimeX = timeGetTime();
        }
    } else {
        m_scrollEdgeActive &= ~SCROLL_EDGE_LEFT;
    }

    if (m_cursorX > modeSize.cx - SCROLL_BORDER_X_PX || (m_scrollKeysHeld & SCROLL_EDGE_RIGHT)) {
        if (m_scrollEdgeActive & SCROLL_EDGE_RIGHT) {
            i32 distance = (timeGetTime() - m_lastScrollTimeX) * speed / MILLIS_PER_SECOND;
            if (distance) {
                distance = min(MAX_SCROLL_STEP_PX, distance);
                scrollX += distance;
                m_lastScrollTimeX = timeGetTime();
                scrolled = true;
            }
        } else {
            m_scrollEdgeActive |= SCROLL_EDGE_RIGHT;
            m_lastScrollTimeX = timeGetTime();
        }
    } else {
        m_scrollEdgeActive &= ~SCROLL_EDGE_RIGHT;
    }

    if (m_cursorY < SCROLL_BORDER_Y_PX || (m_scrollKeysHeld & SCROLL_EDGE_TOP)) {
        if (m_scrollEdgeActive & SCROLL_EDGE_TOP) {
            i32 distance = (timeGetTime() - m_lastScrollTimeY) * speed / MILLIS_PER_SECOND;
            if (distance) {
                distance = min(MAX_SCROLL_STEP_PX, distance);
                scrollY -= distance;
                m_lastScrollTimeY = timeGetTime();
                scrolled = true;
            }
        } else {
            m_scrollEdgeActive |= SCROLL_EDGE_TOP;
            m_lastScrollTimeY = timeGetTime();
            // Retail bug: only the top edge moves the camera here, to where it already is. As at
            // the other three edges nothing has scrolled yet.
            scrolled = true;
        }
    } else {
        m_scrollEdgeActive &= ~SCROLL_EDGE_TOP;
    }

    if (m_cursorY > modeSize.cy - SCROLL_BORDER_Y_PX || (m_scrollKeysHeld & SCROLL_EDGE_BOTTOM)) {
        if (m_scrollEdgeActive & SCROLL_EDGE_BOTTOM) {
            i32 distance = (timeGetTime() - m_lastScrollTimeY) * speed / MILLIS_PER_SECOND;
            if (distance) {
                distance = min(MAX_SCROLL_STEP_PX, distance);
                scrollY += distance;
                m_lastScrollTimeY = timeGetTime();
                scrolled = true;
            }
        } else {
            m_scrollEdgeActive |= SCROLL_EDGE_BOTTOM;
            m_lastScrollTimeY = timeGetTime();
        }
    } else {
        m_scrollEdgeActive &= ~SCROLL_EDGE_BOTTOM;
    }

    if (scrolled) {
        SetViewCenter(scrollX, scrollY);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000d1650, 0x90)
void CPlay::DisplayImageMessage(i32 index, b32 useFront) {
    CImageSet* messages = m_world->FindImageSet("GAME_MESSAGEZ");
    if (messages != NULL) {
        CImage* message = messages->GetAt(index);
        if (message != NULL) {
            LevelCoordRect viewport = m_world->GetLevel()->GetViewportRect();
            i32 centerX = viewport.left + (viewport.right - viewport.left) / 2;
            i32 centerY = viewport.top + (viewport.bottom - viewport.top) / 2;
            LayerBlitFrame(m_world, message, centerX, centerY, useFront, true);
        }
    }
}

RVA(0x000d1710, 0x122)
void CPlay::DrawSaveMessage(i32 messageId) {
    CString text;
    text.LoadString(messageId);

    RECT textRect;
    RECT viewport = m_world->GetLevel()->GetViewportRect();
    GetTextBounds(&textRect, &viewport);
    DrawTextToFrontSurface(m_world, &text, &textRect, IDX(FONTSEL_MEDIUM), true, 255, 255, 0, true);
    m_redrawFrames = 2;
}

RVA(0x000d1890, 0x1ba)
void CPlay::DisplayTextMessage(
    i32 messageId,
    i32 fontSelection,
    b32 toFrontPage,
    i32 red,
    i32 green,
    i32 blue,
    b32 centerText,
    RECT* bounds
) {
    RECT textRect;

    if (messageId != m_lastMessageId) {
        if (!m_messageText.LoadString(messageId)) {
            return;
        }
        m_lastMessageId = messageId;
    }

    if (bounds != NULL) {
        GetTextBounds(&textRect, bounds);
    } else {
        RECT viewport = m_world->GetLevel()->GetViewportRect();
        GetTextBounds(&textRect, &viewport);
    }

    if (toFrontPage != false) {
        DrawTextToFrontSurface(
            m_world,
            &m_messageText,
            &textRect,
            fontSelection,
            true,
            red,
            green,
            blue,
            centerText
        );
    } else {
        DrawTextToBackSurface(
            m_world,
            &m_messageText,
            &textRect,
            fontSelection,
            true,
            red,
            green,
            blue,
            centerText
        );
    }
}

RVA(0x000d1ac0, 0x4f)
void CPlay::ShowCursorSnapSprite() {
    CPoint point = m_world->GetLevel()->ViewportToWorld(CPoint(m_cursorX, m_cursorY));
    point.x = (point.x & ~TILE_MASK_PX) + TILE_HALF_PX;
    point.y = (point.y & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_cursorSnapSprite->SetScreenX(point.x);
    m_cursorSnapSprite->SetScreenY(point.y);
}

RVA(0x000d1b30, 0x20)
b32 CPlay::SelectCursor(i32 cursorId) {
    SetCursor(cursorId, false);
    m_selectedCursorId = cursorId;
    return true;
}

RVA(0x000d1b60, 0xc90)
b32 CPlay::ProcessGruntzCommand(
    u8 playerIndex,
    u8 unitIndex,
    u8 commandKind,
    u16 targetXOrPlayerIndex,
    u16 targetYOrUnitIndex,
    u8 pickupType,
    u8 unusedScheduleSlot
) {
    if (m_mgr->IsPaused() != false) {
        return false;
    }

    switch (commandKind) {
        case PLAYERCMD_PLACE_GRUNT: {
            i32 currentPlayer = g_curPlayer;
            if (m_mgr->GetGruntMgr()->AddGrunt(
                    playerIndex,
                    targetXOrPlayerIndex,
                    targetYOrUnitIndex,
                    SORTKEY_SCREEN_Y_BASE,
                    IDX(GRUNT_ENTRANCE_DROP),
                    g_defaultGruntColorIndex,
                    IDX(PICKUP_NONE),
                    IDX(PICKUP_NONE),
                    IDX(AI_NONE),
                    0,
                    0,
                    0,
                    NULL
                )
                == TM_UNIT_NONE) {
                m_world->GetSoundMgr()->PlaySound("GAME_BADSELECT");
                return false;
            }
            if (playerIndex == currentPlayer) {
                g_pGruntzMgr->GetGruntMgr()->DeselectAllGruntz();
            }
            break;
        }

        case PLAYERCMD_MOVE: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt != NULL && grunt->IsEntranceCommitted() != false) {
                grunt->ClearGruntActionTarget();
            }
            if (!m_mgr->GetGruntMgr()->MoveUnitTo(
                    playerIndex,
                    unitIndex,
                    CPoint(targetXOrPlayerIndex, targetYOrUnitIndex),
                    ARRIVAL_ACTION_NONE
                )) {
                if (playerIndex == g_curPlayer && grunt != NULL
                    && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_BADCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                return false;
            }
            if (playerIndex == g_curPlayer && grunt != NULL
                && grunt->IsEntranceCommitted() != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    grunt,
                    VOICE_ACKNOWLEDGE_GOODCOMMAND,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            break;
        }

        case PLAYERCMD_GUARD_BEGIN: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt != NULL) {
                if (grunt->IsGuarding() != true) {
                    BEGIN_GUARD(grunt);
                }
                grunt->SetGuardCommandPending(false);
            }
            break;
        }

        case PLAYERCMD_GUARD_END: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt != NULL && grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            break;
        }

        case PLAYERCMD_USE_TOOL_AT_POINT: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
                return false;
            }
            if (grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            i32 targetPlayerIndex;
            i32 targetUnitIndex;
            CGrunt* target = m_mgr->GetGruntMgr()->PickGruntAtWorldPoint(
                targetXOrPlayerIndex,
                targetYOrUnitIndex,
                &targetPlayerIndex,
                &targetUnitIndex,
                IDX(PLAYER_SLOT_ALL)
            );
            if (target != NULL && grunt->IsBusy() == false) {
                grunt->SetGruntActionTarget(
                    CPoint(targetPlayerIndex, targetUnitIndex),
                    target->GetSpriteObject()->m_screenX,
                    target->GetSpriteObject()->m_screenY
                );
            } else {
                grunt->ClearGruntActionTarget();
            }
            i32 result =
                m_mgr->GetGruntMgr()
                    ->UseTool(playerIndex, unitIndex, targetXOrPlayerIndex, targetYOrUnitIndex);
            if (result == UNIT_ACTION_REFUSED) {
                if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_BADCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                return false;
            }
            if (result == UNIT_ACTION_OUT_OF_RANGE) {
                if (!m_mgr->GetGruntMgr()->MoveUnitTo(
                        playerIndex,
                        unitIndex,
                        CPoint(targetXOrPlayerIndex, targetYOrUnitIndex),
                        ARRIVAL_ACTION_USE_TOOL
                    )) {
                    if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                        g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                            grunt,
                            VOICE_ACKNOWLEDGE_BADCOMMAND,
                            VOICE_ANY_VARIANT,
                            false,
                            VOICE_DEFAULT_PRIORITY,
                            VOICE_DEFAULT_PERCENT
                        );
                    }
                    return false;
                }
                if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_GOODCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                break;
            }
            if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    grunt,
                    VOICE_ACKNOWLEDGE_GOODCOMMAND,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            break;
        }

        case PLAYERCMD_USE_TOOL_ON_GRUNT: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
                return false;
            }
            if (grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            CGrunt* target = m_mgr->GetGruntMgr()->UnitAt(targetXOrPlayerIndex, targetYOrUnitIndex);
            if (target == NULL || grunt->IsBusy() != false) {
                grunt->ClearGruntActionTarget();
                return false;
            }
            i32 targetX = target->GetSpriteObject()->m_screenX;
            i32 targetY = target->GetSpriteObject()->m_screenY;
            grunt->SetGruntActionTarget(
                CPoint(targetXOrPlayerIndex, targetYOrUnitIndex),
                targetX,
                targetY
            );
            i32 result = m_mgr->GetGruntMgr()->UseTool(playerIndex, unitIndex, targetX, targetY);
            if (result == UNIT_ACTION_REFUSED) {
                if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_BADCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                return false;
            }
            if (result == UNIT_ACTION_OUT_OF_RANGE) {
                if (!m_mgr->GetGruntMgr()->MoveUnitTo(
                        playerIndex,
                        unitIndex,
                        CPoint(targetX, targetY),
                        ARRIVAL_ACTION_USE_TOOL
                    )) {
                    if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                        g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                            grunt,
                            VOICE_ACKNOWLEDGE_BADCOMMAND,
                            VOICE_ANY_VARIANT,
                            false,
                            VOICE_DEFAULT_PRIORITY,
                            VOICE_DEFAULT_PERCENT
                        );
                    }
                    return false;
                }
                if (playerIndex == g_curPlayer && g_curPlayer != targetXOrPlayerIndex
                    && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_ATTACKCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                break;
            }
            if (playerIndex == g_curPlayer && g_curPlayer != targetXOrPlayerIndex
                && grunt->IsEntranceCommitted() != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    grunt,
                    VOICE_ACKNOWLEDGE_ATTACKCOMMAND,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            break;
        }

        case PLAYERCMD_USE_TOY_AT_POINT: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt == NULL || grunt->IsEntranceCommitted() == false
                || grunt->IsBusy() != false) {
                return false;
            }
            if (grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            i32 targetPlayerIndex;
            i32 targetUnitIndex;
            CGrunt* target = m_mgr->GetGruntMgr()->PickGruntAtWorldPoint(
                targetXOrPlayerIndex,
                targetYOrUnitIndex,
                &targetPlayerIndex,
                &targetUnitIndex,
                IDX(PLAYER_SLOT_ALL)
            );
            if (target != NULL && grunt->IsBusy() == false) {
                grunt->SetGruntActionTarget(
                    CPoint(targetPlayerIndex, targetUnitIndex),
                    target->GetSpriteObject()->m_screenX,
                    target->GetSpriteObject()->m_screenY
                );
            } else {
                grunt->ClearGruntActionTarget();
            }
            i32 result =
                m_mgr->GetGruntMgr()
                    ->UseToy(playerIndex, unitIndex, targetXOrPlayerIndex, targetYOrUnitIndex);
            if (result == UNIT_ACTION_REFUSED) {
                if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_BADCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                return false;
            }
            if (result == UNIT_ACTION_OUT_OF_RANGE) {
                if (!m_mgr->GetGruntMgr()->MoveUnitTo(
                        playerIndex,
                        unitIndex,
                        CPoint(targetXOrPlayerIndex, targetYOrUnitIndex),
                        ARRIVAL_ACTION_USE_TOY
                    )) {
                    if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                        g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                            grunt,
                            VOICE_ACKNOWLEDGE_BADCOMMAND,
                            VOICE_ANY_VARIANT,
                            false,
                            VOICE_DEFAULT_PRIORITY,
                            VOICE_DEFAULT_PERCENT
                        );
                    }
                    return false;
                }
                if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_GOODCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                break;
            }
            if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    grunt,
                    VOICE_ACKNOWLEDGE_GOODCOMMAND,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            break;
        }

        case PLAYERCMD_USE_TOY_ON_GRUNT: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt == NULL || grunt->IsEntranceCommitted() == false
                || grunt->IsBusy() != false) {
                return false;
            }
            if (grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            CGrunt* target = m_mgr->GetGruntMgr()->UnitAt(targetXOrPlayerIndex, targetYOrUnitIndex);
            if (target == NULL || grunt->IsBusy() != false) {
                grunt->ClearGruntActionTarget();
                return false;
            }
            i32 targetX = target->GetSpriteObject()->m_screenX;
            i32 targetY = target->GetSpriteObject()->m_screenY;
            grunt->SetGruntActionTarget(
                CPoint(targetXOrPlayerIndex, targetYOrUnitIndex),
                targetX,
                targetY
            );
            i32 result = m_mgr->GetGruntMgr()->UseToy(playerIndex, unitIndex, targetX, targetY);
            if (result == UNIT_ACTION_REFUSED) {
                if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_BADCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                return false;
            }
            if (result == UNIT_ACTION_OUT_OF_RANGE) {
                if (!m_mgr->GetGruntMgr()->MoveUnitTo(
                        playerIndex,
                        unitIndex,
                        CPoint(targetX, targetY),
                        ARRIVAL_ACTION_USE_TOY
                    )) {
                    if (playerIndex == g_curPlayer && grunt->IsEntranceCommitted() != false) {
                        g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                            grunt,
                            VOICE_ACKNOWLEDGE_BADCOMMAND,
                            VOICE_ANY_VARIANT,
                            false,
                            VOICE_DEFAULT_PRIORITY,
                            VOICE_DEFAULT_PERCENT
                        );
                    }
                    return false;
                }
                if (playerIndex == g_curPlayer && g_curPlayer != targetXOrPlayerIndex
                    && grunt->IsEntranceCommitted() != false) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        grunt,
                        VOICE_ACKNOWLEDGE_ATTACKCOMMAND,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
                break;
            }
            if (playerIndex == g_curPlayer && g_curPlayer != targetXOrPlayerIndex
                && grunt->IsEntranceCommitted() != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    grunt,
                    VOICE_ACKNOWLEDGE_ATTACKCOMMAND,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            break;
        }

        case PLAYERCMD_GIVE_TOOL: {
            if (playerIndex == g_curPlayer) {
                m_playerCommandPending = false;
            }
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt != NULL && grunt->IsEntranceCommitted() != false
                && grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            b32 consumed = false;
            b32 countStats = true;
            if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                countStats = false;
            }
            PickupType tool = static_cast<PickupType>(pickupType);
            b32 taken = m_mgr->GetGruntMgr()
                            ->GivePickup(playerIndex, unitIndex, tool, false, 0, countStats);
            if (taken) {
                if (playerIndex == g_curPlayer) {
                    m_mgr->GetGruntMgr()->SelectGrunt(playerIndex, unitIndex, false, false);
                }
                consumed = true;
            }
            if (playerIndex == g_curPlayer) {
                m_pickupPlacementActive = false;
                m_statusBar->FinishResourcePlacement(consumed, m_selectedCursorId);
                SelectCursor(IDX(CURSOR_POINTER));
            }
            return taken;
        }

        case PLAYERCMD_STOP: {
            CGrunt* grunt = m_mgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt == NULL || grunt->IsEntranceCommitted() == false
                || grunt->IsBusy() != false) {
                return false;
            }
            grunt->StopGrunt(true, true);
            if (grunt->IsGuarding() != false) {
                END_GUARD(grunt);
            }
            return true;
        }
    }

    return true;
}

RVA(0x000d2b20, 0x21f)
b32 CPlay::AddGruntz() {
    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return false;
    }
    i32 placedCount = 0;
    GruntEntranceMode entranceMode = GRUNT_ENTRANCE_NONE;
    POSITION pos = objects->GetHeadPosition();
    if (m_mgr->GetGameMode() == GAMEMODE_QUESTZ) {
        entranceMode = GRUNT_ENTRANCE_WORMHOLE;
    }
    while (pos != NULL) {
        CDynamic* object = m_world->GetDynamicMgr()->GetNextObject(pos);
        if (object == NULL) {
            continue;
        }
        CLogic* logicRecord = object->GetLogicRecord();
        LogicDispatchFn dispatch = logicRecord->GetDispatch();
        if (dispatch == GruntStartingPoint) {
            DECLARE_TILE_CENTER(object, x, y)
            i32 unitIndex = m_mgr->GetGruntMgr()->AddGrunt(
                object->GetSmarts(),
                x,
                y,
                SORTKEY_SCREEN_Y_BASE,
                IDX(entranceMode),
                object->GetScore(),
                object->GetPowerup(),
                object->GetDamage(),
                object->GetPoints(),
                object->GetDirection(),
                logicRecord->GetMinX(),
                logicRecord->GetMaxX(),
                &object->m_moveRect
            );
            if (unitIndex == TM_UNIT_NONE) {
                CString message;
                message.Format(
                    "Could not add Grunt: Player=%d, x=%d, y=%d",
                    object->GetSmarts(),
                    x,
                    y
                );
                g_pGruntzMgr->DisplayMessage(message);
                return false;
            }
            object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        } else if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ && dispatch == GruntCreationPoint
                   && object->GetSmarts() == g_curPlayer) {
            CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(g_curPlayer);
            if (player != NULL && placedCount < player->GetMaxGruntz()) {
                DECLARE_TILE_CENTER(object, x, y)
                m_mgr->GetCommandMgr()->PlaceGrunt(object->GetSmarts(), x, y);
                placedCount++;
            }
        }
    }
    return true;
}

RVA(0x000d2dd0, 0x1e40)
b32 CPlay::AddObjects() {
    i32 guardPointCounts[PLAYER_SLOT_COUNT];
    TileCollisionKind type;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        guardPointCounts[i] = 0;
    }

    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return false;
    }
    POSITION pos = objects->GetHeadPosition();

    i32 validCount = 0;
    while (pos != NULL) {
        CDynamic* object = m_world->GetDynamicMgr()->GetNextObject(pos);
        if (object == NULL) {
            continue;
        }

        LogicDispatchFn dispatch = object->GetLogicRecord()->GetDispatch();

        if (dispatch == TileTriggerSwitch) {
            CWorldMgr* level = m_world->GetLevel();
            type = level->GetTileAttribute(object->GetScreenX(), object->GetScreenY());
            if (type == TILEKIND_GIANT_ROCK) {
                CTileTriggerLogic* rock;

                i32 tileX = object->GetSpeedX() - 1;
                i32 tileY = object->GetSpeedY() - 1;
                b32 found = false;
                while (found == false && tileX < object->GetSpeedX() + 2) {
                    tileY = object->GetSpeedY() - 1;
                    while (found == false && tileY < object->GetSpeedY() + 2) {
                        rock = m_tileTriggers->GetTriggerFromID(
                            (tileX << 8) + tileY,
                            TRIGID_GIANT_ROCK
                        );
                        if (rock != NULL) {
                            found = true;
                        }
                        if (found == false) {
                            tileY++;
                        }
                    }
                    if (found == false) {
                        tileX++;
                    }
                }
                if (found == false) {
                    MODAL_REPORT_AT(
                        "Bad switch at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                i32 cell = (object->GetSpeedY() - tileY) * 3 - tileX + object->GetSpeedX();
                i32 tile = (static_cast<CGiantRockLogic*>(rock))->m_replacementTiles[cell + 4];
                if (tile == 0) {
                    MODAL_REPORT_AT(
                        "Bad switch at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                type = (static_cast<CUniformTileImageSet*>(
                            m_world->GetLevel()->m_imageSets.GetAt(tile)
                        ))
                           ->GetCollisionAt(0, 0);
            } else if (type == TILEKIND_ROCK_A || type == TILEKIND_ROCK_B || type == TILEKIND_MOUND
                       || type == TILEKIND_HOLE) {
                CTileTriggerLogic* cover =
                    m_tileTriggers->GetTriggerFromID(object->m_id, TRIGID_COVERED_POWERUP);
                if (cover == NULL) {
                    MODAL_REPORT_AT(
                        "Bad switch at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                i32 tile = cover->GetReplacementTile();
                if (tile == 0) {
                    MODAL_REPORT_AT(
                        "Bad switch at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                type = (static_cast<CUniformTileImageSet*>(
                            m_world->GetLevel()->m_imageSets.GetAt(tile)
                        ))
                           ->GetCollisionAt(0, 0);
            }
            switch (type) {
                case TILEKIND_MULTI_SWITCH:
                case TILEKIND_MULTI_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_MULTI_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_MULTI_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad multi switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                case TILEKIND_EXCLUSIVE_SWITCH:
                case TILEKIND_EXCLUSIVE_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_EXCLUSIVE_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_EXCLUSIVE_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad up-down switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                case TILEKIND_SECRET_SWITCH:
                    g_pGruntzMgr->GetStatsMgr()->AddAvailableSecret();
                    // fall through
                case TILEKIND_SECRET_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_SECRET_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_SECRET_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad secret switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                case TILEKIND_TIME_SWITCH:
                case TILEKIND_TIME_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_TIME_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_TIME_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad time switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                case TILEKIND_CHECKPOINT:
                case TILEKIND_CHECKPOINT_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_CHECKPOINT_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_CHECKPOINT_DOWN,
                            object->m_damage,
                            object->GetSmarts()
                        )) {
                        MODAL_REPORT_AT(
                            "Bad pressure plate at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    // Retail bug: the case has no break, so every checkpoint is added as a toggle
                    // switch, too. It should end here.
                case TILEKIND_TOGGLE_SWITCH:
                case TILEKIND_TOGGLE_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_TOGGLE_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_TOGGLE_SWITCH_DOWN || type == TILEKIND_HOLD_SWITCH_DOWN
                                || type == TILEKIND_ONCE_ONLY_SWITCH_DOWN
                                || type == TILEKIND_SECRET_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad toggle switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                case TILEKIND_HOLD_SWITCH:
                case TILEKIND_HOLD_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_HOLD_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_TOGGLE_SWITCH_DOWN || type == TILEKIND_HOLD_SWITCH_DOWN
                                || type == TILEKIND_ONCE_ONLY_SWITCH_DOWN
                                || type == TILEKIND_SECRET_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad hold switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                case TILEKIND_ONCE_ONLY_SWITCH:
                case TILEKIND_ONCE_ONLY_SWITCH_DOWN:
                    if (!m_tileTriggers->AddTriggerSwitch(
                            TRIGID_ONCE_ONLY_SWITCH,
                            object->GetSpeedX(),
                            object->GetSpeedY(),
                            object->m_id,
                            object->m_moveRect,
                            object->m_hitRect,
                            object->m_attackRect,
                            object->m_clip,
                            object->GetLogicRecord()->GetUserRect1(),
                            object->GetLogicRecord()->GetUserRect2(),
                            type == TILEKIND_TOGGLE_SWITCH_DOWN || type == TILEKIND_HOLD_SWITCH_DOWN
                                || type == TILEKIND_ONCE_ONLY_SWITCH_DOWN
                                || type == TILEKIND_SECRET_SWITCH_DOWN,
                            object->m_damage,
                            0
                        )) {
                        MODAL_REPORT_AT(
                            "Bad once-only switch at: x=%d, y=%d",
                            object->GetScreenX(),
                            object->GetScreenY()
                        );
                        return false;
                    }
                    validCount++;
                    object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    break;
                default: {
                    MODAL_REPORT_AT(
                        "Switch on an unknown tile at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
            }
        } else if (dispatch == TileTrigger) {
            CWorldMgr* level = m_world->GetLevel();
            type = level->GetTileAttribute(object->GetScreenX(), object->GetScreenY());
            if (type == TILEKIND_GIANT_ROCK) {
                CTileTriggerLogic* rock;

                i32 tileX = object->GetSpeedX() - 1;
                i32 tileY = object->GetSpeedY() - 1;
                b32 found = false;
                while (found == false && tileX < object->GetSpeedX() + 2) {
                    tileY = object->GetSpeedY() - 1;
                    while (found == false && tileY < object->GetSpeedY() + 2) {
                        rock = m_tileTriggers->GetTriggerFromID(
                            (tileX << 8) + tileY,
                            TRIGID_GIANT_ROCK
                        );
                        if (rock != NULL) {
                            found = true;
                        }
                        if (found == false) {
                            tileY++;
                        }
                    }
                    if (found == false) {
                        tileX++;
                    }
                }
                if (found == false) {
                    MODAL_REPORT_AT(
                        "Bad trigger at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                // Retail bug: rows and columns are exchanged, so a trigger under a giant rock takes
                // the tile of the mirrored cell. It should be computed as for a switch above.
                i32 cell = (object->GetSpeedX() - tileX) * 3 - tileY + object->GetSpeedY();
                i32 tile = (static_cast<CGiantRockLogic*>(rock))->m_replacementTiles[cell + 4];
                if (tile == 0) {
                    MODAL_REPORT_AT(
                        "Bad trigger at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                type = (static_cast<CUniformTileImageSet*>(
                            m_world->GetLevel()->m_imageSets.GetAt(tile)
                        ))
                           ->GetCollisionAt(0, 0);
            } else if (type == TILEKIND_ROCK_A || type == TILEKIND_ROCK_B
                       || type == TILEKIND_MOUND) {
                CTileTriggerLogic* cover =
                    m_tileTriggers->GetTriggerFromID(object->m_id, TRIGID_COVERED_POWERUP);
                if (cover == NULL) {
                    MODAL_REPORT_AT(
                        "Bad trigger at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                i32 tile = cover->GetReplacementTile();
                if (tile == 0) {
                    MODAL_REPORT_AT(
                        "Bad trigger at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                type = (static_cast<CUniformTileImageSet*>(
                            m_world->GetLevel()->m_imageSets.GetAt(tile)
                        ))
                           ->GetCollisionAt(0, 0);
            }
            if (type >= TILEKIND_TOGGLE_BRIDGE_FIRST && type <= TILEKIND_TOGGLE_BRIDGE_LAST) {
                if (!m_tileTriggers->AddTrigger(
                        type,
                        TRIGID_TIME_TRIGGER,
                        object->GetSpeedX(),
                        object->GetSpeedY(),
                        object->m_id,
                        object->m_moveRect,
                        object->m_hitRect,
                        object->m_attackRect,
                        object->m_clip,
                        object->GetLogicRecord()->GetUserRect1(),
                        object->GetLogicRecord()->GetUserRect2(),
                        0,
                        object->m_damage,
                        object->GetPoints(),
                        object->GetHealth()
                    )) {
                    MODAL_REPORT_AT(
                        "Bad toggle-bridge trigger at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                validCount++;
                object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            } else {
                if (!m_tileTriggers->AddTrigger(
                        type,
                        TRIGID_TILE_TRIGGER,
                        object->GetSpeedX(),
                        object->GetSpeedY(),
                        object->m_id,
                        object->m_moveRect,
                        object->m_hitRect,
                        object->m_attackRect,
                        object->m_clip,
                        object->GetLogicRecord()->GetUserRect1(),
                        object->GetLogicRecord()->GetUserRect2(),
                        object->GetSmarts(),
                        object->m_damage,
                        object->GetPoints(),
                        0
                    )) {
                    MODAL_REPORT_AT(
                        "Bad trigger at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                validCount++;
                object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            }
        } else if (dispatch == TileSecretTrigger) {
            CWorldMgr* level = m_world->GetLevel();
            type = level->GetTileAttribute(object->GetScreenX(), object->GetScreenY());
            if (!m_tileTriggers->AddTrigger(
                    type,
                    TRIGID_SECRET_TRIGGER,
                    object->GetSpeedX(),
                    object->GetSpeedY(),
                    object->m_id,
                    object->m_moveRect,
                    object->m_hitRect,
                    object->m_attackRect,
                    object->m_clip,
                    object->GetLogicRecord()->GetUserRect1(),
                    object->GetLogicRecord()->GetUserRect2(),
                    object->GetSmarts(),
                    object->m_damage,
                    object->GetPoints(),
                    0
                )) {
                MODAL_REPORT_AT(
                    "Bad secret trigger at: x=%d, y=%d",
                    object->GetScreenX(),
                    object->GetScreenY()
                );
                return false;
            }
            validCount++;
            object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        } else if (dispatch == LevelTime) {
            if (m_levelTimer != NULL && m_mgr->GetGameMode() != GAMEMODE_MULTIPLAYER) {
                i32 minutes = object->GetScore();
                i32 seconds = object->GetPoints();
                if (g_pGruntzMgr->IsEasyMode()) {
                    minutes += minutes;
                    seconds += seconds;
                    if (seconds > 59) {
                        minutes++;
                        seconds -= 60;
                    }
                }
                m_levelTimer->SetTime(minutes, seconds);
            }
            object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        } else if (dispatch == InGameIcon) {
            if (object->GetSmarts() == IDX(PICKUP_MEGAPHONE)) {
                m_statusBar->AddResourceItem(object->GetPoints(), object->GetScore());
            }
        } else if (dispatch == GruntCreationPoint) {
            if (object->GetSmarts() == g_curPlayer) {
                CPoint* marker = g_coordPool.Pop();
                marker->x = (object->GetScreenX() & ~TILE_MASK_PX) + TILE_HALF_PX;
                marker->y = (object->GetScreenY() & ~TILE_MASK_PX) + TILE_HALF_PX;
                m_startMarkers.Add(marker);
            }
        } else if (dispatch == Brickz) {
            CPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
            i32 tile = mainPlane->GetValue(object->GetSpeedX(), object->GetSpeedY());
            if (tile >= IDX(BRICKTILE_BROWN_1) && tile <= IDX(BRICKTILE_BLACK_3_TOP)) {
                if (m_tileTriggers->AddBrickz(
                        static_cast<BrickTileId>(tile),
                        object->GetSpeedX(),
                        object->GetSpeedY(),
                        object->m_id,
                        object->m_moveRect
                    )
                    == NULL) {
                    MODAL_REPORT_AT(
                        "Bad brickz at: x=%d, y=%d",
                        object->GetScreenX(),
                        object->GetScreenY()
                    );
                    return false;
                }
                validCount++;
                object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            } else {
                MODAL_REPORT_AT(
                    "Bad brickz at: x=%d, y=%d",
                    object->GetScreenX(),
                    object->GetScreenY()
                );
                return false;
            }
        } else if (dispatch == GruntPuddle) {
            m_mgr->GetGruntMgr()->AddGruntPuddle(object, false);
        } else if (dispatch == GuardPoint) {
            i32 centerX = object->GetScreenX() >> TILE_SHIFT_PX;
            i32 centerY = object->GetScreenY() >> TILE_SHIFT_PX;
            for (i32 dx = -1; dx < 2; dx++) {
                i32 x = centerX + dx;
                for (i32 dy = -1; dy < 2; dy++) {
                    i32 y = centerY + dy;
                    CGruntzMapMgr* mapMgr = g_pGruntzMgr->GetMapMgr();
                    if (!mapMgr->IsValidTile(x, y)) {
                        continue;
                    }
                    i32 flag;
                    // Retail bug: a guard point of a player above 3 keeps the flag of the one in
                    // front of it and is counted behind the array. It should be skipped.
                    switch (static_cast<PlayerSlot>(object->GetSmarts())) {
                        case PLAYER_SLOT_0:
                            flag = IDX(CELL_FLAG_GUARDPOINT_PLAYER0);
                            break;
                        case PLAYER_SLOT_1:
                            flag = IDX(CELL_FLAG_GUARDPOINT_PLAYER1);
                            break;
                        case PLAYER_SLOT_2:
                            flag = IDX(CELL_FLAG_GUARDPOINT_PLAYER2);
                            break;
                        case PLAYER_SLOT_3:
                            flag = IDX(CELL_FLAG_GUARDPOINT_PLAYER3);
                            break;
                    }
                    guardPointCounts[object->GetSmarts()]++;
                    g_pGruntzMgr->GetMapMgr()->SetCellFlags(x, y, flag);
                }
            }
        } else if (dispatch == ToobSpikez) {
            g_pGruntzMgr->GetMapMgr()->SetCellFlags(
                object->GetScreenX() >> TILE_SHIFT_PX,
                object->GetScreenY() >> TILE_SHIFT_PX,
                IDX(CELL_FLAG_TOOBSPIKEZ)
            );
        } else if (dispatch == WarpStonePad) {
            if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                CPoint* cell = g_coordPool.Pop();
                cell->x = object->GetScreenX() >> TILE_SHIFT_PX;
                cell->y = object->GetScreenY() >> TILE_SHIFT_PX;
                m_placedObjectCells[object->GetScore()].Add(cell);
            }
        }
    }

    // Retail keeps the unwind state of a CString in code that the compiler removed here, and
    // nothing else reads the two counts. The text of the report is not known.
    if (false) {
        CString s;
        s.Format(
            "%d %d %d %d %d",
            validCount,
            guardPointCounts[PLAYER_SLOT_0],
            guardPointCounts[PLAYER_SLOT_1],
            guardPointCounts[PLAYER_SLOT_2],
            guardPointCounts[PLAYER_SLOT_3]
        );
        g_pGruntzMgr->DisplayMessage(s);
    }
    return true;
}

RVA(0x000d53d0, 0x466)
b32 CPlay::LoadTriggers() {
    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return false;
    }
    i32 replacementTiles[9];
    POSITION pos = objects->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* object = m_world->GetDynamicMgr()->GetNextObject(pos);
        if (object == NULL) {
            continue;
        }
        if (!object->HasMoveRect()) {
            object->m_moveRect.left = 0;
        }
        if (!object->HasHitRect()) {
            object->m_hitRect.left = 0;
        }
        if (!object->HasAttackRect()) {
            object->m_attackRect.left = 0;
        }
        if (object->m_clip.left == COORD_UNSET) {
            object->m_clip.left = 0;
        }
        LogicDispatchFn dispatch = object->GetLogicRecord()->GetDispatch();
        if (dispatch == GiantRock) {
            replacementTiles[0] = object->m_moveRect.left;
            replacementTiles[1] = object->m_moveRect.top;
            replacementTiles[2] = object->m_moveRect.right;
            replacementTiles[3] = object->m_hitRect.left;
            replacementTiles[4] = object->m_hitRect.top;
            replacementTiles[5] = object->m_hitRect.right;
            replacementTiles[6] = object->m_attackRect.left;
            replacementTiles[7] = object->m_attackRect.top;
            replacementTiles[8] = object->m_attackRect.right;
            if (m_tileTriggers->AddGiantRockLogic(
                    object->m_speedX,
                    object->m_speedY,
                    object->m_id,
                    replacementTiles,
                    object->GetPowerup(),
                    object->GetPoints(),
                    object->GetFaceDirection()
                )
                == NULL) {
                MODAL_REPORT_AT("Bad rock at: x=%d, y=%d", object->m_screenX, object->m_screenY);
                return false;
            }
            if (object->GetPowerup() == IDX(PICKUP_MEGAPHONE)) {
                m_statusBar->AddResourceItem(object->GetPoints(), object->GetScore());
            }
            object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        } else if (dispatch == CoveredPowerup) {
            CWorldMgr* level = m_world->GetLevel();
            TileCollisionKind tile = level->GetTileAttribute(object->m_screenX, object->m_screenY);
            if (m_tileTriggers->AddTrigger(
                    tile,
                    TRIGID_COVERED_POWERUP,
                    object->m_speedX,
                    object->m_speedY,
                    object->m_id,
                    object->m_moveRect,
                    object->m_hitRect,
                    object->m_attackRect,
                    object->m_clip,
                    object->GetLogicRecord()->GetUserRect1(),
                    object->GetLogicRecord()->GetUserRect2(),
                    object->GetSmarts(),
                    object->GetPowerup(),
                    object->GetPoints(),
                    object->GetFaceDirection()
                )
                == NULL) {
                MODAL_REPORT_AT(
                    "Bad covered powerup at: x=%d, y=%d",
                    object->m_screenX,
                    object->m_screenY
                );
                return false;
            }
            if (object->GetPowerup() == IDX(PICKUP_MEGAPHONE)) {
                m_statusBar->AddResourceItem(object->GetPoints(), object->GetScore());
            }
            object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }
    return true;
}

RVA(0x000d5960, 0x160)
b32 CPlay::AddEnemyGruntz() {
    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return false;
    }
    POSITION pos = objects->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* object = m_world->GetDynamicMgr()->GetNextObject(pos);
        if (object == NULL) {
            continue;
        }
        if (object->GetLogicRecord()->GetDispatch() != GruntStartingPoint) {
            continue;
        }
        if (object->GetSmarts() == g_curPlayer) {
            continue;
        }
        DECLARE_TILE_CENTER(object, x, y)
        if (m_mgr->GetGruntMgr()->AddGrunt(
                object->GetSmarts(),
                x,
                y,
                SORTKEY_SCREEN_Y_BASE,
                IDX(GRUNT_ENTRANCE_NONE),
                object->GetScore(),
                object->GetPowerup(),
                object->GetDamage(),
                object->GetPoints(),
                object->GetDirection(),
                object->GetLogicRecord()->GetMinX(),
                object->GetLogicRecord()->GetMaxX(),
                &object->m_moveRect
            )
            == TM_UNIT_NONE) {
            CString message;
            message.Format("Could not add Grunt: Player=%d, x=%d, y=%d", object->GetSmarts(), x, y);
            g_pGruntzMgr->DisplayMessage(message);
            return false;
        }
        object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return true;
}

RVA(0x000d5b20, 0xbb)
b32 CPlay::OnStatusBarMove(i32 dock, i32) {
    SIZE
    modeSize = m_mgr->GetModeSize();
    i32 timerX = modeSize.cx;
    i32 timerY = modeSize.cy;
    if (dock == STATUSBAR_DOCK_LEFT) {
        m_chatBox->SetPos(CHATBOX_WITH_LEFT_STATUSBAR);
        CLevelTimer* timer = m_levelTimer;
        if (timer != NULL) {
            timerX -= TIMER_MARGIN_RIGHT_PX;
            timerY -= TIMER_MARGIN_BOTTOM_PX;
            timer->SetPosition(timerX, timerY);
        }
    } else if (dock == STATUSBAR_DOCK_RIGHT) {
        m_chatBox->SetPos(CHATBOX_WITH_RIGHT_STATUSBAR);
        CLevelTimer* timer = m_levelTimer;
        if (timer != NULL) {
            timerX -= STATUSBAR_WIDTH_PX + TIMER_MARGIN_RIGHT_PX;
            timerY -= TIMER_MARGIN_BOTTOM_PX;
            timer->SetPosition(timerX, timerY);
        }
    } else {
        m_chatBox->SetPos(CHATBOX_WITH_HIDDEN_STATUSBAR);
        CLevelTimer* timer = m_levelTimer;
        if (timer != NULL) {
            timerX -= TIMER_MARGIN_RIGHT_PX;
            timerY -= TIMER_MARGIN_BOTTOM_PX;
            timer->SetPosition(timerX, timerY);
        }
    }

    if (m_mgr->GetGruntMgr()->GetCameraSprite() != NULL) {
        m_mgr->GetGruntMgr()->ClearCameraSprite();
        m_mgr->GetGruntMgr()->AddCameraSprite();
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000d5c10, 0x10d)
b32 CPlay::DrawScreenTextImage(const char* name) {
    char path[64];
    sprintf(path, "\\SCREENZ\\%sTEXT", name);
    CRezItm* item = StateResources()->GetRezFromPath(path, REZ_TAG_PID);
    if (item == NULL) {
        return false;
    }
    CWap* world = m_world;
    CVirtPage* backBuffer = world->GetPageMgr()->GetBackPage();
    if (backBuffer == NULL) {
        return false;
    }
    CImage image(0, world);
    if (!image.Resolve(item, true)) {
        return false;
    }
    image.RenderFrame(backBuffer, SCREEN_HALF_W_PX, 344, IDX(SPRITE_STATE_NONE));
    return true;
}

RVA_COMPGEN(0x000d5d70, 0x16, ??1CWapObj@@UAE@XZ)

RVA_COMPGEN(0x000d5e50, 0x1e, ??_GCImage@@UAEPAXI@Z)

RVA_COMPGEN(0x000d5e80, 0x5b, ??1CImage@@UAE@XZ)

RVA(0x000d5f00, 0x69)
b32 CPlay::SetViewCenter(i32 worldX, i32 worldY) {
    m_mgr->GetGruntMgr()->StopCameraTracking();
    m_mgr->World()->GetLevel()->m_mainPlane->SetScrollPosition(worldX, worldY);
    return true;
}

RVA(0x000d5f90, 0xd7)
b32 CPlay::CanCreateGrunt(i32 x, i32 y, i32* outX, i32* outY) {
    i32 playerIndex = g_curPlayer;
    CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(playerIndex);
    if (player != NULL
        && g_pGruntzMgr->GetGruntMgr()->m_unitCountByPlayer[playerIndex] < player->GetMaxGruntz()) {
        for (i32 i = 0; i < StartMarkerCount(); i++) {
            CPoint* marker = StartMarkerAt(i);
            if (marker != NULL) {
                RECT markerRect;
                SetRect(
                    &markerRect,
                    marker->x - TILE_SIZE_PX,
                    marker->y - TILE_SIZE_PX,
                    marker->x + TILE_SIZE_PX,
                    marker->y + TILE_SIZE_PX
                );
                if (::PtInRect(&markerRect, x, y)) {
                    *outX = marker->x;
                    *outY = marker->y;
                    return true;
                }
            }
        }
    }
    return false;
}

RVA(0x000d60b0, 0x2cd)
b32 CPlay::StartGame() {
    char sequenceName[64];
    if (m_mgr->IsMusicEnabled() != false && g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        m_introMusicTimer.Start(INTRO_MUSIC_DURATION_MS);
        wsprintfA(sequenceName, "INTRO%d", GetMidi());
        if (g_pGruntzMgr->IsMusicEnabled() != false) {
            m_mgr->GetMidiMgr()->PlaySequence(sequenceName, false);
        }
        m_introMusicComplete = false;
    } else {
        wsprintfA(sequenceName, "AMBIENT%d", GetMidi());
        m_mgr->GetMidiMgr()->SelectSequence(sequenceName);
        m_mgr->GetMidiMgr()->SetCurrentLooping(true);
        if (g_pGruntzMgr->IsMusicEnabled() != false
            && g_pGruntzMgr->GetGameMode() == GAMEMODE_BATTLEZ) {
            m_mgr->GetMidiMgr()->PlaySequence(sequenceName, true);
        }
        m_introMusicTimer.Clear();
        m_introMusicComplete = true;
    }
    if (m_mgr->GetGameMode() == GAMEMODE_QUESTZ) {
        if (g_pGruntzMgr->m_strWorldFile.IsEmpty()) {
            m_mgr->GetStatsMgr()->UpdateLevelStats(m_levelIndex, true);
            if (g_pGruntzMgr->GetCheatMgr()->HasUsedCheats() == false) {
                if (m_levelIndex > IDX(QUESTLEVEL_AREA_LAST)
                    || m_levelIndex == IDX(QUESTLEVEL_FIRST)) {
                    g_pGruntzMgr->GetSaveMgr()->UpdateLastLevel(CurrentQuestLevel());
                }
            }
            g_pGruntzMgr->GetSaveMgr()->Save(NULL, IDS_SAVING_GAME);
        }
        CWorldMgr* level = m_mgr->World()->GetLevel();
        SetViewCenter(level->m_header.m_startX, level->m_header.m_startY);
    } else {
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(g_curPlayer);
        if (player != NULL) {
            SetViewCenter(player->GetFocusX(), player->GetFocusY());
        } else {
            CWorldMgr* level = m_mgr->World()->GetLevel();
            SetViewCenter(level->m_header.m_startX, level->m_header.m_startY);
        }
    }
    if (m_cursorSnapSprite != NULL) {
        m_cursorSnapSprite->Show();
    }
    m_waitingForStart = false;
    if (!AddGruntz()) {
        return false;
    }
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        g_pGruntzMgr->GetPlayer(i).GetCompConAI()->AddGruntz();
    }
    m_levelTimeExpired = false;
    if (m_levelTimer != NULL) {
        m_levelTimer->Start();
    }
    m_mgr->GetGruntMgr()->StartLevel();
    return true;
}

RVA(0x000d6440, 0xd3)
b32 CPlay::OpenLevelOverlay(b32 showQuitConfirmation) {
    if (m_levelOverlayOpen != false) {
        return true;
    }
    m_levelOverlayOpen = true;
    m_selectionDragActive = false;
    m_statusBarDragActive = false;
    ResetCursor();
    if (showQuitConfirmation == false) {
        CGruntzStatusBar* statusBar = m_statusBar;
        if (statusBar->GetPos() == STATUSBAR_HIDDEN) {
            statusBar->Restore();
        }
        if (statusBar->GetActiveTab() != TAB_GAME) {
            statusBar->SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
        }
        statusBar->SetGameTabContent(GAME_TAB_MISSION_STATUS, true);
        statusBar->Redraw();
    }
    m_statusBar->Pause(true);
    CGruntzStatusBar* statusBar = m_statusBar;
    statusBar->SetDialogActive(true);
    statusBar->SetQuitDialogActive(showQuitConfirmation);
    statusBar->RemoveAllItems(false);
    statusBar->RestoreAllItems();
    statusBar->SetLayoutLocked(true);
    statusBar->Redraw();
    m_savedGameTimeMs = g_frameTime;
    return true;
}

RVA(0x000d6560, 0x45)
b32 CPlay::CloseLevelOverlay(i32) {
    if (m_levelOverlayOpen != false) {
        m_levelOverlayOpen = false;
        m_statusBar->RemoveDialog();
        if (g_pGruntzMgr->GetGameMode() != GAMEMODE_MULTIPLAYER) {
            g_frameTime = m_savedGameTimeMs;
        }
    }
    return true;
}

RVA(0x000d65d0, 0x7cc)
b32 CPlay::LoadRequiredCharacterAssets(CMulti* multiplayerSession, b32* loadedAssetGroups) {
    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        for (i32 gruntType = IDX(PICKUP_BOOMERANG); gruntType <= IDX(PICKUP_TOYZ_LAST);
             gruntType++) {
            if (loadedAssetGroups[gruntType] == false) {
                UpdateProgressBar(false);
                loadedAssetGroups[gruntType] = true;
            }
            if (!LoadGrunt(gruntType, true, false, multiplayerSession)) {
                return false;
            }
        }
        if (!LoadGrunt(IDX(PICKUP_CONVERSION), true, false, multiplayerSession)) {
            return false;
        }
        if (loadedAssetGroups[ASSETGROUP_HAREKRISHNA] == false) {
            UpdateProgressBar(false);
            loadedAssetGroups[ASSETGROUP_HAREKRISHNA] = true;
        }
        if (!LoadGrunt(IDX(PICKUP_DEATHTOUCH), true, false, multiplayerSession)) {
            return false;
        }
        if (loadedAssetGroups[ASSETGROUP_REAPER] == false) {
            UpdateProgressBar(false);
            loadedAssetGroups[ASSETGROUP_REAPER] = true;
        }
        CString assetGroup("WARLORDZ_NAPOLEAN");
        if (!LoadGrunt(assetGroup, true, false, multiplayerSession)) {
            return false;
        }
        if (loadedAssetGroups[ASSETGROUP_NAPOLEAN] == false) {
            UpdateProgressBar(false);
            loadedAssetGroups[ASSETGROUP_NAPOLEAN] = true;
        }
        assetGroup = "WARLORDZ_VIKING";
        if (!LoadGrunt(assetGroup, true, false, multiplayerSession)) {
            return false;
        }
        if (loadedAssetGroups[ASSETGROUP_VIKING] == false) {
            UpdateProgressBar(false);
            loadedAssetGroups[ASSETGROUP_VIKING] = true;
        }
        assetGroup = "WARLORDZ_PATTON";
        if (!LoadGrunt(assetGroup, true, false, multiplayerSession)) {
            return false;
        }
        if (loadedAssetGroups[ASSETGROUP_PATTON] == false) {
            UpdateProgressBar(false);
            loadedAssetGroups[ASSETGROUP_PATTON] = true;
        }
        return true;
    }

    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return false;
    }
    POSITION pos = objects->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* object = m_world->GetDynamicMgr()->GetNextObject(pos);
        if (object) {
            LogicDispatchFn dispatch = object->GetLogicRecord()->GetDispatch();
            if (dispatch == GruntStartingPoint) {
                i32 gruntType = object->GetPowerup();
                if (gruntType != IDX(PICKUP_NONE)) {
                    if (!LoadGrunt(gruntType, true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[gruntType] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[gruntType] = true;
                    }
                }
                gruntType = object->GetDamage();
                if (gruntType != IDX(PICKUP_NONE)) {
                    if (!LoadGrunt(gruntType, true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[gruntType] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[gruntType] = true;
                    }
                }
                switch (static_cast<EnemyAiType>(object->GetPoints())) {
                    case AI_BOMBER:
                        if (!LoadGrunt(IDX(PICKUP_BOMB), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_BOMB)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_BOMB)] = true;
                        }
                        break;
                    case AI_BRICKLAYER:
                        if (!LoadGrunt(IDX(PICKUP_BRICK), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_BRICK)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_BRICK)] = true;
                        }
                        break;
                    case AI_GAUNTLETZGRUNT:
                        if (!LoadGrunt(IDX(PICKUP_GAUNTLETZ), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_GAUNTLETZ)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_GAUNTLETZ)] = true;
                        }
                        break;
                    case AI_GOOSUCKER:
                        if (!LoadGrunt(IDX(PICKUP_GOOBER), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_GOOBER)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_GOOBER)] = true;
                        }
                        break;
                    case AI_DIGGER:
                        if (!LoadGrunt(IDX(PICKUP_SHOVEL), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_SHOVEL)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_SHOVEL)] = true;
                        }
                        break;
                    case AI_TIMEBOMBER:
                        if (!LoadGrunt(IDX(PICKUP_TIMEBOMB), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_TIMEBOMB)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_TIMEBOMB)] = true;
                        }
                        break;
                    case AI_WANDGRUNT:
                        if (!LoadGrunt(IDX(PICKUP_WAND), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_WAND)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_WAND)] = true;
                        }
                        break;
                    case AI_SCROLLGRUNT:
                        if (!LoadGrunt(IDX(PICKUP_SCROLL), true, false, multiplayerSession)) {
                            return false;
                        }
                        if (loadedAssetGroups[IDX(PICKUP_SCROLL)] == false) {
                            UpdateProgressBar(false);
                            loadedAssetGroups[IDX(PICKUP_SCROLL)] = true;
                        }
                        break;
                }
            } else if (dispatch == InGameIcon) {
                PickupType pickup = static_cast<PickupType>(object->GetSmarts());
                PickupType carried = pickup;
                if (pickup == PICKUP_MEGAPHONE) {
                    carried = static_cast<PickupType>(object->GetPoints());
                }
                if (carried >= PICKUP_TOOLZ_FIRST && carried <= PICKUP_TOOLZ_LAST
                    && carried != PICKUP_WARPSTONE) {
                    m_mgr->GetStatsMgr()->AddAvailableTool();
                } else if (carried >= PICKUP_TOYZ_FIRST && carried <= PICKUP_TOYZ_LAST) {
                    m_mgr->GetStatsMgr()->AddAvailableToy();
                } else if (carried >= PICKUP_TIMED_POWERUPZ_FIRST
                           && carried <= PICKUP_TIMED_POWERUPZ_LAST) {
                    m_mgr->GetStatsMgr()->AddAvailablePowerup();
                } else if (carried == PICKUP_COIN) {
                    m_mgr->GetStatsMgr()->AddAvailableCoin();
                }
                PickupType item = static_cast<PickupType>(object->GetSmarts());
                if (item <= PICKUP_TOYZ_LAST) {
                    if (!LoadGrunt(IDX(item), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[object->GetSmarts()] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[object->GetSmarts()] = true;
                    }
                } else if (item == PICKUP_CONVERSION) {
                    if (!LoadGrunt(IDX(PICKUP_CONVERSION), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[ASSETGROUP_HAREKRISHNA] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[ASSETGROUP_HAREKRISHNA] = true;
                    }
                } else if (item == PICKUP_DEATHTOUCH) {
                    if (!LoadGrunt(IDX(PICKUP_DEATHTOUCH), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[ASSETGROUP_REAPER] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[ASSETGROUP_REAPER] = true;
                    }
                } else if (item == PICKUP_TOYBOX) {
                    if (!LoadGrunt(object->GetPoints(), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[object->GetPoints()] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[object->GetPoints()] = true;
                    }
                } else if (item == PICKUP_MEGAPHONE) {
                    if (!LoadGrunt(object->GetPoints(), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[object->GetPoints()] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[object->GetPoints()] = true;
                    }
                }
            } else if (dispatch == CoveredPowerup || dispatch == GiantRock) {
                PickupType powerup = static_cast<PickupType>(object->GetPowerup());
                PickupType carried = powerup;
                if (powerup == PICKUP_MEGAPHONE) {
                    carried = static_cast<PickupType>(object->GetPoints());
                }
                if (carried >= PICKUP_TOOLZ_FIRST && carried <= PICKUP_TOOLZ_LAST
                    && carried != PICKUP_WARPSTONE) {
                    m_mgr->GetStatsMgr()->AddAvailableTool();
                } else if (carried >= PICKUP_TOYZ_FIRST && carried <= PICKUP_TOYZ_LAST) {
                    m_mgr->GetStatsMgr()->AddAvailableToy();
                } else if (carried >= PICKUP_TIMED_POWERUPZ_FIRST
                           && carried <= PICKUP_TIMED_POWERUPZ_LAST) {
                    m_mgr->GetStatsMgr()->AddAvailablePowerup();
                } else if (carried == PICKUP_COIN) {
                    m_mgr->GetStatsMgr()->AddAvailableCoin();
                }
                PickupType item = static_cast<PickupType>(object->GetPowerup());
                if (item <= PICKUP_TOYZ_LAST) {
                    if (!LoadGrunt(IDX(item), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[object->GetPowerup()] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[object->GetPowerup()] = true;
                    }
                    // Retail bug: this and the next arm ask GetSmarts, as the arms for an icon do,
                    // but here the powerup stands in item. The pictures of a conversion or a
                    // deathtouch under a rock are loaded only when the powerup is taken, in the
                    // middle of the game.
                } else if (object->GetSmarts() == IDX(PICKUP_CONVERSION)) {
                    if (!LoadGrunt(IDX(PICKUP_CONVERSION), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[ASSETGROUP_HAREKRISHNA] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[ASSETGROUP_HAREKRISHNA] = true;
                    }
                } else if (object->GetSmarts() == IDX(PICKUP_DEATHTOUCH)) {
                    if (!LoadGrunt(IDX(PICKUP_DEATHTOUCH), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[ASSETGROUP_REAPER] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[ASSETGROUP_REAPER] = true;
                    }
                } else if (item == PICKUP_TOYBOX) {
                    if (!LoadGrunt(object->GetPoints(), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[object->GetPoints()] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[object->GetPoints()] = true;
                    }
                } else if (item == PICKUP_MEGAPHONE) {
                    if (!LoadGrunt(object->GetPoints(), true, false, multiplayerSession)) {
                        return false;
                    }
                    if (loadedAssetGroups[object->GetPoints()] == false) {
                        UpdateProgressBar(false);
                        loadedAssetGroups[object->GetPoints()] = true;
                    }
                }
            }
        }
    }
    return true;
}

RVA(0x000d6fa0, 0x1fa)
b32 CPlay::EnterMode(GameStateId previousState) {
    g_pGruntzMgr->RestoreVideoResolution();
    m_statusBar->Redraw();
    m_statusBar->Update(0);
    m_mgr->ResetGameTime();

    if (m_initialFramePending != false) {
        m_initialFramePending = false;
        m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
        ScreenPos_Update(g_pGruntzMgr, m_statusBar, m_tinyViewportCurseActive);
        DrawWorldView();
        m_statusBar->Redraw();
        m_statusBar->Draw();
    } else {
        DrawWorldView();
        m_statusBar->Redraw();
        m_statusBar->Draw();
        if (previousState == GAMESTATE_HELP) {
            if (!m_world->GetPageMgr()->HasOverlay()
                && !m_world->GetPageMgr()->CreateOverlay(
                    false,
                    IDX(RENDER_BUFFER_SYSTEM_MEMORY | RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW)
                )) {
                return false;
            }
        } else {
            m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
        }
    }

    m_world->GetPageMgr()->CopyBackToOverlay();
    DissolveFadeIn(80, 1000, 0, true);

    CWorldMgr* level = m_world->m_level;
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->DeactivateDistantObjects();
    }
    m_mgr->ResetGameTime();
    m_cursorSavedSurfaceValid[0] = false;
    m_cursorSavedSurfaceValid[1] = false;
    m_cursorBufferIndex = 0;
    if (m_mgr->m_soundEnabled != false && previousState != GAMESTATE_HELP) {
        m_mgr->m_ambientSoundMgr->Restart();
    }
    if (previousState == GAMESTATE_HELP) {
        g_frameTime = m_savedGameTimeMs;
    }
    m_statusBar->Redraw();
    RemoveInputMessages();
    m_inputBlocked = false;
    return true;
}

RVA(0x000d7220, 0x7b)
b32 CPlay::ShowHelpMessage(i32 messageId) {
    if (m_helpMessageActive) {
        return false;
    }
    if (!m_messageText.LoadString(messageId)) {
        return false;
    }
    m_lastMessageId = messageId;
    m_redrawFrames = 2;
    m_helpMessageActive = true;

    PostMessageA(
        g_pGruntzMgr->GetGameWindow()->GetHwnd(),
        WM_COMMAND,
        IDX(CMD_PAUSE_FOR_MESSAGE),
        0
    );
    if (m_cursorSnapSprite) {
        m_cursorSnapSprite->Hide();
    }
    return true;
}

RVA(0x000d72c0, 0x128)
b32 CPlay::UpdateProgressBar(b32 final) {
    if (m_world->GetPageMgr()->GetBackPage() == NULL) {
        return false;
    }
    if (m_loadingBarStep == 1) {
        LayerBlitFrame(m_world, m_loadingBarStart, SCREEN_HALF_W_PX, LOADING_BAR_Y_PX, true, false);
        LayerBlitFrame(
            m_world,
            m_loadingBarFill,
            LOADING_BAR_LEFT_PX,
            LOADING_BAR_Y_PX,
            true,
            false
        );
    }

    i32 step = m_loadingBarStep;
    i32 offset = static_cast<i32>(step * ((LOADING_BAR_RIGHT_PX - LOADING_BAR_LEFT_PX) / 56.0f));
    if (step < LOADING_BAR_STEPS && final != true) {
        LayerBlitFrame(
            m_world,
            m_loadingBarFill,
            LOADING_BAR_LEFT_PX + offset,
            LOADING_BAR_Y_PX,
            true,
            false
        );
    } else {
        if (step < LOADING_BAR_STEPS) {
            for (i32 i = step; LOADING_BAR_STEPS > i; i++) {
                LayerBlitFrame(
                    m_world,
                    m_loadingBarFill,
                    LOADING_BAR_LEFT_PX
                        - static_cast<i32>(
                            i * ((LOADING_BAR_LEFT_PX - LOADING_BAR_RIGHT_PX) / 56.0f)
                        ),
                    LOADING_BAR_Y_PX,
                    true,
                    false
                );
            }
        }
        LayerBlitFrame(
            m_world,
            m_loadingBarEnd,
            LOADING_BAR_RIGHT_PX,
            LOADING_BAR_Y_PX,
            true,
            false
        );
    }
    m_loadingBarStep++;
    return true;
}

RVA(0x000d7440, 0xad)
b32 CPlay::InitProgressBar() {
    CImageSet* loadingBar = m_world->FindImageSet("GAME_LOADINGBAR");
    if (!loadingBar) {
        return false;
    }
    m_loadingBarStart = loadingBar->GetAt(1);
    m_loadingBarFill = loadingBar->GetAt(2);
    m_loadingBarEnd = loadingBar->GetAt(3);
    m_loadingBarStep = 1;
    return true;
}

RVA(0x000d7520, 0x3b9)
b32 CPlay::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    if (!CState::Archive(ar, mode, typeId, payload)) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!Save(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(ar)) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD: {
            if (m_cursorUsesPlayerTint) {
                CShadeTable* shadeTable = m_mgr->GruntPalettes()->GetShadeTable(
                    IDX(m_mgr->GetPlayer(g_curPlayer).GetColor()),
                    false
                );
                if (shadeTable == NULL) {
                    shadeTable =
                        g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
                }
                m_cursorSprite->SetAllShadeModes(SHADE_PAL_16);
                m_cursorSprite->SetAllShadeTables(shadeTable);
            }
            char sequenceName[64];
            wsprintfA(sequenceName, "AMBIENT%d", GetMidi());
            if (g_pGruntzMgr->IsMusicEnabled()) {
                m_mgr->GetMidiMgr()->PlaySequence(sequenceName, true);
            }
            m_introMusicComplete = true;
            break;
        }
    }

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_syncTiming);
    if (!m_statusBar->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    if (!m_levelTimer->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_messageBlinkTimer);
    if (!m_tileTriggers->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_tinyViewportCurseTimer);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_darknessCurseTimer);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_defeatCountdownTimer);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_monitorCurseTimer);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_randomColorsCurseTimer);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_carriedGruntVoiceTimer);
    return true;
}

RVA(0x000d79d0, 0x537)
b32 CPlay::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = m_world;
    if (world == NULL) {
        return false;
    }

    ar->Write(&m_returnToMenuOnComplete, sizeof(m_returnToMenuOnComplete));
    ar->Write(&m_completedFinalLevel, sizeof(m_completedFinalLevel));
    ar->Write(&m_savedGameTimeMs, sizeof(m_savedGameTimeMs));
    ar->Write(&m_rngSeed, sizeof(m_rngSeed));
    ar->Write(&m_cursorOverStatusBar, sizeof(m_cursorOverStatusBar));
    ar->Write(&m_unusedSaved, sizeof(m_unusedSaved));
    ar->Write(&m_selectedCursorId, sizeof(m_selectedCursorId));
    ar->Write(&m_cursorId, sizeof(m_cursorId));
    ar->Write(&m_cursorOffset, sizeof(m_cursorOffset));
    ar->Write(&m_tileClick, sizeof(m_tileClick));
    ar->Write(&m_gruntPlacementActive, sizeof(m_gruntPlacementActive));
    ar->Write(&m_pickupPlacementActive, sizeof(m_pickupPlacementActive));

    i32 count = StartMarkerCount();
    ar->Write(&count, sizeof(count));
    for (u32 marker = 0; marker < static_cast<u32>(count); marker++) {
        ar->Write(StartMarkerAt(marker), sizeof(CPoint));
    }

    for (i32 anchor = 0; anchor < WARPSTONE_PIECE_COUNT; anchor++) {
        ar->Write(&m_warpStonePositions[anchor], sizeof(m_warpStonePositions[anchor]));
    }

    for (i32 group = 0; group < PLAYER_SLOT_COUNT; group++) {
        count = PlacedObjectCellCount(group);
        ar->Write(&count, sizeof(count));
        for (u32 cell = 0; cell < static_cast<u32>(count); cell++) {
            ar->Write(PlacedObjectCellAt(group, cell), sizeof(CPoint));
        }
    }

    ar->Write(&m_messageBlinkVisible, sizeof(m_messageBlinkVisible));

    g_syncCount++;
    {
        char text[512];
        memset(text, 0, sizeof(text));
        strcpy(text, m_messageText);
        ar->Write(text, sizeof(text));
    }

    ar->Write(&m_lastMessageId, sizeof(m_lastMessageId));
    ar->Write(&s_lastLevelIndex, sizeof(s_lastLevelIndex));

    SERIAL_WRITE_FRAME_REF(ar, world, m_cursorImage);
    SERIAL_WRITE_IMAGE_SET_REF(ar, m_cursorSprite);

    ar->Write(&m_cursorFrameDelayMs, sizeof(m_cursorFrameDelayMs));
    ar->Write(&m_cursorFrameCountdownMs, sizeof(m_cursorFrameCountdownMs));
    ar->Write(&m_cursorFrameIndex, sizeof(m_cursorFrameIndex));

    g_syncCount++;
    {
        i32 objectId = 0;
        if (m_cursorSnapSprite != NULL) {
            objectId = m_cursorSnapSprite->GetObjectId();
        }
        ar->Write(&objectId, sizeof(objectId));
    }

    ar->Write(&m_cursorAnimationActive, sizeof(m_cursorAnimationActive));
    ar->Write(&m_loadingScreenVisible, sizeof(m_loadingScreenVisible));
    ar->Write(&m_levelTimeExpired, sizeof(m_levelTimeExpired));
    ar->Write(&m_initialFramePending, sizeof(m_initialFramePending));
    ar->Write(&m_inputBlocked, sizeof(m_inputBlocked));
    ar->Write(&m_waitingForStart, sizeof(m_waitingForStart));
    ar->Write(&m_levelOverlayOpen, sizeof(m_levelOverlayOpen));
    ar->Write(&m_helpMessageActive, sizeof(m_helpMessageActive));
    ar->Write(&m_playerCommandPending, sizeof(m_playerCommandPending));
    ar->Write(&m_cursorTargetValid, sizeof(m_cursorTargetValid));
    ar->Write(&m_drewThisFrame, sizeof(m_drewThisFrame));
    ar->Write(&m_pathPreviewSource.x, sizeof(m_pathPreviewSource.x));
    ar->Write(&m_pathPreviewSource.y, sizeof(m_pathPreviewSource.y));
    ar->Write(&m_pathPreviewDestination.x, sizeof(m_pathPreviewDestination.x));
    ar->Write(&m_pathPreviewDestination.y, sizeof(m_pathPreviewDestination.y));
    ar->Write(&m_pathPreviewColor, sizeof(m_pathPreviewColor));
    ar->Write(&m_tinyViewportCurseActive, sizeof(m_tinyViewportCurseActive));
    ar->Write(&m_darknessCurseActive, sizeof(m_darknessCurseActive));
    ar->Write(&m_monitorCurseActive, sizeof(m_monitorCurseActive));
    ar->Write(&m_randomColorsCurseActive, sizeof(m_randomColorsCurseActive));
    ar->Write(&m_viewportResizeMode, sizeof(m_viewportResizeMode));
    ar->Write(&m_defeatCountdownActive, sizeof(m_defeatCountdownActive));
    ar->Write(&m_cursorUsesPlayerTint, sizeof(m_cursorUsesPlayerTint));
    ar->Write(&m_cameraBookmarkIndex, sizeof(m_cameraBookmarkIndex));
    ar->Write(&m_focusPlayerIndex, sizeof(m_focusPlayerIndex));

    count = CameraBookmarkCount();
    ar->Write(&count, sizeof(count));
    for (i32 i = 0; i < CameraBookmarkCount(); i++) {
        CPoint* bookmark = CameraBookmarkAt(i);
        if (bookmark != NULL) {
            ar->Write(bookmark, sizeof(*bookmark));
        }
    }
    return true;
}

RVA(0x000d8060, 0x6ce)
b32 CPlay::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = g_pGruntzMgr->World();
    if (world == NULL) {
        return false;
    }

    ar->Read(&m_returnToMenuOnComplete, sizeof(m_returnToMenuOnComplete));
    ar->Read(&m_completedFinalLevel, sizeof(m_completedFinalLevel));
    ar->Read(&m_savedGameTimeMs, sizeof(m_savedGameTimeMs));
    ar->Read(&m_rngSeed, sizeof(m_rngSeed));
    ar->Read(&m_cursorOverStatusBar, sizeof(m_cursorOverStatusBar));
    ar->Read(&m_unusedSaved, sizeof(m_unusedSaved));
    ar->Read(&m_selectedCursorId, sizeof(m_selectedCursorId));
    ar->Read(&m_cursorId, sizeof(m_cursorId));
    ar->Read(&m_cursorOffset, sizeof(m_cursorOffset));
    ar->Read(&m_tileClick, sizeof(m_tileClick));
    ar->Read(&m_gruntPlacementActive, sizeof(m_gruntPlacementActive));
    ar->Read(&m_pickupPlacementActive, sizeof(m_pickupPlacementActive));

    i32 count;
    FreeStartMarkers();
    ar->Read(&count, sizeof(count));
    for (u32 marker = 0; marker < static_cast<u32>(count); marker++) {
        CPoint* node = g_coordPool.Pop();
        ar->Read(node, sizeof(*node));
        m_startMarkers.Add(node);
    }

    for (i32 anchor = 0; anchor < WARPSTONE_PIECE_COUNT; anchor++) {
        ar->Read(&m_warpStonePositions[anchor], sizeof(m_warpStonePositions[anchor]));
    }

    for (i32 group = 0; group < PLAYER_SLOT_COUNT; group++) {
        FreePlacedObjectCells(group);
        ar->Read(&count, sizeof(count));
        for (u32 cell = 0; cell < static_cast<u32>(count); cell++) {
            CPoint* node = g_coordPool.Pop();
            ar->Read(node, sizeof(*node));
            m_placedObjectCells[group].Add(node);
        }
    }

    ar->Read(&m_messageBlinkVisible, sizeof(m_messageBlinkVisible));
    g_syncCount++;
    {
        char text[512];
        ar->Read(text, sizeof(text));
        m_messageText = text;
    }
    ar->Read(&m_lastMessageId, sizeof(m_lastMessageId));
    ar->Read(&s_lastLevelIndex, sizeof(s_lastLevelIndex));

    SERIAL_READ_FRAME_REF(ar, world, m_cursorImage);
    SERIAL_READ_IMAGE_SET_REF(ar, world, m_cursorSprite);
    ar->Read(&m_cursorFrameDelayMs, sizeof(m_cursorFrameDelayMs));
    ar->Read(&m_cursorFrameCountdownMs, sizeof(m_cursorFrameCountdownMs));
    ar->Read(&m_cursorFrameIndex, sizeof(m_cursorFrameIndex));

    g_syncCount++;
    {
        i32 objectId;
        ar->Read(&objectId, sizeof(objectId));
        m_cursorSnapSprite = world->GetDynamicMgr()->GetSpriteById(objectId);
        if (m_cursorSnapSprite == NULL && objectId != 0) {
            return false;
        }
    }

    ar->Read(&m_cursorAnimationActive, sizeof(m_cursorAnimationActive));
    ar->Read(&m_loadingScreenVisible, sizeof(m_loadingScreenVisible));
    ar->Read(&m_levelTimeExpired, sizeof(m_levelTimeExpired));
    ar->Read(&m_initialFramePending, sizeof(m_initialFramePending));
    ar->Read(&m_inputBlocked, sizeof(m_inputBlocked));
    ar->Read(&m_waitingForStart, sizeof(m_waitingForStart));
    ar->Read(&m_levelOverlayOpen, sizeof(m_levelOverlayOpen));
    ar->Read(&m_helpMessageActive, sizeof(m_helpMessageActive));
    ar->Read(&m_playerCommandPending, sizeof(m_playerCommandPending));
    ar->Read(&m_cursorTargetValid, sizeof(m_cursorTargetValid));
    ar->Read(&m_drewThisFrame, sizeof(m_drewThisFrame));
    ar->Read(&m_pathPreviewSource.x, sizeof(m_pathPreviewSource.x));
    ar->Read(&m_pathPreviewSource.y, sizeof(m_pathPreviewSource.y));
    ar->Read(&m_pathPreviewDestination.x, sizeof(m_pathPreviewDestination.x));
    ar->Read(&m_pathPreviewDestination.y, sizeof(m_pathPreviewDestination.y));
    ar->Read(&m_pathPreviewColor, sizeof(m_pathPreviewColor));
    ar->Read(&m_tinyViewportCurseActive, sizeof(m_tinyViewportCurseActive));
    ar->Read(&m_darknessCurseActive, sizeof(m_darknessCurseActive));
    ar->Read(&m_monitorCurseActive, sizeof(m_monitorCurseActive));
    ar->Read(&m_randomColorsCurseActive, sizeof(m_randomColorsCurseActive));
    ar->Read(&m_viewportResizeMode, sizeof(m_viewportResizeMode));
    ar->Read(&m_defeatCountdownActive, sizeof(m_defeatCountdownActive));
    ar->Read(&m_cursorUsesPlayerTint, sizeof(m_cursorUsesPlayerTint));
    ar->Read(&m_cameraBookmarkIndex, sizeof(m_cameraBookmarkIndex));
    m_redrawFrames = 2;
    ar->Read(&m_focusPlayerIndex, sizeof(m_focusPlayerIndex));

    ar->Read(&count, sizeof(count));
    for (i32 i = 0; i < CameraBookmarkCount(); i++) {
        CPoint* bookmark = CameraBookmarkAt(i);
        if (bookmark) {
            g_coordPool.Push(bookmark);
        }
    }
    m_cameraBookmarks.RemoveAll();
    m_cameraBookmarks.SetSize(count);
    for (u32 j = 0; j < static_cast<u32>(count); j++) {
        CPoint* bookmark = g_coordPool.Pop();
        ar->Read(bookmark, sizeof(*bookmark));
        SetCameraBookmarkAt(j, bookmark);
    }
    return true;
}

RVA(0x000d88f0, 0x44)
void CPlay::StartCurseMidi() {
    if (m_savedMusicSequence == NULL) {
        m_savedMusicSequence = m_mgr->GetMidiMgr()->GetCurrentSequence();
        m_mgr->GetMidiMgr()->PauseCurrent();
    }
    if (g_pGruntzMgr->IsMusicEnabled() != false) {
        m_mgr->GetMidiMgr()->PlaySequence("CURSE", false);
    }
}

RVA(0x000d8960, 0x75)
void CPlay::StopCurseMidi() {
    if (m_tinyViewportCurseActive == false && m_darknessCurseActive == false
        && m_monitorCurseActive == false && m_randomColorsCurseActive == false
        && m_savedMusicSequence != NULL) {
        m_mgr->GetMidiMgr()->EndCurrent();
        m_mgr->GetMidiMgr()->m_currentSequence = m_savedMusicSequence;
        if (g_pGruntzMgr->IsMusicEnabled() != false) {
            m_mgr->GetMidiMgr()->RestartCurrent(true);
        }
        m_savedMusicSequence = NULL;
    }
}

RVA(0x000d8a00, 0x73)
b32 CPlay::SetTinyViewportCurse(b32 active) {
    if (active != false) {
        m_tinyViewportCurseActive = true;
        StartCurseMidi();
        m_viewportResizeMode = VIEW_RESIZE_SHRINK;
    } else {
        m_tinyViewportCurseActive = false;
        StopCurseMidi();
        m_viewportResizeMode = VIEW_RESIZE_EXPAND;
    }
    m_tinyViewportCurseTimer.Start(CURSE_DURATION_MS);
    return true;
}

RVA(0x000d8aa0, 0x5f)
b32 CPlay::DoBlackScreen(b32 active) {
    if (active != false) {
        m_darknessCurseActive = true;
        StartCurseMidi();
    } else {
        m_darknessCurseActive = false;
        StopCurseMidi();
    }
    m_darknessCurseTimer.Start(CURSE_DURATION_MS);
    return true;
}

RVA(0x000d8b20, 0x74)
b32 CPlay::DoScreenShake(b32 active) {
    if (active != false) {
        m_monitorCurseActive = true;
        StartCurseMidi();
        ScreenPos_Shake(CURSE_DURATION_MS, 6, 6, 0, 45);
    } else {
        m_monitorCurseActive = false;
        StopCurseMidi();
    }
    m_monitorCurseTimer.Start(CURSE_DURATION_MS);
    return true;
}

RVA(0x000d8bc0, 0x71)
b32 CPlay::DoRandomColors(b32 active) {
    if (active != false) {
        m_randomColorsCurseActive = true;
        StartCurseMidi();
    } else {
        m_randomColorsCurseActive = false;
        StopCurseMidi();
        g_pGruntzMgr->GetGruntMgr()->DoRandomColors(IDX(PLAYER_SLOT_NONE), false);
    }
    m_randomColorsCurseTimer.Start(CURSE_DURATION_MS);
    return true;
}

RVA(0x000d8c60, 0xea)
b32 CPlay::RestoreViewport() {
    SIZE
    modeSize = m_mgr->GetModeSize();
    RECT viewport;
    if (m_statusBar->GetPos() == STATUSBAR_DOCK_LEFT) {
        SetRect(&viewport, STATUSBAR_WIDTH_PX, 0, modeSize.cx - 1, modeSize.cy - 1);
    } else if (m_statusBar->GetPos() == STATUSBAR_DOCK_RIGHT) {
        SetRect(&viewport, 0, 0, modeSize.cx - STATUSBAR_WIDTH_PX - 1, modeSize.cy - 1);
    } else {
        SetRect(&viewport, 0, 0, modeSize.cx - 1, modeSize.cy - 1);
    }
    if (m_tinyViewportCurseActive) {
        i32 halfWidth = (viewport.right - viewport.left) / 2;
        i32 halfHeight = (viewport.bottom - viewport.top) / 2;
        SET_RECT_COMPONENTS(
            viewport,
            viewport.left + halfWidth - TINY_VIEWPORT_SIZE_PX / 2,
            viewport.top + halfHeight - TINY_VIEWPORT_SIZE_PX / 2,
            viewport.right + (TINY_VIEWPORT_SIZE_PX / 2 - halfWidth),
            viewport.bottom + (TINY_VIEWPORT_SIZE_PX / 2 - halfHeight)
        );
    }
    m_viewportResizeMode = VIEW_RESIZE_IDLE;
    m_world->GetLevel()->UpdatePlaneViewports(&viewport);
    m_mgr->RecomputeViewScale();
    return true;
}

RVA(0x000d8d90, 0x1e)
b32 CPlay::ChangeView() {
    if (m_viewportResizeMode == VIEW_RESIZE_IDLE) {
        return false;
    }
    if (m_viewportResizeMode == VIEW_RESIZE_SHRINK) {
        return ShrinkView(4);
    }
    return EnlargeView(4);
}

RVA(0x000d8dc0, 0xce)
b32 CPlay::ShrinkView(i32 step) {
    b32 changed = false;
    RECT viewport = m_world->GetLevel()->GetViewportRect();
    if (viewport.right - viewport.left > TINY_VIEWPORT_SIZE_PX) {
        viewport.left += step;
        viewport.right -= step;
        changed = true;
    }
    if (viewport.bottom - viewport.top > TINY_VIEWPORT_SIZE_PX) {
        viewport.top += step;
        viewport.bottom -= step;
        changed = true;
    }
    if (changed == false) {
        RestoreViewport();
        return false;
    }

    m_world->GetLevel()->UpdatePlaneViewports(&viewport);
    m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
    m_statusBar->Redraw();
    m_mgr->RecomputeViewScale();
    return true;
}

RVA(0x000d8ed0, 0x128)
b32 CPlay::EnlargeView(i32 step) {
    b32 changed = false;
    RECT viewport = m_world->GetLevel()->GetViewportRect();
    SIZE
    modeSize = m_mgr->GetModeSize();
    i32 maxWidth = modeSize.cx;
    if (m_statusBar->GetPos() != STATUSBAR_HIDDEN) {
        maxWidth -= STATUSBAR_WIDTH_PX;
    }
    if (viewport.right - viewport.left < maxWidth) {
        viewport.left -= step;
        viewport.right += step;
        if (viewport.left < 0) {
            viewport.left = 0;
        }
        if (viewport.right >= modeSize.cx) {
            viewport.right = modeSize.cx - 1;
        }
        changed = true;
    }
    if (viewport.bottom - viewport.top < modeSize.cy) {
        viewport.top -= step;
        viewport.bottom += step;
        if (viewport.top < 0) {
            viewport.top = 0;
        }
        if (viewport.bottom >= modeSize.cy) {
            viewport.bottom = modeSize.cy - 1;
        }
        changed = true;
    }
    if (changed == false) {
        RestoreViewport();
        return false;
    }

    m_world->GetLevel()->UpdatePlaneViewports(&viewport);
    m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
    m_statusBar->Redraw();
    m_mgr->RecomputeViewScale();
    return true;
}

RVA(0x000d9050, 0xc7)
b32 CPlay::DrawDarknessView() {
    CWap* world = m_world;
    CVirtPage* backBuffer = world->GetPageMgr()->GetBackPage();
    CObList* objects = world->GetDynamicMgr()->GetList();

    RECT viewport = world->GetLevel()->GetViewportRect();
    viewport.right++;
    viewport.bottom++;
    backBuffer->GetSurface()->FillRect(&viewport, 0);

    POSITION pos = objects->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* object = world->GetDynamicMgr()->GetNextObject(pos);
        LogicDispatchFn dispatch = object->GetLogicRecord()->GetDispatch();
        if (dispatch == Grunt || dispatch == InGameIcon || dispatch == GruntPuddle
            || dispatch == GruntToySprite || dispatch == GruntStaminaSprite
            || dispatch == GruntToyTimeSprite || dispatch == GruntWingzTimeSprite
            || dispatch == GruntHealthSprite || dispatch == GruntSelectedSprite
            || dispatch == GruntPowerupSprite || dispatch == StatusBarSprite
            || dispatch == LightFx) {
            object->Render(backBuffer);
        }
    }
    return true;
}

RVA(0x000d9160, 0xac)
b32 CPlay::RemoveInputMessages() {
    m_mgr->GetGameWindow()->DiscardMessages(WM_CHAR, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_MOUSEMOVE, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_LBUTTONDOWN, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_LBUTTONUP, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_LBUTTONDBLCLK, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_RBUTTONDOWN, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_RBUTTONUP, 64);
    m_mgr->GetGameWindow()->DiscardMessages(WM_RBUTTONDBLCLK, 64);
    return true;
}

RVA(0x000d9240, 0x3c)
b32 CPlay::SetDefeatCountdown(b32 active, i32 durationMs) {
    if (active != false) {
        m_defeatCountdownTimer.Start(durationMs);
    }
    m_defeatCountdownActive = active;
    return true;
}

RVA(0x000d9290, 0x2a7)
b32 CPlay::RandomizePlayerAssignments() {
    CObList* objects = m_world->GetDynamicMgr()->GetList();
    if (objects == NULL) {
        return false;
    }
    POSITION pos = objects->GetHeadPosition();

    i32 playerPermutation[PLAYER_SLOT_COUNT];
    CByteArray remainingPlayerSlots;
    remainingPlayerSlots.Add(0);
    remainingPlayerSlots.Add(1);
    remainingPlayerSlots.Add(2);
    remainingPlayerSlots.Add(3);
    i32 randomIndex = GetRandom(0, remainingPlayerSlots.GetUpperBound());
    playerPermutation[0] = remainingPlayerSlots.GetAt(randomIndex);
    remainingPlayerSlots.RemoveAt(randomIndex);
    randomIndex = GetRandom(0, remainingPlayerSlots.GetUpperBound());
    playerPermutation[1] = remainingPlayerSlots.GetAt(randomIndex);
    remainingPlayerSlots.RemoveAt(randomIndex);
    randomIndex = GetRandom(0, remainingPlayerSlots.GetUpperBound());
    playerPermutation[2] = remainingPlayerSlots.GetAt(randomIndex);
    remainingPlayerSlots.RemoveAt(randomIndex);
    playerPermutation[3] = remainingPlayerSlots.GetAt(0);
    remainingPlayerSlots.RemoveAt(0);

    while (pos != NULL) {
        CDynamic* object = static_cast<CDynamic*>(objects->GetNext(pos));
        if (object == NULL) {
            continue;
        }
        LogicDispatchFn dispatch = object->GetLogicRecord()->GetDispatch();
        // Retail bug: the gruntz that stand on the map and the warp stone pads name a player, too,
        // and are left out. After the shuffle they belong to another player than the fortress
        // beside them.
        if (dispatch == GruntCreationPoint || dispatch == ExitTrigger || dispatch == FortressFlag
            || dispatch == WayPoint || dispatch == GuardPoint) {
            object->SetSmarts(playerPermutation[object->m_smarts]);
        } else if (dispatch == Brickz) {
            if (object->m_moveRect.left == COORD_UNSET) {
                object->m_moveRect.left = 0;
            }
            if (object->m_hitRect.left == COORD_UNSET) {
                object->m_hitRect.left = 0;
            }
            if (object->m_attackRect.left == COORD_UNSET) {
                object->m_attackRect.left = 0;
            }
            if (object->m_clip.left == COORD_UNSET) {
                object->m_clip.left = 0;
            }

            i32 permutedPlayerFlags[PLAYER_SLOT_COUNT];
            permutedPlayerFlags[playerPermutation[0]] = object->m_moveRect.left;
            permutedPlayerFlags[playerPermutation[1]] = object->m_moveRect.top;
            permutedPlayerFlags[playerPermutation[2]] = object->m_moveRect.right;
            permutedPlayerFlags[playerPermutation[3]] = object->m_moveRect.bottom;
            SET_RECT_COMPONENTS(
                object->m_moveRect,
                permutedPlayerFlags[0],
                permutedPlayerFlags[1],
                permutedPlayerFlags[2],
                permutedPlayerFlags[3]
            );
        }
    }
    return true;
}

RVA(0x000d95f0, 0x830)
b32 CPlay::DrawBanner() {
    CString areaTitle;
    CString levelLabel;
    CString levelTitle;
    CString loadingText;

    switch (m_levelArea) {
        case AREA_ROCKY_ROADZ:
            areaTitle.LoadString(IDS_AREA1_TITLE);
            break;
        case AREA_GRUNTZICLEZ:
            areaTitle.LoadString(IDS_AREA2_TITLE);
            break;
        case AREA_TROUBLE_IN_THE_TROPICZ:
            areaTitle.LoadString(IDS_AREA3_TITLE);
            break;
        case AREA_HIGH_ON_SWEETZ:
            areaTitle.LoadString(IDS_AREA4_TITLE);
            break;
        case AREA_HIGH_ROLLERZ:
            areaTitle.LoadString(IDS_AREA5_TITLE);
            break;
        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
            areaTitle.LoadString(IDS_AREA6_TITLE);
            break;
        case AREA_MINIATURE_MASTERZ:
            areaTitle.LoadString(IDS_AREA7_TITLE);
            break;
        case AREA_GRUNTZ_IN_SPACE:
            areaTitle.LoadString(IDS_AREA8_TITLE);
            break;
        default:
            areaTitle = "";
    }

    GameModeId gameMode = g_pGruntzMgr->GetGameMode();
    if (gameMode == GAMEMODE_QUESTZ) {
        if (g_pGruntzMgr->IsCustomLevel() != false) {
            levelLabel.LoadString(IDS_CUSTOM_QUESTZ_LEVEL);
        } else {
            if (m_levelIndex > IDX(QUESTLEVEL_AREA_LAST)) {
                switch (CurrentQuestLevel()) {
                    case QUESTLEVEL_TRAINING_FIRST:
                        levelLabel.LoadString(IDS_TRAINING_STAGE1);
                        break;
                    case QUESTLEVEL_TRAINING_STAGE2:
                        levelLabel.LoadString(IDS_TRAINING_STAGE2);
                        break;
                    case QUESTLEVEL_TRAINING_STAGE3:
                        levelLabel.LoadString(IDS_TRAINING_STAGE3);
                        break;
                    case QUESTLEVEL_TRAINING_LAST:
                        levelLabel.LoadString(IDS_TRAINING_STAGE4);
                        break;
                    default:
                        levelLabel = "";
                }
            } else {
                levelLabel.Format("Stage %d", (m_levelIndex - 1) % QUESTLEVEL_PER_AREA + 1);
            }
            switch (CurrentQuestLevel()) {
                case QUESTLEVEL_AREA1_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA1_STAGE1);
                    break;
                case QUESTLEVEL_AREA1_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA1_STAGE2);
                    break;
                case QUESTLEVEL_AREA1_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA1_STAGE3);
                    break;
                case QUESTLEVEL_AREA1_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA1_STAGE4);
                    break;
                case QUESTLEVEL_AREA2_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA2_STAGE1);
                    break;
                case QUESTLEVEL_AREA2_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA2_STAGE2);
                    break;
                case QUESTLEVEL_AREA2_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA2_STAGE3);
                    break;
                case QUESTLEVEL_AREA2_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA2_STAGE4);
                    break;
                case QUESTLEVEL_AREA3_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA3_STAGE1);
                    break;
                case QUESTLEVEL_AREA3_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA3_STAGE2);
                    break;
                case QUESTLEVEL_AREA3_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA3_STAGE3);
                    break;
                case QUESTLEVEL_AREA3_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA3_STAGE4);
                    break;
                case QUESTLEVEL_AREA4_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA4_STAGE1);
                    break;
                case QUESTLEVEL_AREA4_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA4_STAGE2);
                    break;
                case QUESTLEVEL_AREA4_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA4_STAGE3);
                    break;
                case QUESTLEVEL_AREA4_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA4_STAGE4);
                    break;
                case QUESTLEVEL_AREA5_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA5_STAGE1);
                    break;
                case QUESTLEVEL_AREA5_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA5_STAGE2);
                    break;
                case QUESTLEVEL_AREA5_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA5_STAGE3);
                    break;
                case QUESTLEVEL_AREA5_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA5_STAGE4);
                    break;
                case QUESTLEVEL_AREA6_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA6_STAGE1);
                    break;
                case QUESTLEVEL_AREA6_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA6_STAGE2);
                    break;
                case QUESTLEVEL_AREA6_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA6_STAGE3);
                    break;
                case QUESTLEVEL_AREA6_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA6_STAGE4);
                    break;
                case QUESTLEVEL_AREA7_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA7_STAGE1);
                    break;
                case QUESTLEVEL_AREA7_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA7_STAGE2);
                    break;
                case QUESTLEVEL_AREA7_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA7_STAGE3);
                    break;
                case QUESTLEVEL_AREA7_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA7_STAGE4);
                    break;
                case QUESTLEVEL_AREA8_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA8_STAGE1);
                    break;
                case QUESTLEVEL_AREA8_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA8_STAGE2);
                    break;
                case QUESTLEVEL_AREA8_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA8_STAGE3);
                    break;
                case QUESTLEVEL_AREA8_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_AREA8_STAGE4);
                    break;
                default:
                    levelTitle.Format("");
                    break;
                case QUESTLEVEL_TRAINING_STAGE1:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_TRAINING_STAGE1);
                    break;
                case QUESTLEVEL_TRAINING_STAGE2:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_TRAINING_STAGE2);
                    break;
                case QUESTLEVEL_TRAINING_STAGE3:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_TRAINING_STAGE3);
                    break;
                case QUESTLEVEL_TRAINING_STAGE4:
                    levelTitle.LoadString(IDS_LEVEL_TITLE_TRAINING_STAGE4);
            }
            if (g_isSecretLevel != false) {
                levelLabel.LoadString(IDS_SECRET_LEVEL);
                levelTitle.LoadString(IDS_SECRET_LEVEL_TITLE);
            }
        }
    } else if (gameMode == GAMEMODE_BATTLEZ) {
        if (g_pGruntzMgr->IsCustomLevel() != false) {
            levelLabel.LoadString(IDS_CUSTOM_BATTLEZ_LEVEL);
        } else {
            levelLabel.LoadString(IDS_BATTLEZ_LEVEL);
        }
    } else if (gameMode == GAMEMODE_MULTIPLAYER) {
        if (g_pGruntzMgr->IsCustomLevel() != false) {
            levelLabel.LoadString(IDS_CUSTOM_MULTIPLAYER_LEVEL);
        } else {
            levelLabel.LoadString(IDS_MULTIPLAYER_LEVEL);
        }
    } else {
        areaTitle.Format("");
        levelTitle.Format("");
        levelLabel.Format("");
    }

    if (!g_pGruntzMgr->GetExternalWorld().IsEmpty()) {
        char worldFileName[128];
        // Retail bug: the whole path of a custom level is used as the format and put into 128
        // characters. A percent sign in it spoils the title or ends the game, and a long path runs
        // over the end. Below it is cut at its first dot, so with a dot in the name of a folder
        // that folder is shown.
        wsprintfA(worldFileName, g_pGruntzMgr->GetExternalWorld());
        if (strchr(worldFileName, '.')) {
            *strchr(worldFileName, '.') = 0;
        }
        if (strrchr(worldFileName, '\\') != NULL) {
            levelTitle = strrchr(worldFileName, '\\') + 1;
        } else {
            levelTitle = worldFileName;
        }
    }

    loadingText.LoadString(IDS_LOADING);

    RECT areaTitleRect;
    RECT levelLabelRect;
    RECT levelTitleRect;
    RECT loadingTextRect;
    SetRect(&areaTitleRect, 0, 0, SCREEN_W_PX, 56);
    SetRect(&levelLabelRect, 0, 43, SCREEN_W_PX, 89);
    SetRect(&levelTitleRect, 0, 374, SCREEN_W_PX, 418);
    SetRect(&loadingTextRect, 0, 440, SCREEN_W_PX, SCREEN_H_PX);
    DrawTextToFrontSurface(
        m_world,
        &areaTitle,
        &areaTitleRect,
        IDX(FONTSEL_MEDIUM),
        false,
        0,
        0,
        0,
        true
    );
    DrawTextToFrontSurface(
        m_world,
        &levelLabel,
        &levelLabelRect,
        IDX(FONTSEL_SMALL),
        false,
        0,
        0,
        0,
        true
    );
    DrawTextToFrontSurface(
        m_world,
        &levelTitle,
        &levelTitleRect,
        IDX(FONTSEL_SMALL),
        false,
        0,
        0,
        0,
        true
    );
    DrawTextToFrontSurface(
        m_world,
        &loadingText,
        &loadingTextRect,
        IDX(FONTSEL_SMALL),
        false,
        0,
        0,
        0,
        true
    );
    return true;
}

RVA(0x000da030, 0x169)
i32 CPlay::CheckAllWarpStones() {
    for (i32 group = 0; group < PLAYER_SLOT_COUNT; group++) {
        i32 i = 0;
        b32 done = false;
        while (!done) {
            if (i < PlacedObjectCellCount(group)) {
                CPoint* cell = PlacedObjectCellAt(group, i);
                i32 occupantId = g_pGruntzMgr->GetMapMgr()->ObjectIdAt(cell->x, cell->y);
                if (occupantId != 0) {
                    CDynamic* occupant =
                        g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(occupantId);
                    if (occupant == NULL) {
                        g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(cell->x, cell->y, 0);
                        m_placedObjectCells[group].RemoveAt(i);
                        g_coordPool.Push(cell);
                        return IDX(PLAYER_SLOT_NONE);
                    }
                    if (occupant->GetSmarts() != IDX(PICKUP_WARPSTONE)) {
                        done = true;
                    }
                } else {
                    done = true;
                }
                i++;
            } else {
                if (i > 0) {
                    return group;
                }
                done = true;
            }
        }
    }
    return IDX(PLAYER_SLOT_NONE);
}

RVA(0x000da200, 0x9b)
i32 CPlay::GetMidi() {
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ && g_pGruntzMgr->IsCustomLevel() == false) {
        return (m_levelIndex + 1) % 2;
    }
    DATA(0x0024c26c)
    static i32 s_musicVariant = g_pGruntzMgr->GetRandomNumber(0, 1);
    return s_musicVariant;
}

RVA(0x000da2d0, 0xa5)
b32 CPlay::ResetCursor() {
    if (m_playerCommandPending != false) {
        return false;
    }
    b32 changed = false;
    if (m_gruntPlacementActive != false) {
        m_gruntPlacementActive = false;
        m_statusBar->FinishGruntPlacement(false);
        SelectCursor(IDX(CURSOR_POINTER));
        changed = true;
    }
    if (m_pickupPlacementActive != false) {
        m_pickupPlacementActive = false;
        m_statusBar->FinishResourcePlacement(false, m_selectedCursorId);
        SelectCursor(IDX(CURSOR_POINTER));
        changed = true;
    }
    if (g_pGruntzMgr->GetGruntMgr()->IsTargeting() != false) {
        changed = true;
    }
    g_pGruntzMgr->GetGruntMgr()->SetTargetingCursorId(IDX(CURSOR_POINTER));
    SetCursor(IDX(CURSOR_POINTER), false);
    return changed;
}

RVA(0x000da3b0, 0x6e)
b32 CPlay::CanQuickSave() {
    if (m_loadingScreenVisible == false && m_waitingForStart == false && m_levelOverlayOpen == false
        && m_defeatCountdownActive == false && m_statusBar->IsLayoutLocked() == false
        && m_statusBar->IsDialogActive() == false && m_statusBar->IsQuitDialogActive() == false
        && g_pGruntzMgr->IsPaused() == false
        && g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() != false) {
        return true;
    }
    return false;
}

RVA(0x000da440, 0x60)
b32 CPlay::FinishSelectionDrag() {
    if (m_selectionDragActive != false) {
        m_mgr->GetGruntMgr()->SelectGruntzInRect(
            m_selectionRect,
            g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)
        );
    }
    m_selectionDragActive = false;
    m_statusBarDragActive = false;
    return true;
}
