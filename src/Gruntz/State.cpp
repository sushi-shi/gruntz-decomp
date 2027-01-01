#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/State.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/Attract.h>
#include <Gruntz/Fader.h>
#include <Gruntz/FaderConfig.h>
#include <Gruntz/FaderKind.h>
#include <Gruntz/FaderMgr.h>
#include <Gruntz/FaderSettings.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelPreview.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayStringId.h>
#include <Gruntz/PreviewState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/String.h>
#include <Gruntz/WinMain.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Wap32/EngStr.h>

#include <ddraw.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

RVA(0x000f9ea0, 0x21d)
b32 CState::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    m_mgr = gameManager;
    m_resourceArchive = gameManager->m_resourceArchive;
    m_world = gameManager->World();

    m_faderMgr = gameManager->m_faderMgr;
    m_levelIndex = levelIndex;
    m_reserved44 = -1;
    m_reserved48 = -1;
    m_reserved14c = 0;
    m_levelArea = LevelAreaForLevel(levelIndex);
    m_previousStateId = static_cast<GameStateId>(previousStateId);
    sprintf(m_versionString, "Alpha Version, Build %i, Monolith Productions Inc.", g_buildNumber);
    char areaKey[32];
    sprintf(areaKey, "AREA%i", IDX(m_levelArea));
    m_levelResources = m_resourceArchive->GetDirFromPath(areaKey);
    if (m_levelResources == NULL) {
        return false;
    }
    if (!m_world->GetImageRegistry()->HasWithPrefix("GAME")) {
        CRezDir* imageResources = m_resourceArchive->GetDirFromPath("GAME_IMAGEZ");
        if (imageResources == NULL) {
            return false;
        }
        g_resourceInstallActive = true;
        m_world->GetImageRegistry()->LoadImageSetsFromTree(imageResources, "GAME", "_");
        g_resourceInstallActive = false;
    }
    if (!m_world->SoundRegistry()->HasWithPrefix("GAME")) {
        CRezDir* soundResources = m_resourceArchive->GetDirFromPath("GAME_SOUNDZ");
        if (soundResources == NULL) {
            return false;
        }
        m_world->SoundRegistry()->LoadFromTree(soundResources, "GAME", "_");
    }
    if (!m_world->GetAnimationRegistry()->HasWithPrefix("GAME")) {
        CRezDir* animationResources = m_resourceArchive->GetDirFromPath("GAME_ANIZ");
        if (animationResources == NULL) {
            return false;
        }
        m_world->GetAnimationRegistry()->LoadFromTree(animationResources, "GAME", "_");
    }

    if (!m_mgr->GruntPalettes()->BuildToolToyColorTable(m_mgr->m_resourceArchive)) {
        return false;
    }
    if (m_cursorSavedSurfaces[0] == NULL && m_cursorSavedSurfaces[1] == NULL) {
        CDirectDrawMgr* deviceManager = m_world->GetDeviceManager();
        if (deviceManager == NULL) {
            return false;
        }
        m_cursorSavedSurfaces[0] =
            deviceManager
                ->CreateOffscreenSurface(CURSOR_SAVE_SIZE, CURSOR_SAVE_SIZE, BPP_RGB_16, 0, -1);
        if (m_cursorSavedSurfaces[0] == NULL) {
            return false;
        }
        m_cursorSavedSurfaces[1] =
            deviceManager
                ->CreateOffscreenSurface(CURSOR_SAVE_SIZE, CURSOR_SAVE_SIZE, BPP_RGB_16, 0, -1);
        if (m_cursorSavedSurfaces[1] == NULL) {
            return false;
        }
    }
    m_ready = true;
    return true;
}

RVA(0x000fa150, 0x74)
void CState::Term() {
    if (m_world == NULL) {
        m_ready = false;
        return;
    }
    if (m_cursorSavedSurfaces[0] != NULL) {
        m_world->GetDeviceManager()->RemoveSurface(m_cursorSavedSurfaces[0]);
        m_cursorSavedSurfaces[0] = NULL;
    }
    if (m_cursorSavedSurfaces[1] != NULL) {
        m_world->GetDeviceManager()->RemoveSurface(m_cursorSavedSurfaces[1]);
        m_cursorSavedSurfaces[1] = NULL;
    }
    if (m_ownedSurface0 != NULL) {
        m_world->GetDeviceManager()->RemoveSurface(m_ownedSurface0);
        m_ownedSurface0 = NULL;
    }
    if (m_ownedSurface1 != NULL) {
        m_world->GetDeviceManager()->RemoveSurface(m_ownedSurface1);
        m_ownedSurface1 = NULL;
    }
    m_ready = false;
}

DATA(0x0024e35c)
b32 g_skipNextRestoreMessage = false;
DATA(0x0024e360)
static b32 g_skipNextScreenShade = false;

RVA(0x000fa1f0, 0xc6)
b32 CState::LoadScreen(
    const char* titleName,
    i32 unused1,
    i32 unused2,
    i32 unused3,
    i32 unused4,
    b32 useOverlay
) {
    if (!m_world) {
        return false;
    }
    if (!m_resourceArchive) {
        return false;
    }
    if (!m_stateResources) {
        return false;
    }

    char resourcePath[64];
    sprintf(resourcePath, "\\SCREENZ\\%s", titleName);
    CRezItm* imageResource = StateResources()->GetRezFromPath(resourcePath, IMGTAG_XCP);
    if (imageResource == NULL) {
        return false;
    }

    DDrawPageKind page = DDRAW_PAGE_BACK;
    if (useOverlay != false) {
        page = DDRAW_PAGE_OVERLAY;
    }

    CDisplayBuffers* buffers = m_world->GetDisplayBuffers();
    if (!buffers->LoadPageImage(imageResource, page)) {
        if (useOverlay != false) {
            if (!m_world->GetDisplayBuffers()->LoadPageImage(imageResource, DDRAW_PAGE_BACK)) {
                return false;
            }
        }
    }
    return true;
}

RVA(0x000fa300, 0x3a)
b32 CState::DisplayScreen(
    const char* unusedTitleName,
    i32 unused1,
    i32 unused2,
    i32 unused3,
    i32 unused4
) {
    if (!m_world) {
        return false;
    }
    if (!m_resourceArchive) {
        return false;
    }
    if (!m_stateResources) {
        return false;
    }
    m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Flip(NULL);
    return true;
}

RVA(0x000fa350, 0x84)
b32 CState::LoadAndPresentTitlePage(
    const char* titleName,
    i32 unused1,
    i32 unused2,
    i32 unused3,
    i32 unused4
) {
    if (!m_world) {
        return false;
    }
    if (!m_resourceArchive) {
        return false;
    }
    if (!m_stateResources) {
        return false;
    }
    if (!LoadScreen(titleName, unused1, unused2, unused3, unused4, false)) {
        return false;
    }
    return DisplayScreen(titleName, unused1, unused2, unused3, unused4) != false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000fa410, 0xf5)
b32 CState::CircleFadeOut(
    i32 centerX,
    i32 centerY,
    unsigned long durationMs,
    unsigned long leadMs
) {
    CFaderMgr* faderMgr = m_faderMgr;
    if (faderMgr == NULL) {
        return false;
    }
    if (m_world->GetDeviceManager() == NULL) {
        return false;
    }
    CDDSurface* surface = m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    if (surface == NULL) {
        return false;
    }

    CLightFaderConfig config;
    config.m_clearMode = true;
    config.m_center.x = centerX;
    config.m_center.y = centerY;
    config.m_targetSurface = surface;
    config.m_sourceSurface = NULL;
    CFader* fader = faderMgr->Add(FADERKIND_LIGHT, &config);
    if (fader == NULL) {
        return false;
    }

    m_mgr->PauseMusicIfEnabled();
    if (g_disableFades != false) {
        ActiveWait(durationMs);
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Fill(0);
    } else {
        fader->RunFade(durationMs, leadMs, false);
    }
    m_mgr->ResumeMusicIfEnabled();
    faderMgr->Remove(fader);
    return true;
}

// @identity-TODO: an inline of the render surface's class; its callers here show
// that it has a second arm, taken when a rectangle is given, but not that arm's body.
static inline void BltToSurface(CRenderSurface* target, CDDSurface* source, RECT* rect) {
    if (rect == NULL) {
        target->GetSurface()->Blt(source);
    } else {
        target->GetSurface()->BltEx(rect, source, rect, DDBLT_WAIT, NULL);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000fa550, 0x10c)
b32 CState::CircleFadeIn(i32 centerX, i32 centerY, unsigned long durationMs, unsigned long leadMs) {
    CFaderMgr* faderMgr = m_faderMgr;
    if (faderMgr == NULL) {
        return false;
    }
    if (m_world->GetDeviceManager() == NULL) {
        return false;
    }
    CDDSurface* targetSurface = m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    if (targetSurface == NULL) {
        return false;
    }
    CDDSurface* sourceSurface = m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
    if (sourceSurface == NULL) {
        return false;
    }

    CLightFaderConfig config;
    config.m_clearMode = false;
    config.m_center.x = centerX;
    config.m_center.y = centerY;
    config.m_targetSurface = targetSurface;
    config.m_sourceSurface = sourceSurface;
    CFader* fader = faderMgr->Add(FADERKIND_LIGHT, &config);
    if (fader == NULL) {
        return false;
    }

    m_mgr->PauseMusicIfEnabled();
    if (g_disableFades != false) {
        ActiveWait(durationMs);
        BltToSurface(m_world->GetDisplayBuffers()->GetFrontSurface(), sourceSurface, NULL);
    } else {
        fader->RunFade(durationMs, leadMs, false);
    }
    m_mgr->ResumeMusicIfEnabled();
    faderMgr->Remove(fader);
    return true;
}

RVA(0x000fa6b0, 0xa7)
b32 CState::DrawStateText(i32 x, i32 y, char* str, i32 color, i32 bkMode) {
    if (str == NULL) {
        return false;
    }
    CDDSurface* surface = m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    if (surface == NULL) {
        return false;
    }
    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc == NULL) {
        return false;
    }
    SetBkMode(hdc, bkMode);
    SetTextColor(hdc, color);
    TextOutA(hdc, x, y, str, strlen(str));
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000fa790, 0x104)
b32 CState::DissolveFade(i32 intensityPercent, unsigned long durationMs, unsigned long leadMs) {
    CFaderMgr* faderMgr = m_faderMgr;
    if (faderMgr == NULL) {
        return false;
    }
    if (m_world->GetDeviceManager() == NULL) {
        return false;
    }
    CDDSurface* targetSurface = m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    if (targetSurface == NULL) {
        return false;
    }
    CDDSurface* sourceSurface = m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
    if (sourceSurface == NULL) {
        return false;
    }

    CSineFaderConfig config;
    config.m_clearToBlack = false;
    config.m_intensityPercent = intensityPercent;
    config.m_targetSurface = targetSurface;
    config.m_sourceSurface = sourceSurface;
    CFader* fader = faderMgr->Add(FADERKIND_SINE, &config);
    if (fader == NULL) {
        return false;
    }

    m_mgr->PauseMusicIfEnabled();
    if (g_disableFades != false) {
        ActiveWait(durationMs);
        BltToSurface(m_world->GetDisplayBuffers()->GetFrontSurface(), sourceSurface, NULL);
    } else {
        fader->RunFade(durationMs, leadMs, false);
    }
    m_mgr->ResumeMusicIfEnabled();
    faderMgr->Remove(fader);
    return true;
}

RVA(0x000fa8f0, 0x118)
b32 CState::FadeSineToBuffer(
    i32 intensityPercent,
    unsigned long durationMs,
    unsigned long leadMs,
    b32 useOverlay
) {
    CFaderMgr* faderMgr = m_faderMgr;
    if (faderMgr == NULL) {
        return false;
    }
    if (m_world->GetDeviceManager() == NULL) {
        return false;
    }
    CDDSurface* targetSurface = m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    if (targetSurface == NULL) {
        return false;
    }
    CDDSurface* sourceSurface;
    if (useOverlay != false && m_world->GetDisplayBuffers()->HasOverlay()) {
        sourceSurface = m_world->GetDisplayBuffers()->GetOverlayBuffer()->GetSurface();
    } else {
        sourceSurface = m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
    }
    if (sourceSurface == NULL) {
        return false;
    }

    CSineFaderConfig config;
    config.m_clearToBlack = false;
    config.m_intensityPercent = intensityPercent;
    config.m_targetSurface = targetSurface;
    config.m_sourceSurface = sourceSurface;
    CFader* fader = faderMgr->Add(FADERKIND_SINE, &config);
    if (fader == NULL) {
        return false;
    }

    if (g_disableFades != false) {
        ActiveWait(durationMs);
        BltToSurface(m_world->GetDisplayBuffers()->GetFrontSurface(), sourceSurface, NULL);
    } else {
        fader->RunFade(durationMs, leadMs, false);
    }
    faderMgr->Remove(fader);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000faa60, 0xed)
b32 CState::DissolveFadeOut(i32 intensityPercent, unsigned long durationMs, unsigned long leadMs) {
    CFaderMgr* faderMgr = m_faderMgr;
    if (faderMgr == NULL) {
        return false;
    }
    if (m_world->GetDeviceManager() == NULL) {
        return false;
    }
    CDDSurface* surface = m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    if (surface == NULL) {
        return false;
    }

    CSineFaderConfig config;
    config.m_clearToBlack = true;
    config.m_intensityPercent = intensityPercent;
    config.m_targetSurface = surface;
    config.m_sourceSurface = NULL;
    CFader* fader = faderMgr->Add(FADERKIND_SINE, &config);
    if (fader == NULL) {
        return false;
    }

    m_mgr->PauseMusicIfEnabled();
    if (g_disableFades != false) {
        ActiveWait(durationMs);
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Fill(0);
    } else {
        fader->RunFade(durationMs, leadMs, false);
    }
    m_mgr->ResumeMusicIfEnabled();
    faderMgr->Remove(fader);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000fab90, 0xaa)
b32 CState::LoadPreviewImage(char* imageName, b32 present, i32 unused3, i32 unused4) {
    if (m_world == NULL) {
        return false;
    }
    if (m_resourceArchive == NULL) {
        return false;
    }
    if (m_stateResources == NULL) {
        return false;
    }
    char resourcePath[64];
    sprintf(resourcePath, "\\SCREENZ\\%s", imageName);
    CRezItm* imageResource = StateResources()->GetRezFromPath(resourcePath, IMGTAG_XCP);
    if (imageResource == NULL) {
        return false;
    }
    CDisplayBuffers* buffers = m_world->GetDisplayBuffers();
    if (!buffers->LoadPageImage(imageResource, DDRAW_PAGE_BACK)) {
        return false;
    }
    if (present != false) {
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Flip(NULL);
    }
    return true;
}

RVA(0x000fac70, 0x4c)
b32 CState::OnPaint() {
    if (!m_mgr) {
        return false;
    }
    if (!m_mgr->GetGameWindow()) {
        return false;
    }
    PAINTSTRUCT ps;
    BeginPaint(m_mgr->GetGameWindow()->GetHwnd(), &ps);
    EndPaint(m_mgr->GetGameWindow()->GetHwnd(), &ps);
    return true;
}

RVA(0x000face0, 0x17c)
b32 CState::OnRestore() {
    if (m_world == NULL) {
        return false;
    }

    while (ShowCursor(false) >= 0) {
    }
    if (!m_world->GetDisplayBuffers()->RestoreLostSurfaces()) {
        return false;
    }
    if (g_skipNextRestoreMessage == false) {
        CString text;
        RECT rect;
        text.LoadString(IDX(IDS_PLEASE_WAIT));
        SIZE
        mode = m_mgr->GetModeSize();
        rect.right = mode.cx;
        rect.bottom = mode.cy;
        rect.left = 0;
        rect.top = 0;
        DrawTextToFrontSurface(World(), &text, &rect, 120, true, 255, 255, 0, true);
    }
    while (ShowCursor(false) >= 0) {
    }
    g_skipNextRestoreMessage = false;
    CRezDir* imageResources = m_resourceArchive->GetDirFromPath("GAME_IMAGEZ");
    if (imageResources == NULL) {
        return false;
    }
    if (World()->GetImageRegistry()->ReloadImageSetsFromTree(imageResources, "GAME", "_") == -1) {
        return false;
    }
    m_cursorSavedSurfaceValid[0] = false;
    m_cursorSavedSurfaceValid[1] = true;
    m_cursorBufferIndex = 0;
    return true;
}

RVA(0x000faec0, 0x67)
void CState::ShadeAndPresentScreen(i32 brightnessPercent) {
    if (g_skipNextScreenShade != false) {
        g_skipNextScreenShade = false;
        return;
    }
    m_world->GetDisplayBuffers()->CopyFrontToSurface(m_world->GetDisplayBuffers()->GetBackBuffer());
    m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface()->ShadeRect(brightnessPercent, NULL);
    m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->Flip(NULL);
    m_world->GetDisplayBuffers()->CopyFrontToSurface(m_world->GetDisplayBuffers()->GetBackBuffer());
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000faf50, 0x31)
void CState::ShadeBackBuffer(i32 brightnessPercent) {
    if (g_skipNextScreenShade != false) {
        g_skipNextScreenShade = false;
        return;
    }
    m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface()->ShadeRect(brightnessPercent, NULL);
}

RVA(0x000fafa0, 0x3b)
b32 CPlay::SerializeHeader(CArchiver* ar, SerialMode mode, LogicTypeId typeId, i32 payload) {
    if (ar == NULL) {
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
    }
    return true;
}

RVA(0x000faff0, 0x163)
b32 CState::Save(CArchiver* ar) {
    if (!ar) {
        return false;
    }
    if (!m_world) {
        return false;
    }
    ar->Write(&m_levelIndex, sizeof(m_levelIndex));
    ar->Write(&m_levelArea, sizeof(m_levelArea));
    ar->Write(&m_previousStateId, sizeof(m_previousStateId));
    ar->Write(&m_reserved38, sizeof(m_reserved38));
    ar->Write(&m_ready, sizeof(m_ready));
    ar->Write(&m_returningToMenu, sizeof(m_returningToMenu));
    ar->Write(&m_reserved44, sizeof(m_reserved44));
    ar->Write(&m_reserved48, sizeof(m_reserved48));
    ar->Write(m_versionString, sizeof(m_versionString));
    ar->Write(&m_reserved14c, sizeof(m_reserved14c));
    ar->Write(&m_cursorX, sizeof(m_cursorX));
    ar->Write(&m_cursorY, sizeof(m_cursorY));
    ar->Write(&m_statusBarDragOffsetX, sizeof(m_statusBarDragOffsetX));
    ar->Write(&m_statusBarDragOffsetY, sizeof(m_statusBarDragOffsetY));
    ar->Write(&m_cursorSavedRects[0], sizeof(m_cursorSavedRects[0]));
    ar->Write(&m_cursorSavedRects[1], sizeof(m_cursorSavedRects[1]));
    ar->Write(&m_cursorScreenRects[0], sizeof(m_cursorScreenRects[0]));
    ar->Write(&m_cursorScreenRects[1], sizeof(m_cursorScreenRects[1]));
    ar->Write(&m_cursorSavedSurfaceValid[0], sizeof(m_cursorSavedSurfaceValid[0]));
    ar->Write(&m_cursorSavedSurfaceValid[1], sizeof(m_cursorSavedSurfaceValid[1]));
    ar->Write(&m_cursorBufferIndex, sizeof(m_cursorBufferIndex));
    return true;
}

RVA(0x000fb1c0, 0x168)
b32 CState::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    ar->Read(&m_levelIndex, sizeof(m_levelIndex));
    ar->Read(&m_levelArea, sizeof(m_levelArea));
    ar->Read(&m_previousStateId, sizeof(m_previousStateId));
    ar->Read(&m_reserved38, sizeof(m_reserved38));
    ar->Read(&m_ready, sizeof(m_ready));
    ar->Read(&m_returningToMenu, sizeof(m_returningToMenu));
    ar->Read(&m_reserved44, sizeof(m_reserved44));
    ar->Read(&m_reserved48, sizeof(m_reserved48));
    ar->Read(m_versionString, sizeof(m_versionString));
    ar->Read(&m_reserved14c, sizeof(m_reserved14c));
    ar->Read(&m_cursorX, sizeof(m_cursorX));
    ar->Read(&m_cursorY, sizeof(m_cursorY));
    ar->Read(&m_statusBarDragOffsetX, sizeof(m_statusBarDragOffsetX));
    ar->Read(&m_statusBarDragOffsetY, sizeof(m_statusBarDragOffsetY));
    ar->Read(&m_cursorSavedRects[0], sizeof(m_cursorSavedRects[0]));
    ar->Read(&m_cursorSavedRects[1], sizeof(m_cursorSavedRects[1]));
    ar->Read(&m_cursorScreenRects[0], sizeof(m_cursorScreenRects[0]));
    ar->Read(&m_cursorScreenRects[1], sizeof(m_cursorScreenRects[1]));
    ar->Read(&m_cursorSavedSurfaceValid[0], sizeof(m_cursorSavedSurfaceValid[0]));
    ar->Read(&m_cursorSavedSurfaceValid[1], sizeof(m_cursorSavedSurfaceValid[1]));
    ar->Read(&m_cursorBufferIndex, sizeof(m_cursorBufferIndex));
    return true;
}
