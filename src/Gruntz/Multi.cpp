#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Multi.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Gruntz/Attract.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ChatBox.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/Dialogs.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/MiniMap.h>
#include <Gruntz/MultiDialogs.h>
#include <Gruntz/MultiMgr.h>
#include <Gruntz/MultiPlayer.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/NetLobbyCtrlId.h>
#include <Gruntz/NetMsgId.h>
#include <Gruntz/NetPackets.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/PlayInline.h>
#include <Gruntz/PlayStringId.h>
#include <Gruntz/ScreenPos.h>
#include <Gruntz/Sparam.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/Utils.h>
#include <Gruntz/VoiceMgr.h>
#include <MidiMgr/MidiMgr.h>
#include <MsgParam.h>
#include <NetMgr/NetMgr.h>
#include <NetMgr/NetMgrReportError.h>
#include <RegMgr/RegMgr.h>
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/DebugTiming.h>
#include <Wap32/EngStr.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>

#include <ddraw.h>
#include <dplay.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windowsx.h>

DATA(0x00211d88)
i32 g_dropPlayerId = NET_PLAYER_ID_NONE;
DATA(0x00211d8c)
i32 g_serviceId = NET_SERVICE_NONE;

DATA(0x00246378)
CNetOptionsStatePacket g_optionsClosedMsg;

RVA_DYNINIT(0x000b5360, 0xa, g_dropPlayerName)
RVA_DYNINIT(0x000b5380, 0xa, g_dropPlayerName)
RVA_DYNINIT(0x000b53a0, 0xe, g_dropPlayerName)
RVA_DYNINIT(0x000b53c0, 0xa, g_dropPlayerName)
DATA(0x002473d8)
CString g_dropPlayerName;

RVA_DYNINIT(0x000b53e0, 0xa, g_gruntzLogFile)
RVA_DYNINIT(0x000b5400, 0xa, g_gruntzLogFile)
RVA_DYNINIT(0x000b5420, 0xe, g_gruntzLogFile)
RVA_DYNINIT(0x000b5440, 0xa, g_gruntzLogFile)
DATA(0x00246778)
CFile g_gruntzLogFile;

DATA(0x002467d8)
char g_receiveBuffer[NET_RECEIVE_BUFFER_BYTES];
DATA(0x00246fd8)
CNetOptionsStatePacket g_optionsOpenMsg;

DATA(0x002473e0)
CNetChatPacket g_chatMessage;

namespace NetLobby {
    // @identity-TODO: our name. Multi_Dlg_OnTimer puts a zero into the first byte, as one empties
    // a text, and nothing reads it. Retail keeps 0x500 bytes from here to the next variable; how
    // many of them are its own is not known.
    DATA(0x002487e0)
    char g_sessionFlag;
} // namespace NetLobby

DATA(0x00248ce0)
HWND g_netMessageEditHwnd = NULL;
DATA(0x00248ce4)
b32 g_playerRosterChanged = false;
DATA(0x00248ce8)
i32 g_roundStartTimeMs = 0;
DATA(0x00248cec)
i32 g_playersInOptionsCount = 0;
DATA(0x00248cf0)
b32 g_hostServicesMode = false;
DATA(0x00248cf4)
CNetMgr* g_netMgr = NULL;
DATA(0x00248cf8)
CMulti* g_connectMulti = NULL;
DATA(0x00248d00)
HWND g_sessionListHwnd = NULL;
DATA(0x00248d04)
b32 g_pauseDialogOpen = false;
DATA(0x00248d08)
b32 g_optionsDialogOpen = false;
DATA(0x00248d0c)
b32 g_frameSkipToggle = false;
DATA(0x00248d10)
b32 g_dropDialogOpen = false;
DATA(0x00248d14)
u32 g_ackThrottleDeadline = 0;

RVA_COMPGEN(0x00085460, 0x8, ??_FCPtrList@@QAEXXZ)

RVA(0x000b5460, 0x914)
b32 CMulti::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    g_pGruntzMgr->SetGameMode(GAMEMODE_MULTIPLAYER);
    if (gameManager == NULL) {
        return false;
    }

    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    g_connectMulti = this;

    m_tinyViewportCurseActive = false;
    m_darknessCurseActive = false;
    m_monitorCurseActive = false;
    m_viewportResizeMode = VIEW_RESIZE_IDLE;
    m_inputBlocked = true;
    m_cameraBookmarkIndex = -1;
    m_defeatCountdownActive = false;
    m_scrollEdgeActive = 0;
    m_scrollKeysHeld = 0;
    m_customLevelVerificationPending = false;
    m_allPlayersReady = false;
    m_sessionTerminated = false;
    m_removedByHost = false;
    m_gameClosed = false;
    m_pollAbort = false;
    m_colorSelectionRejected = false;
    m_gameFull = false;
    m_outOfSync = false;
    m_returningToMenu = false;
    m_completedFinalLevel = false;
    m_frameSkipEnabled = false;
    m_gameStarted = false;
    m_waitingForPlayers = false;
    m_waitDialogReplyReceived = false;
    m_lobbyLaunch = false;
    m_versionMismatch = false;
    m_initialFramePending = true;
    m_localPlayer = NULL;
    m_localPlayerId = 0;
    m_cmdDelay = 0;
    m_dynCmdDelay = true;
    m_resendDelay = 0;
    m_minimap = NULL;
    m_savedGameTimeMs = 0;
    m_rngSeed = static_cast<i32>(timeGetTime());
    m_gameSettingsUpdated = false;
    m_roundComplete = false;

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_playerLatencyMs[i] = 0;
        g_pGruntzMgr->GetPlayer(i).m_latency.Clear();
    }

    m_mgr->SetLoadingSaveGame(false);
    m_mgr->ClearCheats();
    m_mgr->ResetPlayers();
    CPlayerSlot::ResetColorAvail();

    m_netMgr = new CNetMgr();
    g_netMgr = m_netMgr;

    m_mgr->SetModalBusy(true);
    if (m_mgr->IsLobbyLaunch()) {
        if (!SetupLobbyConnection()) {
            m_mgr->SetModalBusy(false);
            Term();
            return false;
        }
    } else {
        if (!SetupNetworkConnection()) {
            m_mgr->SetModalBusy(false);
            while (ShowCursor(false) >= 0) {
            }
            return false;
        }
    }

    if (m_isHost) {
        m_gameSettingsUpdated = true;
    }
    m_mgr->SetModalBusy(false);
    memset(&m_saveSlot, 0, sizeof(m_saveSlot));
    m_savedEffectsEnabled = m_mgr->IsEffectsEnabled();
    m_mgr->SetEffectsEnabled(true);
    if (!SetRezDirs()) {
        return false;
    }
    OnSharedAssetDirectoriesResolved();
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_MULTI");
    if (m_stateResources == NULL) {
        return false;
    }
    if (!StartSession()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    if (!CreateMultiMgr()) {
        return false;
    }

    if (m_usesCustomLevel) {
        m_mgr->SetBuiltInMultiplayerLevel(false);
        m_mgr->m_strWorldFile = "custom\\" + GetCustomLevelName();
    } else {
        m_mgr->SetBuiltInMultiplayerLevel(true);
        m_mgr->m_strWorldFile = GetLevelName();
    }
    if (m_mgr->GetExternalWorld().IsEmpty()) {
        return false;
    }

    m_chatBox = new CGruntzChatBox();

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

    m_tileTriggers = new CTriggerMgr();
    if (!m_tileTriggers->Init()) {
        SAFE_DELETE(m_tileTriggers)
        return false;
    }

    if (!SetLevel(1, 1)) {
        return false;
    }
    m_waitingForPlayers = true;
    m_allPlayersReady = false;
    if (!WaitForOtherPlayers()) {
        m_waitingForPlayers = false;
        return false;
    }
    m_waitingForPlayers = false;
    if (!SetCursor(0, false)) {
        return false;
    }
    ReceiveMessages();
    srand(m_rngSeed);
    g_frameDelta = 0;
    g_gameClockMs = 0;
    g_frameTime = 0;
    m_savedGameTimeMs = 0;
    m_mgr->GetChatMgr()->RemoveAll();
    m_gameStarted = true;
    return true;
}

RVA_COMPGEN(0x000b5fd0, 0x1e, ??_GCNetMgr@@UAEPAXI@Z)

RVA(0x000b6110, 0xc7)
void CMulti::Term() {
    if (m_netMgr && m_localPlayer && m_multiMgr && m_gameStarted) {
        SendDataToOthers(NETMSG_WAIT_DIALOG_REPLY, IDX(IDC_NET_RESUME), DPSEND_GUARANTEED);
        SendToOthers(NETMSG_PLAYER_LEFT, DPSEND_GUARANTEED);
    }

    SAFE_DELETE(m_multiMgr)
    SAFE_DELETE(m_netMgr)

    CMiniMap* minimap = m_minimap;
    if (minimap) {
        minimap->Term();
        delete minimap;
        m_minimap = NULL;
    }
    m_mgr->SetEffectsEnabled(m_savedEffectsEnabled);

    CPlay::Term();
}

RVA(0x000b6220, 0x54)
CMultiMgr::~CMultiMgr() {
    Term();
}

RVA(0x000b62a0, 0x4a)
CMultiPlayer::~CMultiPlayer() {
    Term();
}

RVA(0x000b6310, 0x5)
void CMulti::TermLevel() {
    CPlay::TermLevel();
}

RVA(0x000b6330, 0x89)
b32 CMulti::OnEnter(i32 previousState) {
    if (CPlay::OnEnter(previousState) == GAMESTATE_NONE) {
        return false;
    }
    m_mgr->ResetGameTime();
    g_frameTime = m_savedGameTimeMs;
    ResetFrameTiming();
    if (m_gameStarted) {
        SendDataToOthers(NETMSG_WAIT_DIALOG_REPLY, IDX(IDC_NET_RESUME), DPSEND_GUARANTEED);
    }
    return true;
}

RVA(0x000b63f0, 0x11b)
b32 CMulti::OnExit(i32 nextState) {
    m_mgr->GetVoiceMgr()->StopAll();
    m_savedGameTimeMs = static_cast<i32>(g_frameTime);
    if (m_returningToMenu) {
        DoGameOver();
    }
    if (nextState != GAMESTATE_HELP) {
        RECT r;
        m_world->GetPageMgr()->GetOverlayPage()->GetSurface()->Fill(0);
        CString s;
        s.LoadString(IDS_PLEASE_WAIT);
        tagSIZE mode = m_mgr->GetModeSize();
        r.right = mode.cx;
        r.bottom = mode.cy;
        r.left = 0;
        r.top = 0;
        DrawTextToOverlaySurface(m_world, &s, &r, 120, 1, 255, 255, 0, 1);
        DissolveFadeIn(80, 1000, 0, true);
        if (m_mgr && m_mgr->GetGruntMgr()) {
            m_mgr->GetGruntMgr()->RemoveAllGruntz(PLAYER_SLOT_ALL);
        }
    }
    return true;
}

RVA(0x000b6560, 0x5)
b32 CMulti::OnNextLevel() {
    return CPlay::OnNextLevel();
}

RVA(0x000b6580, 0x1eb)
b32 CMulti::SetLevel(i32 level, i32 unused) {
    g_battlezTurnPlayerIndex = 0;
    CPlayerSlot* localPlayer = m_mgr->FindPlayerByNetworkId(m_localPlayerId);
    if (!localPlayer) {
        return false;
    }
    g_curPlayer = localPlayer->GetPlayerIndex();
    srand(m_rngSeed);
    g_playersInOptionsCount = 0;
    g_frameDelta = 0;
    g_gameClockMs = 0;
    g_frameTime = 0;
    m_savedGameTimeMs = 0;
    m_unusedGameFrame = 0;
    ResetFrameTiming();
    m_processedGameFrame = m_multiMgr->GetGameFrame() - 1;
    m_outOfSync = false;

    if (!CPlay::SetLevel(level, 0)) {
        return false;
    }
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; ++i) {
        CPlayerSlot* player = &m_mgr->GetPlayer(i);
        if (player == NULL) {
            return false;
        }
        player->GetCompConAI()->Term();
        if (!player->GetCompConAI()->Init(m_mgr, i, player->GetDifficulty())) {
            return false;
        }
        if (player->IsHumanControlled() && player->IsActive()) {
            player->GetCompConAI()->Deactivate();
        }
    }
    StartGame();
    srand(m_rngSeed);
    g_frameDelta = 0;
    g_gameClockMs = 0;
    g_frameTime = 0;
    m_savedGameTimeMs = 0;
    m_unusedGameFrame = 0;
    ResetFrameTiming();
    m_processedGameFrame = m_multiMgr->GetGameFrame() - 1;
    m_outOfSync = false;
    m_mgr->GetChatMgr()->RemoveAll();
    m_multiMgr->Reset();
    m_mgr->GetVoiceMgr()->StopAll();
    return true;
}

RVA(0x000b67f0, 0x74)
b32 CMulti::RestartLevel(i32 level) {
    m_gameStarted = false;
    m_allPlayersReady = false;
    if (!m_mgr->SetGameLevel(level, false, 0)) {
        m_mgr->ReportError(IDX(IDS_SET_GAME_STATE), 0x446);
        return false;
    }
    m_waitingForPlayers = true;
    if (!WaitForOtherPlayers()) {
        m_waitingForPlayers = false;
        return false;
    }
    m_waitingForPlayers = false;
    m_gameStarted = true;
    return true;
}

RVA(0x000b6890, 0x21b)
b32 CMulti::OnUpdate() {
    m_drewThisFrame = false;
    UpdateDrag(0, m_cursorX, m_cursorY);
    i32 previousFrameTimeMs = m_lastFrameTimeMs;
    m_lastFrameTimeMs = timeGetTime();
    m_frameDeltaMs = m_lastFrameTimeMs - previousFrameTimeMs;
    m_accumTime += m_frameDeltaMs;
    i32 commandTick = m_multiMgr->GetGameFrame();
    if (m_processedGameFrame != commandTick) {
        m_processedGameFrame = commandTick;
        CCommandMgr* commandManager = m_mgr->GetCommandMgr();
        CGruntzCommand* command;
        if (commandManager->m_pendingLocalCommands.IsEmpty()) {
            command = NULL;
        } else {
            command =
                static_cast<CGruntzCommand*>(commandManager->m_pendingLocalCommands.RemoveHead());
        }
        if (command) {
            command->SetSubmitFlags(COMMAND_SUBMIT_SCHEDULED);

            i32 scheduleSlot = (m_processedGameFrame + m_cmdDelay * 2) % NET_FRAME_RING;
            command->SetScheduleSlot(static_cast<u8>(scheduleSlot));
        }
        m_multiMgr->SetFrameCommand(command, static_cast<u8>(m_cmdDelay * 2));
    }
    m_packetsRcvd =
        m_multiMgr->ReceiveMessages(min(static_cast<u32>(m_frameDeltaMs), g_frameDelta));
    m_packetsSent = 0;

    if (static_cast<u32>(m_frameDeltaMs) >= static_cast<u32>(m_sendCountdownMs)) {
        m_sendCountdownMs = 0;
    } else {
        m_sendCountdownMs = m_sendCountdownMs - m_frameDeltaMs;
    }
    if (m_sendCountdownMs == 0) {
        m_packetsSent = m_multiMgr->SendMessages();
        m_sendCountdownMs = m_resendDelay;
    }
    b32 tickAdvanced = false;
    if (m_multiMgr->AdvanceFrame() && m_pollAbort == false) {
        tickAdvanced = true;
    }
    UpdateUserInput();
    CWorldMgr* level = m_world->GetLevel();
    if (level->m_mainPlane != NULL) {
        level->m_mainPlane->ActivateVisibleObjects();
    }

    if (tickAdvanced) {
        if (m_multiMgr->CheckSyncCRC() == false && m_outOfSync == false) {
            if (m_isHost) {
                SendToOthers(NETMSG_OUT_OF_SYNC, DPSEND_GUARANTEED);
                DoOutOfSyncDialog();
            } else {
                SendToOthers(NETMSG_OUT_OF_SYNC_REPORT, DPSEND_GUARANTEED);
            }
        }
        UpdateGameFrame();
        m_sendCountdownMs = 0;
        return true;
    }
    DrawGameFrame();
    DoDropPlayer();
    SoundStream* soundStream = m_world->GetSoundStream();
    if (soundStream) {
        i32 soundTimeMs = timeGetTime();
        soundStream->TickVolumeRamps(soundTimeMs);
        soundStream->TickStreams(soundTimeMs);
    }
    ActiveWait(2);
    return true;
}

RVA(0x000b6b40, 0x29e)
b32 CMulti::UpdateGameFrame() {
    b32 ready = FrameSyncWait();
    if (m_roundComplete == false && m_mgr->IsPaused() && ready == false) {
        DrawGameFrame();
        return true;
    }

    g_frameDelta = MULTI_FRAME_MS;
    g_gameClockMs += MULTI_FRAME_MS;
    g_frameTime += MULTI_FRAME_MS;
    g_engineTimeMs = g_gameClockMs;
    g_engineFrameDelta = MULTI_FRAME_MS;
    UpdateAmbientMusic();
    m_mgr->m_commandMgr->ProcessAllCommands(m_processedGameFrame % NET_FRAME_RING);
    m_multiMgr->CalcSyncCRC();
    g_frameTicks++;
    if (g_period50CountdownMs == 0) {
        g_period50CountdownMs = FRAME_CLOCK_PERIOD_50_MS;
    }
    CountDown(g_period50CountdownMs, g_frameDelta);
    if (g_period100CountdownMs == 0) {
        g_period100CountdownMs = FRAME_CLOCK_PERIOD_100_MS;
    }
    CountDown(g_period100CountdownMs, g_frameDelta);
    if (g_period200CountdownMs == 0) {
        g_period200CountdownMs = FRAME_CLOCK_PERIOD_200_MS;
    }
    CountDown(g_period200CountdownMs, g_frameDelta);
    if (g_period400CountdownMs == 0) {
        g_period400CountdownMs = FRAME_CLOCK_PERIOD_400_MS;
    }
    CountDown(g_period400CountdownMs, g_frameDelta);
    if (g_period500CountdownMs == 0) {
        g_period500CountdownMs = FRAME_CLOCK_PERIOD_500_MS;
    }
    CountDown(g_period500CountdownMs, g_frameDelta);
    m_world->GetDynamicMgr()->UpdateObjects(false);
    m_world->GetDynamicMgr()->CollideBroadcast();
    m_mgr->m_gruntMgr->Update(g_frameDelta);
    m_statusBar->Update(g_frameDelta);
    SoundStream* soundStream = m_world->m_soundStream;
    if (soundStream) {
        i32 soundTimeMs = timeGetTime();
        soundStream->TickVolumeRamps(soundTimeMs);
        soundStream->TickStreams(soundTimeMs);
    }
    m_tileTriggers->Update(g_frameDelta);
    m_mgr->m_mapMgr->UpdateDiagonals(m_mgr);
    if (ready == false) {
        DrawGameFrame();
    }
    m_mgr->UpdateBattlez();
    return true;
}

RVA(0x000b6e90, 0x34d)
void CMulti::DrawGameFrame() {
    if (m_roundComplete == false && m_mgr->IsPaused()) {
        RestoreCursorBackground();
        DrawVisibleWorld();
        m_statusBar->Draw();
        CVirtPage* backBuffer = m_world->GetPageMgr()->GetBackPage();
        if (backBuffer == NULL) {
            return;
        }
        UpdateCursor(g_frameDelta);
        DrawCursor(backBuffer);
        m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
        return;
    }
    RestoreCursorBackground();
    ChangeView();
    if (m_tinyViewportCurseActive) {
        m_world->GetPageMgr()->GetBackPage()->GetSurface()->Fill(0);
        m_statusBar->Redraw();
    }
    if (m_selectionDragActive == false) {
        if (m_mgr->GetGruntMgr()->IsCameraTrackingActive()) {
            m_mgr->GetGruntMgr()->UpdateCameraTracking();
        } else {
            LoadScrollSpeedOptions();
        }
    }
    ShowCursorSnapSprite();
    m_mgr->GetAmbientSoundMgr()->SetPosition(
        m_world->m_level->m_mainPlane->GetScrollPixelX(),
        m_world->m_level->m_mainPlane->GetScrollPixelY()
    );
    DrawWorldView();
    m_statusBar->Draw();
    if (m_minimap != NULL && m_statusBar->m_position != STATUSBAR_HIDDEN
        && m_statusBar->m_activeTab != TAB_GAME) {
        RECT rc;
        if (m_statusBar->m_position == STATUSBAR_DOCK_LEFT) {
            SetRect(&rc, 20, 5, 140, 125);
        } else {
            SetRect(
                &rc,
                g_pGruntzMgr->GetModeSize().cx - 140,
                5,
                g_pGruntzMgr->GetModeSize().cx - 20,
                125
            );
        }
        m_minimap->Update(g_frameDelta, false);
        m_minimap->Draw(m_world->GetPageMgr()->GetBackPage(), &rc);
    }
    m_mgr->GetChatMgr()->Update(g_frameDelta);
    CVirtPage* backBuffer = m_world->GetPageMgr()->GetBackPage();
    if (backBuffer == NULL) {
        return;
    }
    m_chatBox->Draw(backBuffer);
    DrawDebugStats();
    m_mgr->GetGruntMgr()->DrawActionOptions();
    UpdateCursor(g_frameDelta);
    DrawCursor(backBuffer);
    if (m_selectionDragActive) {
        backBuffer->DrawBox(&m_selectionRect, 0xff);
    }
    m_world->GetPageMgr()->GetFrontPage()->GetSurface()->Flip(NULL);
    ScreenPos_Update(g_pGruntzMgr, m_statusBar, m_tinyViewportCurseActive);
    if (m_world->m_level->m_mainPlane != NULL) {
        m_world->m_level->m_mainPlane->DeactivateDistantObjects();
    }
    if (m_tinyViewportCurseActive) {
        if (m_tinyViewportCurseTimer.Expired()) {
            SetTinyViewportCurse(false);
        }
    }
    // Retail bug: CPlay::OnUpdate ends the shaking screen and the random colours here, too, and
    // this does not. In a multiplayer game the gruntz keep their random colours, and after either
    // curse the music of the level never comes back.
    if (m_darknessCurseActive) {
        if (m_darknessCurseTimer.Expired()) {
            DoBlackScreen(false);
        }
    }
}

RVA(0x000b72c0, 0x30b)
b32 CMulti::SetupLobbyConnection() {
    m_mgr->SetLobbyLaunch(0);
    m_lobbyLaunch = true;
    if (!m_netMgr) {
        return false;
    }
    CRezDir* savedResources = m_stateResources;
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_ATTRACT");
    if (!m_stateResources) {
        return false;
    }
    i32 titleNumber = g_pGruntzMgr->GetNumRuns() % g_nAttractScreens + 1;
    CString title;
    title.Format("TITLE%d", titleNumber);

    if (!LoadAndDisplayScreen(title, 0, 0, 1, 0)) {
        m_stateResources = savedResources;
        return false;
    }

    m_world->GetPageMgr()->CopyFrontToBackBuffers();

    m_world->GetDirectDrawMgr()->FlipToGDISurface();
    m_stateResources = savedResources;
    while (ShowCursor(true) < 0) {
    }
    IDirectPlayLobby* lobby = m_mgr->GetLobby();
    if (!lobby) {
        return false;
    }
    LPDPLCONNECTION connection = m_mgr->GetConnSettings();
    if (!connection) {
        return false;
    }
    if (connection->dwFlags & DPLCONNECTION_CREATESESSION) {
        m_isHost = true;
    } else {
        m_isHost = false;
    }

    if (!m_netMgr->Init(lobby, g_dplayAppGuid)) {
        return false;
    }
    m_netMgr->ClearSessions();
    CSession* session = m_netMgr->AddSession(connection->lpSessionDesc);
    if (session == NULL) {
        return false;
    }
    m_netMgr->SetSelectedSession(session);
    char hostName[12];
    strcpy(hostName, connection->lpPlayerName->lpszShortNameA);
    hostName[10] = '\0';
    SetPlayerName(hostName);
    SetSessionName(session->GetName());

    if ((m_isHost ? HostLobbySession() : JoinLobbySession()) == false) {
        return false;
    }
    return true;
}

RVA(0x000b76c0, 0x4f)
void CMulti::SetSessionName(CString s) {
    m_sessionName = s;
}

RVA(0x000b7730, 0x4f)
void CMulti::SetPlayerName(CString s) {
    m_playerName = s;
}

RVA(0x000b77a0, 0xb5)
b32 CMulti::SetupNetworkConnection() {
    if (!m_netMgr) {
        return false;
    }
    LoadAndDisplayScreen("BACKGND", 0, 0, 1, 0);
    m_world->GetPageMgr()->CopyFrontToBackBuffers();
    CNetService* provider = SelectNetworkService();
    if (!provider) {
        return false;
    }
    if (!m_netMgr->Init(provider, g_dplayAppGuid)) {
        return false;
    }
    if (g_hostServicesMode) {
        m_isHost = true;
        if (!HostSession()) {
            return false;
        }
    } else {
        m_isHost = false;
        if (!JoinSession()) {
            return false;
        }
    }
    return true;
}

// @identity-TODO: our name, for its place behind SetupNetworkConnection. It is empty, nothing
// calls it in any build, and the jump table says that the original name is another one.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000b7890, 0x1)
void CMulti::Close() {}

RVA(0x000b78b0, 0x17f)
CNetService* CMulti::SelectNetworkService() {
    if (m_netMgr->EnumServiceProviders(false) != DP_OK) {
        DisplayDirectPlayError(0);
        return NULL;
    }

    if (g_hostServicesMode) {
        if (DoDialog("MULTI_HOSTSERVICES", Multi_ServiceDlg, false) != 0) {
            CRegMgr* store = m_mgr->GetSettings();
            if (store != NULL && g_serviceId != NET_SERVICE_NONE) {
                store->Set("Service", g_serviceId);
                {
                    store->Set("Player Name", GetPlayerName());
                }
                {
                    store->Set("Game Name", GetSessionName());
                }
            }
        }
    } else {
        if (DoDialog("MULTI_JOINSERVICES", Multi_ServiceDlg, false) != 0) {
            CRegMgr* store = m_mgr->GetSettings();
            if (store != NULL) {
                if (g_serviceId != NET_SERVICE_NONE) {
                    store->Set("Service", g_serviceId);
                }
                store->Set("Player Name", GetPlayerName());
            }
        }
    }
    return m_netMgr->m_selectedProvider;
}

RVA(0x000b7b10, 0x27c)
BOOL CALLBACK Multi_ServiceDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    char nameBuf[10];
    char gameBuf[68];
    NetLobby::g_curDlg = hDlg;
    if (PreventScreenSaver(hDlg, msg, wParam, lParam)) {
        return TRUE;
    }

    switch (msg) {
        case WM_INITDIALOG: {
            HWND serviceList = GetDlgItem(hDlg, IDC_NET_LIST);
            g_netMgr->m_selectedProvider = NULL;
            g_netMgr->FillProviderList(serviceList, 0);
            if (g_serviceId == NET_SERVICE_NONE) {
                ListBox_SetCurSel(serviceList, 0);
            } else if (ListBox_SetCurSel(serviceList, g_serviceId) == LB_ERR) {
                ListBox_SetCurSel(serviceList, 0);
            }

            DWORD size = 10;
            g_pGruntzMgr->GetSettings()->Get("Player Name", nameBuf, size, "Player");
            size = 64;
            g_pGruntzMgr->GetSettings()->Get("Game Name", gameBuf, size, "Multiplayer Gruntz");

            HWND nameEdit = GetDlgItem(hDlg, IDC_NET_PLAYER_NAME);
            Edit_LimitText(nameEdit, 9);
            SetDlgItemTextA(hDlg, IDC_NET_PLAYER_NAME, nameBuf);
            HWND gameEdit = GetDlgItem(hDlg, IDC_NET_GAME_NAME);
            Edit_LimitText(gameEdit, 63);
            SetDlgItemTextA(hDlg, IDC_NET_GAME_NAME, gameBuf);
            return TRUE;
        }
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return TRUE;
            }

            if (wParam == IDOK) {
                GetDlgItemTextA(hDlg, IDC_NET_PLAYER_NAME, gameBuf, 10);
                if (gameBuf[0] == '\0') {
                    MessageBeep(MB_OK);
                    return TRUE;
                }
                g_connectMulti->SetPlayerName(CString(gameBuf));

                if (g_hostServicesMode) {
                    GetDlgItemTextA(hDlg, IDC_NET_GAME_NAME, gameBuf, 64);
                    if (gameBuf[0] == '\0') {
                        MessageBeep(MB_OK);
                        return TRUE;
                    }
                    g_connectMulti->SetSessionName(CString(gameBuf));
                }

                HWND serviceList = GetDlgItem(hDlg, IDC_NET_LIST);
                i32 service = ListBox_GetCurSel(serviceList);
                if (service != LB_ERR) {
                    g_serviceId = service;
                }
                g_netMgr->SelectCurrentProvider(GetDlgItem(hDlg, IDC_NET_LIST));
                EndDialog(hDlg, 1);
                return TRUE;
            }
            break;
    }
    return FALSE;
}

RVA(0x000b7e30, 0x63)
void CMulti::DisplayError(const char* message, i32 code) {
    char formattedMessage[512];
    if (message && *message && m_mgr) {
        if (code > 0) {
            sprintf(formattedMessage, "%s (%i)", message, code);
            m_mgr->DisplayMessage(formattedMessage);
        } else {
            m_mgr->DisplayMessage(message);
        }
    }
}

RVA(0x000b7ec0, 0x7d)
void CMulti::DisplayError(u32 stringId, i32 code) {
    char message[298];
    if (m_mgr && m_mgr->m_owner->m_hInstance) {
        if (!LoadStringA(m_mgr->m_owner->m_hInstance, stringId, message, 250)) {
            strcpy(message, "Error.");
        }
        DisplayError(message, code);
    }
}

RVA(0x000b7f60, 0x52)
void CMulti::DisplayDirectPlayError(i32 code) {
    char buf[512];
    if (m_mgr && g_netErrorCode != HRESULT_CODE(DPERR_USERCANCEL)) {
        sprintf(buf, "Error: %s - %i", g_szNetErrorName, g_netErrorCode);
        DisplayError(buf, code);
    }
}

RVA(0x000b7fe0, 0x2f)
b32 CMulti::JoinSession() {
    if (DoDialog("MULTI_JOIN", Multi_JoinDlg, false) == 0) {
        return false;
    }
    SendToOthers(NETMSG_REQUEST_PLAYER_TABLE, DPSEND_GUARANTEED);
    return true;
}

RVA(0x000b8020, 0x22f)
BOOL CALLBACK Multi_JoinDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (PreventScreenSaver(hDlg, msg, wParam, lParam)) {
        return TRUE;
    }
    switch (msg) {
        case WM_INITDIALOG:
            g_sessionListHwnd = GetDlgItem(hDlg, IDC_NET_LIST);
            if (g_sessionListHwnd == NULL || g_netMgr == NULL) {
                EndDialog(hDlg, 0);
                return TRUE;
            }
            g_netMgr->SetSelectedSession(NULL);
            SetTimer(hDlg, MULTI_JOIN_TIMER, 2500, NULL);
            SendMessageA(hDlg, WM_TIMER, 0, 0);
            return TRUE;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                KillTimer(hDlg, MULTI_JOIN_TIMER);
                EndDialog(hDlg, 0);
                return TRUE;
            }

            if (wParam == IDOK) {
                KillTimer(hDlg, MULTI_JOIN_TIMER);

                if (!g_connectMulti->OnJoinConfirm(hDlg)) {
                    MessageBeep(MB_OK);
                    i32 refreshMs = 2000;
                    CNetService* provider = g_netMgr->m_selectedProvider;
                    if (provider && provider->IsTcpIpProvider()) {
                        refreshMs = 5000;
                    }
                    SetTimer(hDlg, MULTI_JOIN_TIMER, refreshMs, NULL);
                    return FALSE;
                }
                EndDialog(hDlg, 1);
                return TRUE;
            }
            break;
        case WM_TIMER: {
            KillTimer(hDlg, MULTI_JOIN_TIMER);
            i32 selection = ListBox_GetCurSel(g_sessionListHwnd);
            i32 hr = g_netMgr->EnumSessions(0, 0);
            if (hr == DPERR_USERCANCEL) {
                EndDialog(hDlg, 0);
                return TRUE;
            }
            if (hr != DP_OK) {
                if (g_connectMulti != NULL) {
                    g_connectMulti->DisplayDirectPlayError(0);
                }
                EndDialog(hDlg, 0);
                return TRUE;
            }
            CMulti::FillSessionList(g_sessionListHwnd, g_netMgr);
            if (selection != LB_ERR) {
                ListBox_SetCurSel(g_sessionListHwnd, selection);
            } else {
                ListBox_SetCurSel(g_sessionListHwnd, 0);
            }
            Multi_UpdateSelection(hDlg, g_sessionListHwnd);
            i32 refreshMs = 2000;
            CNetService* provider = g_netMgr->m_selectedProvider;
            if (provider && provider->IsTcpIpProvider()) {
                refreshMs = 5000;
            }
            SetTimer(hDlg, MULTI_JOIN_TIMER, refreshMs, NULL);
            return TRUE;
        }
    }
    return FALSE;
}

RVA(0x000b82e0, 0x230)
b32 CMulti::HostSession() {
    m_gameClosed = false;
    CNetService* provider = m_netMgr->m_selectedProvider;
    if (provider == NULL) {
        return false;
    }

    m_providerConfigPrefix = "Other";
    if (provider->IsIpxProvider()) {
        m_providerConfigPrefix = "Ipx";
        m_cmdDelay = 2;
        m_resendDelay = 10;
    } else if (provider->IsTcpIpProvider()) {
        m_providerConfigPrefix = "TcpIp";
        m_cmdDelay = 3;
        m_resendDelay = 10;
    } else if (provider->IsModemProvider()) {
        m_providerConfigPrefix = "Modem";
        m_cmdDelay = 4;
        m_resendDelay = 30;
    } else if (provider->IsSerialProvider()) {
        m_providerConfigPrefix = "Serial";
        m_cmdDelay = 2;
        m_resendDelay = 10;
    } else {
        m_cmdDelay = 2;
        m_resendDelay = 10;
    }

    CRegMgr* cfg = m_mgr->GetSettings();
    CString cmdDelayName = m_providerConfigPrefix + "_CmdDelay";
    CString resendName = m_providerConfigPrefix + "_Resend";
    CString dynCmdDelayName = m_providerConfigPrefix + "_DynCmdDelay";
    i32 cmdDelay = cfg->Get(cmdDelayName, -1);
    i32 resendDelay = cfg->Get(resendName, -1);
    if (cmdDelay != -1 && resendDelay != -1) {
        m_cmdDelay = cmdDelay;
        m_resendDelay = resendDelay;
    }

    CPlayerSlot* hostPlayer = m_mgr->m_players;

    hostPlayer->m_name = GetPlayerName();
    hostPlayer->SetColor(TINT_ORANGE);

    CSession* session = CreateSession();
    if (session == NULL) {
        return false;
    }
    m_netMgr->SetSelectedSession(session);
    return true;
}

RVA(0x000b85a0, 0xd2)
void CMulti::SaveDelaySettings() {
    CRegMgr* reg = g_pGruntzMgr->GetSettings();

    CString cmdDelayName = m_providerConfigPrefix + "_CmdDelay";
    CString resendName = m_providerConfigPrefix + "_Resend";
    CString dynCmdDelayName = m_providerConfigPrefix + "_DynCmdDelay";

    reg->Set(cmdDelayName, m_cmdDelay);
    reg->Set(resendName, m_resendDelay);
}

RVA(0x000b86c0, 0x206)
b32 CMulti::StartSession() {
    CMultiStartDlg dlg(m_mgr, NULL);
    i32 result = m_mgr->DoDialogMFC(&dlg, false);
    g_netMessageEditHwnd = NULL;
    if (result != IDOK) {
        if (m_isHost) {
            CPlayerSlot* player = m_mgr->FindPlayerByNetworkId(m_localPlayerId);
            if (player == NULL) {
                return false;
            }
            player->SetActive(false);
            CPlayerSlot::SetColorAvail(IDX(player->GetColor()), true);
            SendPlayerTable(NULL);
        }
        if (m_isHost == false && m_removedByHost == false) {
            SendToOthers(NETMSG_PLAYER_LEFT, DPSEND_GUARANTEED);
        }
        return false;
    }

    if (m_isHost) {
        SaveDelaySettings();
    } else {
        m_world->GetSoundMgr()->PlaySound("GAME_KEY");
        ActiveWait(250);
    }
    return true;
}

RVA_COMPGEN(0x000b8960, 0x59, ??1CMultiStartDlg@@UAE@XZ)

RVA(0x000b89e0, 0xc8)
void CMulti::FillSessionList(HWND hList, CNetMgr* manager) {
    char buf[256];
    if (!hList) {
        return;
    }
    if (!manager) {
        return;
    }
    ListBox_ResetContent(hList);
    CSession* listing = manager->GetFirstSession();
    while (listing) {
        MsgParam name;
        i32 itemIndex;
        if (Sparam_Get(buf, listing->m_sessionDesc.lpszSessionNameA, "NAME")) {
            name.m_str = buf;
            itemIndex = ListBox_AddString(hList, name.m_lparam);
        } else {
            name.m_str = listing->m_sessionDesc.lpszSessionNameA;
            itemIndex = ListBox_AddString(hList, name.m_lparam);
        }
        if (itemIndex != LB_ERR) {
            MsgParam cookie;
            cookie.m_sessionListing = listing;
            ListBox_SetItemData(hList, itemIndex, cookie.m_lparam);
        }

        listing = manager->GetNextSession();
    }
}

RVA(0x000b8af0, 0x1)
void Multi_UpdateSelection(HWND hDlg, HWND hList) {}

RVA(0x000b8b10, 0x175)
CSession* CMulti::CreateSession() {
    char buf[256] = "";
    Sparam_Add(buf, "NAME", m_sessionName);
    Sparam_Add(buf, "CMDDELAY", m_cmdDelay);
    Sparam_Add(buf, "RESEND", m_resendDelay);
    Sparam_Add(buf, "LEVEL", m_levelIndex);

    CSession* session = g_netMgr->CreateSession(PLAYER_SLOT_COUNT, buf, 0, "");
    if (session == NULL) {
        g_connectMulti->DisplayDirectPlayError(0);
        return NULL;
    }

    CPlayer* player = m_netMgr->CreatePlayer("Host", "", NULL);
    m_localPlayer = player;
    if (player == NULL) {
        DisplayDirectPlayError(0);
        return NULL;
    }

    m_localPlayerId = player->GetPlayerId();
    CPlayerSlot* hostPlayer = m_mgr->m_players;
    ColorTint hostColor = hostPlayer->GetColor();

    if (!RegisterLocalPlayer(hostPlayer->GetName(), hostColor, -1, m_localPlayerId)) {
        return NULL;
    }
    return session;
}

RVA(0x000b8cf0, 0x23b)
b32 CMulti::OnJoinConfirm(HWND hDlg) {
    if (hDlg == NULL) {
        return false;
    }

    g_netMgr->SelectCurrentSession(GetDlgItem(hDlg, IDC_NET_LIST));
    CSession* session = m_netMgr->GetSelectedSession();
    if (session == NULL) {
        return false;
    }

    m_localPlayer = m_netMgr->JoinSessionAndCreatePlayer(session, GetPlayerName(), "", NULL);
    if (m_localPlayer == NULL) {
        DisplayDirectPlayError(0);
        return false;
    }

    char buf[256];

    if (Sparam_Get(buf, session->m_sessionDesc.lpszSessionNameA, "CMDDELAY")) {
        m_cmdDelay = atoi(buf);
    }
    if (Sparam_Get(buf, session->m_sessionDesc.lpszSessionNameA, "RESEND")) {
        m_resendDelay = atoi(buf);
    }
    if (Sparam_Get(buf, session->m_sessionDesc.lpszSessionNameA, "NAME")) {
        SetSessionName(CString(buf));
    }
    m_frameSkipEnabled = false;
    i32 playerId = m_localPlayer->GetPlayerId();
    m_levelIndex = 1;
    m_localPlayerId = playerId;
    if (Sparam_Get(buf, session->m_sessionDesc.lpszSessionNameA, "LEVEL")) {
        m_levelIndex = atoi(buf);
    }

    CNetPlayerRegistrationPacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_flags |= NET_PACKET_APPLICATION;
    packet.m_messageId = NETMSG_REGISTER_PLAYER;

    packet.m_networkPlayerId = m_localPlayerId;
    packet.m_active = true;
    packet.m_color = TINT_ORANGE;
    packet.m_humanControlled = true;
    packet.m_difficulty = BZDIFF_EASY;
    packet.m_preferredPlayerIndex = NET_PREFERRED_PLAYER_INDEX_ANY;
    packet.m_ready = false;
    packet.m_maxGruntz = TM_UNITS_PER_PLAYER;
    strcpy(packet.m_name, GetPlayerName());
    SendDataToOthers(&packet, sizeof(packet), DPSEND_GUARANTEED);
    return true;
}

RVA(0x000b8fc0, 0x151)
b32 CMulti::VerifyCustomLevel(CSession* session, CPlayer* localPlayer) {
    if (session == NULL) {
        return false;
    }
    if (localPlayer == NULL) {
        return false;
    }

    if (m_customLevelVerificationPending) {
        b32 usesCustomLevel = m_usesCustomLevel;
        i32 checksum = g_pGruntzMgr->GetLevelCRC(
            false,
            false,
            usesCustomLevel,
            0,
            usesCustomLevel ? GetCustomLevelName() : GetLevelName()
        );

        g_connectMulti->m_levelChecksumsMatch = false;
        if (!g_connectMulti->ExchangeLevelChecksums(checksum)) {
            m_customLevelVerificationPending = false;
            g_pGruntzMgr->DisplayMessage(
                "Unable to verify custom level with other players. The game will not start."
            );
            return false;
        }

        if (g_connectMulti->m_levelChecksumsMatch) {
            return true;
        }
        g_pGruntzMgr->DisplayMessage("Not all players have the (same) custom level.");
        m_customLevelVerificationPending = false;
        return false;
    }
    ReceiveMessages();
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000b9180, 0x4a)
b32 CMulti::CheckForSessionStart(CSession* session, CPlayer* localPlayer) {
    if (session == NULL) {
        return false;
    }
    if (localPlayer == NULL) {
        return false;
    }
    if (m_allPlayersReady) {
        return true;
    }
    ReceiveMessages();
    return m_allPlayersReady != false;
}

RVA(0x000b91f0, 0x31)
b32 CMulti::SendDataToOthers(CNetMsg* packet, unsigned long flags) {
    packet->m_flags |= NET_PACKET_APPLICATION;
    i32 hr = m_netMgr->BroadcastFrom(m_localPlayer, flags, packet, sizeof(*packet));
    return hr == DP_OK;
}

RVA(0x000b9240, 0x38)
b32 CMulti::SendToOthers(unsigned long messageId, unsigned long flags) {
    CNetMsg pkt;
    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = static_cast<NetMsgId>(messageId);
    pkt.m_value = m_localPlayer->GetPlayerId();
    return SendDataToOthers(&pkt, flags);
}

RVA(0x000b9290, 0x32)
b32 CMulti::SendDataToOthers(unsigned long messageId, unsigned long value, unsigned long flags) {
    CNetMsg pkt;
    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = static_cast<NetMsgId>(messageId);
    pkt.m_value = value;
    return SendDataToOthers(&pkt, flags);
}

RVA(0x000b92e0, 0x34)
b32 CMulti::SendDataToOthers(void* packet, unsigned long packetSize, unsigned long flags) {
    if (packet == NULL) {
        return false;
    }
    i32 hr = m_netMgr->BroadcastFrom(m_localPlayer, flags, packet, packetSize);
    return hr == DP_OK;
}

RVA(0x000b9330, 0x41)
b32 CMulti::SendDataToPlayer(CPlayer* recipient, CNetMsg* packet, unsigned long flags) {
    if (recipient == NULL) {
        return false;
    }
    packet->m_flags |= NET_PACKET_APPLICATION;
    i32 hr = m_netMgr->Send(m_localPlayer, recipient, flags, packet, sizeof(*packet));
    return hr == DP_OK;
}

RVA(0x000b93a0, 0x47)
b32 CMulti::SendToPlayer(CPlayer* recipient, unsigned long messageId, unsigned long flags) {
    if (recipient == NULL) {
        return false;
    }
    CNetMsg pkt;
    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = static_cast<NetMsgId>(messageId);
    pkt.m_value = m_localPlayer->GetPlayerId();
    return SendDataToPlayer(recipient, &pkt, flags);
}

RVA(0x000b9410, 0x51)
b32 CMulti::SendToPlayer(unsigned long recipientId, unsigned long messageId, unsigned long flags) {
    CNetMsg pkt;
    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = static_cast<NetMsgId>(messageId);
    pkt.m_value = m_localPlayer->GetPlayerId();
    i32 hr =
        m_netMgr->SendById(m_localPlayer->GetPlayerId(), recipientId, flags, &pkt, sizeof(pkt));
    return hr == DP_OK;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000b9490, 0x42)
b32 CMulti::SendDataToPlayer(
    CPlayer* recipient,
    unsigned long messageId,
    unsigned long value,
    unsigned long flags
) {
    if (recipient == NULL) {
        return false;
    }
    CNetMsg pkt;
    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = static_cast<NetMsgId>(messageId);
    pkt.m_value = value;
    return SendDataToPlayer(recipient, &pkt, flags);
}

RVA(0x000b9500, 0x46)
b32 CMulti::SendDataToPlayer(
    CPlayer* recipient,
    void* packet,
    unsigned long packetSize,
    unsigned long flags
) {
    if (recipient == NULL) {
        return false;
    }
    if (packet == NULL) {
        return false;
    }
    i32 hr = m_netMgr->Send(m_localPlayer, recipient, flags, packet, packetSize);
    return hr == DP_OK;
}

RVA(0x000b9570, 0x53)
b32 CMulti::SendDataToPlayer(
    unsigned long recipientId,
    unsigned long messageId,
    unsigned long value,
    unsigned long flags
) {
    CNetMsg pkt;
    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = static_cast<NetMsgId>(messageId);
    pkt.m_value = value;
    i32 hr =
        m_netMgr->SendById(m_localPlayer->GetPlayerId(), recipientId, flags, &pkt, sizeof(pkt));
    return hr == DP_OK;
}

RVA(0x000b95f0, 0x10f)
i32 CMulti::ReceiveMessages() {
    if (m_localPlayer == NULL) {
        return 0;
    }
    i32 count = m_netMgr->GetMessageCount(m_localPlayer);
    if (count <= 0) {
        return 0;
    }

    i32 status = DP_OK;
    DPID senderId = 0;
    DWORD messageSize = sizeof(g_receiveBuffer);
    i32 received = 0;
    while (status == DP_OK && count > 0 && m_pollAbort == false) {
        messageSize = sizeof(g_receiveBuffer);
        status = m_netMgr->ReceiveMessage(&senderId, m_localPlayer, g_receiveBuffer, &messageSize);
        if (status == DP_OK) {
            count--;
            DPID localId = m_localPlayer->GetPlayerId();
            if (senderId != localId) {
                ProcessMessage(senderId, g_receiveBuffer, messageSize);
                received++;
            }
        }
    }
    return received;
}

RVA(0x000b9750, 0x810)
b32 CMulti::ProcessMessage(unsigned long senderId, void* packet, unsigned long packetSize) {
    CNetWireMsg wire;
    wire.m_bytes = static_cast<u8*>(packet);
    CNetMsg* msg = wire.m_msg;
    if (msg == NULL) {
        return false;
    }
    if (senderId == 0) {
        return ProcessSystemMessage(packet, packetSize);
    }

    CPlayer* senderPlayer = m_netMgr->GetPlayer(senderId);
    if (IsGameStarted() || m_waitingForPlayers) {
        if (senderPlayer != NULL) {
            CMultiPlayer* slot = m_multiMgr->FindPlayerById(senderPlayer->GetPlayerId());
            if (slot != NULL) {
                slot->SetMsSinceMessage(0);
            }
        }
    }

    if (!HAS(msg->m_flags, NET_PACKET_APPLICATION)) {
        return false;
    }

    switch (msg->m_messageId) {
        case NETMSG_ALL_PLAYERS_READY:
            m_allPlayersReady = true;
            return true;

        case NETMSG_VERIFY_CUSTOM_LEVEL:
            m_customLevelVerificationPending = true;
            return true;

        case NETMSG_PLAYER_READY:
            if (m_allPlayersReady) {
                break;
            }
            RecordPlayerReady(senderPlayer, senderId);
            break;

        case NETMSG_OPTIONS_OPENED: {
            if (IsGameStarted() == false) {
                break;
            }
            CPlayerSlot* player = m_mgr->FindPlayerByNetworkId(senderId);
            if (player == NULL) {
                return true;
            }
            if (player->IsOptionsPresenceCounted() == false) {
                player->SetOptionsPresenceCounted(true);
                g_playersInOptionsCount++;
            }
            DoOptionzDialog();
            break;
        }

        case NETMSG_OPTIONS_CLOSED: {
            if (IsGameStarted() == false) {
                break;
            }
            CPlayerSlot* player = m_mgr->FindPlayerByNetworkId(senderId);
            if (player == NULL) {
                return true;
            }
            if (player->IsOptionsPresenceCounted() == false) {
                break;
            }
            player->SetOptionsPresenceCounted(false);
            g_playersInOptionsCount--;
            break;
        }

        case NETMSG_CHAT_MESSAGE: {
            char* text = wire.m_chat->m_text;
            if (g_netMessageEditHwnd != NULL) {
                AppendEditLine(g_netMessageEditHwnd, text);
                break;
            }
            if (IsGameStarted() == false) {
                break;
            }
            CPlayerSlot* player = m_mgr->FindPlayerByNetworkId(senderId);
            if (player == NULL) {
                return true;
            }
            m_mgr->GetChatMgr()
                ->AddString(text, GAME_TEXT_COLORED | GAME_TEXT_SHADOW, IDX(player->GetColor()));
            m_world->GetSoundMgr()->PlaySound("GAME_CHAT");
            break;
        }

        case NETMSG_YOU_WERE_DROPPED:
            if (m_pollAbort) {
                break;
            }
            DisplayError("You have been dropped from the game.", 0);
            PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
            m_pollAbort = true;
            break;

        case NETMSG_APPLY_PLAYER_DROP:
            OnDropPlayer(msg->m_value);
            break;

        case NETMSG_PLAYER_LEFT:
            RemovePlayer(senderId);
            ResetPlayerCommands(senderId);
            return g_playerRosterChanged = true;

        case NETMSG_REQUEST_PLAYER_TABLE:
            if (IsHost() == false) {
                break;
            }
            SendPlayerTable(senderPlayer);
            break;

        case NETMSG_PLAYER_TABLE:
            if (IsHost()) {
                break;
            }
            ApplyPlayerTable(wire.m_playerTable);
            g_playerRosterChanged = true;
            break;

        case NETMSG_REGISTER_PLAYER: {
            if (IsHost() == false) {
                break;
            }
            if (IsGameStarted()) {
                break;
            }
            if (m_mgr->GetNumPlayersPlaying(true) >= PLAYER_SLOT_COUNT) {
                break;
            }

            CNetPlayerRegistrationPacket* registration = wire.m_playerRegistration;
            if (!CPlayerSlot::IsColorAvail(IDX(registration->m_color))) {
                registration->m_color = static_cast<ColorTint>(CPlayerSlot::FindFreeColor());
            }
            CPlayerSlot::SetColorAvail(IDX(registration->m_color), false);
            RegisterPlayerFromPacket(registration);
            SendPlayerTable(NULL);
            SendGameSettings(senderPlayer);
            g_playerRosterChanged = true;
            break;
        }

        case NETMSG_UPDATE_PLAYER: {
            if (IsHost() == false) {
                break;
            }
            if (IsGameStarted()) {
                break;
            }
            CNetPlayerUpdatePacket* update = wire.m_playerUpdate;
            CPlayerSlot* player = m_mgr->FindPlayerByNetworkId(update->m_networkPlayerId);
            if (player == NULL) {
                return false;
            }
            if (!player->ChangeColor(static_cast<ColorTint>(update->m_color))) {
                ColorTint color = player->GetColor();
                update->m_color = color;
                SendToPlayer(senderPlayer, NETMSG_COLOR_REJECTED, DPSEND_GUARANTEED);
            }
            ApplyPlayerUpdate(update);
            SendPlayerTable(NULL);
            g_playerRosterChanged = true;
            break;
        }

        case NETMSG_REMOVED_BY_HOST:
            if (IsHost()) {
                break;
            }
            m_removedByHost = true;
            break;

        case NETMSG_COLOR_REJECTED:
            if (IsHost()) {
                break;
            }
            m_colorSelectionRejected = true;
            break;

        case NETMSG_GAME_CLOSED:
            if (IsHost()) {
                break;
            }
            m_gameClosed = true;
            break;

        case NETMSG_GAME_FULL:
            if (IsHost()) {
                break;
            }
            m_gameFull = true;
            break;

        case NETMSG_LATENCY_PROBE:
            SendDataToPlayer(senderId, NETMSG_LATENCY_REPLY, msg->m_value, 0);
            break;

        case NETMSG_LATENCY_REPLY: {
            i32 stamp = msg->m_value;
            i32 delta = timeGetTime();
            delta -= stamp;
            CPlayerSlot* player = g_pGruntzMgr->FindPlayerByNetworkId(senderId);
            if (player == NULL) {
                return true;
            }
            player->m_latency.AddSample(delta);
            break;
        }

        case NETMSG_ACK_LATENCY_REPORT: {
            if (IsHost() == false) {
                break;
            }
            CPlayerSlot* player = g_pGruntzMgr->FindPlayerByNetworkId(senderId);
            if (player == NULL) {
                return true;
            }
            m_playerLatencyMs[player->GetPlayerIndex()] = msg->m_value;
            break;
        }

        case NETMSG_VERIFY_OK:
            m_levelVerificationComplete = true;
            m_levelChecksumsMatch = true;
            return true;

        case NETMSG_VERIFY_FAILED:
            m_levelChecksumsMatch = false;
            m_levelVerificationComplete = true;
            return true;

        case NETMSG_LEVEL_CHECKSUM: {
            CPlayerSlot* player = g_pGruntzMgr->FindPlayerByNetworkId(senderId);
            if (player == NULL) {
                return true;
            }
            m_levelChecksumReceived[player->GetPlayerIndex()] = true;
            m_levelChecksums[player->GetPlayerIndex()] = msg->m_value;
            break;
        }

        case NETMSG_WAIT_DIALOG_REPLY:
            m_waitDialogReply = msg->m_value;
            m_waitDialogReplyReceived = true;
            return true;

        case NETMSG_OUT_OF_SYNC_REPORT:
            if (IsHost() == false) {
                break;
            }
            if (IsGameStarted() == false) {
                break;
            }
            if (m_allPlayersReady == false) {
                break;
            }
            SendToOthers(NETMSG_OUT_OF_SYNC, DPSEND_GUARANTEED);
            DoOutOfSyncDialog();
            break;

        case NETMSG_OUT_OF_SYNC:
            if (IsGameStarted() == false) {
                break;
            }
            DoOutOfSyncDialog();
            break;

        case NETMSG_PAUSE:
            if (IsGameStarted() == false) {
                break;
            }
            DoPauseDialog();
            break;

        case NETMSG_REQUEST_GAME_SETTINGS:
            if (IsHost() == false) {
                break;
            }
            SendGameSettings(senderPlayer);
            break;

        case NETMSG_GAME_SETTINGS:
            if (!ApplyGameSettings(wire.m_gameSettings)) {
                break;
            }
            m_gameSettingsUpdated = true;
            break;

        case NETMSG_VERSION_INFO:
            HandleVersionCheck(wire.m_versionInfo);
            break;

        case NETMSG_VERSION_MISMATCH: {
            CString result;
            if (senderPlayer != NULL) {
                result.Format(
                    "*** %s has a different version of the game.",
                    static_cast<const char*>(senderPlayer->GetFriendlyName())
                );
            } else {
                result.Format("*** A player had a different version of the game.");
            }
            if (g_netMessageEditHwnd != NULL) {
                AppendEditLine(g_netMessageEditHwnd, result);
            } else {
                m_mgr->GetChatMgr()->AddString(result, GAME_TEXT_FLAGS_NONE, 17);
            }
            break;
        }

        case NETMSG_KEEP_ALIVE:
            break;

        default:
            return false;
    }
    return true;
}

RVA(0x000ba1a0, 0x1a0)
b32 CMulti::ProcessSystemMessage(void* message, unsigned long messageSize) {
    if (message == NULL) {
        return false;
    }

    switch (static_cast<LPDPMSG_GENERIC>(message)->dwType) {
        case DPSYS_DESTROYPLAYERORGROUP: {
            LPDPMSG_DESTROYPLAYERORGROUP destroyed =
                static_cast<LPDPMSG_DESTROYPLAYERORGROUP>(message);
            if (destroyed->dwPlayerType != DPPLAYERTYPE_PLAYER) {
                return true;
            }
            RemovePlayer(destroyed->dpId);
            g_playerRosterChanged = true;
            return true;
        }
        case DPSYS_CREATEPLAYERORGROUP:
            HandlePlayerCreated(static_cast<LPDPMSG_CREATEPLAYERORGROUP>(message));
            return true;
        case DPSYS_HOST:
            m_isHost = true;
            return true;
        case DPSYS_SESSIONLOST:
            m_sessionTerminated = true;
            return true;
        default:
            return false;
    }
}

RVA(0x000ba3b0, 0x17f)
b32 CMulti::RemovePlayer(unsigned long playerId) {
    CPlayer* player = m_netMgr->GetPlayer(playerId);
    if (player == m_localPlayer) {
        return false;
    }

    CPlayerSlot* slot = m_mgr->FindPlayerByNetworkId(playerId);
    if (slot == NULL) {
        return false;
    }
    if (slot->IsActive() == false) {
        return false;
    }
    if (slot->IsHumanControlled() == false) {
        return false;
    }

    if (slot->IsOptionsPresenceCounted()) {
        slot->SetOptionsPresenceCounted(false);
        g_playersInOptionsCount--;
    }
    slot->SetActive(false);
    CPlayerSlot::SetColorAvail(IDX(slot->GetColor()), true);

    CString line = slot->GetName() + " has left the game.";
    m_mgr->GetChatMgr()->AddString(line, GAME_TEXT_SHADOW, 17);

    if (player != NULL) {
        m_netMgr->RemovePlayer(player);
    }
    if (m_isHost && m_gameStarted == false) {
        SendPlayerTable(NULL);
        g_playerRosterChanged = true;
    }
    return true;
}

RVA(0x000ba590, 0x63)
void CMulti::OnDropPlayer(unsigned long playerId) {
    if (m_allPlayersReady == false) {
        RecordPlayerReady(NULL, playerId);
        CMultiPlayer* slot = m_multiMgr->FindPlayerById(playerId);
        if (slot != NULL) {
            slot->Drop();
            slot->Reset();
            slot->SetState(NETSLOT_INACTIVE);
            slot->GetPlayer()->SetDropped(true);
        }
        return;
    }

    RemovePlayer(playerId);
    ResetPlayerCommands(playerId);
}

RVA(0x000ba620, 0x14a)
b32 CMulti::HandlePlayerCreated(LPDPMSG_CREATEPLAYERORGROUP message) {
    if (message == NULL) {
        return false;
    }
    if (message->dwPlayerType != DPPLAYERTYPE_PLAYER) {
        return false;
    }
    CPlayer* player = m_netMgr->GetPlayer(message->dpId);
    if (player == NULL) {
        player = m_netMgr->AddPlayer(
            message->dpId,
            message->dpnName.lpszShortNameA,
            message->dpnName.lpszLongNameA,
            NULL
        );
        if (player == NULL) {
            return false;
        }
    }
    if (m_customLevelVerificationPending == false && m_gameStarted == false) {
        if (m_isHost) {
            if (m_mgr->GetNumPlayersPlaying(true) >= PLAYER_SLOT_COUNT) {
                SendToPlayer(message->dpId, NETMSG_GAME_FULL, DPSEND_GUARANTEED);
                return false;
            }
            if (m_isHost) {
                SendVersionInfo(player);
            }
        }
        m_world->GetSoundMgr()->PlaySound("GAME_MENUS_SELECT");
        return true;
    }
    SendToPlayer(message->dpId, NETMSG_GAME_CLOSED, DPSEND_GUARANTEED);
    return true;
}

RVA(0x000ba7d0, 0x2e)
b32 CMulti::UpdateLocalPlayer() {
    if (m_netMgr == NULL) {
        return false;
    }
    m_localPlayer = m_netMgr->FindPlayerById(m_localPlayerId);
    return m_localPlayer != NULL;
}

RVA(0x000ba810, 0x11c)
b32 CMulti::SendPlayerTable(CPlayer* recipient) {
    CNetPlayerTablePacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_flags |= NET_PACKET_APPLICATION;
    packet.m_messageId = NETMSG_PLAYER_TABLE;

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &m_mgr->GetPlayer(i);
        if (player != NULL) {
            b32 active = player->IsActive();
            packet.m_rows[i].m_active = active;
            ColorTint color = player->GetColor();
            packet.m_rows[i].m_color = color;
            b32 humanControlled = player->IsHumanControlled();
            packet.m_rows[i].m_humanControlled = humanControlled;
            BattlezDifficulty difficulty = player->GetDifficulty();
            packet.m_rows[i].m_difficulty = difficulty;
            b32 ready = player->IsReady();
            packet.m_rows[i].m_ready = ready;
            i32 maxGruntz = player->GetMaxGruntz();
            packet.m_rows[i].m_maxGruntz = maxGruntz;
            packet.m_rows[i].m_networkPlayerId = player->GetNetworkPlayerId();
            strcpy(packet.m_rows[i].m_name, player->GetName());
        }
    }

    if (recipient != NULL) {
        if (!SendDataToPlayer(recipient, &packet, sizeof(packet), DPSEND_GUARANTEED)) {
            return false;
        }
    } else {
        if (!SendDataToOthers(&packet, sizeof(packet), DPSEND_GUARANTEED)) {
            return false;
        }
    }
    return true;
}

RVA(0x000ba980, 0xca)
b32 CMulti::ApplyPlayerTable(CNetPlayerTablePacket* packet) {
    if (packet == NULL) {
        return false;
    }
    if (m_isHost == false) {
        CPlayerSlot::ResetColorAvail();
    }

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &m_mgr->GetPlayer(i);
        if (player != NULL) {
            player->SetActive(packet->m_rows[i].m_active);
            player->SetColor(static_cast<ColorTint>(packet->m_rows[i].m_color));
            player->SetHumanControlled(packet->m_rows[i].m_humanControlled);
            player->SetDifficulty(static_cast<BattlezDifficulty>(packet->m_rows[i].m_difficulty));
            if (packet->m_rows[i].m_ready) {
                player->SetReady(true);
            } else {
                player->SetReady(false);
            }
            player->SetMaxGruntz(packet->m_rows[i].m_maxGruntz);
            player->m_name = packet->m_rows[i].m_name;
            player->SetNetworkPlayerId(packet->m_rows[i].m_networkPlayerId);
            if (m_isHost == false && player->IsActive()) {
                CPlayerSlot::SetColorAvail(IDX(player->GetColor()), false);
            }
        }
    }
    return true;
}

RVA(0x000baa90, 0x20)
b32 CMulti::RegisterLocalPlayer(
    const char* name,
    ColorTint color,
    i32 preferredPlayerIndex,
    i32 networkPlayerId
) {
    return RegisterPlayer(name, color, true, BZDIFF_EASY, preferredPlayerIndex, networkPlayerId);
}

RVA(0x000baac0, 0x12e)
b32 CMulti::RegisterPlayer(
    const char* name,
    ColorTint color,
    b32 humanControlled,
    BattlezDifficulty difficulty,
    i32 preferredPlayerIndex,
    i32 networkPlayerId
) {
    if (m_mgr->GetNumPlayersPlaying(true) >= PLAYER_SLOT_COUNT) {
        return false;
    }

    CPlayerSlot* slot = NULL;
    // Retail bug: the last player is 3, so 4 reads behind the table. It should be <.
    if (preferredPlayerIndex >= 0 && preferredPlayerIndex <= 4) {
        slot = &m_mgr->GetPlayer(preferredPlayerIndex);
        if (slot != NULL && slot->IsActive()) {
            slot = NULL;
        }
    }
    if (slot == NULL) {
        i32 i;
        CPlayerSlot* candidate;
        for (i = 0, candidate = m_mgr->m_players; i < PLAYER_SLOT_COUNT; i++, candidate++) {
            slot = candidate;
            if (candidate != NULL && candidate->IsActive() == false) {
                break;
            }
            slot = NULL;
        }
        if (slot == NULL) {
            return false;
        }
    }

    CPlayerSlot::SetColorAvail(IDX(color), false);

    slot->m_name = CString(name);
    slot->SetColor(color);
    slot->SetHumanControlled(humanControlled);
    slot->SetDifficulty(difficulty);
    slot->SetReady(false);
    slot->SetNetworkPlayerId(networkPlayerId);
    slot->SetActive(true);
    slot->m_latency.Clear();
    return true;
}

RVA(0x000bac40, 0x38)
b32 CMulti::RegisterPlayerFromPacket(CNetPlayerRegistrationPacket* packet) {
    if (packet->m_active) {
        RegisterPlayer(
            packet->m_name,
            static_cast<ColorTint>(packet->m_color),
            packet->m_humanControlled,
            static_cast<BattlezDifficulty>(packet->m_difficulty),
            packet->m_preferredPlayerIndex,
            packet->m_networkPlayerId
        );
    }
    return true;
}

RVA(0x000bac90, 0x46)
b32 CMulti::DeactivatePlayer(i32 slotIndex) {
    CPlayerSlot* player = &m_mgr->GetPlayer(slotIndex);
    if (player == NULL) {
        return false;
    }
    if (player->IsActive() == false) {
        return false;
    }
    player->SetActive(false);
    CPlayerSlot::SetColorAvail(IDX(player->GetColor()), true);
    return true;
}

RVA(0x000bad00, 0x2d)
b32 CMulti::OnPause() {
    if (m_gameStarted == false) {
        return false;
    }
    SendToOthers(NETMSG_PAUSE, DPSEND_GUARANTEED);
    DoPauseDialog();
    return true;
}

RVA(0x000bad40, 0x6c)
void CMulti::DoPauseDialog() {
    if (g_pauseDialogOpen) {
        return;
    }

    m_waitDialogReplyReceived = false;
    g_pauseDialogOpen = true;
    NetLobbyCtrlId result =
        static_cast<NetLobbyCtrlId>(DoDialog("MULTI_PAUSE", Multi_PauseDlg, false));
    g_pauseDialogOpen = false;
    g_netMessageEditHwnd = NULL;

    if (result == IDC_NET_RESTART) {
        HWND hwnd = m_mgr->GetGameWindow()->GetHwnd();
        PostMessageA(hwnd, WM_COMMAND, IDX(CMD_MULTI_LOAD_LEVEL), m_levelIndex);
    }
}

RVA(0x000badd0, 0x43)
void CMulti::DoOptionzDialog() {
    if (g_optionsDialogOpen) {
        return;
    }

    m_waitDialogReplyReceived = false;
    g_optionsDialogOpen = true;
    DoDialog("MULTI_OPTIONZ", Multi_OptionzDlg, false);
    g_optionsDialogOpen = false;
    g_netMessageEditHwnd = NULL;
}

RVA(0x000bae40, 0x84)
void CMulti::DoOutOfSyncDialog() {
    if (m_outOfSync) {
        return;
    }

    m_outOfSync = true;
    m_waitDialogReplyReceived = false;
    NetLobbyCtrlId result =
        static_cast<NetLobbyCtrlId>(DoDialog("MULTI_OUTOFSYNC", Multi_SyncDlg, false));
    g_netMessageEditHwnd = NULL;

    switch (result) {
        case IDC_NET_RESTART: {
            HWND hwnd = m_mgr->GetGameWindow()->GetHwnd();
            PostMessageA(hwnd, WM_COMMAND, IDX(CMD_MULTI_LOAD_LEVEL), m_levelIndex);
            break;
        }
        case IDC_NET_CONTINUE:
            break;
        default: {
            HWND hwnd = m_mgr->GetGameWindow()->GetHwnd();
            PostMessageA(hwnd, WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
            break;
        }
    }
}

RVA(0x000baf00, 0xb2)
b32 CMulti::SendPlayerUpdate(CPlayerSlot* player) {
    CNetPlayerUpdatePacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_flags |= NET_PACKET_APPLICATION;
    packet.m_messageId = NETMSG_UPDATE_PLAYER;
    packet.m_playerIndex = player->GetPlayerIndex();

    ColorTint color = player->GetColor();
    packet.m_color = color;
    b32 humanControlled = player->IsHumanControlled();
    packet.m_humanControlled = humanControlled;
    BattlezDifficulty difficulty = player->GetDifficulty();
    packet.m_difficulty = difficulty;
    b32 ready = player->IsReady();
    packet.m_ready = ready;
    packet.m_active = true;
    i32 maxGruntz = player->GetMaxGruntz();
    packet.m_maxGruntz = maxGruntz;
    i32 networkPlayerId = player->GetNetworkPlayerId();
    packet.m_networkPlayerId = networkPlayerId;
    strcpy(packet.m_name, player->GetName());

    return SendDataToOthers(&packet, sizeof(packet), DPSEND_GUARANTEED);
}

RVA(0x000baff0, 0x88)
b32 CMulti::ApplyPlayerUpdate(CNetPlayerUpdatePacket* packet) {
    if (packet == NULL) {
        return false;
    }
    i32 playerIndex = packet->m_playerIndex;
    if (playerIndex < 0 || playerIndex >= PLAYER_SLOT_COUNT) {
        return false;
    }
    CPlayerSlot* player = &m_mgr->GetPlayer(playerIndex);
    if (player == NULL) {
        return false;
    }

    player->m_name = packet->m_name;
    player->SetColor(static_cast<ColorTint>(packet->m_color));
    player->SetDifficulty(static_cast<BattlezDifficulty>(packet->m_difficulty));
    if (packet->m_ready) {
        player->SetReady(true);
    } else {
        player->SetReady(false);
    }
    player->SetMaxGruntz(packet->m_maxGruntz);
    player->SetHumanControlled(packet->m_humanControlled);
    player->SetNetworkPlayerId(packet->m_networkPlayerId);
    player->SetActive(true);
    return true;
}

RVA(0x000bb0b0, 0x44)
b32 CMulti::SendPause() {
    g_optionsOpenMsg.m_messageId = NETMSG_OPTIONS_OPENED;
    g_optionsOpenMsg.m_flags |= NET_PACKET_APPLICATION;
    g_optionsOpenMsg.m_value = 0;
    m_netMgr->BroadcastFrom(
        m_localPlayer,
        DPSEND_GUARANTEED,
        &g_optionsOpenMsg,
        offsetof(CNetOptionsStatePacket, m_payload)
    );
    return true;
}

RVA(0x000bb120, 0x44)
b32 CMulti::SendExitOptionz() {
    g_optionsClosedMsg.m_messageId = NETMSG_OPTIONS_CLOSED;
    g_optionsClosedMsg.m_flags |= NET_PACKET_APPLICATION;
    g_optionsClosedMsg.m_value = 0;
    m_netMgr->BroadcastFrom(
        m_localPlayer,
        DPSEND_GUARANTEED,
        &g_optionsClosedMsg,
        offsetof(CNetOptionsStatePacket, m_payload)
    );
    return true;
}

RVA(0x000bb190, 0x1c5)
b32 CMulti::SendChatMessage(char* text, b32 prefixPlayerName, b32 echoLocally, HWND edit) {
    if (text == NULL) {
        return false;
    }
    if (text[0] == '\0') {
        return false;
    }

    i32 len = strlen(text);
    if (len > 128) {
        text[128] = '\0';
        len = 128;
    }

    // Retail bug: char has a sign, so a letter with an accent is below a space, too. Up to two of
    // them are cut off at the end of a message. Only control characters were meant.
    if (len > 0 && text[len - 1] < ' ') {
        text[len - 1] = '\0';
        len--;
    }
    if (len > 0 && text[len - 1] < ' ') {
        text[len - 1] = '\0';
    }

    char line[300];
    if (prefixPlayerName) {
        sprintf(
            line,
            "%s: %s",
            static_cast<const char*>(static_cast<CPlayerSlot*>(
                                         m_mgr->FindPlayerByNetworkId(m_localPlayer->GetPlayerId())
            )
                                         ->GetName()),
            text
        );
    } else {
        strcpy(line, text);
    }

    if (echoLocally && edit != NULL) {
        AppendEditLine(edit, line);
    } else if (echoLocally) {
        CPlayerSlot* player = m_mgr->FindPlayerByNetworkId(m_localPlayerId);
        if (player == NULL) {
            return false;
        }
        m_mgr->GetChatMgr()
            ->AddString(line, GAME_TEXT_COLORED | GAME_TEXT_SHADOW, IDX(player->GetColor()));
    }

    g_chatMessage.m_messageId = NETMSG_CHAT_MESSAGE;

    i32 packetLen = strlen(line) + offsetof(CNetChatPacket, m_text) + 1;
    g_chatMessage.m_value = 0;
    strcpy(g_chatMessage.m_text, line);
    g_chatMessage.m_flags |= NET_PACKET_APPLICATION;
    m_netMgr->BroadcastFrom(m_localPlayer, DPSEND_GUARANTEED, &g_chatMessage, packetLen);
    return true;
}

RVA(0x000bb3e0, 0xe5)
void CMulti::AppendEditLine(HWND edit, const char* str) {
    if (!edit || !str || !str[0]) {
        return;
    }
    i32 len = Edit_GetTextLength(edit);
    if (len == 0) {
        Edit_SetSel(edit, len, -1);
    } else {
        Edit_SetSel(edit, len, len);
    }
    char buf[128];
    buf[0] = '\0';
    if (len > 0) {
        strcat(buf, "\r\n");
    }
    // Retail bug: the buffer holds 128 characters, and a line may be longer: a name with a text of
    // 128 behind it, or whatever another computer sends.
    strcat(buf, str);
    MsgParam text;
    text.m_str = buf;
    Edit_ReplaceSel(edit, text.m_lparam);
    Edit_Scroll(edit, 9999, 0);
}

RVA(0x000bb510, 0x9d)
b32 CMulti::DropLobbyPlayer(i32 slotIndex) {
    if (slotIndex < 0 || slotIndex >= PLAYER_SLOT_COUNT) {
        return false;
    }
    if (m_isHost == false) {
        return false;
    }

    CPlayerSlot* slot = &m_mgr->GetPlayer(slotIndex);
    if (slot == NULL) {
        return false;
    }

    CPlayer* player = m_netMgr->GetPlayer(slot->GetNetworkPlayerId());

    if (player == NULL && slot->IsHumanControlled()) {
        return false;
    } else if (slot->IsHumanControlled()) {
        SendToPlayer(player, NETMSG_REMOVED_BY_HOST, DPSEND_GUARANTEED);
    }

    if (!DeactivatePlayer(slotIndex)) {
        return false;
    }
    SendPlayerTable(NULL);
    g_playerRosterChanged = true;
    return true;
}

RVA(0x000bb5e0, 0xd9)
void CMulti::RecordPlayerReady(CPlayer* unusedPlayer, unsigned long playerId) {
    if (m_allPlayersReady) {
        return;
    }
    if (playerId == m_localPlayerId) {
        return;
    }

    i32 count = m_readyPlayerIds.GetSize();
    i32 i;
    for (i = 0; i < count; i++) {
        if (m_readyPlayerIds[i] == playerId) {
            return;
        }
    }

    i32 slot = 0;
    while (slot < count) {
        if (m_readyPlayerIds[slot] == 0) {
            break;
        }
        slot++;
    }
    if (slot >= count) {
        return;
    }
    m_readyPlayerIds[slot] = playerId;

    i32 remoteCount = 0;
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* player = &m_multiMgr->m_players[i];
        if (player != NULL && player->GetState() == NETSLOT_REMOTE) {
            remoteCount++;
        }
    }

    i32 total = m_readyPlayerIds.GetSize();
    i32 recorded = 0;
    for (i = 0; i < total; i++) {
        if (m_readyPlayerIds[i] != 0) {
            recorded++;
        }
    }
    if (recorded < remoteCount) {
        return;
    }

    SendToOthers(NETMSG_ALL_PLAYERS_READY, DPSEND_GUARANTEED);
    SendToOthers(NETMSG_ALL_PLAYERS_READY, DPSEND_GUARANTEED);
    m_allPlayersReady = true;
}

RVA(0x000bb700, 0x265)
b32 CMulti::WaitForOtherPlayers() {
    m_readyPlayerIds.RemoveAll();
    for (i32 k = 0; k < PLAYER_SLOT_COUNT - 1; k++) {
        m_readyPlayerIds.Add(0);
    }
    if (m_netMgr->m_players.GetCount() != 1) {
        i32 remoteCount = 0;
        for (i32 j = 0; j < PLAYER_SLOT_COUNT; j++) {
            CMultiPlayer* slot = &m_multiMgr->m_players[j];
            if (slot != NULL && slot->GetState() == NETSLOT_REMOTE) {
                remoteCount++;
            }
        }
        if (remoteCount != 0) {
            SendToOthers(NETMSG_PLAYER_READY, DPSEND_GUARANTEED);
            CString waitStr("Waiting for other playerz...");
            CGruntzMgr* g = g_pGruntzMgr;

            RECT rc;
            tagSIZE mode = g->GetModeSize();
            rc.right = g->GetModeSize().cx;
            rc.bottom = mode.cy;
            rc.left = 0;
            rc.top = 0;
            DrawTextToFrontSurface(g->World(), &waitStr, &rc, 130, 1, 255, 255, 0, 1);

            i32 resend = MULTI_RESEND_MS;
            i32 abort = MULTI_START_TIMEOUT_MS;
            while (m_allPlayersReady == false) {
                u32 start = timeGetTime();
                Sleep(MULTI_POLL_SLEEP_MS);
                ReceiveMessages();
                if (GetAsyncKeyState(VK_ESCAPE) & 0x80000000) {
                    return false;
                }
                u32 elapsed = timeGetTime() - start;
                CountDown(resend, elapsed);
                CountDown(abort, elapsed);
                for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
                    CMultiPlayer* slot = &m_multiMgr->m_players[i];
                    if (slot->GetState() == NETSLOT_REMOTE) {
                        slot->m_msSinceMessage += elapsed;
                    }
                }
                if (abort == 0) {
                    DoDropPlayer();
                    abort = MULTI_START_TIMEOUT_MS;
                }
                if (resend == 0) {
                    resend = MULTI_RESEND_MS;
                    SendKeepAliveMessage();
                    SendToOthers(NETMSG_PLAYER_READY, DPSEND_GUARANTEED);
                }
            }

            g_roundStartTimeMs = timeGetTime();

            if (g_pGruntzMgr->IsMusicEnabled()) {
                char sequenceName[64];
                wsprintfA(sequenceName, "AMBIENT%d", GetMidi());
                m_mgr->GetMidiMgr()->PlaySequence(sequenceName, true);
            }
            return true;
        }
    }
    // Retail bug: the music of the level is started only above. A game without other human players
    // gets here and stays silent.
    m_allPlayersReady = true;
    return true;
}

RVA(0x000bba10, 0x1fb)
b32 CMulti::ExchangeLevelChecksums(i32 checksum) {
    if (m_isHost == false) {
        SendDataToOthers(NETMSG_LEVEL_CHECKSUM, checksum, DPSEND_GUARANTEED);
        i32 resend = MULTI_RESEND_MS;
        i32 abort = MULTI_VERIFY_TIMEOUT_MS;
        m_levelVerificationComplete = false;

        while (m_levelVerificationComplete == false) {
            u32 start = timeGetTime();
            Sleep(MULTI_POLL_SLEEP_MS);
            ReceiveMessages();
            u32 elapsed = timeGetTime() - start;
            CountDown(resend, elapsed);
            CountDown(abort, elapsed);
            if (abort == 0) {
                return false;
            }
            if (resend == 0) {
                resend = MULTI_RESEND_MS;
                SendKeepAliveMessage();
                SendDataToOthers(NETMSG_LEVEL_CHECKSUM, checksum, DPSEND_GUARANTEED);
            }
        }
        return true;
    }

    i32 abort = MULTI_VERIFY_TIMEOUT_MS;
    m_levelVerificationComplete = false;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_levelChecksumReceived[i] = false;
        m_levelChecksums[i] = 0;
    }
    while (m_levelVerificationComplete == false) {
        u32 start = timeGetTime();
        Sleep(MULTI_POLL_SLEEP_MS);
        ReceiveMessages();
        u32 elapsed = timeGetTime() - start;
        CountDown(abort, elapsed);
        if (abort == 0) {
            return false;
        }

        b32 allReceived = true;
        b32 allAgree = true;
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(i);
            if (player->GetNetworkPlayerId() != m_localPlayerId && player->IsActive()
                && player->IsHumanControlled()) {
                if (!m_levelChecksumReceived[i]) {
                    allReceived = false;
                } else if (!(m_levelChecksums[i] == checksum && checksum != 0)) {
                    allAgree = false;
                }
            }
        }
        if (allReceived) {
            if (allAgree) {
                SendToOthers(NETMSG_VERIFY_OK, DPSEND_GUARANTEED);
                m_levelChecksumsMatch = true;
                m_levelVerificationComplete = true;
            } else {
                SendToOthers(NETMSG_VERIFY_FAILED, DPSEND_GUARANTEED);
                m_levelChecksumsMatch = false;
                m_levelVerificationComplete = true;
            }
        }
    }
    return true;
}

RVA(0x000bbc90, 0x1b8)
b32 CMulti::CreateMultiMgr() {
    CSession* rec = g_netMgr->GetSelectedSession();
    if (rec == NULL) {
        return false;
    }
    m_netMgr->EnumPlayers(rec, DPENUMPLAYERS_ALL);
    if (!UpdateLocalPlayer()) {
        return false;
    }

    m_multiMgr = new CMultiMgr();
    if (m_multiMgr == NULL) {
        return false;
    }
    if (!m_multiMgr->Init(m_mgr, this, m_netMgr)) {
        return false;
    }

    m_multiMgr->SetLocalPlayer(m_localPlayer);
    u8 tick = static_cast<u8>(m_multiMgr->GetGameFrame());
    if (tick == 0) {
        tick = NET_FRAME_RING - 1;
    } else {
        tick--;
    }
    m_processedGameFrame = tick;

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &m_mgr->GetPlayer(i);
        NetSlotState state = NETSLOT_INACTIVE;
        if (player->IsActive() && player->IsHumanControlled()) {
            state = NETSLOT_LOCAL;
            if (player->GetNetworkPlayerId() != m_localPlayerId) {
                state = NETSLOT_REMOTE;
            }
        }
        if (m_multiMgr->AddPlayer(i, state) == NULL) {
            return false;
        }
    }
    return true;
}

RVA(0x000bbec0, 0x81)
CMultiPlayer::CMultiPlayer() {
    m_state = NETSLOT_EMPTY;
    m_dropping = false;
    m_dropNetFrame = 0;
    m_player = NULL;
    m_msSinceMessage = 0;
    m_readyNetFrame = 0;
    m_ackNetFrame = 0;
    m_owner = NULL;
    ClearNetFrameState();
}

RVA(0x000bbf80, 0xb7)
void CMultiMgr::Clear() {
    m_mgr = NULL;
    m_owner = NULL;
    m_netMgr = NULL;
    m_localPlayer = NULL;
    m_gameFrame = 0;
    m_netFrameBuilt = false;
    m_netFrame = 0;
    m_cmdDelay = 1;

    i32 i;
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        slot->SetState(NETSLOT_EMPTY);
        slot->m_dropping = false;
        slot->m_dropNetFrame = 0;
        slot->m_player = NULL;
        slot->SetMsSinceMessage(0);
        slot->m_readyNetFrame = 0;
        slot->m_ackNetFrame = 0;
        slot->m_owner = NULL;
        slot->ClearNetFrameState();
    }

    for (i = 0; i < NET_FRAME_RING; i++) {
        m_frameCommands[i] = NULL;
    }

    for (i = 0; i < NET_FRAME_RING; i++) {
        m_netFrames[i].m_netFrame = 0;
        m_netFrames[i].m_commandCount = 0;
        m_netFrames[i].m_payloadLength = 0;
        m_netFrames[i].m_syncCRC = 0;
    }
}

RVA(0x000bc070, 0x73)
b32 CMulti::FrameSyncWait() {
    u32 now = timeGetTime();
    b32 skipFrame = false;
    m_accumTime = now - m_lastFrameSyncTime;
    m_lastFrameSyncTime = now;

    if (m_accumTime <= 30) {
        ActiveWait(31 - m_accumTime);
        m_lastFrameSyncTime = (now - m_accumTime) + 31;
    } else if (m_accumTime > 40 && m_frameSkipEnabled) {
        g_frameSkipToggle ^= 1;
        skipFrame = g_frameSkipToggle;
    }
    return skipFrame;
}

RVA(0x000bc110, 0xf6)
void CMulti::DoDropPlayerDialog() {
    if (g_dropDialogOpen) {
        return;
    }

    m_waitDialogReplyReceived = false;
    g_dropDialogOpen = true;
    NetLobbyCtrlId result =
        static_cast<NetLobbyCtrlId>(DoDialog("MULTI_DROPPLAYER", Multi_DropPlayerDlg, false));
    g_dropDialogOpen = false;
    g_netMessageEditHwnd = NULL;

    switch (result) {
        case IDC_NET_CONTINUE:
            m_multiMgr->SetEveryoneLagTime();
            break;
        case IDC_NET_ABORT: {
            m_multiMgr->SetEveryoneLagTime();
            HWND hwnd = m_mgr->GetGameWindow()->GetHwnd();
            PostMessageA(hwnd, WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
            break;
        }
        case IDC_NET_DROP_PLAYER:
            if (g_dropPlayerId != NET_PLAYER_ID_NONE) {
                if (m_netMgr->FindPlayerById(g_dropPlayerId)) {
                    SendToPlayer(g_dropPlayerId, NETMSG_YOU_WERE_DROPPED, DPSEND_GUARANTEED);
                }
            }
            SendDataToOthers(NETMSG_APPLY_PLAYER_DROP, g_dropPlayerId, DPSEND_GUARANTEED);
            OnDropPlayer(g_dropPlayerId);
            m_multiMgr->SetEveryoneLagTime();
            break;
    }
}

RVA(0x000bc250, 0x55)
i32 CMulti::DoDialog(const char* tmpl, DLGPROC handler, b32 notify) {
    if (!m_mgr) {
        return IDCANCEL;
    }
    m_mgr->GetVoiceMgr()->StopAll();
    i32 result = m_mgr->DoDialog(tmpl, handler, notify);
    ForceActiveFocus(m_mgr->GetGameWindow()->GetHwnd());
    SendKeepAliveMessage();
    return result;
}

RVA(0x000bc2d0, 0xd2)
void CMulti::DoDropPlayer() {
    if (m_multiMgr->GetDeadPlayer(MULTI_LATE_PLAYER_MS) == NULL) {
        return;
    }
    if (g_ackThrottleDeadline < timeGetTime()) {
        SendKeepAliveMessage();
        g_ackThrottleDeadline = timeGetTime() + 1000;
    }
    CMultiPlayer* slot = m_multiMgr->GetDeadPlayer(MULTI_DEAD_PLAYER_MS);
    if (slot == NULL) {
        return;
    }
    g_dropPlayerId = slot->GetPlayer()->GetNetworkPlayerId();
    g_dropPlayerName = slot->GetName();
    SendDataToOthers(NETMSG_DROP_TIMEOUT, g_dropPlayerId, DPSEND_GUARANTEED);
    DoDropPlayerDialog();
}

RVA(0x000bc3f0, 0x1e)
CString CMultiPlayer::GetName() {
    return m_player->GetName();
}

RVA(0x000bc420, 0x2b)
void CMulti::SendKeepAliveMessage() {
    if (m_netMgr && m_localPlayer && m_gameStarted) {
        SendToOthers(NETMSG_KEEP_ALIVE, DPSEND_GUARANTEED);
    }
}

RVA(0x000bc460, 0x24e)
b32 CMulti::HostLobbySession() {
    m_providerConfigPrefix = "TcpIp";
    m_gameClosed = false;
    m_cmdDelay = 5;
    m_resendDelay = 60;

    CRegMgr* cfg = m_mgr->GetSettings();
    CString cmdDelayName = m_providerConfigPrefix + "_CmdDelay";
    CString resendName = m_providerConfigPrefix + "_Resend";
    CString dynCmdDelayName = m_providerConfigPrefix + "_DynCmdDelay";
    i32 cmdDelay = cfg->Get(cmdDelayName, -1);
    i32 resendDelay = cfg->Get(resendName, -1);
    if (cmdDelay != -1 && resendDelay != -1) {
        m_cmdDelay = cmdDelay;
        m_resendDelay = resendDelay;
    }

    CPlayerSlot* hostPlayer = m_mgr->m_players;

    hostPlayer->m_name = GetPlayerName();
    hostPlayer->SetColor(TINT_ORANGE);

    m_localPlayer = m_netMgr->CreatePlayer(hostPlayer->GetName(), "", NULL);
    if (m_localPlayer == NULL) {
        DisplayDirectPlayError(0);
        return false;
    }

    i32 playerId = m_localPlayer->GetPlayerId();
    m_localPlayerId = playerId;
    ColorTint hostColor = hostPlayer->GetColor();

    if (!RegisterLocalPlayer(hostPlayer->GetName(), hostColor, -1, m_localPlayerId)) {
        return false;
    }
    return true;
}

RVA(0x000bc750, 0x151)
b32 CMulti::JoinLobbySession() {
    m_localPlayer = m_netMgr->CreatePlayer(GetPlayerName(), "", NULL);
    if (m_localPlayer == NULL) {
        DisplayDirectPlayError(0);
        return false;
    }

    i32 playerId = m_localPlayer->GetPlayerId();
    m_localPlayerId = playerId;
    if (!GetGameSettingsFromHost()) {
        return false;
    }

    CNetPlayerRegistrationPacket pkt;
    memset(&pkt, 0, sizeof(pkt));

    pkt.m_flags |= NET_PACKET_APPLICATION;
    pkt.m_messageId = NETMSG_REGISTER_PLAYER;
    pkt.m_active = true;
    pkt.m_color = TINT_ORANGE;
    pkt.m_humanControlled = true;
    pkt.m_difficulty = BZDIFF_EASY;

    pkt.m_ready = false;
    pkt.m_maxGruntz = TM_UNITS_PER_PLAYER;
    pkt.m_preferredPlayerIndex = NET_PREFERRED_PLAYER_INDEX_ANY;
    pkt.m_networkPlayerId = m_localPlayerId;
    strcpy(pkt.m_name, GetPlayerName());
    SendDataToOthers(&pkt, sizeof(pkt), DPSEND_GUARANTEED);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bc910, 0xf6)
b32 CMulti::CreateHostPlayer(
    void* hostToken,
    const char* name,
    ColorTint color,
    i32 cmdDelay,
    i32 resend,
    i32 unused6,
    i32 unused7,
    i32 unused8
) {
    if (hostToken == NULL) {
        return false;
    }
    m_cmdDelay = cmdDelay;
    m_resendDelay = resend;
    m_levelIndex = 1;
    m_rngSeed = timeGetTime();
    m_localPlayer = m_netMgr->CreatePlayer(static_cast<const char*>(GetPlayerName()), "", NULL);
    if (m_localPlayer == NULL) {
        DisplayDirectPlayError(0);
        return false;
    }
    m_localPlayerId = m_localPlayer->GetPlayerId();
    return RegisterLocalPlayer(name, color, -1, m_localPlayerId) != 0;
}

RVA(0x000bca50, 0x155)
b32 CMulti::GetGameSettingsFromHost() {
    if (m_netMgr == NULL) {
        return false;
    }
    if (m_localPlayer == NULL) {
        return false;
    }

    SendToOthers(NETMSG_REQUEST_GAME_SETTINGS, DPSEND_GUARANTEED);
    m_gameSettingsUpdated = false;

    u32 deadline = timeGetTime() + MULTI_SETTINGS_TIMEOUT_MS;

    while (m_gameSettingsUpdated == false) {
        if (timeGetTime() > deadline || (GetAsyncKeyState(VK_ESCAPE) & 0x80000000)) {
            DisplayError(IDS_CANT_GET_GAME_SETTINGS, 0);
            return false;
        }
        ReceiveMessages();
        if (m_sessionTerminated) {
            DisplayError("The game session has been terminated.", 0);
            return false;
        }
        if (m_removedByHost) {
            DisplayError("You have been removed from the game by the host.", 0);
            return false;
        }
        if (m_gameClosed) {
            DisplayError("This game is closed.", 0);
            return false;
        }
        if (m_gameFull) {
            DisplayError("This game is already full.", 0);
            return false;
        }
        if (m_versionMismatch) {
            DisplayError(
                "This version is not the same as the host computer's version of the game.",
                0
            );
            return false;
        }
    }
    return true;
}

RVA(0x000bcc10, 0x8e)
b32 CMulti::CalcGameSettings() {
    if (m_customLevelVerificationPending) {
        return true;
    }

    u32 ping = GetMaxAckLatency();
    u32 tuned = ping / 30 + 2;
    i32 cmdDelay = max(3u, tuned);

    i32 playerCount = m_mgr->GetNumPlayersPlaying(false);

    i32 extra = playerCount > 2 ? 2 : 1;
    cmdDelay += extra;
    m_cmdDelay = cmdDelay;

    i32 resend;
    if (cmdDelay <= 5) {
        resend = 10;
    } else if (cmdDelay <= 8) {
        resend = 20;
    } else {
        resend = 30;
    }
    m_resendDelay = resend;
    return SendGameSettings(NULL);
}

RVA(0x000bccd0, 0x141)
b32 CMulti::SendGameSettings(CPlayer* recipient) {
    CNetGameSettingsPacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_flags |= NET_PACKET_APPLICATION;
    packet.m_messageId = NETMSG_GAME_SETTINGS;
    packet.m_usesCustomLevel = m_usesCustomLevel;
    // Retail bug: both names are used as the format. With a percent sign in it the name of a
    // custom level reaches the others changed, and the level is not found there.
    wsprintfA(packet.m_builtInLevelName, GetLevelName());
    wsprintfA(packet.m_customLevelName, GetCustomLevelName());
    packet.m_cmdDelay = m_cmdDelay;
    packet.m_resendDelay = m_resendDelay;
    packet.m_dynCmdDelay = m_dynCmdDelay;
    packet.m_rngSeed = m_rngSeed;

    if (recipient != NULL) {
        SendDataToPlayer(recipient, &packet, sizeof(packet), DPSEND_GUARANTEED);
    } else {
        SendDataToOthers(&packet, sizeof(packet), DPSEND_GUARANTEED);
    }
    return true;
}

RVA(0x000bce80, 0x77)
b32 CMulti::ApplyGameSettings(CNetGameSettingsPacket* config) {
    if (config == NULL) {
        return false;
    }

    m_usesCustomLevel = config->m_usesCustomLevel;
    m_builtInLevelName = config->m_builtInLevelName;
    m_customLevelName = config->m_customLevelName;
    m_cmdDelay = config->m_cmdDelay;
    m_resendDelay = config->m_resendDelay;
    m_dynCmdDelay = config->m_dynCmdDelay;
    m_rngSeed = config->m_rngSeed;
    return true;
}

RVA(0x000bcf20, 0xaf)
b32 CMulti::ResetPlayerCommands(i32 playerId) {
    if (m_gameStarted == false) {
        return false;
    }

    CMultiPlayer* slot = m_multiMgr->FindPlayerById(playerId);
    if (slot == NULL) {
        return false;
    }
    if (slot->IsDropping()) {
        return false;
    }

    slot->Drop();
    i32 seq = (slot->GetReadyNetFrame() + 1) * m_cmdDelay;
    i32 end = seq + m_cmdDelay * 3;
    for (; seq < end; seq++) {
        m_mgr->GetCommandMgr()->RemoveCommand(slot->GetPlayer()->GetPlayerIndex(), seq);
        slot->RemoveNetFrame(seq / m_cmdDelay);
    }
    slot->ClearAdvance(slot->ReadyAdvance());
    slot->ClearAdvance(slot->AckAdvance());
    return true;
}

RVA(0x000bd000, 0x19)
void CMulti::ReportMaxAckLatency() {
    u32 latency = GetMaxAckLatency();
    SendDataToOthers(NETMSG_ACK_LATENCY_REPORT, latency, 0);
}

RVA(0x000bd030, 0x5d)
u32 CMulti::GetMaxAckLatency() {
    u32 max = 0;

    if (m_isHost) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            max = max(m_playerLatencyMs[i], max);
        }
    } else {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            if (m_mgr->GetPlayer(i).IsHumanControlled() && m_mgr->GetPlayer(i).IsActive()) {
                max = max(m_mgr->GetPlayer(i).m_latency.m_averageRoundTripMs, max);
            }
        }
    }
    return max;
}

RVA(0x000bd0b0, 0x9a)
void CMulti::HandleVersionCheck(CNetVersionPacket* packet) {
    if (packet == NULL) {
        return;
    }

    b32 mismatch = false;
    if (g_rezSync != packet->m_rezSync) {
        mismatch = true;
    }
    if (g_gameVersion != packet->m_gameVersion) {
        mismatch = true;
    }

    if (mismatch) {
        b32 gameWasStarted = m_gameStarted;
        m_versionMismatch = true;
        if (gameWasStarted) {
            DisplayError(
                "This version is not the same as the host computer's version of the game.",
                0
            );
            HWND hwnd = m_mgr->GetGameWindow()->GetHwnd();
            PostMessageA(hwnd, WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
        }
    }
    if (mismatch) {
        SendToOthers(NETMSG_VERSION_MISMATCH, DPSEND_GUARANTEED);
        Sleep(250);
    }
}

RVA(0x000bd180, 0x66)
void CMulti::SendVersionInfo(CPlayer* recipient) {
    CNetVersionPacket packet;
    memset(&packet, 0, sizeof(packet));

    packet.m_flags |= NET_PACKET_APPLICATION;
    packet.m_cfgWord = g_cfgWord;
    packet.m_gameVersion = g_gameVersion;
    packet.m_buteChecksum = g_ButeMgr.GetChecksum();
    packet.m_rezSync = g_rezSync;
    packet.m_messageId = NETMSG_VERSION_INFO;

    SendDataToPlayer(recipient, &packet, sizeof(packet), DPSEND_GUARANTEED);
}

RVA(0x000bd210, 0x14d)
b32 CMulti::OnChar(i32 charCode, long keyData) {
    if (m_chatBox && m_chatBox->IsInputActive()) {
        if (m_gameStarted) {
            if (m_mgr->GetChatMgr()->OnChar(charCode, keyData)) {
                CString line = m_mgr->GetChatMgr()->GetCurInput();
                i32 n = line.GetLength();
                if (n > 9) {
                    CString text = line.Right(n - 9);
                    char buf[256];
                    strcpy(buf, text);
                    SendChatMessage(buf, true, true, NULL);
                    m_mgr->GetChatMgr()->m_inputText.Empty();
                }
            }
        }
        return true;
    }
    return CPlay::OnChar(charCode, keyData);
}

RVA(0x000bd3c0, 0x9)
void CMulti::UpdateUserInput() {
    m_mgr->UpdatePlayerControls();
}

RVA(0x000bd3e0, 0x34)
void CMulti::OpenLogFile(char* path) {
    g_gruntzLogFile.Open(path, CFile::modeCreate, NULL);
    g_gruntzLogFile.Close();
    g_gruntzLogFile.Open(path, CFile::modeWrite, NULL);
}

RVA(0x000bd430, 0xa)
void CMulti::CloseLogFile() {
    g_gruntzLogFile.Close();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd450, 0x16)
void CMulti::OpenGruntzLog() {
    CloseLogFile();
    OpenLogFile("c:\\gruntz.log");
}

// @identity-TODO: our name, for its place among the functions of the log file. Nothing calls
// it in any build, and the jump table says that the original name is another one.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd480, 0x3)
b32 CMulti::IsLoggingEnabled() {
    return false;
}

RVA(0x000bd4a0, 0x3)
void CMulti::WriteTag(const char*) {}

// @identity-TODO: our names, here and below, for the place behind the functions of the log
// file. Both are empty and nothing calls them in any build. The jump table excludes the names;
// members of CMulti with a variable argument list would look the same.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd4c0, 0x1)
void FileLogNoOp() {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd4e0, 0x1)
void FileLogNoOpNext() {}
