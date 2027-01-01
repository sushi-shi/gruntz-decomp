#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LevelPreview.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PreviewState.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundMgrInline.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/State.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap32/GameApp.h>
#include <Wap32/Wap32.h>

#include <ddraw.h>
#include <stdio.h>

GZ_ENUM_CONST_BEGIN(PreviewTiming)
    PREVIEW_DISPLAY_MS = 60000
GZ_ENUM_CONST_END(PreviewTiming)

DATA(0x0024c69c)
b32 g_previewCancelQuits;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de030, 0xc2)
b32 CPreviewState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    if (!CState::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_PREVIEW");
    if (m_stateResources == NULL) {
        return false;
    }
    if (!g_disableAudio && !g_disableSound) {
        CRezDir* soundResources = StateResources()->GetDir("SOUNDZ");
        if (soundResources != NULL) {
            m_world->SoundRegistry()->LoadFromTree(soundResources, "PREVIEW", "_");
        }
    }
    m_currentPreviewName = "PREVIEW0";
    m_nextPreviewIndex = 0;
    m_mgr->GetGameWindow()->DiscardMessages(WM_KEYDOWN, 64);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de140, 0x33)
void CPreviewState::Term() {
    CSoundMgr* soundRegistry = m_world->SoundRegistry();
    if (soundRegistry->GetSoundStream() != NULL) {
        soundRegistry->GetSoundStream()->StopAllStreams();
    }
    m_world->SoundRegistry()->RemoveWithPrefix("PREVIEW", "_");
    CState::Term();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de190, 0x35)
b32 CPreviewState::OnEnter(i32 unused) {
    while (ShowCursor(false) >= 0) {
    }
    ShowNextPreviewScreen();
    m_previewCountdownMs = PREVIEW_DISPLAY_MS;
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de1e0, 0x8)
b32 CPreviewState::OnExit(i32 unused) {
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de200, 0x85)
b32 CPreviewState::OnUpdate() {
    IDirectDrawSurface* frontSurface =
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frontSurface == NULL || frontSurface->IsLost() != DD_OK) {
        if (!OnRestore()) {
            m_mgr->ReportError(IDX(IDS_RESTORE_GAME), 4000);
            return false;
        }
    }
    m_world->SoundRegistry()->TickVolumeRamps();
    if (static_cast<u32>(g_gameAppFrameDeltaMs) >= m_previewCountdownMs) {
        m_previewCountdownMs = 0;
    } else {
        m_previewCountdownMs -= g_gameAppFrameDeltaMs;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de2c0, 0x5c)
b32 CPreviewState::OnRestore() {
    if (!m_world->GetDisplayBuffers()->RestoreLostSurfaces()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    b32 presented = LoadScreen(m_currentPreviewName, 0, 0, 0, 0, true);
    FadeSineToBuffer(80, 1000, 0, true);
    return presented;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de340, 0x56)
b32 CPreviewState::OnRebuild() {
    if (!IsValid()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    b32 presented = LoadScreen(m_currentPreviewName, 0, 0, 0, 0, true);
    FadeSineToBuffer(80, 1000, 0, true);
    return presented;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de3c0, 0x2d)
b32 CPreviewState::OnKeyDown(i32 virtualKey, long unused) {
    if (virtualKey == VK_ESCAPE) {
        Cancel();
    }
    if (virtualKey == VK_SPACE || virtualKey == VK_RETURN) {
        ShowNextPreviewScreen();
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000de400, 0xd)
b32 CPreviewState::OnLButtonDown(u16, i32, i32) {
    ShowNextPreviewScreen();
    return true;
}

RVA(0x000de420, 0x115)
void CPreviewState::ShowNextPreviewScreen() {
    char resourceKey[64];
    sprintf(resourceKey, "PREVIEW%i", m_nextPreviewIndex++);
    m_currentPreviewName = resourceKey;
    sprintf(resourceKey, "\\SCREENZ\\%s", static_cast<const char*>(m_currentPreviewName));
    StateResources()->GetRezFromPath(resourceKey, IMGTAG_XCP);
    b32 failed = false;
    if (!LoadScreen(m_currentPreviewName, 0, 0, 0, 0, true)) {
        failed = true;
    } else {
        PlayRegistryCueIfElapsed(m_world->SoundRegistry(), "GAME_TELEPORTEROPEN");
        FadeSineToBuffer(80, 1000, 0, true);
    }
    m_previewCountdownMs = PREVIEW_DISPLAY_MS;
    if (failed) {
        Cancel();
    }
}

RVA(0x000de590, 0x2e)
void CPreviewState::Cancel() {
    if (g_previewCancelQuits) {
        m_mgr->DelayedQuit();
        return;
    }
    PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_ATTRACT), 0);
}
