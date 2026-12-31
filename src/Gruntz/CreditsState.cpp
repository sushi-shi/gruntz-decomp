#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CreditsState.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/Attract.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/Fader.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameMode.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelPreview.h>
#include <Gruntz/Play.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundCueRegistryInline.h>
#include <Gruntz/String.h>
#include <Io/FileMem.h>
#include <Io/MoviePlayer.h>
#include <MidiMgr/MidiMgr.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Wap32/EngStr.h>
#include <Wap32/ScreenGeometry.h>

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

DATA(0x0022bf74)
b32 g_clipRegionEnabled;

DATA(0x001e96f0)
static const double s_scrollPixelsPerMs = 0.025;
DATA(0x001e96f8)
static const double s_screenHeight = 480.0;

DATA(0x001e9700)
static const double s_msToSeconds = 0.001;
DATA(0x001e9708)
static const double s_msPerSecond = 1000.0;

RVA(0x00038d20, 0x176)
b32 CCreditsState::LoadGameAssetNamespaces(
    CGruntzMgr* gameManager,
    i32 levelIndex,
    i32 previousStateId
) {
    if (!CState::LoadGameAssetNamespaces(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }

    m_flashColor = 0;
    m_flashTimer = 0;
    m_fadeCountdown = 0;
    m_fxEnabled = false;
    m_stateResources = m_resourceArchive->GetDirFromPath("STATEZ_CREDITZ");
    if (!m_stateResources) {
        return false;
    }

    CRezDir* soundResources = StateResources()->GetDir("SOUNDZ");
    if (!soundResources) {
        return false;
    }
    m_world->SoundRegistry()->LoadFromTree(soundResources, "CREDITZ", "_");

    CRezDir* midiResources = StateResources()->GetDirFromPath("MIDIZ");
    if (midiResources) {
        CRezItm* creditsEntry = midiResources->GetRez("PLAY", REZ_TAG_XMI);
        if (creditsEntry) {
            u8* creditsData = creditsEntry->Load();
            if (creditsData) {
                m_mgr->GetMidiManager()
                    ->LoadBuffer(creditsData, creditsEntry->GetSize(), "CREDITZ");
            }
        }
    }

    if (midiResources) {
        CRezItm* monolithEntry = midiResources->GetRez("MONOLITH", REZ_TAG_XMI);
        if (monolithEntry) {
            u8* monolithData = monolithEntry->Load();
            if (monolithData) {
                m_mgr->GetMidiManager()
                    ->LoadBuffer(monolithData, monolithEntry->GetSize(), "MONOLITH");
            }
        }
    }

    if (!m_world->GetDisplayBuffers()->HasOverlay()) {
        if (!m_world->GetDisplayBuffers()->CreateOverlay(
                false,
                IDX(RENDER_BUFFER_SYSTEM_MEMORY | RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW)
            )) {
            return false;
        }
    }

    SetupTitle();
    m_reserved20c = 2;
    b32 result = FinishState();
    m_musicStarted = false;
    return result;
}

RVA(0x00038f00, 0x87)
void CCreditsState::ReleaseResources() {
    if (m_world) {
        SoundCueRegistry* reg = m_world->SoundRegistry();
        if (reg->GetSoundStream()) {
            reg->GetSoundStream()->StopAllStreams();
        }
        m_world->SoundRegistry()->RemoveWithPrefix("CREDITZ", "_");
        m_world->GetImageRegistry()->RemoveWithPrefix("CREDITZ", "_");

        m_world->GetAnimationRegistry()->RemoveWithPrefix("CREDITZ", "_");
    }

    if (m_videoHandle) {
        delete m_videoHandle;
        m_videoHandle = NULL;
    }
    CState::ReleaseResources();
}

RVA_COMPGEN(0x00038fc0, 0xa5, ??1CMoviePlayer@@QAE@XZ)
RVA_COMPGEN(0x000390a0, 0x5d, ??1CFecFile@@QAE@XZ)

RVA(0x00039120, 0x2c)
b32 CCreditsState::EnterState(GameStateId previousState) {
    while (ShowCursor(false) >= 0) {
    }
    return InitAttractTitle() != false;
}

RVA(0x00039160, 0x46)
b32 CCreditsState::LeaveState(GameStateId nextState) {
    GetGameManager()->GetMidiManager()->EndCurrent();
    GetGameManager()->GetMidiManager()->ClearSequences();
    m_stateResources = ResourceArchive()->GetDirFromPath("STATEZ_ATTRACT");
    LoadAndPresentTitlePage("TITLE", 0, 0, 1, 0);
    return true;
}

RVA(0x000391d0, 0x17c)
b32 CCreditsState::Render() {
    IDirectDrawSurface* frontSurface =
        m_world->GetDisplayBuffers()->GetFrontSurface()->GetSurface()->GetDirectDrawSurface();
    if (frontSurface == NULL || frontSurface->IsLost() != DD_OK) {
        if (!RestoreGraphics()) {
            GetGameManager()->ReportError(IDX(IDS_RESTORE_GAME), 4000);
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
            if (m_previousStateId == GAMESTATE_MENU) {
                PostMessageA(
                    GetGameManager()->GetGameWindow()->GetHwnd(),
                    WM_COMMAND,
                    IDX(CMD_MAIN_MENU),
                    0
                );
            } else {
                PostMessageA(
                    GetGameManager()->GetGameWindow()->GetHwnd(),
                    WM_COMMAND,
                    IDX(CMD_ATTRACT),
                    0
                );
            }
            GetGameManager()->m_owner->SetRunning(false);
            break;
        }
    }

    StepVideo();
    DrawScrollingCredits();

    CDisplayBuffers* buffers = m_world->GetDisplayBuffers();
    buffers->GetFrontSurface()->GetSurface()->Flip(NULL);
    buffers->GetBackBuffer()->CopyFrom(buffers->GetOverlayBuffer());

    if (!m_musicStarted && GetGameManager()->IsMusicEnabled()) {
        GetGameManager()->GetMidiManager()->PlaySequence("CREDITZ", true);
        m_musicStarted = true;
    }

    if (m_fxEnabled) {
        MidiSequence* monolithSequence =
            GetGameManager()->GetMidiManager()->FindSequence("MONOLITH");
        if (monolithSequence && !monolithSequence->IsPlaying()) {
            LoadCreditzAssets();
        }
    }
    return true;
}

RVA(0x000393b0, 0x3a)
b32 CCreditsState::RestoreGraphics() {
    if (!m_world->GetDisplayBuffers()->RestoreLostSurfaces()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    InitAttractTitle();
    return true;
}

RVA(0x00039400, 0x2f)
b32 CCreditsState::RestoreDisplay() {
    if (!IsActive()) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    return InitAttractTitle();
}

RVA(0x00039440, 0x46)
b32 CCreditsState::OnKeyDown(i32 virtualKey, i32 keyData) {
    if (virtualKey == VK_ESCAPE || virtualKey == VK_SPACE || virtualKey == VK_RETURN) {
        if (m_previousStateId == GAMESTATE_MENU) {
            PostMessageA(
                GetGameManager()->GetGameWindow()->GetHwnd(),
                WM_COMMAND,
                IDX(CMD_MAIN_MENU),
                0
            );
        } else {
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

RVA(0x000394b0, 0x86)
b32 CCreditsState::OnLButtonDown(i32 keyFlags, i32 x, i32 y) {
    POINT point = {x, y};
    RECT danceCorner = {0, 0, 100, 100};
    if (PtInRect(&danceCorner, point)) {
        LoadCreditzAssets();
        return true;
    }
    if (m_previousStateId == GAMESTATE_MENU) {
        PostMessageA(
            GetGameManager()->GetGameWindow()->GetHwnd(),
            WM_COMMAND,
            IDX(CMD_MAIN_MENU),
            0
        );
    } else {
        PostMessageA(GetGameManager()->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_ATTRACT), 0);
    }
    return true;
}

RVA(0x00039570, 0x122)
b32 CCreditsState::InitAttractTitle() {
    if (m_videoPlaying != false) {
        m_world->GetDisplayBuffers()->CopyFrontToBackBuffers();
        m_world->GetDisplayBuffers()->CopyBackToOverlay();
        m_world->GetDisplayBuffers()->ClearAllPages(0);
        m_world->GetDisplayBuffers()->GetOverlayBuffer()->GetSurface()->Fill(0);
        return true;
    }
    char attractPath[32];
    char titleName[32];
    i32 titleNumber = g_gameReg->m_numRuns % g_attractStateCount + 1;
    sprintf(attractPath, "STATEZ_ATTRACT");
    sprintf(titleName, "TITLE%d", titleNumber);
    CRezDir* creditsResources = m_stateResources;
    CRezDir* attractResources = m_resourceArchive->GetDirFromPath(attractPath);
    m_stateResources = attractResources;
    if (attractResources == NULL) {
        return false;
    }
    b32 loaded = LoadTitlePage(titleName, 0, 0, 1, 0, false);
    if (!loaded) {
        m_stateResources = creditsResources;
        return false;
    }
    m_stateResources = creditsResources;
    CDDSurface* surface = m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
    surface->ShadeRect(g_buteMgr.GetInt("Menu", "BrightnessPercent", 50), NULL);
    m_world->GetDisplayBuffers()->CopyBackToOverlay();
    FadeSineToBuffer(80, 1000, 0, true);
    return true;
}

// @early-stop
RVA(0x000396f0, 0x2b8)
b32 CCreditsState::DrawScrollingCredits() {
    if (m_world == NULL) {
        return false;
    }

    CDDSurface* surface = m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface();

    CountDown(m_scrollReseedTimer, g_frameDelta);
    if (m_fxEnabled != false) {
        CountDown(m_flashTimer, g_frameDelta);
        CountDown(m_fadeCountdown, g_frameDelta);
    }

    double step = static_cast<double>(g_frameDelta) * m_scrollStep;
    m_scrollAccum += step * s_msToSeconds;
    m_drawRect = m_scrollRect;
    i32 scrolled = static_cast<i32>(m_scrollAccum);
    m_drawRect.top -= scrolled;
    m_drawRect.bottom -= scrolled;
    if (m_drawRect.bottom < 0) {
        m_scrollAccum = 0.0;
        m_drawRect = m_scrollRect;
        m_scrollReseedTimer = static_cast<i32>(s_screenHeight / s_scrollPixelsPerMs);
    }

    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc != NULL) {
        i32 oldBkMode = SetBkMode(hdc, TRANSPARENT);
        if (g_clipRegionEnabled != false) {
            SelectClipRgn(hdc, m_clipRegion);
        }
        COLORREF oldColor = SetTextColor(hdc, FlashColor());
        DrawTextA(hdc, m_caption, -1, &m_drawRect, DT_WORDBREAK | DT_EXPANDTABS);
        SetTextColor(hdc, oldColor);
        if (m_fxEnabled != false && m_fadeCountdown != 0) {
            CString danceText("Now is the time at Monolith when we dance");
            RECT screenRect = {0, 0, SCREEN_W_PX, SCREEN_H_PX};
            COLORREF creditsColor = SetTextColor(hdc, RGB(255, 255, 255));
            DrawTextA(
                hdc,
                danceText,
                -1,
                &screenRect,
                DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_SINGLELINE | DT_EXPANDTABS
            );
            SetTextColor(hdc, creditsColor);
        }
        if (g_clipRegionEnabled != false) {
            SelectClipRgn(hdc, NULL);
        }
        SetBkMode(hdc, oldBkMode);
        surface->GetDirectDrawSurface()->ReleaseDC(hdc);
    }
    return true;
}

// @early-stop
RVA(0x00039a60, 0x179)
b32 CCreditsState::SetupTitle() {
    CRezItm* creditsText = StateResources()->GetRez("CREDITZ", REZ_TAG_TXT);
    if (creditsText) {
        u8* data = creditsText->Load();
        if (!data) {
            return false;
        }
        i32 length = creditsText->GetSize();
        char* text = new char[length + 1];
        if (!text) {
            return false;
        }
        memcpy(text, data, length);
        text[length] = '\0';
        m_caption = text;
        creditsText->UnLoad();
        delete[] text;
    }
    m_clipRegion.CreateRectRgn(50, 0, 590, SCREEN_H_PX);
    CDDSurface* surface = m_world->GetDisplayBuffers()->GetBackBuffer()->GetSurface();
    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc) {
        i32 textHeight =
            DrawTextA(hdc, m_caption, -1, &m_drawRect, DT_WORDBREAK | DT_EXPANDTABS | DT_CALCRECT);
        m_scrollRect.SetRect(50, SCREEN_H_PX, 590, textHeight + SCREEN_H_PX);
        surface->GetDirectDrawSurface()->ReleaseDC(hdc);
    }
    m_scrollAccum = 0.0;
    m_scrollReseedTimer = static_cast<i32>(s_screenHeight / s_scrollPixelsPerMs);
    m_scrollStep = (s_screenHeight * s_msPerSecond)
                   / static_cast<double>(static_cast<unsigned>(m_scrollReseedTimer));
    return true;
}

RVA(0x00039c40, 0x10)
b32 CCreditsState::FinishState() {
    m_videoPlaying = false;
    return true;
}

RVA(0x00039c60, 0x7a)
b32 CCreditsState::StepVideo() {
    if (!m_videoPlaying) {
        return true;
    }
    b32 finished = false;
    if (m_videoHandle) {
        CDisplayBuffers* buffers = m_world->GetDisplayBuffers();
        CRenderBuffer* overlay = buffers->GetOverlayBuffer();
        CRenderBuffer* back = buffers->GetBackBuffer();
        if (!m_videoHandle->Advance(overlay->GetSurface()->GetDirectDrawSurface(), -1)) {
            m_videoHandle->CloseSmacker();
            finished = FinishState();
        }
        if (overlay && back) {
            COPY_RENDER_BUFFER(back, overlay);
        }
    }
    return finished;
}

RVA(0x00039d00, 0x8c)
i32 CCreditsState::FlashColor() {
    i32 color = RGB(255, 255, 255);
    if (m_fxEnabled) {
        if (m_flashTimer == 0) {
            i32 r = GetRandom(255);
            i32 g = GetRandom(255);
            i32 b = GetRandom(255);
            m_flashTimer = 300;
            color = RGB(r, g, b);
            m_flashColor = color;
        } else {
            return m_flashColor;
        }
    }
    return color;
}

RVA(0x00039dc0, 0x10b)
void CCreditsState::LoadCreditzAssets() {
    m_fxEnabled = !m_fxEnabled;
    if (m_fxEnabled) {
        m_flashTimer = 0;
        m_fadeCountdown = 3000;
        MidiSequence* creditsSequence = m_mgr->GetMidiManager()->FindSequence("CREDITZ");
        if (creditsSequence != NULL && creditsSequence->IsPlaying()) {
            creditsSequence->Pause();
        }
        MidiSequence* monolithSequence = m_mgr->GetMidiManager()->FindSequence("MONOLITH");
        if (monolithSequence != NULL) {
            g_gameReg->GetMidiManager()->m_currentSequence = monolithSequence;
            g_gameReg->GetMidiManager()->RestartCurrent(false);
        }
    } else {
        m_fadeCountdown = 0;
        MidiSequence* currentSequence = m_mgr->GetMidiManager()->m_currentSequence;
        MidiSequence* monolithSequence = g_gameReg->GetMidiManager()->FindSequence("MONOLITH");
        if (currentSequence == monolithSequence && monolithSequence != NULL
            && monolithSequence->IsPlaying()) {
            monolithSequence->End();
        }
        MidiSequence* creditsSequence = m_mgr->GetMidiManager()->FindSequence("CREDITZ");
        if (creditsSequence != NULL && currentSequence != creditsSequence) {
            m_mgr->GetMidiManager()->m_currentSequence = creditsSequence;
            if (!creditsSequence->IsPlaying()) {
                creditsSequence->Resume(0);
            }
        }
    }
}

RVA_COMPGEN(0x00039f20, 0x51, ??1?$CArray@PAUPLAYLISTINFOSTRUCT@@PAU1@@@UAE@XZ)
RVA_COMPGEN(0x00039fa0, 0x188, ?Serialize@?$CArray@PAUPLAYLISTINFOSTRUCT@@PAU1@@@UAEXAAVCArchive@@@Z)
RVA_COMPGEN(0x0003a1a0, 0x1e, ??_G?$CArray@PAUPLAYLISTINFOSTRUCT@@PAU1@@@UAEPAXI@Z)

RVA(0x0003a1d0, 0x1d)
void CRenderBuffer::CopyFrom(CRenderBuffer* src) {
    COPY_RENDER_BUFFER(this, src);
}

RVA_COMPGEN(0x0008c400, 0x46, ??1CRgn@@UAE@XZ)
RVA_COMPGEN(0x0008d5b0, 0x1e, ??_GCCreditsState@@UAEPAXI@Z)
RVA(0x0008d5e0, 0x8b)
CCreditsState::~CCreditsState() {
    ReleaseResources();
}
