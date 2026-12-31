#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SplashState.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/GameMode.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundCueRegistryInline.h>
#include <Gruntz/State.h>
#include <Gruntz/View.h>
#include <RezMgr/rezmgr.h>
#include <Wap32/GameApp.h>

#include <ddraw.h>

RVA_DYNINIT(0x000f96f0, 0xa, s_titleName)
RVA_DYNINIT(0x000f9710, 0xa, s_titleName)
RVA_DYNINIT(0x000f9730, 0xe, s_titleName)
RVA_DYNINIT(0x000f9750, 0x1f, s_titleName)
DATA(0x0024e25c)
CString CSplashState::s_titleName;

RVA(0x000f9780, 0x8c)
b32 CSplashState::LoadGameAssetNamespaces(
    CGruntzMgr* gameManager,
    i32 levelIndex,
    i32 previousStateId
) {
    if (s_titleName.IsEmpty()) {
        return false;
    }

    if (!CState::LoadGameAssetNamespaces(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    SetCursor(NULL);
    m_mgr->EnsureStandardVideoMode(false);

    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_SPLASH");
    if (!m_stateResources) {
        return false;
    }

    CRezDir* soundResources = StateResources()->GetDir("SOUNDZ");
    if (soundResources) {
        m_world->SoundRegistry()->LoadFromTree(soundResources, "", "_");
    }
    return true;
}

RVA(0x000f9840, 0x29)
void CSplashState::ReleaseResources() {
    SoundCueRegistry* reg = m_world->SoundRegistry();
    if (reg->GetSoundStream() != NULL) {
        reg->GetSoundStream()->StopAllStreams();
    }
    m_world->SoundRegistry()->ClearCues();
    CState::ReleaseResources();
}

RVA(0x000f9880, 0x43)
b32 CSplashState::EnterState(GameStateId previousState) {
    while (ShowCursor(false) >= 0) {
    }
    LoadAndPresentTitlePage(s_titleName, 1, 1, 1, 0);
    m_splashCountdownMs = 60000;
    return true;
}

RVA(0x000f98f0, 0x16)
b32 CSplashState::LeaveState(GameStateId nextState) {
    m_world->GetDisplayBuffers()->ClearAllPages(0);
    return true;
}

inline b32 CSplashState::IsAdvanceRequested() {
    CInputDeviceGroup* devices = g_joystickDevices;
    i32 count = devices->m_count;
    for (i32 i = 0; i < count; i++) {
        if (devices->m_items[i]->GetPressedButtons() & IDX(INPUT_BUTTON0)) {
            return true;
        }
    }
    return false;
}

RVA(0x000f9920, 0x108)
b32 CSplashState::Render() {
    IDirectDrawSurface* frontSurface =
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frontSurface == NULL || frontSurface->IsLost() != DD_OK) {
        if (!RestoreGraphics()) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 1095);
            return false;
        }
    }

    m_world->SoundRegistry()->TickVolumeRamps();

    if (static_cast<u32>(g_gameAppFrameDeltaMs) >= m_splashCountdownMs) {
        m_splashCountdownMs = 0;
    } else {
        m_splashCountdownMs = m_splashCountdownMs - g_gameAppFrameDeltaMs;
    }

    CInputDeviceGroup* devices = g_joystickDevices;
    for (i32 i = 0; i < devices->m_count; i++) {
        devices->m_items[i]->Poll();
    }

    if (!IsAdvanceRequested() && m_splashCountdownMs != 0) {
        return true;
    }
    PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    m_mgr->m_owner->SetRunning(false);
    return true;
}

RVA(0x000f9a80, 0x44)
b32 CSplashState::RestoreGraphics() {
    if (m_world->GetDisplayBuffers()->RestoreLostSurfaces() == 0) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    return LoadAndPresentTitlePage(s_titleName, 0, 0, 1, 0);
}

RVA(0x000f9af0, 0x3e)
b32 CSplashState::RestoreDisplay() {
    if (!IsActive()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    return LoadAndPresentTitlePage(s_titleName, 0, 0, 1, 0);
}

RVA(0x000f9b40, 0x37)
b32 CSplashState::OnKeyDown(i32 virtualKey, i32 keyData) {
    if (virtualKey == VK_ESCAPE || virtualKey == VK_SPACE || virtualKey == VK_RETURN) {
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    }
    return true;
}

RVA(0x000f9b90, 0x24)
b32 CSplashState::OnLButtonDown(i32 keyFlags, i32 x, i32 y) {
    PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    return true;
}
