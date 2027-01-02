#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Config_Audio.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/Play.h>
#include <Gruntz/Resolution.h>
#include <Gruntz/StartUpPrompt.h>
#include <Gruntz/State.h>
#include <NetMgr/NetMgr.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap32/ScreenGeometry.h>

#include <string.h>

typedef enum ConfigAudioDlgId {
    IDC_EASY_MODE = 0x455,
    IDC_SOUND = 0x46d,
    IDC_SOUND_VOLUME = 0x470,
    IDC_MUSIC = 0x471,
    IDC_MUSIC_VOLUME = 0x472,
    IDC_VOICE = 0x475,
    IDC_VOICE_VOLUME = 0x476,
    IDC_SCROLL_SPEED = 0x478,
    IDC_RESOLUTION = 0x52c,
    IDC_RESCAPTION = 0x52d,
} ConfigAudioDlgId;

static const i32 s_scrollPage = 10;

DATA(0x0020ccc4)
Resolution g_resolution = RES_640X480;

DATA(0x0022bd64)
b32 s_nOrgMidiPlaying;
DATA(0x0022bd68)
i32 s_nOrgScrollSpeed;
DATA(0x0022bd6c)
i32 s_nOrgSoundVolume;
DATA(0x0022bd70)
b32 s_bOrgEasy;
DATA(0x0022bd84)
b32 s_bOrgSound;
DATA(0x0022bdc4)
i32 s_nOrgVoiceVolume;
DATA(0x0022bdc8)
Resolution s_nOrgRes;
DATA(0x0022bdcc)
i32 s_nOrgMusicVolume;
DATA(0x0022bdd0)
b32 s_bOrgMusic;
DATA(0x0022bdd4)
b32 s_bOrgVoice;

DATA(0x0022bdd8)
HWND g_hwndSound = NULL;
DATA(0x0022bddc)
HWND g_hwndVoice = NULL;
DATA(0x0022bde0)
HWND g_hwndMusic = NULL;
DATA(0x0022bde4)
HWND g_hwndEasyMode = NULL;
DATA(0x0022bde8)
HWND g_hwndResolution = NULL;
DATA(0x0022bdec)
HWND g_hwndMusicVolume = NULL;
DATA(0x0022bdf0)
HWND g_hwndSoundVolume = NULL;
DATA(0x0022bdf4)
HWND g_hwndVoiceVolume = NULL;

RVA(0x000363a0, 0x41)
i32 GetResolution() {
    i32 w = g_pGruntzMgr->m_savedModeSize.cx;
    i32 h = g_pGruntzMgr->m_savedModeSize.cy;
    if (w == DISPLAY_WIDTH_1024 && h == DISPLAY_HEIGHT_768) {
        return RES_1024X768;
    }
    if (w == DISPLAY_WIDTH_800 && h == DISPLAY_HEIGHT_600) {
        return RES_800X600;
    }
    return RES_640X480;
}

RVA(0x00036410, 0x366)
BOOL CALLBACK Config_AudioDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;

    switch (msg) {
        case WM_HSCROLL: {
            i32 code = LOWORD(wParam);
            i32 pos = HIWORD(wParam);
            HWND hCtrl = reinterpret_cast<HWND>(lParam);
            if (hCtrl == g_hwndResolution) {
                UpdateSlider(hDlg, hCtrl, code, pos);
            } else {
                UpdateScrollBar(hDlg, hCtrl, code, pos);
            }
            return true;
        }

        case WM_COMMAND:
            switch (wParam) {
                case IDCANCEL:
                    if (g_pGruntzMgr->GetCurrentState()->GetType() == GAMESTATE_MULTI) {
                        static_cast<CMulti*>(g_pGruntzMgr->GetCurrentState())->SendExitOptionz();
                    }
                    Audio_RestoreSettings();
                    EndDialog(hDlg, 0);
                    return true;
                case IDOK: {
                    if (g_pGruntzMgr->GetCurrentState()->GetType() == GAMESTATE_MULTI) {
                        static_cast<CMulti*>(g_pGruntzMgr->GetCurrentState())->SendExitOptionz();
                    }
                    Audio_ReadDialog(hDlg);
                    EndDialog(hDlg, 1);
                    i32 w, h;
                    if (g_resolution == RES_1024X768) {
                        w = DISPLAY_WIDTH_1024;
                        h = DISPLAY_HEIGHT_768;
                    } else if (g_resolution == RES_800X600) {
                        w = DISPLAY_WIDTH_800;
                        h = DISPLAY_HEIGHT_600;
                    } else {
                        w = DISPLAY_WIDTH_640;
                        h = DISPLAY_HEIGHT_480;
                    }
                    CGruntzMgr* reg = g_pGruntzMgr;
                    SET_SIZE_COMPONENTS(reg->m_savedModeSize, w, h);
                    if (g_pGruntzMgr->IsInPlayState()) {
                        g_pGruntzMgr->RestoreVideoResolution();
                    }
                    return true;
                }
            }

            {
                HWND hCtrl = reinterpret_cast<HWND>(lParam);
                if (g_hwndSound != NULL && hCtrl == g_hwndSound) {
                    Audio_UpdateSoundControls(hDlg);
                    return false;
                }
                if (g_hwndVoice != NULL && hCtrl == g_hwndVoice) {
                    Audio_UpdateVoiceControls(hDlg);
                    return false;
                }
                if (g_hwndMusic != NULL && hCtrl == g_hwndMusic) {
                    Audio_UpdateMusicControls(hDlg);
                    return false;
                }
                if (g_hwndEasyMode != NULL && hCtrl == g_hwndEasyMode) {
                    Audio_UpdateDifficultyControls(hDlg);
                    return false;
                }

                if (g_hwndResolution != NULL && hCtrl == g_hwndResolution) {
                    Audio_UpdateResControls(hDlg);
                }
            }

            break;

        case WM_INITDIALOG: {
            Audio_FillDialog(hDlg);
            g_hwndSound = GetDlgItem(hDlg, IDC_SOUND);
            g_hwndVoice = GetDlgItem(hDlg, IDC_VOICE);
            g_hwndMusic = GetDlgItem(hDlg, IDC_MUSIC);
            g_hwndEasyMode = GetDlgItem(hDlg, IDC_EASY_MODE);
            g_hwndResolution = GetDlgItem(hDlg, IDC_RESOLUTION);
            g_hwndMusicVolume = GetDlgItem(hDlg, IDC_MUSIC_VOLUME);
            g_hwndSoundVolume = GetDlgItem(hDlg, IDC_SOUND_VOLUME);
            g_hwndVoiceVolume = GetDlgItem(hDlg, IDC_VOICE_VOLUME);

            if (g_pGruntzMgr->GetCurrentState()->GetType() != GAMESTATE_PLAY) {
                if (g_pGruntzMgr->GetCurrentState()->GetType() == GAMESTATE_MULTI) {
                    static_cast<CMulti*>(g_pGruntzMgr->GetCurrentState())->SendPause();
                } else {
                    EnableWindow(g_hwndEasyMode, !g_spawnMode);
                }
            }
            if (g_disableAudio) {
                EnableWindow(g_hwndSound, false);
                EnableWindow(g_hwndSoundVolume, false);
                EnableWindow(g_hwndVoice, false);
                EnableWindow(g_hwndVoiceVolume, false);
                EnableWindow(g_hwndMusic, false);
                EnableWindow(g_hwndMusicVolume, false);
            }
            if (g_disableSound) {
                EnableWindow(g_hwndSound, false);
                EnableWindow(g_hwndSoundVolume, false);
                EnableWindow(g_hwndVoice, false);
                EnableWindow(g_hwndVoiceVolume, false);
            }
            if (g_disableMusic || !g_pGruntzMgr->GetMidiMgr()->IsEnabled()) {
                EnableWindow(g_hwndMusic, false);
                EnableWindow(g_hwndMusicVolume, false);
            }
            return true;
        }
    }
    return false;
}

RVA(0x00036860, 0x16f)
void Audio_FillDialog(HWND hDlg) {
    if (g_pGruntzMgr == NULL) {
        return;
    }
    s_bOrgEasy = g_pGruntzMgr->GetEasyMode();
    s_nOrgSoundVolume = g_pGruntzMgr->GetSoundVolume();
    s_bOrgSound = g_pGruntzMgr->IsSoundEnabled();
    s_nOrgVoiceVolume = g_pGruntzMgr->GetVoiceVolume();
    s_bOrgVoice = g_pGruntzMgr->IsVoiceEnabled();
    s_nOrgMusicVolume = g_pGruntzMgr->GetMidiMgr()->GetMasterVolume();
    s_bOrgMusic = g_pGruntzMgr->IsMusicEnabled();
    s_nOrgScrollSpeed = g_pGruntzMgr->GetScrollSpeed();
    s_nOrgMidiPlaying = g_pGruntzMgr->IsMusicEnabled();
    s_nOrgRes = static_cast<Resolution>(GetResolution());
    g_resolution = static_cast<Resolution>(GetResolution());

    CheckDlgButton(hDlg, IDC_EASY_MODE, g_pGruntzMgr->GetEasyMode());
    InitSlider(hDlg, IDC_RESOLUTION, IDX(g_resolution));
    CheckDlgButton(hDlg, IDC_SOUND, g_pGruntzMgr->IsSoundEnabled());
    InitScrollBar(hDlg, IDC_SOUND_VOLUME, g_pGruntzMgr->GetSoundVolume(), 80);
    CheckDlgButton(hDlg, IDC_VOICE, g_pGruntzMgr->IsVoiceEnabled());
    InitScrollBar(hDlg, IDC_VOICE_VOLUME, g_pGruntzMgr->GetVoiceVolume(), 80);
    CheckDlgButton(hDlg, IDC_MUSIC, g_pGruntzMgr->IsMusicEnabled());
    InitScrollBar(hDlg, IDC_MUSIC_VOLUME, g_pGruntzMgr->GetMidiMgr()->GetMasterVolume(), 100);
    InitScrollBar(hDlg, IDC_SCROLL_SPEED, g_pGruntzMgr->GetScrollSpeed(), 100);
}

RVA(0x00036a30, 0x14e)
void Audio_ReadDialog(HWND hDlg) {
    if (g_pGruntzMgr == NULL) {
        return;
    }
    g_pGruntzMgr->SetEasyMode(IsDlgButtonChecked(hDlg, IDC_EASY_MODE));
    // Retail bug: this control is a slider and not a scroll bar, so its place cannot be read this
    // way. What comes back was never set, and if it happens to be a small number the resolution
    // chosen with the slider is lost.
    i32 resolution = GetScrollBarPos(hDlg, IDC_RESOLUTION);
    if (resolution >= IDX(RES_UNSET) && resolution <= 100) {
        g_resolution = static_cast<Resolution>(resolution);
    }
    if (!g_disableAudio) {
        if (!g_disableSound) {
            g_pGruntzMgr->SetSound(IsDlgButtonChecked(hDlg, IDC_SOUND));
            i32 volume = GetScrollBarPos(hDlg, IDC_SOUND_VOLUME);
            if (volume >= 0 && volume <= VOLUME_PCT_MAX) {
                g_pGruntzMgr->SetMasterSoundVolume(volume);
            }
            g_pGruntzMgr->SetVoiceEnabled(IsDlgButtonChecked(hDlg, IDC_VOICE));
            volume = GetScrollBarPos(hDlg, IDC_VOICE_VOLUME);
            if (volume >= 0 && volume <= VOLUME_PCT_MAX) {
                g_pGruntzMgr->SetMasterVoiceVolume(volume);
            }
        }
        if (!g_disableAudio && !g_disableMusic && g_pGruntzMgr->GetMidiMgr()->IsEnabled()) {
            g_pGruntzMgr->SetMusic(IsDlgButtonChecked(hDlg, IDC_MUSIC));
            i32 volume = GetScrollBarPos(hDlg, IDC_MUSIC_VOLUME);
            if (volume >= 0 && volume <= VOLUME_PCT_MAX) {
                g_pGruntzMgr->GetMidiMgr()->SetMasterVolume(volume);
            }
        }
    }
    i32 speed = GetScrollBarPos(hDlg, IDC_SCROLL_SPEED);
    if (speed >= 0 && speed <= 100) {
        g_pGruntzMgr->SetScrollSpeed(speed);
    }
}

RVA(0x00036be0, 0xd3)
void Audio_RestoreSettings() {
    if (g_pGruntzMgr == NULL) {
        return;
    }
    g_pGruntzMgr->SetEasyMode(s_bOrgEasy);
    g_resolution = s_nOrgRes;
    if (!g_disableAudio) {
        if (!g_disableSound) {
            g_pGruntzMgr->SetSound(s_bOrgSound);
            g_pGruntzMgr->SetMasterSoundVolume(s_nOrgSoundVolume);
            g_pGruntzMgr->SetVoiceEnabled(s_bOrgVoice);
            g_pGruntzMgr->SetMasterVoiceVolume(s_nOrgVoiceVolume);
        }
        if (!g_disableAudio && !g_disableMusic && g_pGruntzMgr->GetMidiMgr()->IsEnabled()) {
            g_pGruntzMgr->SetMusic(s_bOrgMusic);
            g_pGruntzMgr->GetMidiMgr()->SetMasterVolume(s_nOrgMusicVolume);
        }
    }
    g_pGruntzMgr->SetScrollSpeed(s_nOrgScrollSpeed);
}

RVA(0x00036d00, 0x40)
void Audio_UpdateSoundControls(HWND hDlg) {
    if (g_pGruntzMgr) {
        b32 enabled = IsDlgButtonChecked(hDlg, IDC_SOUND);
        g_pGruntzMgr->SetSound(enabled);
        EnableWindow(GetDlgItem(hDlg, IDC_SOUND_VOLUME), enabled);
    }
}

RVA(0x00036d50, 0x3c)
void Audio_UpdateVoiceControls(HWND hDlg) {
    if (g_pGruntzMgr) {
        b32 enabled = IsDlgButtonChecked(hDlg, IDC_VOICE);
        g_pGruntzMgr->SetVoiceEnabled(enabled);
        EnableWindow(GetDlgItem(hDlg, IDC_VOICE_VOLUME), enabled);
    }
}

RVA(0x00036da0, 0x40)
void Audio_UpdateMusicControls(HWND hDlg) {
    if (g_pGruntzMgr) {
        b32 enabled = IsDlgButtonChecked(hDlg, IDC_MUSIC);
        g_pGruntzMgr->SetMusic(enabled);
        EnableWindow(GetDlgItem(hDlg, IDC_MUSIC_VOLUME), enabled);
    }
}

RVA(0x00036df0, 0x1)
void Audio_UpdateResControls(HWND hDlg) {}

RVA(0x00036e10, 0x26)
void Audio_UpdateDifficultyControls(HWND hDlg) {
    if (g_pGruntzMgr) {
        g_pGruntzMgr->SetEasyMode(IsDlgButtonChecked(hDlg, IDC_EASY_MODE));
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00036e50, 0x43)
void SetScrollBarPos(HWND hDlg, u32 id, i32 pos) {
    HWND h = GetDlgItem(hDlg, id);
    if (h) {
        SCROLLINFO si;
        si.cbSize = sizeof(si);
        si.fMask = SIF_POS;
        si.nPos = pos;
        SetScrollInfo(h, SB_CTL, &si, true);
    }
}

RVA(0x00036ec0, 0x41)
i32 GetScrollBarPos(HWND hDlg, u32 id) {
    HWND h = GetDlgItem(hDlg, id);
    if (!h) {
        return 0;
    }
    SCROLLINFO si;
    si.cbSize = sizeof(si);
    si.fMask = SIF_POS;
    GetScrollInfo(h, SB_CTL, &si);
    return si.nPos;
}

static inline void UpdateResCaption(HWND hDlg) {
    HWND hCaption = GetDlgItem(hDlg, IDC_RESCAPTION);
    if (hCaption) {
        char szCaption[64] = "Video Resolution ";
        switch (g_resolution) {
            case RES_640X480:
                strcat(szCaption, "(640x480)");
                break;
            case RES_800X600:
                strcat(szCaption, "(800x600)");
                break;
            case RES_1024X768:
                strcat(szCaption, "(1024x768)");
                break;
        }
        SetWindowTextA(hCaption, szCaption);
    }
}

RVA(0x00036f30, 0x114)
void InitSlider(HWND hDlg, u32 id, i32 pos) {
    if (hDlg) {
        HWND hSlider = GetDlgItem(hDlg, id);
        if (hSlider) {
            CSliderCtrl* pSlider = static_cast<CSliderCtrl*>(CWnd::FromHandle(hSlider));
            if (pSlider) {
                pSlider->SetRange(IDX(RES_640X480), IDX(RES_1024X768), true);
                pSlider->SetPos(pos);
                UpdateResCaption(hDlg);
            }
        }
    }
}

RVA(0x000370a0, 0xf1)
void UpdateSlider(HWND hDlg, HWND hSlider, i32 code, i32 pos) {
    CSliderCtrl* pSlider = static_cast<CSliderCtrl*>(CWnd::FromHandle(hSlider));
    if (pSlider) {
        g_resolution = static_cast<Resolution>(pSlider->GetPos());
        UpdateResCaption(hDlg);
    }
}

RVA(0x000371e0, 0x5b)
void InitScrollBar(HWND hDlg, u32 id, i32 pos, i32 max) {
    HWND h = GetDlgItem(hDlg, id);
    if (h) {
        SCROLLINFO si;
        si.nMax = max;
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS;
        si.nMin = 1;
        // Retail bug: a bar with a page ends nine places before nMax. Music and scroll speed reach
        // 91 and not 100, sound and voice 71 and not 80, and a higher setting comes down when the
        // dialog is opened and closed with OK.
        si.nPage = s_scrollPage;
        si.nPos = pos;
        SetScrollInfo(h, SB_CTL, &si, false);
    }
}

RVA(0x00037260, 0x220)
void UpdateScrollBar(HWND hDlg, HWND hCtrl, i32 code, i32 pos) {
    if (!hCtrl) {
        return;
    }
    SCROLLINFO si;
    si.cbSize = sizeof(si);
    si.fMask = SIF_POS;
    GetScrollInfo(hCtrl, SB_CTL, &si);
    if (code != SB_THUMBTRACK && code != SB_THUMBPOSITION) {
        pos = si.nPos;
    }
    switch (code) {
        case SB_LINEUP:
            pos--;
            break;
        case SB_LINEDOWN:
            pos++;
            break;
        case SB_PAGEUP:
            pos -= s_scrollPage;
            break;
        case SB_PAGEDOWN:
            pos += s_scrollPage;
            break;
        case SB_THUMBPOSITION:
            break;
        case SB_THUMBTRACK:
            break;
        default:
            return;
    }
    si.fMask = SIF_POS;
    si.nPos = pos;
    // Retail bug: the bar stays within its range, but pos goes on to the volumes as it is. With a
    // click beside the slider it can be below zero until the dialog is closed.
    SetScrollInfo(hCtrl, SB_CTL, &si, true);
    if (hCtrl == GetDlgItem(hDlg, IDC_MUSIC_VOLUME)) {
        g_pGruntzMgr->GetMidiMgr()->SetMasterVolume(pos);
        return;
    }
    if (hCtrl == GetDlgItem(hDlg, IDC_SCROLL_SPEED)) {
        g_pGruntzMgr->SetScrollSpeed(pos);
        return;
    }
    if (hCtrl == GetDlgItem(hDlg, IDC_VOICE_VOLUME)) {
        g_pGruntzMgr->SetMasterVoiceVolume(pos);
        if (code == SB_THUMBTRACK) {
            return;
        }
        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_VOICE", pos);
        return;
    }
    if (hCtrl == GetDlgItem(hDlg, IDC_SOUND_VOLUME)) {
        g_pGruntzMgr->SetMasterSoundVolume(pos);
        if (code == SB_THUMBTRACK) {
            return;
        }
        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_CHIPFALLOUT");
        return;
    }
}
