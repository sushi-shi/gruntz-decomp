#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/PlayerSlot.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawWorkerHost.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DinMgr2/DirectInputMgr.h>
#include <DinMgr2/InputMgrPtr.h>
#include <Enums.h>
#include <Gruntz/ActionOptions.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CBrickz.h>
#include <Gruntz/ChatBox.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/DrawDebugStats.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GameText.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/InitLevel.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MgrAutoScroll.h>
#include <Gruntz/MiniMap.h>
#include <Gruntz/Multi.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/PlayStringId.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/String.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/View.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/Warlord.h>
#include <Gruntz/WwdGameReg.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <MidiMgr/MidiMgr.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/EngStr.h>
#include <Wap32/Object.h>
#include <Wap32/ScreenGeometry.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdGameObjectFamily.h>

#include <ddraw.h>
#include <new>
#include <stdio.h>
#include <string.h>
#include <windowsx.h>

static const i32 s_noNetworkPlayer = -2;
static const i32 s_defaultMaxGruntz = 15;

DATA(0x00212f78)
char* g_colorNames[] =
    {"Color 0", "Color 1", "Color 2", "Color 3", "Color 4", "Color 5", "Color 6", "Color 7"};
DATA(0x00212fc0)
char* g_difficultyNames[] = {"Easy", "Normal", "Hard"};

DATA(0x0024c3f0)
b32 g_playerColorAvailable[TINT_COUNT];

RVA(0x000da790, 0xb0)
CPlayerSlot::CPlayerSlot() {
    m_playerIndex = -1;
    m_networkPlayerId = s_noNetworkPlayer;
    m_active = false;
    m_joined = false;
    m_humanControlled = true;
    m_name = "";
    m_color = TINT_ORANGE;
    m_difficulty = BZDIFF_EASY;
    m_focusX = 0;
    m_focusY = 0;
    m_maxGruntz = s_defaultMaxGruntz;
    m_dropped = false;
    m_optionsPresenceCounted = false;
    m_latency.Clear();
}

RVA(0x000da870, 0xb8)
b32 CPlayerSlot::Init(i32 index) {
    m_playerIndex = index;
    m_networkPlayerId = s_noNetworkPlayer;
    m_active = false;
    m_joined = false;
    m_humanControlled = true;
    m_name = "";
    m_color = static_cast<ColorTint>(index);
    m_difficulty = BZDIFF_EASY;
    m_focusX = 0;
    m_focusY = 0;
    m_maxGruntz = s_defaultMaxGruntz;
    m_dropped = false;
    m_optionsPresenceCounted = false;
    m_name = GetDefaultPlayerName(0);
    m_latency.Clear();
    return true;
}

inline void CPlayerSlot::Clear() {
    m_playerIndex = -1;
    m_networkPlayerId = s_noNetworkPlayer;
    m_active = false;
    m_humanControlled = true;
    m_name = "";
    m_color = TINT_ORANGE;
    m_difficulty = BZDIFF_EASY;
    m_focusX = 0;
    m_focusY = 0;
    m_maxGruntz = s_defaultMaxGruntz;
    m_dropped = false;
    m_optionsPresenceCounted = false;
    m_latency.Clear();
}

RVA(0x000da960, 0x5b)
void CPlayerSlot::Term() {
    Clear();
}

RVA(0x000da9e0, 0x60)
b32 CPlayerSlot::Reset() {
    Clear();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000daa60, 0x24)
b32 CPlayerSlot::ClearRoundState() {
    m_active = true;
    m_ready = false;
    m_dropped = false;
    m_optionsPresenceCounted = false;
    m_latency.Clear();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000daaa0, 0xd3)
b32 FillColorCombo(HWND hDlg, i32 nID, i32 curSel) {
    if (hDlg == NULL) {
        return false;
    }
    HWND cb = GetDlgItem(hDlg, nID);
    if (cb == NULL) {
        return false;
    }
    ComboBox_ResetContent(cb);
    for (i32 i = 0; i < TINT_COUNT; i++) {
        ComboBox_AddString(cb, static_cast<const char*>(GetColorName(i, false)));
    }
    if (curSel >= 0) {
        ComboBox_SetCurSel(cb, curSel);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000dabc0, 0xd3)
b32 FillDifficultyCombo(HWND hDlg, i32 nID, i32 curSel) {
    if (hDlg == NULL) {
        return false;
    }
    HWND cb = GetDlgItem(hDlg, nID);
    if (cb == NULL) {
        return false;
    }
    ComboBox_ResetContent(cb);
    for (i32 i = 0; i < IDX(BZDIFF_HARD) + 1; i++) {
        ComboBox_AddString(cb, static_cast<const char*>(GetDifficultyName(i, false)));
    }
    if (curSel >= 0) {
        ComboBox_SetCurSel(cb, curSel);
    }
    return true;
}

RVA(0x000dace0, 0x239)
b32 CPlayerSlot::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    char name[SERIAL_NAME_LEN];

    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_playerIndex, sizeof(m_playerIndex));
            ar->Write(&m_color, sizeof(m_color));
            ar->Write(&m_warlordObjectId, sizeof(m_warlordObjectId));
            ar->Write(&m_difficulty, sizeof(m_difficulty));
            ar->Write(&m_humanControlled, sizeof(m_humanControlled));
            ar->Write(&m_networkPlayerId, sizeof(m_networkPlayerId));
            ar->Write(&m_ready, sizeof(m_ready));
            ar->Write(&m_active, sizeof(m_active));
            ar->Write(&m_joined, sizeof(m_joined));
            ar->Write(&m_eliminated, sizeof(m_eliminated));
            g_serialCounter++;
            memset(name, 0, sizeof(name));
            strcpy(name, m_name);
            ar->Write(name, SERIAL_NAME_LEN);
            ar->Write(&m_focusX, sizeof(m_focusX));
            ar->Write(&m_focusY, sizeof(m_focusY));
            ar->Write(&m_maxGruntz, sizeof(m_maxGruntz));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_playerIndex, sizeof(m_playerIndex));
            ar->Read(&m_color, sizeof(m_color));
            ar->Read(&m_warlordObjectId, sizeof(m_warlordObjectId));
            ar->Read(&m_difficulty, sizeof(m_difficulty));
            ar->Read(&m_humanControlled, sizeof(m_humanControlled));
            ar->Read(&m_networkPlayerId, sizeof(m_networkPlayerId));
            ar->Read(&m_ready, sizeof(m_ready));
            ar->Read(&m_active, sizeof(m_active));
            ar->Read(&m_joined, sizeof(m_joined));
            ar->Read(&m_eliminated, sizeof(m_eliminated));
            g_serialCounter++;
            ar->Read(name, SERIAL_NAME_LEN);
            m_name = name;
            ar->Read(&m_focusX, sizeof(m_focusX));
            ar->Read(&m_focusY, sizeof(m_focusY));
            ar->Read(&m_maxGruntz, sizeof(m_maxGruntz));
            break;
    }
    return GetBattlezAiController()->Archive(ar, mode, typeId, payload) != false;
}

RVA(0x000dafb0, 0x71)
CString CPlayerSlot::GetDefaultPlayerName(i32) {
    CString name("Player");
    return name;
}

RVA(0x000db050, 0x90)
CString GetColorName(i32 colorIdx, b32 upper) {
    CString s;
    s = g_colorNames[colorIdx];
    if (upper) {
        s.MakeUpper();
    }
    return s;
}

RVA(0x000db110, 0x90)
CString GetDifficultyName(i32 diffIdx, b32 upper) {
    CString s;
    s = g_difficultyNames[diffIdx];
    if (upper) {
        s.MakeUpper();
    }
    return s;
}

RVA(0x000db1d0, 0x14)
void ResetPlayerColorAvailability() {
    for (i32 i = 0; i < TINT_COUNT; i++) {
        g_playerColorAvailable[i] = true;
    }
}

RVA(0x000db200, 0x51)
b32 CPlayerSlot::ChangeColor(i32 color) {
    if (m_color == color) {
        return true;
    }
    if (IsPlayerColorAvailable(static_cast<ColorTint>(color))) {
        SetPlayerColorAvailable(m_color, true);
        SetPlayerColorAvailable(static_cast<ColorTint>(color), false);
        m_color = static_cast<ColorTint>(color);
        return true;
    }
    return false;
}

RVA(0x000db280, 0x1b)
ColorTint FindAvailablePlayerColor() {
    for (i32 i = 0; i < TINT_COUNT; i++) {
        if (g_playerColorAvailable[i]) {
            return static_cast<ColorTint>(i);
        }
    }
    return TINT_ORANGE;
}

RVA(0x000db2b0, 0x10)
void SetPlayerColorAvailable(ColorTint color, b32 available) {
    g_playerColorAvailable[IDX(color)] = available;
}

RVA(0x000db2d0, 0xc)
b32 IsPlayerColorAvailable(ColorTint color) {
    return g_playerColorAvailable[IDX(color)];
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000db2f0, 0x2b)
b32 CPlayerSlot::Deactivate() {
    if (!m_active) {
        return false;
    }
    if (!m_humanControlled) {
        GetBattlezAiController()->Deactivate();
    }
    m_active = false;
    return true;
}
