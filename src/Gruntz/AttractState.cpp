#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/Attract.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundCueRegistryInline.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/String.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>

#include <ddraw.h>
#include <stddef.h>

RVA(0x00013fb0, 0xd5)
b32 CAttract::LoadGameAssetNamespaces(
    CGruntzMgr* gameManager,
    i32 levelIndex,
    i32 previousStateId
) {
    if (!CState::LoadGameAssetNamespaces(gameManager, levelIndex, previousStateId)) {
        return false;
    }

    while (ShowCursor(false) >= 0) {
    }

    GetGameManager()->EnsureStandardVideoMode(false);

    CRezDir* stateResources = ResourceArchive()->GetDirFromPath("STATEZ_ATTRACT");
    m_stateResources = stateResources;
    if (stateResources == NULL) {
        return false;
    }

    CRezDir* soundResources = stateResources->GetDir("SOUNDZ");
    if (soundResources == NULL) {
        return false;
    }

    World()->SoundRegistry()->LoadFromTree(soundResources, "ATTRACT", "_");

    while (ShowCursor(false) >= 0) {
    }

    if (static_cast<GameStateId>(previousStateId) == GAMESTATE_PLAY) {
        m_titleCueEnabled = false;
        m_titleCue = NULL;
    } else {
        m_titleCueEnabled = true;
        m_titleCue = NULL;
    }
    return true;
}

RVA(0x000140d0, 0x33)
void CAttract::ReleaseResources() {
    SoundCueRegistry* reg = World()->SoundRegistry();
    if (reg->GetSoundStream()) {
        reg->GetSoundStream()->StopAllStreams();
    }
    World()->SoundRegistry()->RemoveWithPrefix("ATTRACT", "_");

    CState::ReleaseResources();
}

RVA(0x00014120, 0x1a9)
b32 CAttract::EnterState(GameStateId previousState) {
    while (ShowCursor(false) >= 0) {
    }
    i32 titleNumber = g_gameReg->m_numRuns % g_attractStateCount + 1;
    CString titleName;
    titleName.Format("TITLE%d", titleNumber);
    LoadAndPresentTitlePage(titleName, 0, 0, 1, 0);
    CDisplayBuffers* buffers = World()->GetDisplayBuffers();
    buffers->CopyFrontToSurface(buffers->GetBackBuffer());

    i32 r = GetRandomNumber();
    const char* cueSuffix = (r % 2) ? "2" : "";

    char cueName[64];
    wsprintfA(cueName, "ATTRACT_TITLE%s", cueSuffix);

    SoundCue* cue = World()->SoundRegistry()->FindCue(cueName);
    m_titleCue = cue;
    if (cue != NULL && m_titleCueEnabled != false) {
        if (g_soundEnabled) {
            m_titleCue->GetSound()->ApplyAndPlay(100, 0, 0, false);
        }
        m_titleCountdownMs = m_titleCue->GetSound()->GetDurationMs() + 10000;
    } else {
        m_titleCountdownMs = 8000;
    }

    CInputDeviceGroup* devices = g_joystickDevices;
    for (i32 i = 0; i < devices->m_count; i++) {
        devices->m_items[i]->ResetState();
    }
    return true;
}

RVA(0x00014340, 0x71)
b32 CAttract::LeaveState(GameStateId nextState) {
    if (m_titleCue != NULL && m_titleCue->IsPlaying()) {
        m_titleCue->GetSound()->RampVolumeTo(0, 500, true);
        while (m_titleCue->IsPlaying()) {
            World()->SoundRegistry()->TickVolumeRamps();
        }
    }
    return true;
}

RVA(0x000143e0, 0xfb)
b32 CAttract::Render() {
    IDirectDrawSurface* frontSurface =
        World()->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frontSurface == NULL || frontSurface->IsLost() != DD_OK) {
        if (!RestoreGraphics()) {
            GetGameManager()->ReportError(IDX(IDS_RESTORE_GAME), 1000);
            return false;
        }
    }

    World()->SoundRegistry()->TickVolumeRamps();

    CountDown(m_titleCountdownMs, g_frameDelta);

    CInputDeviceGroup* devices = g_joystickDevices;
    i32 i;
    for (i = 0; i < devices->m_count; i++) {
        devices->m_items[i]->Poll();
    }

    i32 n = g_joystickDevices->GetCount();
    for (i = 0; i < n; i++) {
        if (g_joystickDevices->GetAt(i)->GetPressedButtons() & IDX(INPUT_BUTTON8)) {
            PostMessageA(
                GetGameManager()->GetGameWindow()->GetHwnd(),
                WM_COMMAND,
                IDX(CMD_MAIN_MENU),
                0
            );
            return true;
        }
    }
    return true;
}

RVA(0x00014520, 0xc3)
b32 CAttract::RestoreGraphics() {
    if (World()->GetDisplayBuffers()->RestoreLostSurfaces() == 0) {
        return false;
    }

    while (ShowCursor(false) >= 0) {
    }
    i32 titleNumber = g_gameReg->m_numRuns % g_attractStateCount + 1;
    CString titleName;
    titleName.Format("TITLE%d", titleNumber);
    return LoadAndPresentTitlePage(titleName, 0, 0, 1, 0);
}

RVA(0x00014630, 0xbd)
b32 CAttract::RestoreDisplay() {
    if (!IsActive()) {
        return false;
    }

    while (ShowCursor(false) >= 0) {
    }
    i32 titleNumber = g_gameReg->m_numRuns % g_attractStateCount + 1;
    CString titleName;
    titleName.Format("TITLE%d", titleNumber);
    return LoadAndPresentTitlePage(titleName, 0, 0, 1, 0);
}

RVA(0x00014720, 0x37)
b32 CAttract::OnKeyDown(i32 virtualKey, i32 keyData) {
    if (virtualKey == VK_SPACE || virtualKey == VK_RETURN || virtualKey == VK_ESCAPE) {
        PostMessageA(
            GetGameManager()->GetGameWindow()->GetHwnd(),
            WM_COMMAND,
            IDX(CMD_MAIN_MENU),
            0
        );
    }
    return true;
}

RVA(0x00014770, 0x24)
b32 CAttract::OnLButtonDown(i32 keyFlags, i32 x, i32 y) {
    PostMessageA(GetGameManager()->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    return true;
}

RVA(0x000147b0, 0x6a)
b32 CAttract::OnPaint() {
    if (!IsActive()) {
        return false;
    }
    if (!World()) {
        return false;
    }
    if (!CState::OnPaint()) {
        return false;
    }

    while (ShowCursor(false) >= 0) {
    }
    m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Flip(NULL);
    m_world->GetDisplayBuffers()->CopyFrontToSurface(m_world->GetDisplayBuffers()->GetBackBuffer());
    return true;
}
