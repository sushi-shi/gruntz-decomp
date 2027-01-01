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
#include <DinMgr2/DirectInputMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/Fader.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/LevelPreview.h>
#include <Gruntz/MainMenuBuilder.h>
#include <Gruntz/MenuTree.h>
#include <Gruntz/Play.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundMgrInline.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/StartUpPrompt.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/String.h>
#include <Gruntz/WinMain.h>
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

RVA_DYNINIT(0x0009fb20, 0x5, N)
RVA_DYNINIT(0x0009fb40, 0x1a, N)
RVA_DYNINIT(0x0009fb70, 0x5, NE)
RVA_DYNINIT(0x0009fb90, 0x1a, NE)
RVA_DYNINIT(0x0009fbc0, 0x5, E)
RVA_DYNINIT(0x0009fbe0, 0x1f, E)
RVA_DYNINIT(0x0009fc10, 0x5, SE)
RVA_DYNINIT(0x0009fc30, 0x1a, SE)
RVA_DYNINIT(0x0009fc60, 0x5, S)
RVA_DYNINIT(0x0009fc80, 0x1f, S)
RVA_DYNINIT(0x0009fcb0, 0x5, SW)
RVA_DYNINIT(0x0009fcd0, 0x1f, SW)
RVA_DYNINIT(0x0009fd00, 0x5, W)
RVA_DYNINIT(0x0009fd20, 0x1f, W)
RVA_DYNINIT(0x0009fd50, 0x5, NW)
RVA_DYNINIT(0x0009fd70, 0x17, NW)
RVA_DYNINIT(0x0009fda0, 0x5, None)
RVA_DYNINIT(0x0009fdc0, 0x1a, None)
RVA_DYNINIT(0x0009fdf0, 0x5, g_versionRect)
RVA_DYNINIT(0x0009fe10, 0x29, g_versionRect)
DATA(0x00245cc8)
CRect g_versionRect(5, 453, 635, 478);

RVA(0x0009fe50, 0x343)
b32 CMenuState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    if (previousStateId == IDX(GAMESTATE_NONE)) {
        return false;
    }

    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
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
        CSound* activationCue = World()->SoundRegistry()->FindCue("MENU_ACTIVATE");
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
void CMenuState::Term() {
    m_world->GetImageRegistry()->RemoveWithPrefix("MENU", "_");
    m_world->SoundRegistry()->RemoveWithPrefix("MENU", "_");
    if (m_world) {
        CSoundMgr* soundRegistry = m_world->SoundRegistry();
        if (soundRegistry->GetSoundStream()) {
            soundRegistry->GetSoundStream()->StopAllStreams();
        }
        m_world->m_transientDrawList->Clear();
    }

    if (m_menuTree) {
        delete m_menuTree;
        m_menuTree = NULL;
    }
    CState::Term();
}

RVA(0x000a03f0, 0x14b)
b32 CMenuState::OnEnter(i32 previousState) {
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
        if (!LoadScreen(titleName, 0, 0, 1, 0, false)) {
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
b32 CMenuState::OnExit(i32 nextState) {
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
b32 CMenuState::OnUpdate() {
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
b32 CMenuState::OnRestore() {
    if (!CState::OnRestore()) {
        return false;
    }
    CRezDir* imageResources = StateResources()->GetDirFromPath("IMAGEZ");
    if (imageResources == NULL) {
        return false;
    }
    if (m_world->GetImageRegistry()->ReloadImageSetsFromTree(imageResources, "MENU", "_") == -1) {
        return false;
    }
    if (!OnRebuild()) {
        return false;
    }
    while (ShowCursor(true) < 0) {
    }
    return true;
}

RVA(0x000a0a30, 0x110)
b32 CMenuState::OnRebuild() {
    char stateName[32];
    char titleName[32];

    if (!IsValid()) {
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
    if (!LoadScreen(titleName, 0, 0, 1, 0, false)) {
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
b32 CMenuState::OnKeyDown(i32 virtualKey, long keyData) {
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
b32 CMenuState::OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
    if (m_menuTree) {
        m_menuTree->ClickAt(x, y);
    }
    return true;
}

RVA(0x000a0ce0, 0x21)
b32 CMenuState::OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    if (m_menuTree) {
        m_menuTree->ClickAt(x, y);
    }
    return true;
}

RVA(0x000a0d20, 0x8)
b32 CMenuState::OnMouseMove(u16 keyFlags, i32 x, i32 y) {
    return true;
}

RVA(0x000a0d40, 0x24)
b32 CMenuState::OnPaint() {
    if (!IsValid()) {
        return false;
    }
    if (!CState::OnPaint()) {
        return false;
    }
    return OnRebuild();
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
