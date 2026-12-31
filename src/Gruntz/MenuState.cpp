#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MenuState.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerList.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/Fader.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameMode.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GameStats.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelPreview.h>
#include <Gruntz/MainMenuBuilder.h>
#include <Gruntz/MenuTree.h>
#include <Gruntz/MenuVersion.h>
#include <Gruntz/Play.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundCueRegistryInline.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/StartUpPrompt.h>
#include <Gruntz/State.h>
#include <Gruntz/String.h>
#include <Gruntz/WwdGameReg.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap32/EngStr.h>

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

DATA(0x00245574)
CInputDeviceGroup* g_joystickDevices = NULL;
DATA(0x00251608)
i32 g_versionMajor = 0;
DATA(0x0025160c)
i32 g_versionMid = 0;
DATA(0x00251610)
i32 g_versionMinor = 0;

RVA(0x0008ce60, 0x55)
CMenuState::~CMenuState() {
    ReleaseResources();
}

RVA(0x0009fe50, 0x343)
b32 CMenuState::LoadGameAssetNamespaces(
    CGruntzMgr* gameManager,
    i32 levelIndex,
    i32 previousStateId
) {
    if (previousStateId == IDX(GAMESTATE_NONE)) {
        return false;
    }

    if (!CState::LoadGameAssetNamespaces(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    m_mgr->EnsureStandardVideoMode(false);
    m_stateResources = ResourceArchive()->GetDirFromPath("STATEZ_MENU");
    if (m_stateResources == NULL) {
        return false;
    }

    if (!World()->GetImageRegistry()->HasWithPrefix("MENU")) {
        CRezDir* imageResources = StateResources()->GetDirFromPath("IMAGEZ");
        if (imageResources == NULL) {
            return false;
        }
        g_resourceInstallActive = true;
        World()->GetImageRegistry()->LoadImageSetsFromTree(imageResources, "MENU", "_");
        g_resourceInstallActive = false;
    }

    if (!World()->SoundRegistry()->HasWithPrefix("MENU")) {
        CRezDir* soundResources = StateResources()->GetDirFromPath("SOUNDZ");
        if (soundResources == NULL) {
            return false;
        }
        World()->SoundRegistry()->LoadFromTree(soundResources, "MENU", "_");
    }

    if (!World()->GetDisplayBuffers()->HasOverlay()) {
        if (!World()->GetDisplayBuffers()->CreateOverlay(
                false,
                IDX(RENDER_BUFFER_SYSTEM_MEMORY | RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW)
            )) {
            return false;
        }
    }

    RECT menuBounds;
    SET_RECT_COMPONENTS(menuBounds, 0, 8, 639, 479);
    m_menuTree = new CMenuTree;
    if (!m_menuTree->Configure(
            World(),
            GetGameManager()->GetGameWindow()->GetHwnd(),
            &menuBounds,
            20,
            10,
            MENU_TREE_WRAP
        )) {
        return false;
    }

    m_menuTree->ConfigureCursorAnimations("MENU_CURSOR", 100, 32);
    m_menuTree->SetSoundKeys("MENU_SELECT", "MENU_ACTIVATE");

    if (World()->SoundRegistry()->FindCue("MENU_ACTIVATE")) {
        SoundCue* activationCue = World()->SoundRegistry()->FindCue("MENU_ACTIVATE");
        m_activateCueDurationMs = activationCue->GetSound()->GetDurationMs();
    } else {
        m_activateCueDurationMs = 0;
    }

    if (!BuildMainMenuTree(m_menuTree, previousStateId)) {
        return false;
    }

    m_menuMusicCue = g_gameReg->World()->SoundRegistry()->FindCue("MENU_MENU");
    return true;
}

RVA(0x000a02c0, 0x7d)
void CMenuState::ReleaseResources() {
    m_world->GetImageRegistry()->RemoveWithPrefix("MENU", "_");
    m_world->SoundRegistry()->RemoveWithPrefix("MENU", "_");
    if (m_world) {
        SoundCueRegistry* soundRegistry = m_world->SoundRegistry();
        if (soundRegistry->GetSoundStream()) {
            soundRegistry->GetSoundStream()->StopAllStreams();
        }
        m_world->m_transientDrawList->Clear();
    }

    if (m_menuTree) {
        delete m_menuTree;
        m_menuTree = NULL;
    }
    CState::ReleaseResources();
}

RVA(0x000a03f0, 0x14b)
b32 CMenuState::EnterState(GameStateId previousState) {
    char stateName[32];
    char titleName[32];

    if (previousState != GAMESTATE_ATTRACT) {
        i32 titleNumber = g_gameReg->m_numRuns % g_attractStateCount + 1;
        sprintf(stateName, "STATEZ_ATTRACT");
        sprintf(titleName, "TITLE%d", titleNumber);

        CRezDir* menuResources = StateResources();
        m_stateResources = ResourceArchive()->GetDirFromPath(stateName);
        if (m_stateResources == NULL) {
            return false;
        }
        if (!LoadTitlePage(titleName, 0, 0, 1, 0, false)) {
            m_stateResources = menuResources;
            return false;
        }
        m_stateResources = menuResources;

        CDDSurface* backSurface = World()->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
        backSurface->ShadeRect(g_buteMgr.GetInt("Menu", "BrightnessPercent", 50), NULL);
        World()->GetDisplayBuffers()->CopyBackToOverlay();
    } else {
        World()->GetDisplayBuffers()->CopyFrontToOverlay();
        CDDSurface* overlaySurface = World()->GetDisplayBuffers()->GetOverlayBuffer()->GetSurface();
        overlaySurface->ShadeRect(g_buteMgr.GetInt("Menu", "BrightnessPercent", 50), NULL);
        World()->GetDisplayBuffers()->CopyOverlayToBack();
    }

    FadeSineToBuffer(80, 1000, 0, true);

    while (ShowCursor(true) < 0) {
    }
    StartMusic();
    return true;
}

RVA(0x000a05a0, 0x74)
void CMenuState::StartMusic() {
    if (m_menuMusicCue == NULL) {
        return;
    }
    if (!g_gameReg->IsSoundEnabled()) {
        return;
    }
    b32 soundEnabled = g_soundEnabled;
    if (!soundEnabled) {
        g_soundEnabled = true;
    }
    PlaySoundCueIfElapsed(m_menuMusicCue, g_gameReg->GetSoundVolume(), 0, 0, true);
    if (!soundEnabled) {
        g_soundEnabled = soundEnabled;
    }
}

RVA(0x000a0640, 0x6a)
void CMenuState::StopMusicChain() {
    if (m_menuMusicCue && m_menuMusicCue->IsPlaying()) {
        m_menuMusicCue->GetSound()->RampVolumeTo(0, 500, true);
        while (m_menuMusicCue->IsPlaying()) {
            m_world->SoundRegistry()->TickVolumeRamps();
        }
    }
}

RVA(0x000a06d0, 0x5f)
b32 CMenuState::LeaveState(GameStateId nextState) {
    m_world->GetDisplayBuffers()->CopyOverlayToBack();
    m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Flip(NULL);
    u32 start = timeGetTime();
    StopMusicChain();
    while (timeGetTime() < start + m_activateCueDurationMs) {
    }
    return true;
}

static inline b32 IsPressed(CInputDeviceGroup* devices, u32 buttons) {
    for (i32 i = 0; i < devices->GetCount(); i++) {
        if (devices->GetAt(i)->GetPressedButtons() & buttons) {
            return true;
        }
    }
    return false;
}

inline void CMenuState::HandleControllerInput() {
    if (IsPressed(g_joystickDevices, IDX(INPUT_DOWN))) {
        m_menuTree->MoveFocusDown();
    } else if (IsPressed(g_joystickDevices, IDX(INPUT_UP))) {
        m_menuTree->MoveFocusUp();
    } else if (IsPressed(g_joystickDevices, IDX(INPUT_RIGHT))) {
        m_menuTree->MoveFocusRight();
    } else if (IsPressed(g_joystickDevices, IDX(INPUT_LEFT))) {
        m_menuTree->MoveFocusLeft();
    } else if (IsPressed(g_joystickDevices, IDX(INPUT_BUTTON0 | INPUT_BUTTON1))) {
        m_menuTree->ActivateFocusedItem();
    } else if (IsPressed(g_joystickDevices, IDX(INPUT_BUTTON8))) {
        if (!m_menuTree->ReturnToParentPage()) {
            PostMessageA(
                GetGameManager()->GetGameWindow()->GetHwnd(),
                WM_COMMAND,
                IDX(CMD_NEXT_STATE),
                0
            );
        }
    }
}

RVA(0x000a0750, 0x1d0)
b32 CMenuState::Render() {
    CInputDeviceGroup* devices = g_joystickDevices;
    for (i32 i = 0; i < devices->GetCount(); i++) {
        devices->GetAt(i)->Poll();
    }
    HandleControllerInput();

    m_menuTree->Update(g_frameDelta);
    m_menuTree->DrawActivePage();
    BuildVersionString(g_versionRect);
    m_menuTree->PresentFrame();
    return true;
}

RVA(0x000a09a0, 0x6a)
b32 CMenuState::RestoreGraphics() {
    if (!CState::RestoreGraphics()) {
        return false;
    }
    CRezDir* imageResources = StateResources()->GetDirFromPath("IMAGEZ");
    if (imageResources == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imageResources, "MENU", "_") == -1) {
        return false;
    }
    if (!RestoreDisplay()) {
        return false;
    }
    while (ShowCursor(true) < 0) {
    }
    return true;
}

RVA(0x000a0a30, 0x110)
b32 CMenuState::RestoreDisplay() {
    char stateName[32];
    char titleName[32];

    if (!IsActive()) {
        return false;
    }

    World()->GetDisplayBuffers()->GetBackBuffer()->GetSurface()->Fill(0);

    i32 titleNumber = g_gameReg->m_numRuns % g_attractStateCount + 1;
    sprintf(stateName, "STATEZ_ATTRACT");
    sprintf(titleName, "TITLE%d", titleNumber);

    CRezDir* menuResources = StateResources();
    m_stateResources = ResourceArchive()->GetDirFromPath(stateName);
    if (m_stateResources == NULL) {
        return false;
    }
    if (!LoadTitlePage(titleName, 0, 0, 1, 0, false)) {
        m_stateResources = menuResources;
        return false;
    }
    m_stateResources = menuResources;

    CDDSurface* backSurface = World()->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
    backSurface->ShadeRect(g_buteMgr.GetInt("Menu", "BrightnessPercent", 50), NULL);
    World()->GetDisplayBuffers()->CopyBackToOverlay();

    FadeSineToBuffer(80, 1000, 0, true);

    while (ShowCursor(true) < 0) {
    }
    return true;
}

RVA(0x000a0b90, 0xc7)
b32 CMenuState::OnKeyDown(i32 virtualKey, i32 keyData) {
    if (virtualKey == VK_DOWN) {
        m_menuTree->MoveFocusDownFollowingLinks();
    } else if (virtualKey == VK_UP) {
        m_menuTree->MoveFocusUpFollowingLinks();
    } else if (virtualKey == VK_RIGHT) {
        m_menuTree->MoveFocusRightFollowingLinks();
    } else if (virtualKey == VK_LEFT) {
        m_menuTree->MoveFocusLeftFollowingLinks();
    } else if (virtualKey == VK_RETURN || virtualKey == VK_SPACE) {
        m_menuTree->ActivateFocusedItem();
    } else if (virtualKey == VK_ESCAPE) {
        if (!m_menuTree->ReturnToParentPage()) {
            m_activateCueDurationMs = 0;
            PostMessageA(
                GetGameManager()->GetGameWindow()->GetHwnd(),
                WM_COMMAND,
                IDX(CMD_ATTRACT),
                0
            );
        }
    }
    return true;
}

RVA(0x000a0ca0, 0x21)
b32 CMenuState::OnLButtonDown(i32 keyFlags, i32 x, i32 y) {
    if (m_menuTree) {
        m_menuTree->ClickAt(x, y);
    }
    return true;
}

RVA(0x000a0ce0, 0x21)
b32 CMenuState::OnLButtonDblClk(i32 keyFlags, i32 x, i32 y) {
    if (m_menuTree) {
        m_menuTree->ClickAt(x, y);
    }
    return true;
}

RVA(0x000a0d20, 0x8)
b32 CMenuState::OnMouseMove(i32 keyFlags, i32 x, i32 y) {
    return true;
}

RVA(0x000a0d40, 0x24)
b32 CMenuState::OnPaint() {
    if (!IsActive()) {
        return false;
    }
    if (!CState::OnPaint()) {
        return false;
    }
    return RestoreDisplay();
}

RVA(0x000a0d80, 0xd7)
void CMenuState::BuildVersionString(CRect bounds) {
    CString text;
    if (g_versionMid == 0) {
        text.Format("Gruntz v%d.%d", g_versionMajor, g_versionMinor);
    } else {
        text.Format("Gruntz v%d.%d%d", g_versionMajor, g_versionMid, g_versionMinor);
    }
    if (g_cdPromptResult) {
        text += " (SPAWN MODE)";
    }
    DrawTextToOverlaySurface(m_world, &text, &bounds, 100, true, 255, 255, 0, false);
}
