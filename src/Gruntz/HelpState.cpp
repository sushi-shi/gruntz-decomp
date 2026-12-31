#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/HelpState.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Enums.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/SoundCueRegistryInline.h>
#include <RezMgr/rezmgr.h>

#include <ddraw.h>

RVA(0x00095090, 0x6e)
b32 CHelpState::LoadGameAssetNamespaces(
    CGruntzMgr* gameManager,
    i32 levelIndex,
    i32 previousStateId
) {
    if (!CState::LoadGameAssetNamespaces(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_HELP");
    if (!m_stateResources) {
        return false;
    }
    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 64);
    return true;
}

RVA(0x00095120, 0x5)
void CHelpState::ReleaseResources() {
    CState::ReleaseResources();
}

RVA(0x00095140, 0x6e)
b32 CHelpState::EnterState(GameStateId previousState) {
    m_mgr->EnsureStandardVideoMode(false);

    if (!m_world->GetDisplayBuffers()->HasOverlay()
        && !m_world->GetDisplayBuffers()->CreateOverlay(
            false,
            IDX(RENDER_BUFFER_SYSTEM_MEMORY | RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW)
        )) {
        return false;
    }
    if (!LoadTitlePage("HELP", 0, 0, 0, 0, true)) {
        return false;
    }
    FadeSineToBuffer(80, 1000, 0, true);
    return true;
}

RVA(0x000951d0, 0x8)
b32 CHelpState::LeaveState(GameStateId nextState) {
    return true;
}

RVA(0x000951f0, 0xeb)
b32 CHelpState::Render() {
    IDirectDrawSurface* frontSurface =
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frontSurface == NULL || frontSurface->IsLost() != DD_OK) {
        if (!RestoreGraphics()) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 1093);
            return false;
        }
    }

    m_world->SoundRegistry()->TickVolumeRamps();

    CInputDeviceGroup* devices = g_joystickDevices;
    i32 i;
    for (i = 0; i < devices->m_count; i++) {
        devices->m_items[i]->Poll();
    }

    i32 n = g_joystickDevices->GetCount();
    for (i = 0; i < n; i++) {
        if (g_joystickDevices->GetAt(i)->GetPressedButtons() & IDX(INPUT_BUTTON_MASK)) {
            PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_NEXT_STATE), 0);
            m_mgr->m_owner->SetRunning(false);
            return true;
        }
    }
    return true;
}

RVA(0x00095320, 0x56)
b32 CHelpState::RestoreGraphics() {
    if (m_world->GetDisplayBuffers()->RestoreLostSurfaces() == 0) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    b32 presented = LoadAndPresentTitlePage("HELP", 0, 0, 1, 0);
    while (ShowCursor(false) >= 0) {
    }
    return presented;
}

RVA(0x000953a0, 0x3c)
b32 CHelpState::RestoreDisplay() {
    if (!IsActive()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    return LoadAndPresentTitlePage("HELP", 0, 0, 1, 0);
}

RVA(0x000953f0, 0x37)
b32 CHelpState::OnKeyDown(i32 virtualKey, i32 keyData) {
    if (virtualKey == VK_ESCAPE || virtualKey == VK_SPACE || virtualKey == VK_RETURN) {
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_NEXT_STATE), 0);
    }
    return true;
}

RVA(0x00095440, 0x24)
b32 CHelpState::OnLButtonDown(i32 keyFlags, i32 x, i32 y) {
    PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_NEXT_STATE), 0);
    return true;
}
