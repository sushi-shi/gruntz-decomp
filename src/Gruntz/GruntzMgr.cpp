#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzMgr.h>

#include <ButeMgr/ButeMgr.h>
#include <CryptMgr/BitStreamBlowfish.h>
#include <CryptMgr/Blowfish.h>
#include <Crypto/FecCrypt.h>
#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawShadeBlit.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/PixelShift.h>
#include <DDrawMgr/ShadeTableCache.h>
#include <DDrawMgr/WorkerLookup.h>
#include <DinMgr2/InputMgrPtr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/Dialogs.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FaderMgr.h>
#include <Gruntz/FaderSettings.h>
#include <Gruntz/FileStream.h>
#include <Gruntz/Fonts.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GameText.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzApp.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzCommandMacros.h>
#include <Gruntz/GruntzDebugDialog.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgrMacros.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/InputDeviceSel.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightMgr.h>
#include <Gruntz/LoadGameMenu.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapLogic.h>
#include <Gruntz/MgrAutoScroll.h>
#include <Gruntz/MovieEntryId.h>
#include <Gruntz/MovieId.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/PathBuffer.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PortalPath.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/Resolution.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SaveFrontBufferShot.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialObjectFactory.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundFont.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/StartUpPrompt.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/Utils.h>
#include <Gruntz/VideoConfig.h>
#include <Gruntz/Warlord.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Io/SmackMgr.h>
#include <Lith/BDefs.h>
#include <MidiMgr/MidiMgr.h>
#include <NetMgr/NetMgr.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RegMgr/RegMgr.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap32/GameApp.h>
#include <Wap32/Object.h>
#include <Wap32/ScreenGeometry.h>
#include <Wap32/Wap32.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdGameObjectFamily.h>
// The state and manager headers stand in retail's class-definition order: cl emits
// the inline members of a unit in that order (include-order-pinned.tsv).
#include <Gruntz/Play.h>
#include <Gruntz/Attract.h>
#include <Gruntz/MenuState.h>
#include <Gruntz/HelpState.h>
#include <Gruntz/SplashState.h>
#include <Gruntz/Demo.h>
#include <Gruntz/Multi.h>
#include <Gruntz/BootyState.h>
#include <Gruntz/CreditsState.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Gruntz/FontConfig.h>
#include <DinMgr2/DirectInputMgr.h>

#include <ddraw.h>
#include <dplobby.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strstrea.h>
#include <time.h>

RVA_DYNINIT(0x00082970, 0xa, g_areaNames)
RVA_DYNINIT(0x00082990, 0x79, g_areaNames)
RVA_DYNINIT(0x00082a30, 0xe, g_areaNames)
RVA_DYNINIT(0x00082a50, 0x14, g_areaNames)
DATA(0x002454e8)
CString g_areaNames[8] = {
    "Rocky Roadz",
    "Gruntziclez",
    "Trouble in the Tropicz",
    "High on Sweetz",
    "High Rollerz",
    "Honey, I Shrunk the Gruntz!",
    "The Miniature Masterz",
    "Gruntz in Space",
};

RVA_DYNINIT(0x00082a80, 0xa, theApp)
RVA_DYNINIT(0x00082aa0, 0x10, theApp)
RVA_DYNINIT(0x00082ac0, 0xe, theApp)
RVA_DYNINIT(0x00082ae0, 0xa, theApp)
DATA(0x002451a8)
CWinApp theApp("Gruntz");

DATA(0x00245270)
GruntDeathType g_areaPitDeath;

RVA_DYNINIT(0x00082b00, 0xa, g_buteMgr)
RVA_DYNINIT(0x00082b20, 0xa, g_buteMgr)
RVA_DYNINIT(0x00082b40, 0xe, g_buteMgr)
RVA_DYNINIT(0x00082b60, 0xa, g_buteMgr)
DATA(0x002453d8)
CButeMgr g_buteMgr;

DATA(0x002452a4)
i32 g_screenShakeAmplitudeX;
DATA(0x002452cc)
i32 g_screenShakeAmplitudeY;
DATA(0x00245508)
i32 g_screenShakeMinDelayMs;
DATA(0x0024550c)
i32 g_screenShakeMaxDelayMs;

DATA(0x00245510)
FILE* g_logFile;

RVA_DYNINIT(0x00082b80, 0xa, g_sDebug1)
RVA_DYNINIT(0x00082ba0, 0xa, g_sDebug1)
RVA_DYNINIT(0x00082bc0, 0xe, g_sDebug1)
RVA_DYNINIT(0x00082be0, 0xa, g_sDebug1)
DATA(0x00245524)
CString g_sDebug1;

RVA_DYNINIT(0x00082c00, 0xa, g_sDebug2)
RVA_DYNINIT(0x00082c20, 0xa, g_sDebug2)
RVA_DYNINIT(0x00082c40, 0xe, g_sDebug2)
RVA_DYNINIT(0x00082c60, 0xa, g_sDebug2)
DATA(0x00245528)
CString g_sDebug2;

RVA_DYNINIT(0x00082c80, 0xa, g_sDebug3)
RVA_DYNINIT(0x00082ca0, 0xa, g_sDebug3)
RVA_DYNINIT(0x00082cc0, 0xe, g_sDebug3)
RVA_DYNINIT(0x00082ce0, 0xa, g_sDebug3)
DATA(0x0024552c)
CString g_sDebug3;

RVA_DYNINIT(0x00082d00, 0xa, g_sDebug4)
RVA_DYNINIT(0x00082d20, 0xa, g_sDebug4)
RVA_DYNINIT(0x00082d40, 0xe, g_sDebug4)
RVA_DYNINIT(0x00082d60, 0xa, g_sDebug4)
DATA(0x00245530)
CString g_sDebug4;

RVA_DYNINIT(0x00082d80, 0xa, g_sDebug5)
RVA_DYNINIT(0x00082da0, 0xa, g_sDebug5)
RVA_DYNINIT(0x00082dc0, 0xe, g_sDebug5)
RVA_DYNINIT(0x00082de0, 0xa, g_sDebug5)
DATA(0x00245514)
CString g_sDebug5;

RVA_DYNINIT(0x00082e00, 0xa, g_sDebug6)
RVA_DYNINIT(0x00082e20, 0xa, g_sDebug6)
RVA_DYNINIT(0x00082e40, 0xe, g_sDebug6)
RVA_DYNINIT(0x00082e60, 0xa, g_sDebug6)
DATA(0x00245518)
CString g_sDebug6;

RVA_DYNINIT(0x00082e80, 0xa, g_sDebug7)
RVA_DYNINIT(0x00082ea0, 0xa, g_sDebug7)
RVA_DYNINIT(0x00082ec0, 0xe, g_sDebug7)
RVA_DYNINIT(0x00082ee0, 0xa, g_sDebug7)
DATA(0x0024551c)
CString g_sDebug7;

RVA_DYNINIT(0x00082f00, 0xa, g_sDebug8)
RVA_DYNINIT(0x00082f20, 0xa, g_sDebug8)
RVA_DYNINIT(0x00082f40, 0xe, g_sDebug8)
RVA_DYNINIT(0x00082f60, 0xa, g_sDebug8)
DATA(0x00245520)
CString g_sDebug8;

DATA(0x00245534)
i32 g_attractStateCount;
DATA(0x0024553c)
GruntDeathType g_nHazardDeath;

RVA_DYNINIT(0x00082f80, 0xa, g_coordPool)
RVA_DYNINIT(0x00082fa0, 0x17, g_coordPool)
RVA_DYNINIT(0x00082fd0, 0xe, g_coordPool)
RVA_DYNINIT(0x00082ff0, 0x2f, g_coordPool)
DATA(0x00245540)
FreeNodePool<Coord> g_coordPool;

DATA(0x00245550)
i32 g_cfgWord;

DATA(0x002452d8)
char g_msgScratch[256];

DATA(0x002451a4)
i32 g_nGRow;
DATA(0x00245268)
i32 g_nGToy;
DATA(0x0024526c)
i32 g_nGPlayer;
DATA(0x002452a8)
i32 g_nGRadius;
DATA(0x002452d0)
i32 g_nGTool;
DATA(0x002452d4)
i32 g_nGColor;
DATA(0x00245538)
i32 g_nGCol;
DATA(0x00245558)
i32 g_debugGruntMoveLeft;
DATA(0x0024555c)
i32 g_debugGruntMoveTop;
DATA(0x00245560)
i32 g_debugGruntMoveRight;
DATA(0x00245564)
i32 g_debugGruntMoveBottom;
DATA(0x00245568)
i32 g_nGAIType;

DATA(0x0024556c)
CGruntzMgr* g_gameReg = NULL;

DATA(0x00245570)
CDirectInputMgr* g_inputMgr = NULL;
DATA(0x00245574)
CInputDeviceGroup* g_joystickDevices = NULL;
DATA(0x00245578)
CControlMgr* g_gameplayInput = NULL;

namespace NetLobby {

    DATA(0x0024557c)
    HWND g_curDlg = NULL;
} // namespace NetLobby

DATA(0x00245580)
i32 g_lastNow = 0;
DATA(0x00245584)
u32 g_frameDelta = 0;
DATA(0x00245588)
u32 g_frameTime = 0;
DATA(0x0024558c)
i32 g_frameTicks = 0;
DATA(0x00245590)
i32 g_period50CountdownMs = 0;
DATA(0x00245594)
i32 g_period100CountdownMs = 0;
DATA(0x00245598)
i32 g_period200CountdownMs = 0;
DATA(0x0024559c)
i32 g_period400CountdownMs = 0;
DATA(0x002455a0)
i32 g_period500CountdownMs = 0;

DATA(0x002455a4)
b32 g_gruntDestruction = false;
DATA(0x002455a8)
b32 g_gruntCreation = false;
DATA(0x002455ac)
b32 g_gooPuddlez = false;
DATA(0x002455b0)
b32 g_traitorMode = false;

DATA(0x0020fa70)
i32 g_localVersion = 1;
DATA(0x0020fa74)
i32 g_remoteVersion = 1;
DATA(0x0020fa78)
// The number of each movie on the DVD, by MovieId + 1; nothing reads it.
i32 g_nDvdMovieNumbers[16] = {1, 2, -1, 3, -1, 4, -1, 5, -1, 6, -1, 7, -1, 8, 9, 10};
DATA(0x0020fab8)
GUID g_dplayAppGuid =
    {0xf41cf640, 0x91b2, 0x11d1, {0x8d, 0xfc, 0x00, 0x60, 0x97, 0x9f, 0xa8, 0x1e}};
DATA(0x0020fac8)
b32 g_graphicsRestoreEnabled = true;

RVA(0x00083030, 0x1b6)
CGruntzMgr::CGruntzMgr() {
    m_curState = NULL;
    m_world = NULL;
    m_resourceArchive = NULL;
    m_settings = NULL;
    m_gameStats = NULL;
    m_reserved3c = NULL;
    m_faderMgr = NULL;
    m_cheatMgr = NULL;
    m_midi = NULL;
    m_reserved4c = 0;
    m_shadeCache = NULL;
    m_reserved64 = 0;
    m_lobby = NULL;
    m_worldSounds = NULL;
    m_saveGame = NULL;
    m_chatLog = NULL;
    m_voiceManager = NULL;
    m_triggerMgr = NULL;
    m_commandMgr = NULL;
    m_tileGrid = NULL;
    m_gruntPalettes = NULL;
    m_lightFxMgr = NULL;
    m_lobbyResult = 0;
    m_lobbyProbed = false;
    m_delayedQuitPending = false;
    m_reserveda8 = 0;
    m_modalBusy = false;
    m_renderSuspended = false;
    m_reservedb4 = 0;
    m_loadingSaveGame = false;
    m_isCheckpointPrompts = true;
    m_connSettings = NULL;
    m_saveInfoRec = NULL;
    m_numRuns = 0;
    m_numMovies = 0;
    m_reservedcc = 30;
    SET_SIZE_COMPONENTS(m_modeSize, 0, 0);
    m_colorDepth = BPP_RGB_16;
    m_runsFromCd = true;
    m_rezOnCd = false;
    m_moviezOnCd = false;
    m_musicEnabled = true;
    m_soundEnabled = true;
    m_isVoiceEnabled = true;
    m_isAmbientEnabled = true;
    m_isInterlaced = false;
    m_isEasyMode = false;
    m_isCustomLevel = false;
    m_isBuiltInBattlezLevel = false;
    m_isBuiltInMultiplayerLevel = false;
    m_gameMode = GAMEMODE_NONE;
    m_isHighDetail = true;
    m_isEffectsEnabled = true;
    m_computerPlayerCount = PLAYER_SLOT_COUNT - 1;
}

RVA(0x00083300, 0x17)
b32 CGruntzMgr::IsValid() {
    if (m_world) {
        if (m_curState) {
            return true;
        }
    }
    return false;
}

RVA_COMPGEN(0x00083330, 0x1e, ??_GCGruntzMgr@@UAEPAXI@Z)

GZ_ENUM_CONST_BEGIN(GruntzGameTiming)
    GRUNTZ_PERIODIC_TIMER_MS = 33
GZ_ENUM_CONST_END(GruntzGameTiming)

GZ_ENUM_CONST_BEGIN(CheatStringId)
    IDS_CHEATED_CANNOT_SAVE = 0x81aa
GZ_ENUM_CONST_END(CheatStringId)

DATA(0x002455b4)
b32 g_disableAudio = false;
DATA(0x002455bc)
b32 g_disableSound = false;
DATA(0x002455c0)
b32 g_disableMusic = false;
DATA(0x002455c4)
b32 g_disableFades = false;
DATA(0x002455c8)
b32 g_disableJoystick = false;
DATA(0x002455cc)
b32 g_disableSoundFonts = false;
DATA(0x002455d0)
b32 g_disableDirectVideo = false;
DATA(0x002455d4)
b32 g_enableHqMovie = false;
DATA(0x002455d8)
b32 g_enableTriple = false;
DATA(0x002455dc)
b32 g_enableHiColor = false;
DATA(0x002455e0)
b32 g_enableTrueColor = false;
DATA(0x002455e4)
b32 g_enableEmulation = false;
DATA(0x002455e8)
b32 g_monolithOverlayVisible = false;
DATA(0x002455ec)
b32 g_cdPromptResult = false;
DATA(0x002455f0)
b32 g_levelBias100 = false;
DATA(0x002455f4)
DebugDisplayFlags g_debugDisplayFlags = DEBUG_DISPLAY_NONE;
DATA(0x002455f8)
b32 g_explosionz = false;
DATA(0x002455fc)
i32 g_battlezTurnPlayerIndex = 0;
DATA(0x00245600)
b32 g_resolutionChanged = false;

RVA(0x00083360, 0xb2)
CGruntzMgr::~CGruntzMgr() {
    Term();
}

RVA(0x00083450, 0x192d)
b32 CGruntzMgr::Setup(CGameWnd* pGameWnd, char* szCmdLine) {
    if (!g_coordPool.Init(20000, 4)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1028);
        return false;
    }

    if (!CGameMgr::Setup(pGameWnd, szCmdLine)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1122);
        return false;
    }
    if (!InitializeFonts()) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1123);
        return false;
    }
    srand((timeGetTime() + GetTickCount()) >> 1);
    g_gameAppTimerPeriodMs = GRUNTZ_PERIODIC_TIMER_MS;
    while (ShowCursor(false) >= 0) {
    }

    m_settings = new CRegMgr;
    if (!m_settings
             ->Init("Monolith Productions", "Gruntz", "1.0", NULL, HKEY_LOCAL_MACHINE, NULL)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1030);
        return false;
    }
    SET_SIZE_COMPONENTS(m_savedModeSize, SCREEN_W_PX, SCREEN_H_PX);
    m_numRuns = m_settings->Get("Num Runs", 0);
    m_numMovies = m_settings->Get("Num Movies", 0);
    g_enableHqMovie = !m_settings->Get("Disable High Quality Movie", false);
    g_disableAudio = m_settings->Get("Disable Audio", false);
    g_disableSound = m_settings->Get("Disable Sound", false);
    g_disableMusic = m_settings->Get("Disable Music", false);
    g_disableFades = m_settings->Get("Disable Fades", false);
    g_disableDirectVideo = m_settings->Get("Disable Direct Video Access", false);
    g_disableJoystick = m_settings->Get("Disable Joystick", false);
    g_disableSoundFonts = m_settings->Get("Disable SoundFonts", false);
    g_enableTriple = m_settings->Get("Enable Triple", false);
    g_enableHiColor = m_settings->Get("Enable HiColor", false);
    g_enableTrueColor = m_settings->Get("Enable TrueColor", false);
    g_enableEmulation = m_settings->Get("Enable Emulation", false);
    m_isCheckpointPrompts = m_settings->Get("Checkpoint Prompts", true);
    g_enableHiColor = true;
    g_nGPlayer = 0;
    g_nGTool = 0;
    g_nGToy = 0;
    g_nGAIType = 0;
    g_nGCol = 0;
    g_nGRow = 0;
    g_nGColor = 1;
    g_nGRadius = 0;
    g_debugGruntMoveLeft = 0;
    g_debugGruntMoveRight = 0;
    g_debugGruntMoveTop = 0;
    g_debugGruntMoveBottom = 0;

    b32 musicEnabled = m_settings->Get("Music", IsMusicEnabled());
    b32 soundEnabled = m_settings->Get("Sound", IsSoundEnabled());
    b32 voiceEnabled = m_settings->Get("Voice", m_isVoiceEnabled);
    b32 ambientEnabled = m_settings->Get("Ambient", m_isAmbientEnabled);
    b32 interlaced = m_settings->Get("Interlaced", m_isInterlaced);
    b32 highDetail = m_settings->Get("High Detail", m_isHighDetail);
    b32 effectsEnabled = m_settings->Get("High Detail", m_isEffectsEnabled);
    m_isEasyMode = m_settings->Get("Easy Mode", m_isEasyMode);
    Resolution resolution =
        static_cast<Resolution>(m_settings->Get("Resolution", IDX(RES_640X480)));
    if (resolution == RES_1024X768) {
        SET_SIZE_COMPONENTS(m_savedModeSize, DISPLAY_WIDTH_1024, DISPLAY_HEIGHT_768);
    } else if (resolution == RES_800X600) {
        SET_SIZE_COMPONENTS(m_savedModeSize, DISPLAY_WIDTH_800, DISPLAY_HEIGHT_600);
    } else {
        SET_SIZE_COMPONENTS(m_savedModeSize, SCREEN_W_PX, SCREEN_H_PX);
    }
    i32 musicVolume = m_settings->Get("Music Volume", VOLUME_PCT_MAX);
    i32 soundVolume = m_settings->Get("Sound Volume", 60);
    i32 voiceVolume = m_settings->Get("Voice Volume", 80);
    i32 scrollSpeed = m_settings->Get("Scroll Speed", 20);
    m_soundVolume = soundVolume;
    m_voiceVolume = voiceVolume;

    m_scrollSpeed = scrollSpeed;
    m_numRuns++;
    if (g_disableDirectVideo) {
        g_disableFades = true;
        g_enableEmulation = true;
    }
    m_modalBusy = false;
    m_renderSuspended = false;
    m_driveLetterProbed = false;
    m_driveLetter = 0;
    GetGruntzDriveLetter();

    b32 noLogo = false;
    GameStateId mode = GAMESTATE_ATTRACT;
    char cpy[300];
    char levelName[128];
    levelName[0] = 0;
    if (szCmdLine) {
        char buf[300];
        strcpy(buf, szCmdLine);
        strupr(buf);
        if (strstr(buf, "PLAY")) {
            mode = GAMESTATE_PLAY;
        }
        if (strstr(buf, "MULTI")) {
            mode = GAMESTATE_MULTI;
        }
        if (strstr(buf, "DEMO")) {
            mode = GAMESTATE_DEMO;
        }
        if (strstr(buf, "SELECT")) {
            mode = GAMESTATE_LEVEL_SELECT;
        }
        if (strstr(buf, "NOLOGO")) {
            noLogo = true;
        }
        strstr(buf, "NOMOVIES");
        if (strstr(buf, "LOAD:")) {
            strcpy(cpy, buf);
            char* tok = strstr(cpy, "LOAD:");
            if (tok && strlen(tok) > 5) {
                tok += 5;
                i32 j = 0;
                while (tok[j] != ' ' && tok[j] != 0) {
                    ++j;
                }
                tok[j] = 0;
                if (tok[0] != 0) {
                    for (char* q = tok; *q; ++q) {
                        if (*q == '_') {
                            *q = ' ';
                        }
                        if (*q == '+') {
                            *q = ' ';
                        }
                    }
                }
                strcpy(levelName, tok);
            }
        }
    }
    if (InitializeLobbyConnectionSettings()) {
        mode = GAMESTATE_MULTI;
        m_reservedb4 = 0;
    }

    theApp.m_hInstance = m_owner->m_hInstance;
    char dpBuf[256];
    strcpy(dpBuf, szCmdLine);
    AfxWinInit(m_owner->m_hInstance, NULL, dpBuf, SW_SHOWNORMAL);
    m_strWorldFile.Empty();

    m_world = new CWap;
    i32 flags =
        IDX(SURFACEMGR_SKIP_OVERLAY | SURFACEMGR_DIRECT_OBJECT_MOVEMENT
            | SURFACEMGR_CONSUME_ANIMATION_EVENTS | SURFACEMGR_SOUND_PRIORITY);
    if (g_disableAudio || g_disableSound) {
        flags =
            IDX(SURFACEMGR_SKIP_OVERLAY | SURFACEMGR_DISABLE_SOUND
                | SURFACEMGR_DIRECT_OBJECT_MOVEMENT | SURFACEMGR_CONSUME_ANIMATION_EVENTS
                | SURFACEMGR_SOUND_PRIORITY);
    }
    if (g_enableEmulation) {
        flags |= IDX(SURFACEMGR_EMULATION_ONLY);
    }
    m_colorDepth = BPP_RGB_16;
    if (!m_world->Init(m_gameWnd->m_hwnd, SCREEN_W_PX, SCREEN_H_PX, BPP_RGB_16, flags)) {
        ReportWorldStatus(WORLD_REPORT_STARTUP_INIT);
        return false;
    }
    LevelCoordRect rect;
    SET_RECT_COMPONENTS(rect, 0, 0, SCREEN_H_PX - 1, SCREEN_H_PX - 1);
    m_world->GetLevel()->UpdatePlaneViewports(&rect);
    SET_SIZE_COMPONENTS(m_modeSize, SCREEN_W_PX, SCREEN_H_PX);
    m_world->SetRestoreHandler(&RestoreGameGraphics);
    CGameLevel* view = m_world->GetLevel();
    view->m_maxStepX = 14;
    view->m_maxStepY = 14;
    m_world->m_displayBuffers->CreateOverlay(false, 0x30000);
    RecomputeViewScale();
    RegisterGameObjectLogicTypes(m_world);
    if (!MakeRezPath()) {
        return false;
    }

    SAFE_DELETE(m_resourceArchive);
    m_resourceArchive = new CRezMgr;
    if (!ResourceArchive()->Open(GetRezPath(), true, false)) {
        ReportError(IDX(IDS_LOAD_RESOURCE_FILE), 1033);
        return false;
    }
    if (!ResourceArchive()->OpenAdditional("GRUNTZ.VRZ", false)) {
        ReportError(IDX(IDS_LOAD_VOICE_RESOURCE_FILE), 1120);
        return false;
    }
    ResourceArchive()->OpenAdditional("GRUNTZ.ZZZ", true);
    ResourceArchive()->OpenAdditional("GRUNTZ.XXX", true);
    ConfigureSurfaceColorKey(m_colorDepth);

    m_faderMgr = new CFaderMgr;
    if (!m_faderMgr->SetDefaults(NULL, NULL, NULL)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1034);
        return false;
    }
    m_cheatMgr = new CCheatMgr;
    if (!GetCheatMgr()->Init(m_gameWnd->m_hwnd)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1035);
        return false;
    }
    if (!g_disableAudio && !g_disableSoundFonts) {
        if (SFManager_SelectBestDevice()) {
            if (!BuildSoundFontPath(GetGruntzDriveLetter())) {
                CloseSoundFontDevice();
            }
        }
    }

    m_midi = new CMidiMgr;
    if (!m_midi->Initialize(m_owner->m_hInstance, m_gameWnd->m_hwnd, false)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1036);
        return false;
    }
    if (!g_disableAudio && !g_disableMusic) {
        m_midi->SetMasterVolume(musicVolume);
    } else {
        m_midi->SetEnabled(false);
    }

    SAFE_DELETE(m_worldSounds);
    m_worldSounds = new CAmbientSoundMgr;
    if (!m_worldSounds->Init(m_world->SoundRegistry(), soundVolume)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1037);
        return false;
    }
    m_worldSounds->SetEnabled(ambientEnabled);
    SetSoundVolume(soundVolume);

    SetVoiceVolume(voiceVolume);
    m_scrollSpeed = scrollSpeed;

    g_inputMgr = new CDirectInputMgr;
    if (!g_inputMgr->Create(
            m_gameWnd->m_hwnd,
            m_owner->m_hInstance,
            IDX(DIN_CREATE_ASYNC_KEYBOARD | DIN_CREATE_NO_MOUSE | DIN_CREATE_NO_JOYSTICKS)
        )) {
        SAFE_DELETE(g_inputMgr);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1038);
        return false;
    }

    g_joystickDevices = g_inputMgr->CreateDeviceGroup(
        g_inputMgr->GetJoystick(0),
        g_inputMgr->GetJoystick(1),
        g_inputMgr->GetJoystick(2),
        g_inputMgr->GetJoystick(3),
        NULL,
        NULL,
        0
    );
    if (!g_joystickDevices) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1039);
        return false;
    }

    CKeyboardDevice* keyboard = g_inputMgr->GetKeyboard();
    if (keyboard != NULL) {
        keyboard->SetKeyBinding(INPUT_BINDING_BUTTON0, VK_CONTROL);
        keyboard->SetKeyBinding(INPUT_BINDING_BUTTON1, 'X');
        keyboard->SetKeyBinding(INPUT_BINDING_BUTTON2, VK_SPACE);
        keyboard->SetKeyBinding(INPUT_BINDING_BUTTON3, VK_RETURN);
        keyboard->SetKeyBinding(INPUT_BINDING_BUTTON8, 0);
    }

    m_shadeCache = new CShadeTableCache;
    if (!m_shadeCache->Init()) {
        SAFE_DELETE(m_shadeCache);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1040);
        return false;
    }

    m_lightFxMgr = new CLightMgr;
    if (!m_lightFxMgr->Init(this, NULL)) {
        SAFE_DELETE(m_lightFxMgr);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1041);
        return false;
    }
    m_saveGame = new CSaveMgr;
    if (!m_saveGame->Init("")) {
        SAFE_DELETE(m_saveGame);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1042);
        return false;
    }
    m_gameStats = new CStatsMgr;
    if (!m_gameStats->ResetWithLevelRecords(m_saveGame->m_progress.m_levelStats)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1124);
        return false;
    }

    g_gameplayInput = new CControlMgr;
    if (!g_gameplayInput->Init(g_inputMgr, INPUTDEV_KEYBOARD_JOYSTICK1)) {
        SAFE_DELETE(g_gameplayInput);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1043);
        return false;
    }

    m_commandMgr = new CCommandMgr;

    if (!m_commandMgr->Init(this)) {
        SAFE_DELETE(m_commandMgr);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1044);
        return false;
    }
    m_tileGrid = new CGruntzMapMgr;
    if (!m_tileGrid) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1045);
        return false;
    }
    m_gruntPalettes = new CGruntPaletteTable;

    if (!m_gruntPalettes->Init(m_shadeCache, m_world)) {
        SAFE_DELETE(m_gruntPalettes);

        ReportError(IDX(IDS_INITIALIZE_GAME), 1046);
    }

    g_gameReg = this;
    g_lastNow = timeGetTime();
    g_frameDelta = 0;
    for (i32 slot = 0; slot < PLAYER_SLOT_COUNT; ++slot) {
        if (!m_players[slot].Init(slot)) {
            ReportError(IDX(IDS_INITIALIZE_GAME), 1047);
            return false;
        }
    }

    {
        CRezItm* stream =
            g_gameReg->ResourceArchive()->GetRezFromPath("GAME_ATTRIBUTEZ", REZ_TAG_TXT);
        // Dead trace: retail keeps two NULL-action unwind states and no conditional-temporary flag.
        if (0) {
            AfxTrace("%s\n", static_cast<LPCTSTR>(CString("parsing ") + "GAME_ATTRIBUTEZ"));
        }
        g_buteMgr.Init(&ButeParseErrorSink);
        if (!g_buteMgr.Parse(stream, "1212C")) {
            ReportError(IDX(IDS_INITIALIZE_GAME), 1048);
            return false;
        }
    }

    GetCheatMgr()->RegisterCheats();
    m_chatLog = new CChatMgr;
    if (!ChatLog()->Initialize(5000, 3000)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1050);
        return false;
    }
    m_triggerMgr = new CGruntMgr;
    if (!m_triggerMgr->Init(World())) {
        SAFE_DELETE(m_triggerMgr);
        ReportError(IDX(IDS_INITIALIZE_GAME), 1051);
        return false;
    }
    g_localVersion = static_cast<i32>(
        g_buteMgr.GetDword("General", "RezSync", static_cast<u32>(g_localVersion))
    );
    m_voiceManager = new CVoiceMgr;
    if (!VoiceMgr()->Init(this)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1119);
        return false;
    }
    VoiceMgr()->SetVolume(voiceVolume);
    m_musicEnabled = musicEnabled;
    m_soundEnabled = soundEnabled;
    g_soundEnabled = soundEnabled;
    m_isVoiceEnabled = voiceEnabled;
    m_isAmbientEnabled = ambientEnabled;
    m_isInterlaced = interlaced;
    m_isHighDetail = highDetail;
    m_isEffectsEnabled = effectsEnabled;
    if (!World()->SoundRegistry()->HasWithPrefix("GAME")) {
        CRezDir* soundz = ResourceArchive()->GetDirFromPath("GAME_SOUNDZ");
        if (!soundz) {
            return false;
        }
        m_world->SoundRegistry()->LoadFromTree(soundz, "GAME", "_");
    }
    CSound* movieCue = World()->SoundRegistry()->FindCue("GAME_MOVIE");
    World()->SoundRegistry()->ConfigurePrimaryFromCue(movieCue, false);
    CanPlayMovies();
    if (!InitializeLobbyConnectionSettings()) {
        if (m_numMovies > 0 && m_numRuns > 1) {
            b32 skipLogo = m_settings->Get("Skip Logo Movies", false);
            if (!skipLogo && !noLogo) {
                PlayLogoMovie();
            }
        } else {
            PlayLogoMovie();
            if (PlayMovie(IDX(MOVIE_ENTRY_INTRO))) {
                ++m_numMovies;
            }
        }
    }

    CRezDir* attract = ResourceArchive()->GetDirFromPath("STATEZ_ATTRACT");
    g_attractStateCount = 0;
    CString title;
    title.Format("\\SCREENZ\\TITLE%d", g_attractStateCount + 1);
    CRezItm* titleImage = attract->GetRezFromPath(title, IMGTAG_XCP);
    while (titleImage != NULL) {
        g_attractStateCount++;
        title.Format("\\SCREENZ\\TITLE%d", g_attractStateCount + 1);
        titleImage = attract->GetRezFromPath(title, IMGTAG_XCP);
    }
    if (!SetGameState(mode, 1, false, 0)) {
        if (mode == GAMESTATE_MULTI) {
            if (!SetGameState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1052);
                return false;
            }
        } else {
            ReportError(IDX(IDS_SET_GAME_STATE), 1053);
            return false;
        }
    }
    g_frameDelta = 0;
    return true;
}

RVA(0x00085500, 0x23)
CString CGruntzMgr::GetRezPath() {
    return m_strRezPath;
}

RVA_COMPGEN(0x00085540, 0xb, ??1CGameMgr@@UAE@XZ)

RVA(0x00085560, 0xb)
b32 CGameMgr::IsValid() {
    return m_gameWnd != NULL;
}

RVA(0x00085580, 0x5)
b32 CGameMgr::OnCommand(u16, u32, long) {
    return false;
}

RVA_COMPGEN(0x000855a0, 0x24, ??_GCGameMgr@@UAEPAXI@Z)

RVA(0x000855e0, 0x448)
void CGruntzMgr::Term() {
    if (m_world) {
        World()->SetRestoreHandler(NULL);
    }
    FreeFontsMemory();
    if (m_settings) {
        m_settings->Set("Num Runs", m_numRuns);
        m_settings->Set("Num Movies", m_numMovies);
        m_settings->Set("Sound", IsSoundEnabled());
        m_settings->Set("Voice", m_isVoiceEnabled);
        m_settings->Set("Ambient", m_isAmbientEnabled);
        m_settings->Set("Music", IsMusicEnabled());
        m_settings->Set("Interlaced", m_isInterlaced);
        m_settings->Set("High Detail", m_isHighDetail);
        m_settings->Set("Effects", m_isEffectsEnabled);
        m_settings->Set("Disable Joystick", g_disableJoystick);
        if (m_midi) {
            m_settings->Set("Music Volume", m_midi->GetMasterVolume());
        }
        if (m_voiceManager) {
            m_settings->Set("Voice Volume", VoiceMgr()->m_voiceVolume);
        }
        if (m_world && World()->SoundRegistry()) {
            m_settings->Set("Sound Volume", g_soundVolumePercent);
        }
        m_settings->Set("Scroll Speed", m_scrollSpeed);
        m_settings->Set("Easy Mode", m_isEasyMode);
        Resolution res = RES_640X480;
        if (m_savedModeSize.cx == DISPLAY_WIDTH_1024 && m_savedModeSize.cy == DISPLAY_HEIGHT_768) {
            res = RES_1024X768;
        } else if (m_savedModeSize.cx == DISPLAY_WIDTH_800
                   && m_savedModeSize.cy == DISPLAY_HEIGHT_600) {
            res = RES_800X600;
        }
        m_settings->Set("Resolution", IDX(res));
        m_settings->Set("Checkpoint Prompts", m_isCheckpointPrompts);
        if (m_colorDepth == BPP_RGB_16) {
            m_settings->Set("Enable HiColor", true);
        } else {
            m_settings->Set("Enable HiColor", static_cast<DWORD>(false));
        }
        m_settings->Set("Enable TrueColor", static_cast<DWORD>(false));
    }
    ClearStateStack();
    SAFE_DELETE(m_curState)
    SAFE_DELETE(m_gruntPalettes)
    SAFE_DELETE(m_triggerMgr)
    SAFE_DELETE(m_tileGrid)
    SAFE_DELETE(m_gameStats)
    SAFE_DELETE(m_commandMgr)
    SAFE_DELETE(g_gameplayInput)
    SAFE_DELETE(g_inputMgr)
    SAFE_DELETE(m_cheatMgr)
    SAFE_DELETE(m_midi)
    SAFE_DELETE(m_worldSounds)
    SAFE_DELETE(m_faderMgr)
    SAFE_DELETE(m_chatLog)
    SAFE_DELETE(m_voiceManager)
    SAFE_DELETE(m_world)
    SAFE_DELETE(m_resourceArchive)
    SAFE_DELETE(m_settings)
    SAFE_DELETE(m_reserved3c)
    SAFE_DELETE(m_shadeCache)
    SAFE_DELETE(m_saveGame)
    SAFE_DELETE(m_lightFxMgr)
    CloseSoundFontDevice();
    SAFE_RELEASE(m_lobby)
    if (m_connSettings) {
        RecordBytes<DPLCONNECTION> settings;
        settings.m_rec = m_connSettings;
        delete[] settings.m_bytes;
        m_connSettings = NULL;
    }
    CGameMgr::Term();
    g_gameReg = NULL;
}

RVA_COMPGEN(0x00085b50, 0x56, ??1CSaveMgr@@QAE@XZ)

RVA_COMPGEN(0x00085ed0, 0x4a, ??1CAmbientSoundMgr@@QAE@XZ)

RVA_COMPGEN(0x00085fc0, 0x57, ??1CDirectInputMgr@@QAE@XZ)

RVA_COMPGEN(0x00086040, 0x49, ??1CMidiMgr@@QAE@XZ)

RVA(0x000860b0, 0xe8)
void CGruntzMgr::UpdateStats() {
    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    CState* currentState = g_gameReg->m_curState;

    m_gameStats->m_gruntzExited += m_triggerMgr->m_gruntzExitedByPlayer[g_curPlayer];
    m_gameStats->m_gruntzLost += m_triggerMgr->m_gruntzLostByPlayer[g_curPlayer];

    if (!m_strWorldFile.IsEmpty()) {
        m_gameStats->SetLevel(IDX(QUESTLEVEL_FIRST));
        m_gameStats->SetCustomLevel(true);
        return;
    }

    if (!GetCheatMgr()->HasUsedCheats()) {
        m_gameStats->UpdateLevelStats(currentState->m_levelIndex, false);
        g_gameReg->m_saveGame->UpdateMaxLevel(static_cast<QuestLevel>(currentState->m_levelIndex));
        g_gameReg->m_saveGame->UpdateLastLevel(
            static_cast<QuestLevel>(
                (currentState->m_levelIndex % IDX(QUESTLEVEL_TRAINING_LAST)) + 1
            )
        );
        g_gameReg->m_saveGame->Save(NULL, IDX(IDS_SAVING_GAME));
    }
    m_gameStats->SetLevel(currentState->m_levelIndex);
    m_gameStats->SetCustomLevel(false);
}

RVA(0x000861e0, 0xc5)
void CGruntzMgr::FinalizeLevelAndShowResults() {
    CState* currentState = m_curState;
    if (m_gameMode == GAMEMODE_QUESTZ) {
        if (m_triggerMgr->GetFinishState() == FINISH_STATE_VICTORY) {
            UpdateStats();
        }
        SetGameState(GAMESTATE_BOOTY, 1, false, 0);
        return;
    }
    g_gameReg->m_gameStats->SetLevel(currentState->m_levelIndex);
    if (m_gameMode == GAMEMODE_BATTLEZ) {

        g_gameReg->m_gameStats->m_elapsedTimeMs +=
            static_cast<CPlay*>(currentState)->m_levelTimer->m_stamp.Elapsed();
        SetGameState(GAMESTATE_MULTIBOOTY, 1, false, 0);
        return;
    }
    CStatsMgr* gameStats = g_gameReg->m_gameStats;
    u32 now = timeGetTime();
    gameStats->m_elapsedTimeMs += (now - g_roundStartTimeMs);
    SetGameState(GAMESTATE_MULTIBOOTY, 1, false, 0);
}

RVA(0x000862f0, 0x4369)
b32 CGruntzMgr::OnCommand(u16 notifyCode, u32 nID, long lParam) {
    switch (nID) {
        case CMD_NEW_GAME:
        case CMD_NEW_GAME_ALT:
            m_gameMode = GAMEMODE_QUESTZ;
            if (!SetGameLevel(1, false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1054);
            }
            return true;
        case CMD_LOAD_WORLD:
            m_gameMode = GAMEMODE_QUESTZ;
            m_strWorldFile.Empty();
            if (!SetGameLevel(lParam, false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1055);
            }
            return true;
        case CMD_CONTINUE_AT_MAX_LEVEL:
            m_gameMode = GAMEMODE_QUESTZ;
            m_strWorldFile.Empty();
            if (!SetGameLevel(IDX(m_saveGame->m_progress.m_maxLevel), false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1055);
            }
            return true;
        case CMD_START_BATTLEZ_GAME:
            m_gameMode = GAMEMODE_BATTLEZ;
            if (!SetGameLevel(1, false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1056);
            }
            return true;
        case CMD_OPEN_BATTLEZ_SETUP:
            DoBattlezLevel();
            // fall through
        default:
            if (m_curState->GetType() == GAMESTATE_PLAY) {
                switch (static_cast<GruntzCommandId>(LOWORD(nID))) {
                    case CHEAT_PROGRAMMING_GOD:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Brian L. Goble is a programming God...");
                        return true;
                    case CHEAT_TRAITOR_MODE:
                        g_traitorMode ^= 1;
                        PLAY_CUE("GAME_MINORCHEAT");
                        ShowToggleMessage("Traitor Mode", g_traitorMode);
                        return true;
                    case CHEAT_OBJECT_COUNT_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_OBJECT_COUNT;
                        PLAY_CUE("GAME_MINORCHEAT");
                        ShowToggleMessage(
                            "Object Count Display",
                            HAS(g_debugDisplayFlags, DEBUG_DISPLAY_OBJECT_COUNT)
                        );
                        return true;
                    case CHEAT_WORLD_POSITION_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_WORLD_POSITION;
                        PLAY_CUE("GAME_MINORCHEAT");
                        ShowToggleMessage(
                            "World Position Display",
                            HAS(g_debugDisplayFlags, DEBUG_DISPLAY_WORLD_POSITION)
                        );
                        return true;
                    case CHEAT_FRAME_RATE_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_FRAME_RATE;
                        PLAY_CUE("GAME_MINORCHEAT");
                        ShowToggleMessage(
                            "Frame Rate Display",
                            HAS(g_debugDisplayFlags, DEBUG_DISPLAY_FRAME_RATE)
                        );
                        return true;
                    case CHEAT_DEBUG_FLAG20:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_SUPPRESS;
                        PLAY_CUE("GAME_MINORCHEAT");
                        break;
                    case CHEAT_BRICK_TEXT_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_TIMING;
                        g_debugDisplayFlags &= ~DEBUG_DISPLAY_TIMING_ALTERNATE;
                        g_sDebug1.Empty();
                        g_sDebug2.Empty();
                        PLAY_CUE("GAME_MINORCHEAT");
                        break;
                    case CHEAT_BRICK_TEXT_ALT_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_TIMING_ALTERNATE;
                        g_debugDisplayFlags &= ~DEBUG_DISPLAY_TIMING;
                        g_sDebug1.Empty();
                        PLAY_CUE("GAME_MINORCHEAT");
                        break;
                    case CHEAT_ELAPSED_TIME_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_ELAPSED_TIME;
                        PLAY_CUE("GAME_MINORCHEAT");
                        ShowToggleMessage(
                            "Elapsed Time Display",
                            HAS(g_debugDisplayFlags, DEBUG_DISPLAY_ELAPSED_TIME)
                        );
                        return true;
                    case CHEAT_MONOLITH: {
                        CPlay* play = FindPlayState();
                        if (play && ToggleMonolithOverlay()) {
                            PLAY_CUE("GAME_MONOLITH");
                            AppendChatMessage("Monolith Rulez...");
                            if (IsMusicEnabled()) {
                                if (g_monolithOverlayVisible) {
                                    m_midi->PlaySequence("MONOLITH", true);
                                } else {
                                    char sequenceName[128];
                                    wsprintfA(sequenceName, "AMBIENT%d", play->GetMidi());
                                    m_midi->PlaySequence(sequenceName, true);
                                }
                            }
                        }
                        return true;
                    }
                    case CHEAT_NO_OP:
                        break;
                    case CHEAT_BRICK_GO_AWAY:
                        GIVE_POWERUP(PICKUP_GHOST, "Hey, where did you go?");

                    case CHEAT_GIVE_BOMB:
                        GIVE_ITEM(PICKUP_BOMB, "Bombz are cool!");
                    case CHEAT_GIVE_BOOMERANG:
                        GIVE_ITEM(PICKUP_BOOMERANG, "Boomerangz are cool!");
                    case CHEAT_GIVE_BRICK_LAYER:
                        GIVE_ITEM(PICKUP_BRICK, "Brick Laying Toolz are cool!");
                    case CHEAT_GIVE_CLUB:
                        GIVE_ITEM(PICKUP_CLUB, "Clubz are cool!");
                    case CHEAT_GIVE_GAUNTLET:
                        GIVE_ITEM(PICKUP_GAUNTLETZ, "Gauntletz are cool!");
                    case CHEAT_GIVE_GLOVE:
                        GIVE_ITEM(PICKUP_GLOVEZ, "Glovez are cool!");
                    case CHEAT_GIVE_GOOBER:
                        GIVE_ITEM(PICKUP_GOOBER, "Gooberz are cool!");
                    case CHEAT_GIVE_GRAVITY_BOOT:
                        GIVE_ITEM(PICKUP_GRAVITYBOOTZ, "Gravity Bootz are cool!");
                    case CHEAT_GIVE_GUN_HAT:
                        GIVE_ITEM(PICKUP_GUNHAT, "Gun Hatz are cool!");
                    case CHEAT_GIVE_SPONGE_GUN:
                        GIVE_ITEM(PICKUP_NERFGUN, "Sponge Gunz are cool!");
                    case CHEAT_GIVE_ROCK:
                        GIVE_ITEM(PICKUP_ROCK, "Rockz are cool!");
                    case CHEAT_GIVE_SHIELD:
                        GIVE_ITEM(PICKUP_SHIELD, "Shieldz are cool!");
                    case CHEAT_GIVE_SHOVEL:
                        GIVE_ITEM(PICKUP_SHOVEL, "Shovelz are cool!");
                    case CHEAT_GIVE_SPRING:
                        GIVE_ITEM(PICKUP_SPRING, "Springz are cool!");
                    case CHEAT_GIVE_SPY_GEAR:
                        GIVE_ITEM(PICKUP_SPY, "Spy Gear is cool!");
                    case CHEAT_GIVE_SWORD:
                        GIVE_ITEM(PICKUP_SWORD, "Swordz are cool!");
                    case CHEAT_GIVE_TIME_BOMB:
                        GIVE_ITEM(PICKUP_TIMEBOMB, "Time Bombz are cool!");
                    case CHEAT_GIVE_TOOB:
                        GIVE_ITEM(PICKUP_TOOB, "Toobz are cool!");
                    case CHEAT_GIVE_MAGIC_WAND:
                        GIVE_ITEM(PICKUP_WAND, "Magic Wandz are cool!");
                    case CHEAT_GIVE_WARPSTONE:
                        GIVE_ITEM(PICKUP_WARPSTONE, "Hey, how did you get this cheat?");
                    case CHEAT_GIVE_WELDERS_KIT:
                        GIVE_ITEM(PICKUP_WELDER, "Welder's Kitz are cool!");
                    case CHEAT_GIVE_WING:
                        GIVE_ITEM(PICKUP_WINGZ, "Wingz are cool!");
                    case CHEAT_GIVE_BABY_WALKER:
                        GIVE_ITEM(PICKUP_BABYWALKER, "Baby-Walkerz are cool!");
                    case CHEAT_GIVE_BEACH_BALL:
                        GIVE_ITEM(PICKUP_BEACHBALL, "Beach Ballz are cool!");
                    case CHEAT_GIVE_MONSTER_WHEEL:
                        GIVE_ITEM(PICKUP_BIGWHEEL, "Monster Wheelz are cool!");
                    case CHEAT_GIVE_GO_KART:
                        GIVE_ITEM(PICKUP_GOKART, "Go-Kartz are cool!");
                    case CHEAT_GIVE_JACK_IN_THE_BOX:
                        GIVE_ITEM(PICKUP_JACKINTHEBOX, "Jack-In-The-Boxez are cool!");
                    case CHEAT_GIVE_JUMP_ROPE:
                        GIVE_ITEM(PICKUP_JUMPROPE, "Jump Ropez are cool!");
                    case CHEAT_GIVE_POGO_STICK:
                        GIVE_ITEM(PICKUP_POGOSTICK, "Pogo Stickz are cool!");
                    case CHEAT_GIVE_SCROLL:
                        GIVE_ITEM(PICKUP_SCROLL, "Scrollz are cool!");
                    case CHEAT_GIVE_SQUEAK_TOY:
                        GIVE_ITEM(PICKUP_SQUEAKTOY, "Squeak Toyz are cool!");
                    case CHEAT_GIVE_YO_YO:
                        GIVE_ITEM(PICKUP_YOYO, "Yo-Yoz are cool!");
                    case CHEAT_NUKE: {
                        if (!FindPlayState()) {
                            return false;
                        }
                        m_triggerMgr->StartPlayerDefeatSequence(IDX(PLAYER_SLOT_ALL));
                        i32 warlordId = g_gameReg->GetPlayer(0).GetWarlordObjectId();
                        if (warlordId) {
                            CDynamic* object = NULL;
                            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(
                                    warlordId,
                                    object
                                )
                                && object) {
                                CWarlord* warlord =
                                    static_cast<CWarlord*>(object->GetLogicRecord()->UserLogic());
                                if (warlord) {
                                    warlord->SetDeath();
                                }
                            }
                        }
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Global thermal nuclear war!");
                        return true;
                    }
                    case CHEAT_KILL_TIMER: {
                        CPlay* play = FindPlayState();
                        if (!play) {
                            return false;
                        }
                        play->m_levelTimer->Stop();
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("Ah, who needed that stupid timer anyway?");
                        return true;
                    }
                    case CHEAT_GIVE_BOMB_BRICK:
                        GIVE_ITEM(PICKUP_BLACKBRICK, "Bomb Brickz are cool!");
                    case CHEAT_GIVE_INDESTRUCTIBLE_BRICK:
                        GIVE_ITEM(PICKUP_GOLDBRICK, "Indestructible Brickz are cool!");
                    case CHEAT_GIVE_GAUNTLET_BREAKER_BRICK:
                        GIVE_ITEM(PICKUP_REDBRICK, "Gauntlet-Breaker Brickz are cool!");
                    case CHEAT_GIVE_TELEPORT_BRICK:
                        GIVE_ITEM(PICKUP_BLUEBRICK, "Teleport Brickz are cool!");

                    case CHEAT_BRICK_ASSIMILATE:
                        GIVE_POWERUP(PICKUP_CONVERSION, "Oh yes, they will be assimilated!");
                    case CHEAT_BRICK_DEATH:
                        GIVE_POWERUP(
                            PICKUP_DEATHTOUCH,
                            "Ladies and gentlemen, please welcome... death... "
                            "He'll be here all week."
                        );
                    case CHEAT_BRICK_SUPER_GRUNT:
                        GIVE_POWERUP(PICKUP_INVULNERABILITY, "Super Grunt to the rescue!");
                    case CHEAT_BRICK_HURT:
                        GIVE_POWERUP(
                            PICKUP_REACTIVEARMOR,
                            "This is gonna hurt them more than it will hurt you."
                        );
                    case CHEAT_BRICK_SWALLOW:
                        GIVE_POWERUP(PICKUP_ROIDZ, "How did you swallow that?");
                    case CHEAT_BRICK_NO_RUNNING:
                        GIVE_POWERUP(PICKUP_SUPERSPEED, "There is no running allowed by the pool!");
                    case CHEAT_COLOR_GRUNTZ:
                        if (!FindPlayState()) {
                            return false;
                        }
                        m_triggerMgr->DoRandomColors(-1, true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("How about a little color in your Gruntz?");
                        return true;
                    case CHEAT_REGION_MONITOR: {
                        CPlay* play = FindPlayState();
                        if (!play) {
                            return false;
                        }
                        play->DoScreenShake(true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("Whoah... you should get this monitor fixed.");
                        return true;
                    }
                    case CHEAT_REGION_DARK: {
                        CPlay* play = FindPlayState();
                        if (!play) {
                            return false;
                        }
                        play->DoBlackScreen(true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("Is is dark in here?");
                        return true;
                    }
                    case CHEAT_REGION_WINDOW: {
                        CPlay* play = FindPlayState();
                        if (!play) {
                            return false;
                        }
                        play->SetTinyViewportCurse(true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("Awww... isn't this little window cute?");
                        return true;
                    }
                    case CHEAT_ABILITY_FREEZE:
                        CAST_SPELL(SPELL_FREEZE, "Freeze spellz are coooooooooooooooooool!");
                    case CHEAT_ABILITY_HEAL:
                        CAST_SPELL(
                            SPELL_HEALTH,
                            "For only $9.95, you too can have the healing power!"
                        );
                    case CHEAT_ABILITY_ZOMBIE:
                        CAST_SPELL(SPELL_RESURRECTION, "Aaahh!  Zombiez!");
                    case CHEAT_ABILITY_PARTY:
                        CAST_SPELL(SPELL_RANDOM_TOYZ, "It's party time!");
                    case CHEAT_ABILITY_TELEPORT:
                        CAST_SPELL(
                            SPELL_TELEPORT,
                            "Oh where oh where did the teleported Gruntz go?"
                        );
                    case CHEAT_ABILITY_ROLL:
                        CAST_SPELL(SPELL_ROLLING_BALLZ, "Rollin, rollin, rollin.");
                    case CHEAT_DEBUG_FLAG400:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_BUILD_INFO;
                        PLAY_CUE("GAME_MINORCHEAT");
                        break;
                    case CHEAT_WAWA:
                        if (m_world->SoundRegistry()->IsSilent() == false) {
                            CSound* cue = static_cast<CSound*>(
                                m_world->SoundRegistry()->GetSound("GAME_WAWA")
                            );
                            if (cue) {
                                cue->Play(VOLUME_PCT_MAX, 0, 0, false);
                            }
                        }
                        AppendChatMessage("WA WA WA WA WA WA!");
                        return true;
                    case CHEAT_KEVIN_LAMBERT:
                    case CHEAT_KEVIN_LAMBERT_ALT:
                    case CHEAT_KEVIN_LAMBERT_ALT2: {
                        CPlay* play = FindPlayState();
                        if (!play) {
                            return false;
                        }
                        play->m_statusBar->StartDestructWarning(4999);
                        AppendChatMessage(
                            "My name is Kevin Lambert.  You typed in my cheat "
                            "code.  Prepare to die."
                        );
                        return true;
                    }

                    case CHEAT_GOO_PUDDLEZ:
                        g_gooPuddlez ^= 1;
                        PLAY_CUE("GAME_MAJORCHEAT");
                        ShowToggleMessage("Goo puddlez", g_gooPuddlez);
                        return true;
                    case CHEAT_FILL_GOO: {
                        CPlay* play = FindPlayState();
                        if (!play) {
                            return false;
                        }
                        if (!play->m_statusBar) {
                            return false;
                        }
                        play->m_statusBar->AddWellGoo(GRUNT_WELL_FULL);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("May your Wellz be full of Goo!");
                        return true;
                    }
                    case CHEAT_GRUNT_CREATION:
                        g_gruntCreation ^= 1;
                        PLAY_CUE("GAME_MAJORCHEAT");
                        ShowToggleMessage("Grunt creation", g_gruntCreation);
                        return true;
                    case CHEAT_GRUNT_DESTRUCTION:
                        g_gruntDestruction ^= 1;
                        PLAY_CUE("GAME_MAJORCHEAT");
                        ShowToggleMessage("Grunt destruction", g_gruntDestruction);
                        return true;
                    case CHEAT_CHEATELSON:
                        PLAY_CUE("GAME_MAJORCHEAT");
                        if (m_saveGame) {
                            m_saveGame->UpdateMaxLevel(QUESTLEVEL_CAMPAIGN_LAST);
                            m_saveGame->SetMagic();
                        }
                        AppendChatMessage(
                            "They should call you Cheat Cheatelson from "
                            "Cheatstown Virginia who lives at 1105 Cheat Circle "
                            "just behind the CheatMart superstore."
                        );
                        return true;
                    case CHEAT_PSYCHE:
                        DoDialog("PSYCHE", PsycheDlg, false);
                        return true;
                    case CHEAT_CLEAR_CHEATS:
                        PLAY_CUE("GAME_MAJORCHEAT");
                        m_cheatMgr->m_cheatsUsed = false;
                        AppendChatMessage("Cheatz cleared");
                        return true;
                    case CHEAT_WARP_TROPICZ:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to Trouble in the Tropicz activated!");
                        m_saveGame->UpdateMaxLevel(QUESTLEVEL_AREA2_STAGE4);
                        return true;
                    case CHEAT_WARP_SWEETZ:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to High on Sweetz activated!");
                        m_saveGame->UpdateMaxLevel(QUESTLEVEL_AREA3_STAGE4);
                        return true;
                    case CHEAT_WARP_ROLLERZ:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to High Rollerz activated!");
                        m_saveGame->UpdateMaxLevel(QUESTLEVEL_AREA4_STAGE4);
                        return true;
                    case CHEAT_WARP_HONEY_SHRUNK:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to Honey, I Shrunk the Gruntz activated!");
                        m_saveGame->UpdateMaxLevel(QUESTLEVEL_AREA5_STAGE4);
                        return true;
                    case CHEAT_WARP_MINIATURE_MASTERZ:
                        m_world->SoundRegistry()->PlayCue("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to The Miniature Masterz activated!");
                        m_saveGame->UpdateMaxLevel(QUESTLEVEL_AREA6_STAGE4);
                        return true;
                    case CHEAT_WARP_GRUNTZ_IN_SPACE:
                        m_world->SoundRegistry()->PlayCue("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to Gruntz in Space activated!");
                        m_saveGame->UpdateMaxLevel(QUESTLEVEL_AREA7_STAGE4);
                        return true;
                    case CHEAT_EXPLOSIONZ:
                        g_explosionz ^= 1;
                        PlayRegistryCueIfElapsed(m_world->SoundRegistry(), "GAME_MAJORCHEAT");
                        ShowToggleMessage("Explosionz", g_explosionz);
                        break;
                    default:
                        return false;
                }
                return true;
            }
            return false;

        case CMD_LOAD_SAVED_GAME: {
            SaveSlot* slot = m_saveInfoRec;
            if (slot && (slot->m_flags & SAVESLOT_PRESENT)) {
                m_loadingSaveGame = true;
                CString levelName(slot->m_levelName);
                m_strWorldFile = levelName;
                if (levelName.GetLength()) {
                    if (slot->m_isBattlez) {
                        if (slot->m_isCustom) {
                            m_isBuiltInBattlezLevel = false;
                            m_isCustomLevel = true;
                            m_gameMode = GAMEMODE_BATTLEZ;
                        } else {
                            m_isBuiltInBattlezLevel = true;
                            m_isCustomLevel = false;
                            m_gameMode = GAMEMODE_BATTLEZ;
                        }
                    } else {
                        m_gameMode = GAMEMODE_QUESTZ;
                        m_isCustomLevel = true;
                    }
                } else {
                    m_gameMode = GAMEMODE_QUESTZ;
                    m_isCustomLevel = false;
                }
                if (!SetGameLevel(slot->m_levelId, false, 1)) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1057);
                }
                if (!RestoreGameFromFile(this, slot->m_savePath)) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1125);
                }
                RestoreVideoResolution();
                m_loadingSaveGame = false;
            }
            return true;
        }
        case CMD_NO_OP80_8:
            return true;
        case CMD_MULTI_LOAD_LEVEL:
            if (m_curState && m_curState->GetType() == GAMESTATE_MULTI) {
                static_cast<CMulti*>(m_curState)->LoadAndSynchronizeLevel(lParam);
            }
            return true;
        case CMD_LOAD_GAME_DIALOG:
            if (m_curState->GetType() == GAMESTATE_PLAY
                || m_curState->GetType() == GAMESTATE_MENU) {
                if (!g_cdPromptResult) {
                    DoLoadDialog();
                }
            }
            return true;
        case CMD_QUICK_SAVE_PROMPT:
            if (m_curState->GetType() == GAMESTATE_PLAY) {
                CPlay* play = FindPlayState();
                if (play->CanQuickSave()) {
                    DoSaveDialog();
                }
            }
            return true;
        case CMD_QUICK_SAVE:
            if (m_curState->GetType() == GAMESTATE_PLAY) {
                CPlay* play = FindPlayState();
                if (play->CanQuickSave()) {
                    DoQuickSave();
                }
            }
            return true;
        case CMD_QUICK_LOAD:
            if (m_curState->GetType() == GAMESTATE_PLAY
                || m_curState->GetType() == GAMESTATE_MENU) {
                if (!g_cdPromptResult) {
                    DoQuickLoad();
                }
            }
            return true;
        case CMD_RESTART_LEVEL:
            PLAY_MOVIE(MOVIE_ENTRY_LOGO);
        case CMD_RESTART_WORLD:
            PLAY_MOVIE(MOVIE_ENTRY_INTRO);
        case CMD_RESTART_WORLD_NO_CURSOR:
            PLAY_MOVIE_KEEP_CURSOR(MOVIE_ENTRY_INTRO);
        case CMD_RESTART_GAME:
            PLAY_MOVIE(MOVIE_ENTRY_ENDING);
        case CMD_WARP_LEVEL1:
            WARP_TO_LEVEL(1, 1058);
        case CMD_DEBUG_WARP_LEVEL37:
            WARP_TO_LEVEL(37, 1114);
        case CMD_DEBUG_WARP_LEVEL38:
            WARP_TO_LEVEL(38, 1115);
        case CMD_DEBUG_WARP_LEVEL39:
            WARP_TO_LEVEL(39, 1116);
        case CMD_DEBUG_WARP_LEVEL40:
            WARP_TO_LEVEL(40, 1117);
        case CMD_DEBUG_WARP_LEVEL1:
            WARP_TO_LEVEL(1, 1118);
        case CMD_DEBUG_WARP_LEVEL2:
            WARP_TO_LEVEL(2, 1119);
        case CMD_DEBUG_WARP_LEVEL3:
            WARP_TO_LEVEL(3, 1120);
        case CMD_DEBUG_WARP_LEVEL4:
            WARP_TO_LEVEL(4, 1121);
        case CMD_DEBUG_WARP_LEVEL5:
            WARP_TO_LEVEL(5, 1122);
        case CMD_DEBUG_WARP_LEVEL6:
            WARP_TO_LEVEL(6, 1119);
        case CMD_DEBUG_WARP_LEVEL7:
            WARP_TO_LEVEL(7, 1120);
        case CMD_DEBUG_WARP_LEVEL8:
            WARP_TO_LEVEL(8, 1121);
        case CMD_DEBUG_WARP_LEVEL9:
            WARP_TO_LEVEL(9, 1122);
        case CMD_DEBUG_WARP_LEVEL10:
            WARP_TO_LEVEL(10, 1123);
        case CMD_DEBUG_WARP_LEVEL11:
            WARP_TO_LEVEL(11, 1124);
        case CMD_DEBUG_WARP_LEVEL12:
            WARP_TO_LEVEL(12, 1125);
        case CMD_DEBUG_WARP_LEVEL13:
            WARP_TO_LEVEL(13, 1126);
        case CMD_DEBUG_WARP_LEVEL14:
            WARP_TO_LEVEL(14, 1127);
        case CMD_DEBUG_WARP_LEVEL15:
            WARP_TO_LEVEL(15, 1128);
        case CMD_DEBUG_WARP_LEVEL16:
            WARP_TO_LEVEL(16, 1129);
        case CMD_DEBUG_WARP_LEVEL17:
            WARP_TO_LEVEL(17, 1130);
        case CMD_DEBUG_WARP_LEVEL18:
            WARP_TO_LEVEL(18, 1131);
        case CMD_DEBUG_WARP_LEVEL19:
            WARP_TO_LEVEL(19, 1132);
        case CMD_DEBUG_WARP_LEVEL20:
            WARP_TO_LEVEL(20, 1133);
        case CMD_DEBUG_WARP_LEVEL21:
            WARP_TO_LEVEL(21, 1134);
        case CMD_DEBUG_WARP_LEVEL22:
            WARP_TO_LEVEL(22, 1135);
        case CMD_DEBUG_WARP_LEVEL23:
            WARP_TO_LEVEL(23, 1136);
        case CMD_DEBUG_WARP_LEVEL24:
            WARP_TO_LEVEL(24, 1137);
        case CMD_DEBUG_WARP_LEVEL25:
            WARP_TO_LEVEL(25, 1138);
        case CMD_DEBUG_WARP_LEVEL26:
            WARP_TO_LEVEL(26, 1139);
        case CMD_DEBUG_WARP_LEVEL27:
            WARP_TO_LEVEL(27, 1140);
        case CMD_DEBUG_WARP_LEVEL28:
            WARP_TO_LEVEL(28, 1141);
        case CMD_DEBUG_WARP_LEVEL29:
            WARP_TO_LEVEL(29, 1142);
        case CMD_DEBUG_WARP_LEVEL30:
            WARP_TO_LEVEL(30, 1143);
        case CMD_DEBUG_WARP_LEVEL31:
            WARP_TO_LEVEL(31, 1144);
        case CMD_DEBUG_WARP_LEVEL32:
            WARP_TO_LEVEL(32, 1145);
        case CMD_DEBUG_WARP_LEVEL101:
            WARP_TO_LEVEL(101, 1118);
        case CMD_DEBUG_WARP_LEVEL102:
            WARP_TO_LEVEL(102, 1119);
        case CMD_DEBUG_WARP_LEVEL103:
            WARP_TO_LEVEL(103, 1120);
        case CMD_DEBUG_WARP_LEVEL104:
            WARP_TO_LEVEL(104, 1121);
        case CMD_DEBUG_WARP_LEVEL105:
            WARP_TO_LEVEL(105, 1122);
        case CMD_DEBUG_WARP_LEVEL106:
            WARP_TO_LEVEL(106, 1119);
        case CMD_DEBUG_WARP_LEVEL107:
            WARP_TO_LEVEL(107, 1120);
        case CMD_DEBUG_WARP_LEVEL108:
            WARP_TO_LEVEL(108, 1121);
        case CMD_DEBUG_WARP_LEVEL109:
            WARP_TO_LEVEL(109, 1122);
        case CMD_DEBUG_WARP_LEVEL110:
            WARP_TO_LEVEL(110, 1123);
        case CMD_DEBUG_WARP_LEVEL111:
            WARP_TO_LEVEL(111, 1124);
        case CMD_DEBUG_WARP_LEVEL112:
            WARP_TO_LEVEL(112, 1125);
        case CMD_DEBUG_WARP_LEVEL113:
            WARP_TO_LEVEL(113, 1126);
        case CMD_DEBUG_WARP_LEVEL114:
            WARP_TO_LEVEL(114, 1127);
        case CMD_DEBUG_WARP_LEVEL115:
            WARP_TO_LEVEL(115, 1128);
        case CMD_DEBUG_WARP_LEVEL116:
            WARP_TO_LEVEL(116, 1129);
        case CMD_DEBUG_WARP_LEVEL117:
            WARP_TO_LEVEL(117, 1130);
        case CMD_DEBUG_WARP_LEVEL118:
            WARP_TO_LEVEL(118, 1131);
        case CMD_DEBUG_WARP_LEVEL119:
            WARP_TO_LEVEL(119, 1132);
        case CMD_DEBUG_WARP_LEVEL120:
            WARP_TO_LEVEL(120, 1133);
        case CMD_DEBUG_WARP_LEVEL121:
            WARP_TO_LEVEL(121, 1134);
        case CMD_DEBUG_WARP_LEVEL122:
            WARP_TO_LEVEL(122, 1135);
        case CMD_DEBUG_WARP_LEVEL123:
            WARP_TO_LEVEL(123, 1136);
        case CMD_DEBUG_WARP_LEVEL124:
            WARP_TO_LEVEL(124, 1137);
        case CMD_DEBUG_WARP_LEVEL125:
            WARP_TO_LEVEL(125, 1138);
        case CMD_DEBUG_WARP_LEVEL126:
            WARP_TO_LEVEL(126, 1139);
        case CMD_DEBUG_WARP_LEVEL127:
            WARP_TO_LEVEL(127, 1140);
        case CMD_DEBUG_WARP_LEVEL128:
            WARP_TO_LEVEL(128, 1141);
        case CMD_DEBUG_WARP_LEVEL129:
            WARP_TO_LEVEL(129, 1142);
        case CMD_DEBUG_WARP_LEVEL130:
            WARP_TO_LEVEL(130, 1143);
        case CMD_DEBUG_WARP_LEVEL131:
            WARP_TO_LEVEL(131, 1144);
        case CMD_DEBUG_WARP_LEVEL132:
            WARP_TO_LEVEL(132, 1145);
        case CMD_WEB_SITE:
            if (m_curState->GetType() == GAMESTATE_MENU
                || m_curState->GetType() == GAMESTATE_ATTRACT) {
                while (ShowCursor(true) < 0) {
                }
                BrowseWeb("http://www.gruntzgoo.com/");
            }
            return true;
        case CMD_MULTI_JOIN:
            m_gameMode = GAMEMODE_MULTIPLAYER;
            g_hostServicesMode = false;
            if (!SetGameState(GAMESTATE_MULTI, 1, false, 0)
                && !SetGameState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1060);
            }
            return true;
        case CMD_MULTI_HOST:
            m_gameMode = GAMEMODE_MULTIPLAYER;
            g_hostServicesMode = true;
            if (!SetGameState(GAMESTATE_MULTI, 1, false, 0)
                && !SetGameState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1061);
            }
            return true;
        case CMD_MAIN_MENU:
            if (!SetGameState(GAMESTATE_MENU, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1062);
            }
            return true;
        case CMD_SHOW_CREDITS:
            if (!SetGameState(GAMESTATE_CREDITS_OVER_CURRENT, 1, true, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1063);
            }
            return true;
        case CMD_SHOW_BOOTY:
            if (!SetGameState(GAMESTATE_BOOTY_OVER_CURRENT, 1, true, lParam)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1064);
            }
            return true;
        case CMD_NEXT_STATE:
            if (!SetPrevGameState()) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1065);
            }
            return true;
        case CMD_SHOW_HELP:
            if (!SetGameState(GAMESTATE_CREDITS, 1, false, 0)
                && !SetGameState(GAMESTATE_MENU, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1066);
            }
            return true;
        case CMD_ATTRACT:
            if (!SetGameState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1067);
            }
            return true;
        case CMD_RETURN_TO_ATTRACT:
            if (!SetGameState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1068);
            } else {
                PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
            }
            return true;
        case CMD_SHOW_STATE0:
            if (!SetGameState(GAMESTATE_SPLASH, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1069);
            }
            return true;
        case CMD_SHOW_STATE07:
            if (!SetGameState(GAMESTATE_DEMO, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1070);
            }
            return true;
        case CMD_PAUSE_TOGGLE: {
            if (m_curState->GetType() == GAMESTATE_PLAY
                || m_curState->GetType() == GAMESTATE_MULTI) {
                CPlay* play = static_cast<CPlay*>(m_curState);
                if (!play->m_waitingForStart && !play->m_loadingScreenVisible
                    && (!play->m_statusBar
                        || (!play->m_statusBar->m_levelOverlayActive
                            && !play->m_statusBar->m_quitConfirmationActive))) {
                    FinishLevel(ToggleFrameGate(), true);
                }
            }
            return true;
        }
        case CMD_FINISH_LEVEL: {
            if (m_curState->GetType() == GAMESTATE_PLAY
                || m_curState->GetType() == GAMESTATE_MULTI) {
                FinishLevel(ToggleFrameGate(), false);
            }
            return true;
        }
        case CMD_PRESENT_WORLD:
            if (IsPlayState()) {
                if (!static_cast<CPlay*>(m_curState)->DrawWorldPresent()) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1071);
                }
            }
            return true;
        case CMD_LOBBY_RESET:
            m_lobbyProbed = false;
            PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, CMD_PLAY_RACING, 0);
            return true;
        case CMD_EXIT_TO_ATTRACT:
            if (IsPlayState()) {
                if (!m_curState->OnNextLevel()) {
                    if (!SetGameState(GAMESTATE_ATTRACT, 1, false, 0)) {
                        ReportError(IDX(IDS_SET_GAME_STATE), 1072);
                    } else {
                        PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
                    }
                }
            }
            return true;
        case CMD_CAPTURE_WORLD:
            if (!g_cdPromptResult) {
                DoExternalLevel();
            }
            return true;
        case CMD_NEXT_LEVEL:
            if (!SetNextGameLevel()) {
                ReportError(IDX(IDS_CHANGE_LEVEL), 1073);
            }
            return true;
        case CMD_PREV_LEVEL:
            if (m_curState->GetType() == GAMESTATE_PLAY
                || m_curState->GetType() == GAMESTATE_MULTI) {
                SetPreviousGameLevel();
                return true;
            }
            // fall through
        case CMD_RETURN_TO_MENU:
            m_curState->m_returningToMenu = true;
            if (!SetGameState(GAMESTATE_MENU, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1074);
            }
            return true;
        case CMD_QUIT:
            DelayedQuit();
            return true;
        case CMD_SHOW_BOOTY_STATE: {
            if (m_curState->GetType() == GAMESTATE_HELP
                || m_curState->GetType() == GAMESTATE_BOOTY_OVER_CURRENT
                || m_curState->GetType() == GAMESTATE_RESERVED_0F
                || m_curState->GetType() == GAMESTATE_SPLASH
                || m_curState->GetType() == GAMESTATE_CREDITS
                || m_curState->GetType() == GAMESTATE_BOOTY
                || m_curState->GetType() == GAMESTATE_MULTIBOOTY
                || m_curState->GetType() == GAMESTATE_MULTI) {
                return true;
            }
            if (!SetGameState(GAMESTATE_HELP, 1, true, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1075);
            }
            return true;
        }
        case CMD_CONFIG_SETTINGS: {
            GameStateId state = static_cast<GameStateId>(m_curState->GetType());
            CMenuState* menu;
            if (state == GAMESTATE_MENU) {
                menu = static_cast<CMenuState*>(m_curState);
                static_cast<CMenuState*>(m_curState)->StopMusicChain();
            } else {
                menu = NULL;
            }
            DoDialog("CONFIG_SETTINGS", GameOptionsDlgProc, false);
            if (menu) {
                menu->StartMusic();
            }
            return true;
        }
        case CMD_TOGGLE_MUSIC: {
            if (!GetFrameGate()) {
                m_musicEnabled ^= 1;
                b32 enabled = IsMusicEnabled();
                if (IsPlayState() || m_curState->GetType() == GAMESTATE_CREDITS_OVER_CURRENT
                    || m_curState->GetType() == GAMESTATE_MENU) {
                    if (enabled) {
                        m_midi->RestartCurrent(true);
                    } else {
                        m_midi->PauseCurrent();
                    }
                }
            }
            return true;
        }
        case CMD_TOGGLE_SOUND: {
            if (m_world) {
                SoundStream* soundStream = m_world->SoundRegistry()->GetSoundStream();
                if (soundStream) {
                    soundStream->StopAllStreams();
                }
            }
            m_soundEnabled ^= 1;
            g_soundEnabled = IsSoundEnabled();
            if (IsSoundEnabled()) {
                m_worldSounds->Resume();
            } else {
                m_worldSounds->StopAll();
            }
            return true;
        }
        case CMD_STANDARD_RESOLUTION:
            if (IsInPlayState()) {
                EnsureStandardVideoMode(false);
            }
            return true;
        case CMD_NEXT_RESOLUTION:
            if (IsInPlayState()) {
                IncVideoResolution();
            }
            return true;
        case CMD_PREVIOUS_RESOLUTION:
            if (IsInPlayState()) {
                DecVideoResolution();
            }
            return true;
        case CMD_SCREENSHOT: {
            SaveFrontBufferShot(
                m_settings,
                this,
                g_gameReg->GetModeSize().cx,
                g_gameReg->GetModeSize().cy,
                NULL,
                0
            );
            return true;
        }
        case CMD_RELOAD_LEVEL: {
            if (FindPlayState()) {
                m_strWorldFile = m_strWorldFile;
                if (!SetGameLevel(m_curState->m_levelIndex, false, 1)) {
                    ReportError(IDX(IDS_CHANGE_LEVEL), 1076);
                }
            }
            return true;
        }
    }
    return false;
}

RVA(0x0008b740, 0x12d)
b32 CGruntzMgr::OnUpdate() {
    if (m_curState == NULL) {
        return false;
    }

    CGameMgr::OnUpdate();

    if (m_curState->GetType() != GAMESTATE_MULTI) {
        g_lastNow = g_gameAppNowMs;
        g_frameDelta = g_gameAppFrameDeltaMs;
        if (g_frameDelta > 100) {
            g_frameDelta = 100;
        }
        g_frameTime += g_frameDelta;

        if (g_period50CountdownMs == 0) {
            g_period50CountdownMs = FRAME_CLOCK_PERIOD_50_MS;
        }
        CountDown(g_period50CountdownMs, g_frameDelta);
        if (g_period100CountdownMs == 0) {
            g_period100CountdownMs = FRAME_CLOCK_PERIOD_100_MS;
        }
        CountDown(g_period100CountdownMs, g_frameDelta);
        if (g_period200CountdownMs == 0) {
            g_period200CountdownMs = FRAME_CLOCK_PERIOD_200_MS;
        }
        CountDown(g_period200CountdownMs, g_frameDelta);
        if (g_period400CountdownMs == 0) {
            g_period400CountdownMs = FRAME_CLOCK_PERIOD_400_MS;
        }
        CountDown(g_period400CountdownMs, g_frameDelta);
        if (g_period500CountdownMs == 0) {
            g_period500CountdownMs = FRAME_CLOCK_PERIOD_500_MS;
        }
        CountDown(g_period500CountdownMs, g_frameDelta);

        g_frameTicks++;
    }

    if (m_renderSuspended) {
        return false;
    }

    m_curState->OnUpdate();
    return true;
}

RVA(0x0008b8c0, 0x76)
b32 RestoreGameGraphics() {
    if (!g_graphicsRestoreEnabled) {
        return false;
    }
    g_graphicsRestoreEnabled = false;
    if (g_gameReg == NULL) {
        return false;
    }
    CWap* world = g_gameReg->World();
    if (world == NULL) {
        return false;
    }
    if (world->GetImageRegistry() == NULL) {
        return false;
    }
    if (g_gameReg->GetCurrentState() == NULL) {
        return false;
    }
    if (!g_gameReg->GetCurrentState()->OnRestore()) {
        g_gameReg->ReportError(IDX(IDS_RESTORE_GAME), 1077);
        return false;
    }
    g_gameReg->RefreshGameClock();
    g_graphicsRestoreEnabled = true;
    return true;
}

RVA(0x0008b960, 0x808)
b32 CGruntzMgr::SetGameState(i32 stateId, i32 level, b32 keepCurrent, i32) {
    TRACE("SetGameState %d\n", stateId);
    GameStateId previousState = GAMESTATE_NONE;
    if (m_curState != NULL) {
        previousState = static_cast<GameStateId>(m_curState->GetType());
        i32 currentLevel = m_curState->m_levelIndex;
        m_curState->OnExit(stateId);
        if (keepCurrent) {
            AddPrevState(m_curState);
            level = currentLevel;
            m_curState = NULL;
        } else {
            delete m_curState;
            m_curState = NULL;
            ClearStateStack();
            m_curState = NULL;
        }
    } else if (!keepCurrent) {
        ClearStateStack();
    }

    if (m_delayedQuitPending) {
        m_curState = new CState;
        return true;
    }

    TRACE("creating state %d\n", stateId);
    switch (stateId) {
        case GAMESTATE_ATTRACT:
            m_curState = new CAttract;
            break;
        case GAMESTATE_PLAY:
            m_curState = new CPlay;
            break;
        case GAMESTATE_MULTI:
            m_curState = new CMulti;
            break;
        case GAMESTATE_DEMO:
            m_curState = new CDemo;
            break;
        case GAMESTATE_MENU:
            m_curState = new CMenuState;
            break;
        case GAMESTATE_HELP:
            m_curState = new CHelpState;
            break;
        case GAMESTATE_SPLASH:
            m_curState = new CSplashState;
            break;
        case GAMESTATE_BOOTY:
            m_curState = new CBootyState;
            break;
        case GAMESTATE_CREDITS:
            m_curState = new CCreditsState;
            break;
        case GAMESTATE_MULTIBOOTY:
            m_curState = new CMultiBootyState;
            break;
    }

    if (m_curState == NULL) {
        m_owner->SetRunning(false);
        return false;
    }
    RefreshGameClock();
    if (!m_curState->Init(this, level, IDX(previousState))) {
        delete m_curState;
        m_curState = NULL;
        return false;
    }
    m_curState->OnEnter(previousState);
    m_owner->SetRunning(true);
    g_inputMgr->ReadAll();
    RefreshGameClock();
    TRACE("SetGameState %d done\n", stateId);
    return true;
}

RVA_COMPGEN(0x0008c3d0, 0x1e, ??_GCRgn@@UAEPAXI@Z)

RVA_COMPGEN(0x0008c400, 0x46, ??1CRgn@@UAE@XZ)

RVA_COMPGEN(0x0008c470, 0xb, ??1CState@@UAE@XZ)

RVA_COMPGEN(0x0008c710, 0x24, ??_GCState@@UAEPAXI@Z)

RVA_COMPGEN(0x0008c750, 0xa9, ??0CState@@QAE@XZ)

RVA_COMPGEN(0x0008c830, 0xaf, ??1CPlay@@UAE@XZ)

RVA_COMPGEN(0x0008c9a0, 0x1e, ??_GCPlay@@UAEPAXI@Z)

RVA_COMPGEN(0x0008c9d0, 0x2bd, ??0CPlay@@QAE@XZ)

RVA_COMPGEN(0x0008cd60, 0x1e, ??_GCAttract@@UAEPAXI@Z)

RVA_COMPGEN(0x0008ce30, 0x1e, ??_GCMenuState@@UAEPAXI@Z)

RVA_COMPGEN(0x0008cf00, 0x1e, ??_GCHelpState@@UAEPAXI@Z)

RVA_COMPGEN(0x0008cfd0, 0x1e, ??_GCSplashState@@UAEPAXI@Z)

RVA_COMPGEN(0x0008d0a0, 0x1e, ??_GCDemo@@UAEPAXI@Z)

RVA(0x0008d1e0, 0x6)
i32 CMulti::GetType() {
    return GAMESTATE_MULTI;
}

RVA(0x0008d200, 0x3)
i32 CMulti::UnusedPlayQuery() {
    return 0;
}

RVA(0x0008d220, 0xa)
i32 CMulti::GetGameFrameNumber() {
    return m_session->GetCommandTick();
}

RVA_COMPGEN(0x0008d240, 0x1e, ??_GCMulti@@UAEPAXI@Z)

RVA_COMPGEN(0x0008d410, 0x1e, ??_GCBootyState@@UAEPAXI@Z)

RVA_COMPGEN(0x0008d4e0, 0x1e, ??_GCMultiBootyState@@UAEPAXI@Z)

RVA_COMPGEN(0x0008d5b0, 0x1e, ??_GCCreditsState@@UAEPAXI@Z)

RVA(0x0008d6a0, 0xaf)
b32 CGruntzMgr::SetPrevGameState() {
    if (!IsValid()) {
        return false;
    }
    CState* state = GetPrevState();
    if (state == NULL) {
        return false;
    }
    if (m_curState == state) {
        return false;
    }
    GameStateId previousState = GAMESTATE_NONE;
    if (m_curState) {
        previousState = static_cast<GameStateId>(m_curState->GetType());
        m_curState->OnExit(state->GetType());
        if (m_curState) {
            delete m_curState;
        }
        m_curState = NULL;
    }
    m_curState = state;
    RemovePrevState(state);
    if (!m_curState->OnEnter(previousState) && !m_curState->OnRebuild()) {
        return false;
    }
    m_owner->SetRunning(true);
    RefreshGameClock();
    return true;
}

RVA(0x0008d780, 0x95)
b32 CGruntzMgr::SetGameLevel(i32 level, b32 forceTransition, i32 unused) {
    b32 inPlay = false;
    if (m_curState->GetType() == GAMESTATE_PLAY) {
        inPlay = true;
    }
    if (m_curState->GetType() == GAMESTATE_MULTI) {
        inPlay = true;
    }
    if (inPlay && !forceTransition) {
        CPlay* play = static_cast<CPlay*>(m_curState);
        m_curState->OnExit(m_curState->GetType());
        if (!play->SetLevel(level, unused)) {
            return false;
        }
        m_curState->OnEnter(m_curState->GetType());
        return true;
    }
    return SetGameState(GAMESTATE_PLAY, level, false, 0);
}

RVA(0x0008d850, 0x83)
b32 CGruntzMgr::SetNextGameLevel() {
    if (m_curState->GetType() != GAMESTATE_PLAY) {
        return false;
    }
    m_strWorldFile.Empty();
    CState* state = m_curState;
    i32 next = state->m_levelIndex + 1;
    if (next > IDX(QUESTLEVEL_TRAINING_LAST)) {
        next = IDX(QUESTLEVEL_FIRST);
    }
    if (next <= IDX(QUESTLEVEL_CAMPAIGN_LAST) || next >= IDX(QUESTLEVEL_TRAINING_FIRST)) {
        state->OnExit(state->GetType());
        if (static_cast<CPlay*>(state)->SetLevel(next, 1)) {
            state->OnEnter(state->GetType());
            return true;
        }
    }
    ReportError(IDX(IDS_CHANGE_LEVEL), 1078);
    return false;
}

RVA(0x0008d910, 0x82)
b32 CGruntzMgr::SetPreviousGameLevel() {
    if (m_curState->GetType() != GAMESTATE_PLAY) {
        return false;
    }
    m_strWorldFile.Empty();
    CState* state = m_curState;
    i32 prev = state->m_levelIndex - 1;
    if (prev <= 0) {
        prev = IDX(QUESTLEVEL_TRAINING_LAST);
    }
    if (prev <= IDX(QUESTLEVEL_CAMPAIGN_LAST) || prev >= IDX(QUESTLEVEL_TRAINING_FIRST)) {
        state->OnExit(state->GetType());
        if (static_cast<CPlay*>(state)->SetLevel(prev, 1)) {
            state->OnEnter(state->GetType());
            return true;
        }
    }
    ReportError(IDX(IDS_CHANGE_LEVEL), 1079);
    return false;
}

RVA(0x0008d9d0, 0x1e)
b32 CGruntzMgr::OnChar(i32 charCode, long keyData) {
    if (m_curState) {
        return m_curState->OnChar(charCode, keyData);
    }
    return false;
}

RVA(0x0008da00, 0x1e)
b32 CGruntzMgr::OnKeyDown(i32 virtualKey, long keyData) {
    if (m_curState) {
        return m_curState->OnKeyDown(virtualKey, keyData);
    }
    return false;
}

RVA(0x0008da30, 0x1e)
b32 CGruntzMgr::OnKeyUp(i32 virtualKey, long keyData) {
    if (m_curState) {
        return m_curState->OnKeyUp(virtualKey, keyData);
    }
    return false;
}

RVA(0x0008da60, 0x23)
b32 CGruntzMgr::OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnLButtonDown(keyFlags, x, y);
    }
    return false;
}

RVA(0x0008daa0, 0x23)
b32 CGruntzMgr::OnLButtonUp(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnLButtonUp(keyFlags, x, y);
    }
    return false;
}

RVA(0x0008dae0, 0x23)
b32 CGruntzMgr::OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnLButtonDblClick(keyFlags, x, y);
    }
    return false;
}

RVA(0x0008db20, 0x23)
b32 CGruntzMgr::OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnRButtonDown(keyFlags, x, y);
    }
    return false;
}

RVA(0x0008db60, 0x23)
b32 CGruntzMgr::OnRButtonUp(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnRButtonUp(keyFlags, x, y);
    }
    return false;
}

RVA(0x0008dba0, 0x23)
b32 CGruntzMgr::OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnRButtonDblClick(keyFlags, x, y);
    }
    return false;
}

RVA(0x0008dbe0, 0x23)
b32 CGruntzMgr::OnMouseMove(u16 keyFlags, i32 x, i32 y) {
    if (m_curState) {
        return m_curState->OnMouseMove(keyFlags, x, y);
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008dc20, 0x2b)
void CGruntzMgr::ToggleDrawFlags(unsigned long flags) {
    CObList* list = World()->ChildGroup()->GetList();
    if (list == NULL) {
        return;
    }
    POSITION pos = list->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = World()->ChildGroup()->NextChild(pos);
        if (obj) {
            obj->m_stateFlags ^= static_cast<SpriteStateFlags>(flags);
        }
    }
}

RVA(0x0008dc60, 0x19)
void CGruntzMgr::ReportError(WPARAM wParam, LPARAM lParam) {
    CGameApp* pApp = m_owner;
    if (pApp) {
        pApp->ReportError(wParam, lParam);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008dc90, 0xb1)
void CGruntzMgr::DumpMemoryStats() {
    CWap* world = m_world;
    if (world == NULL) {
        return;
    }

    CSoundMgr* sounds = world->SoundRegistry();
    world->GetImageRegistry()->GetMemoryUsageByPrefix(NULL, true);
    sounds->SumAudioBytes(NULL);
    world->GetDeviceManager()->GetCapsChecked();
    world->GetDeviceManager()->GetCapsChecked();
    world->GetImageRegistry()->GetMemoryUsageByPrefix(NULL, true);
    world->GetImageRegistry()->GetMemoryUsageByPrefix("GRUNTZ", true);
    world->GetImageRegistry()->GetMemoryUsageByPrefix("GAME", true);
    world->GetImageRegistry()->GetMemoryUsageByPrefix("LEVEL", true);
    world->GetImageRegistry()->GetMemoryUsageByPrefix("ACTION", true);
    world->SoundRegistry()->SumAudioBytes(NULL);
    world->SoundRegistry()->SumAudioBytes("GRUNTZ");
    world->SoundRegistry()->SumAudioBytes("GAME");
    world->SoundRegistry()->SumAudioBytes("LEVEL");
}

// Retail reports this body from ddrawmgr.h line 309: it is an inline of that
// header. Defined there, cl expands both calls above and emits no copy.
RVA(0x0008dd80, 0x31)
i32 CDirectDrawMgr::GetCapsChecked() {
    i32 hr = m_device->GetCaps(&m_driverCaps, &m_helCaps);
    if (hr != DD_OK) {
        CDirectDrawMgr::ReportError(DDRAWMGR_H_FILE, 309, hr);
    }
    return hr;
}

RVA(0x0008ddd0, 0x7e)
b32 CGruntzMgr::EnsureStandardVideoMode(b32 save) {
    if (IS_DEF_VIDEO_RESOLUTION) {
        if (save) {
            m_savedModeSize = m_modeSize;
        }
        return true;
    }
    if (!SetVideoResolution(SCREEN_W_PX, SCREEN_H_PX, save)) {
        ReportError(IDX(IDS_SET_VIDEO_MODE), 1080);
        return false;
    }
    return true;
}

RVA(0x0008de70, 0x61)
b32 CGruntzMgr::RestoreVideoResolution() {

    if ((m_modeSize.cx == m_savedModeSize.cx && m_modeSize.cy == m_savedModeSize.cy)
        || SetVideoResolution(m_savedModeSize.cx, m_savedModeSize.cy, true)
        || EnsureStandardVideoMode(true)) {
        return true;
    }
    ReportError(IDX(IDS_SET_VIDEO_MODE), 1118);
    return false;
}

RVA(0x0008df00, 0x238)
b32 CGruntzMgr::SetVideoResolution(i32 width, i32 height, b32 save) {
    if (width == m_modeSize.cx && height == m_modeSize.cy) {
        return true;
    }
    if (m_world == NULL) {
        return false;
    }
    if (m_curState->GetType() == GAMESTATE_PLAY || m_curState->GetType() == GAMESTATE_MULTI) {
        if (m_world->GetLevel() != NULL) {
            CLevelPlane* plane = m_world->GetLevel()->m_mainPlane;
            if (plane != NULL) {
                if (width > plane->GetPlanePixelWidth() || height > plane->GetPlanePixelHeight()) {
                    CPlay* play = static_cast<CPlay*>(m_curState);
                    play->ResetViewport();
                    if (play->m_statusBar != NULL) {
                        play->m_statusBar->m_displayHeight = m_modeSize.cy;
                        if (play->m_statusBar->GetDockState() == STATUSBAR_DOCK_RIGHT) {
                            play->m_statusBar->GoLeft();
                            play->m_statusBar->GoRight();
                            DisplayMessage(
                                "This map is too small to be displayed under your "
                                "desired video resolution. Default resolution will "
                                "be used."
                            );
                            return false;
                        }
                        if (play->m_statusBar->GetDockState() == STATUSBAR_DOCK_LEFT) {
                            play->m_statusBar->GoRight();
                            play->m_statusBar->GoLeft();
                        }
                    }
                    DisplayMessage(
                        "This map is too small to be displayed under your desired "
                        "video resolution. Default resolution will be used."
                    );
                    return false;
                }
            }
        }
    }

    if (!m_world->SetDimensions(width, height, m_colorDepth)) {
        return false;
    }
    while (ShowCursor(false) >= 0) {
    }
    SET_SIZE_COMPONENTS(m_modeSize, width, height);
    if (m_curState->GetType() == GAMESTATE_PLAY || m_curState->GetType() == GAMESTATE_MULTI) {
        if (save) {
            SET_SIZE_COMPONENTS(m_savedModeSize, width, height);
        }
        CPlay* play = static_cast<CPlay*>(m_curState);
        play->ResetViewport();
        if (play->m_statusBar != NULL) {
            play->m_statusBar->m_displayHeight = height;
            if (play->m_statusBar->GetDockState() == STATUSBAR_DOCK_RIGHT) {
                play->m_statusBar->GoLeft();
                play->m_statusBar->GoRight();
            } else if (play->m_statusBar->GetDockState() == STATUSBAR_DOCK_LEFT) {
                play->m_statusBar->GoRight();
                play->m_statusBar->GoLeft();
            }
        }
    }
    RecomputeViewScale();
    RefreshGameClock();
    if (g_resolutionChanged) {
        g_resolutionChanged = false;
        char buf[SERIAL_NAME_LEN];
        sprintf(buf, "Resolution is now %ix%ix%i", m_modeSize.cx, m_modeSize.cy, m_colorDepth);
        AppendChatMessage(buf);
    }
    return true;
}

RVA(0x0008e1d0, 0xa5)
b32 CGruntzMgr::IncVideoResolution() {
    if (m_curState->GetType() != GAMESTATE_PLAY && m_curState->GetType() != GAMESTATE_MULTI) {
        return true;
    }
    DisplayResolution resolution;
    resolution =
        World()->GetDeviceManager()->FindNextResolution(m_modeSize.cx, m_modeSize.cy, m_colorDepth);
    i32 width = resolution.m_width;
    i32 height = resolution.m_height;
    if (width > 1300 || width == -1 || height == -1) {
        return true;
    }
    if (SetVideoResolution(width, height, true)) {
        return true;
    }
    if (SetVideoResolution(SCREEN_W_PX, SCREEN_H_PX, true)) {
        return true;
    }
    ReportError(IDX(IDS_SET_VIDEO_MODE), 1081);
    return false;
}

RVA(0x0008e2b0, 0xb1)
b32 CGruntzMgr::DecVideoResolution() {
    if (m_curState->GetType() != GAMESTATE_PLAY && m_curState->GetType() != GAMESTATE_MULTI) {
        return true;
    }
    DisplayResolution resolution;
    resolution = World()->GetDeviceManager()->FindPreviousResolution(
        m_modeSize.cx,
        m_modeSize.cy,
        m_colorDepth
    );
    i32 width = resolution.m_width;
    i32 height = resolution.m_height;
    if (width == -1 || height == -1 || width < SCREEN_HALF_W_PX || height < 200) {
        return true;
    }
    if (SetVideoResolution(width, height, true)) {
        return true;
    }
    if (SetVideoResolution(SCREEN_W_PX, SCREEN_H_PX, true)) {
        return true;
    }
    ReportError(IDX(IDS_SET_VIDEO_MODE), 1082);
    return false;
}

RVA(0x0008e3a0, 0x94)
RECT* CGruntzMgr::GetViewRect(RECT* out) {
    RECT local;
    SetRect(&local, 0, 0, SCREEN_W_PX - 1, SCREEN_H_PX - 1);
    if (!m_world) {
        *out = local;
        return out;
    }
    local = World()->GetLevel()->GetViewportRect();
    *out = local;
    return out;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008e470, 0x50)
b32 CGruntzMgr::SetDebugPosition() {
    i32 result = false;
    if (m_curState->GetType() == GAMESTATE_PLAY) {
        result = DoDialog("DEBUG_POSITION", Debug_PositionDlg, true);
        if (result == true) {
            PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, CMD_GOTO_POSITION, 0);
        }
    }
    return result != false;
}

RVA(0x0008e4e0, 0x172)
BOOL CALLBACK Debug_PositionDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    char szValue[64];

    switch (msg) {
        case WM_INITDIALOG: {
            CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
            i32 x = plane->GetScrollPixelX();
            i32 y = plane->GetScrollPixelY();
            SetDlgItemInt(hDlg, IDC_POSITION_X, x, false);
            SetDlgItemInt(hDlg, IDC_POSITION_Y, y, false);
            return true;
        }

        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, false);
                return true;
            }
            if (wParam == IDOK) {
                i32 x = GetDlgItemInt(hDlg, IDC_POSITION_X, NULL, false);
                i32 y = GetDlgItemInt(hDlg, IDC_POSITION_Y, NULL, false);
                g_warpX = x;
                g_warpY = y;
                if (IsDlgButtonChecked(hDlg, IDC_POSITION_SAVE_WARP)) {
                    sprintf(szValue, "Level %i Warp X", g_gameReg->GetCurrentState()->m_levelIndex);
                    g_gameReg->m_settings->Set(szValue, x);
                    sprintf(szValue, "Level %i Warp Y", g_gameReg->GetCurrentState()->m_levelIndex);
                    g_gameReg->m_settings->Set(szValue, y);
                    g_gameReg->m_settings->Set(
                        "Last Warp Level",
                        g_gameReg->GetCurrentState()->m_levelIndex
                    );
                }
                EndDialog(hDlg, true);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x0008e6c0, 0x85)
void CGruntzMgr::DoCheckpointDialog() {
    if (!m_isCheckpointPrompts) {
        return;
    }
    CCheckpointDlg dlg(NULL);
    if (RunMfcDialog(&dlg, false) == IDOK) {
        SendMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_QUICK_SAVE_PROMPT), 0);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008e780, 0x2a)
b32 CGruntzMgr::DoJumpLevelDialog() {
    i32 level = DoDialog("DEBUG_JUMPLEVEL", Debug_JumpLevelDlg, true);
    if (level > 0) {
        return SetGameLevel(level, false, 1);
    }
    return false;
}

RVA(0x0008e7c0, 0x86)
BOOL CALLBACK Debug_JumpLevelDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            SetDlgItemInt(
                hDlg,
                IDC_JUMPLEVEL_LEVEL,
                g_gameReg->GetCurrentState()->m_levelIndex,
                false
            );
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDOK) {
                EndDialog(hDlg, GetDlgItemInt(hDlg, IDC_JUMPLEVEL_LEVEL, NULL, false));
                return true;
            }
            break;
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008e880, 0x27)
b32 CGruntzMgr::DoSetSkillDialog() {
    if (m_curState->GetType() == GAMESTATE_PLAY) {
        DoDialog("DEBUG_SETSKILL", Debug_SkillDlg, true);
    }
    return false;
}

RVA(0x0008e8c0, 0x86)
BOOL CALLBACK Debug_SkillDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            SetDlgItemInt(
                hDlg,
                IDC_SETSKILL_SKILL,
                g_gameReg->GetCurrentState()->m_levelIndex,
                false
            );
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDOK) {
                EndDialog(hDlg, GetDlgItemInt(hDlg, IDC_SETSKILL_SKILL, NULL, false));
                return true;
            }
            break;
    }
    return false;
}

RVA(0x0008e980, 0x11e)
b32 CGruntzMgr::FinishLevel(b32 pauseGame, b32 pauseMusic) {
    if (m_curState && m_curState->GetType() == GAMESTATE_MULTI) {
        i32 activePlayers = 0;
        CMultiMgr* session = static_cast<CMulti*>(m_curState)->Session();
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* player = &session->m_slots[i];
            if (player != NULL && player->m_state == NETSLOT_ACTIVE) {
                activePlayers++;
            }
        }
        if (activePlayers > 0) {
            m_frameGate = true;
            static_cast<CMulti*>(m_curState)->RequestMultiplayerPause();
            m_frameGate = false;
            return true;
        }
    }

    if (pauseGame) {
        if (m_worldSounds) {
            m_worldSounds->StopAll();
        }
        if (m_world) {
            CSoundMgr* soundRegistry = World()->SoundRegistry();
            if (soundRegistry && soundRegistry->GetSoundStream()) {
                soundRegistry->GetSoundStream()->StopAllStreams();
            }
        }
        if (m_midi->IsCurrentPlaying() && pauseMusic) {
            m_midi->PauseCurrent();
        }
        m_curState->Pause();
    }
    if (pauseGame) {
        return true;
    }

    if (IsMusicEnabled()) {
        if (IsPlayState()) {
            m_midi->ResumeCurrent(true);
        }
    }
    if (IsSoundEnabled()) {
        m_worldSounds->Resume();
        if (m_triggerMgr && IsSoundEnabled()) {
            m_triggerMgr->DestroyAllAnims();
        }
    }
    m_curState->UnPause();
    g_inputMgr->ReadAll();
    RefreshGameClock();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008eaf0, 0x10b)
b32 CGruntzMgr::WarpToPosition() {
    char key[64];
    sprintf(key, "Level %i Warp X", g_gameReg->GetCurrentState()->m_levelIndex);
    i32 x = m_settings->Get(key, WARP_UNSET);
    sprintf(key, "Level %i Warp Y", g_gameReg->GetCurrentState()->m_levelIndex);
    i32 y = m_settings->Get(key, WARP_UNSET);
    if (x != WARP_UNSET && y != WARP_UNSET) {
        if (m_curState->GetType() != GAMESTATE_PLAY) {
            i32 level = m_settings->Get("Last Warp Level", WARP_UNSET);
            if (level != WARP_UNSET) {
                if (!SetGameLevel(level, false, 1)) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1083);
                    return false;
                }
                PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, CMD_WARP_POSITION, 0);
                return true;
            }
        } else {
            m_settings->Set("Last Warp Level", m_curState->m_levelIndex);
            return true;
        }
    }
    return false;
}

RVA(0x0008ec50, 0x33)
b32 CGruntzMgr::IsPlayState() {
    if (m_curState == NULL) {
        return false;
    }
    if (m_curState->GetType() == GAMESTATE_PLAY) {
        return true;
    }
    return m_curState->GetType() == GAMESTATE_MULTI;
}

RVA(0x0008eca0, 0x164)
b32 CGruntzMgr::InitializeLobbyConnectionSettings() {
    if (m_lobbyProbed) {
        return m_lobbyResult;
    }

    m_lobbyProbed = true;
    m_lobbyResult = false;

    SAFE_RELEASE(m_lobby)

    i32 hr = DirectPlayLobbyCreate(NULL, &m_lobby, NULL, NULL, 0);
    if (hr != DP_OK) {
        CNetMgr::ReportError("C:\\Proj\\Gruntz\\GruntzMgr.cpp", 4621, hr, m_gameWnd->GetHwnd());
        return false;
    }
    if (!m_lobby) {
        return false;
    }

    if (m_connSettings) {
        RecordBytes<DPLCONNECTION> settings;
        settings.m_rec = m_connSettings;
        delete[] settings.m_bytes;
        m_connSettings = NULL;
    }

    DWORD dwSize = 0;
    hr = m_lobby->GetConnectionSettings(0, NULL, &dwSize);
    if (hr != DP_OK && hr != static_cast<i32>(DPERR_BUFFERTOOSMALL)) {
        CNetMgr::ReportError("C:\\Proj\\Gruntz\\GruntzMgr.cpp", 4641, hr, m_gameWnd->GetHwnd());
        m_lobby->Release();
        m_lobby = NULL;
        return false;
    }

    RecordBytes<DPLCONNECTION> settings;
    settings.m_bytes = new u8[dwSize];
    m_connSettings = settings.m_rec;
    if (!m_connSettings) {
        m_lobby->Release();
        m_lobby = NULL;
        return false;
    }

    hr = m_lobby->GetConnectionSettings(0, m_connSettings, &dwSize);
    if (hr != DP_OK) {
        CNetMgr::ReportError("C:\\Proj\\Gruntz\\GruntzMgr.cpp", 4658, hr, m_gameWnd->GetHwnd());
        m_lobby->Release();
        m_lobby = NULL;
        return false;
    }

    m_lobbyResult = true;
    return m_lobbyResult;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008ee70, 0x7c)
i32 CGruntzMgr::ShowMessageBox(const char* text, u32 type) {
    if (m_world) {
        m_world->GetDisplayBuffers()->CopyFrontToSurface(
            m_world->GetDisplayBuffers()->GetBackBuffer()
        );

        CDirectDrawMgr* deviceManager = m_world->GetDeviceManager();
        deviceManager->FlipToGDISurface();
    }
    i32 shown = ShowCursor(true);
    while (ShowCursor(true) < 0) {
    }
    i32 result = MessageBoxA(m_gameWnd->GetHwnd(), text, "Gruntz", type);
    if (shown <= 0) {
        while (ShowCursor(false) >= 0) {
        }
    }
    return result;
}

RVA(0x0008ef10, 0x9e)
void CGruntzMgr::DisplayMessage(const char* msg) {
    CGameApp* app = m_owner;
    if (app == NULL) {
        return;
    }
    if (m_voiceManager) {
        m_voiceManager->StopAll();
    }
    if (m_world) {
        m_world->GetDisplayBuffers()->CopyFrontToSurface(
            m_world->GetDisplayBuffers()->GetBackBuffer()
        );

        CDirectDrawMgr* deviceManager = m_world->GetDeviceManager();
        deviceManager->FlipToGDISurface();
    }

    i32 shown = ShowCursor(true);
    while (ShowCursor(true) < 0) {
    }

    m_modalBusy = true;
    static_cast<CGruntzApp*>(app)->DisplayMessage(msg, m_gameWnd->GetHwnd());
    NetLobby::g_curDlg = NULL;
    m_modalBusy = false;
    if (shown <= 0) {
        while (ShowCursor(false) >= 0) {
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008efe0, 0x54)
b32 CGruntzMgr::ToggleTopPlane() {
    if (IsValid() && m_world) {
        CGameLevel* level = World()->GetLevel();
        if (level) {
            u32 idx = level->m_planes.GetSize();
            if (idx == LEVEL_EXTENDED_PLANE_COUNT) {
                idx--;
            }
            CLevelPlane* plane = level->GetPlane(idx - 1);
            if (plane && !(plane->m_flags & IDX(WWD_PLANE_FLAG_MAIN_PLANE))) {
                plane->m_flags ^= IDX(WWD_PLANE_FLAG_NO_DRAW);
                return true;
            }
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008f060, 0x35)
b32 CGruntzMgr::ToggleMiddlePlane() {
    if (IsValid() && m_world) {
        CGameLevel* level = World()->GetLevel();
        if (level) {
            CLevelPlane* plane = level->m_mainPlane;
            if (plane) {
                plane->m_flags ^= IDX(WWD_PLANE_FLAG_NO_DRAW);
                return true;
            }
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008f0b0, 0x46)
b32 CGruntzMgr::ToggleBottomPlane() {
    if (IsValid() && m_world) {
        CGameLevel* level = World()->GetLevel();
        if (level) {
            CLevelPlane* plane = level->GetPlane(0);
            if (plane && !(plane->m_flags & IDX(WWD_PLANE_FLAG_MAIN_PLANE))) {
                plane->m_flags ^= IDX(WWD_PLANE_FLAG_NO_DRAW);
                return true;
            }
        }
    }
    return false;
}

RVA(0x0008f120, 0x170)
b32 CGruntzMgr::BrowseWeb(char* url) {
    LONG len = MAX_PATH;
    char cmd[MAX_PATH];
    if (RegQueryValueA(HKEY_CLASSES_ROOT, "http\\shell\\open\\command", cmd, &len)) {
        return false;
    }
    if (strlen(cmd) < 3) {
        return false;
    }
    HANDLE process = NULL;
    strupr(cmd);
    if (strstr(cmd, "IEXPLORE.EXE")) {
        ExistProcess("IEXPLORE.EXE", 1, &process);
    }
    char* dash = strchr(cmd, '-');
    i32 dn = dash - cmd + 1;
    if (dash) {
        if (dn <= 2) {
            return false;
        }
    }
    if (dash) {
        cmd[dn - 2] = 0;
    }
    char* slash = strchr(cmd, '/');
    i32 sn = slash - cmd + 1;
    if (slash) {
        if (sn <= 2) {
            return false;
        }
    }
    if (slash) {
        cmd[sn - 2] = 0;
    }
    char cmdline[MAX_PATH];
    sprintf(cmdline, "%s %s", cmd, url);
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    return CreateProcessA(NULL, cmdline, NULL, NULL, false, 0, NULL, NULL, &si, &pi);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008f2f0, 0x1b)
b32 CGruntzMgr::ToggleUploading() {
    if (m_curState->GetType() != GAMESTATE_MENU) {
        IsPlayState();
    }
    return false;
}

// @identity-TODO: owner, ABI, and false result are proven; the command identity is not.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008f320, 0x3)
b32 CGruntzMgr::RejectWorldFileCommand() {
    return false;
}

RVA(0x0008f340, 0xf6)
b32 CGruntzMgr::DoExternalLevel() {
    GameStateId state = static_cast<GameStateId>(m_curState->GetType());
    if (state != GAMESTATE_MENU && state != GAMESTATE_ATTRACT && state != GAMESTATE_PLAY
        && state != GAMESTATE_DEMO) {
        return false;
    }
    CString name = RunCustomWorldDialog(m_gameWnd->GetHwnd(), NULL);
    if (name.IsEmpty()) {
        return false;
    }
    m_strWorldFile = name;
    m_isBuiltInMultiplayerLevel = false;
    m_isBuiltInBattlezLevel = false;
    PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_NEW_GAME), 0);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008f480, 0x49)
b32 CGruntzMgr::DoRandomLevel() {
    GameStateId state = static_cast<GameStateId>(m_curState->GetType());
    if (state == GAMESTATE_MENU || state == GAMESTATE_ATTRACT || state == GAMESTATE_PLAY) {
        m_strWorldFile.Empty();
        PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_NEW_GAME), 0);
        return true;
    }
    return false;
}

RVA(0x0008f4f0, 0x26)
void CGruntzMgr::ClearCheats() {
    g_resolutionChanged = false;
    g_traitorMode = false;
    g_gruntDestruction = false;
    g_gruntCreation = false;
    g_gooPuddlez = false;
    g_explosionz = false;
    g_debugDisplayFlags = DEBUG_DISPLAY_NONE;
}

// @early-stop
RVA(0x0008f530, 0xbd)
void CGruntzMgr::DelayedQuit() {
    if (m_delayedQuitPending) {
        return;
    }
    m_delayedQuitPending = true;
    u32 deadline;
    if (World()->SoundRegistry()->FindCue("MENU_ACTIVATE")) {
        deadline =
            World()->SoundRegistry()->FindCue("MENU_ACTIVATE")->GetSound()->GetDurationMs() + 500;
    } else {
        deadline = 0;
    }
    deadline += timeGetTime();
    while (timeGetTime() < deadline) {
    }
    if (m_owner) {
        m_owner->SetRunning(false);
    }
    if (m_gameWnd) {
        PostMessageA(m_gameWnd->GetHwnd(), WM_CLOSE, 0, 0);
    }
}

RVA(0x0008f620, 0x51)
void CGruntzMgr::RefreshGameClock() {
    if (m_curState && m_curState->GetType() == GAMESTATE_MULTI) {
        return;
    }
    ResetFrameTiming();

    if (m_world) {
        g_engineTimeMs = timeGetTime();
        g_engineFrameDelta = 0;
    }

    g_lastNow = g_gameAppNowMs;
    g_frameDelta = g_gameAppFrameDeltaMs;
}

RVA(0x0008f6a0, 0x7d)
void CGruntzMgr::OnActivateApp(b32 active, unsigned long unused) {
    if (!IsValid()) {
        return;
    }

    if (active) {
        RefreshGameClock();
        if (GetFrameGate()) {
            return;
        }
        if (!IsMusicEnabled()) {
            return;
        }
        if (!IsPlayState() && (m_curState == NULL || m_curState->GetType() != GAMESTATE_CREDITS)) {
            return;
        }
        m_midi->ResumeCurrent(true);
        return;
    }

    if (!IsMusicEnabled()) {
        return;
    }
    if (!m_midi->IsCurrentPlaying()) {
        return;
    }
    m_midi->PauseCurrent();
}

RVA(0x0008f740, 0x46)
void CGruntzMgr::StopAudio() {
    if (m_world) {
        CSoundMgr* soundRegistry = World()->SoundRegistry();
        if (soundRegistry) {
            SoundStream* soundStream = soundRegistry->GetSoundStream();
            if (soundStream) {
                soundStream->StopAllStreams();
            }
        }
    }
    if (m_midi && m_midi->IsCurrentPlaying()) {
        m_midi->EndCurrent();
    }
}

RVA(0x0008f7b0, 0x2b)
void CGruntzMgr::SetTimes(unsigned long now, unsigned long delta, unsigned long abs) {
    g_lastNow = now;
    g_frameDelta = delta;
    g_frameTime = abs;
    g_engineTimeMs = now;
    g_engineFrameDelta = delta;
}

RVA(0x0008f7f0, 0x131)
void CGruntzMgr::RecomputeViewScale() {
    if (m_world == NULL) {
        return;
    }
    CGameLevel* level = World()->GetLevel();
    LevelCoordRect viewport = level->GetViewportRect();
    i32 width = viewport.right - viewport.left + 1;
    i32 height = viewport.bottom - viewport.top + 1;

    level->m_defaultActiveRegionSize.m_w = static_cast<i32>(static_cast<float>(width) * 1.4f);
    level->m_defaultActiveRegionSize.m_h = static_cast<i32>(static_cast<float>(height) * 1.4f);
    level->MainPlaneNotify();

    level = World()->GetLevel();
    level->m_largeActiveRegionSize.m_w = static_cast<i32>(static_cast<float>(width) * 5.3f);
    level->m_largeActiveRegionSize.m_h = static_cast<i32>(static_cast<float>(height) * 5.3f);
    level->MainPlaneNotify();

    level = World()->GetLevel();
    level->m_smallActiveRegionSize.m_w = static_cast<i32>(static_cast<float>(width) * 1.12f);
    level->m_smallActiveRegionSize.m_h = static_cast<i32>(static_cast<float>(height) * 1.12f);
    level->MainPlaneNotify();

    level = World()->GetLevel();
    if (level->m_mainPlane == NULL) {
        return;
    }
    SET_RECT_COMPONENTS(
        m_viewBounds,
        World()->GetLevel()->m_mainPlane->GetPlaneViewRect()->left - 96,
        World()->GetLevel()->m_mainPlane->GetPlaneViewRect()->top - 96,
        World()->GetLevel()->m_mainPlane->GetPlaneViewRect()->right + 96,
        World()->GetLevel()->m_mainPlane->GetPlaneViewRect()->bottom + 96
    );
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0008f980, 0x21)
b32 CGruntzMgr::IsDefVideoResolution() {
    return IS_DEF_VIDEO_RESOLUTION;
}

RVA(0x0008f9c0, 0x1d)
b32 CGruntzMgr::AppendChatMessage(const char* msg) {
    CChatMgr* log = m_chatLog;
    if (log == NULL) {
        return false;
    }
    return log->AddMessage(msg, GAME_TEXT_FLAGS_NONE, 17);
}

RVA(0x0008f9f0, 0x3e)
b32 CGruntzMgr::ShowToggleMessage(char* itemName, b32 on) {
    if (on) {
        sprintf(g_msgScratch, "%s is ON", itemName);
    } else {
        sprintf(g_msgScratch, "%s is OFF", itemName);
    }
    return AppendChatMessage(g_msgScratch);
}

RVA(0x0008fa40, 0x16)
b32 CGruntzMgr::IsInPlayState() {
    if (m_curState == NULL) {
        return false;
    }
    return IsPlayState() != 0;
}

RVA(0x0008fa70, 0x2c)
char CGruntzMgr::GetGruntzDriveLetter() {
    if (m_driveLetterProbed) {
        return m_driveLetter;
    }
    m_driveLetter = ::GetGruntzDriveLetter();
    m_driveLetterProbed = true;
    return m_driveLetter;
}

RVA(0x0008fab0, 0x318)
b32 CGruntzMgr::PlayMovie(i32 entryId) {
    if (entryId < IDX(MOVIE_ENTRY_FIRST) || entryId > IDX(MOVIE_ENTRY_LAST)) {
        return false;
    }
    if (!FileExists(m_strMoviePath)) {
        return false;
    }

    CSmackMgr player;
    IDirectSound* dsound = NULL;

    CDDSurface* front = World()->GetDisplayBuffers()->GetFrontSurface()->GetSurface();
    IDirectDraw2* dd2 = World()->GetDeviceManager()->GetDirectDraw();

    if (!World()->SoundRegistry()->HasWithPrefix("GAME")) {
        CRezDir* soundz = ResourceArchive()->GetDirFromPath("GAME_SOUNDZ");
        if (soundz == NULL) {
            return false;
        }
        World()->SoundRegistry()->LoadFromTree(soundz, "GAME", "_");
    }
    if (front == NULL || dd2 == NULL) {
        return false;
    }

    if (World()->GetSoundStream() != NULL) {
        dsound = World()->GetSoundStream()->GetDirectSound();
    }
    if (player.InitMode(
            m_gameWnd->GetHwnd(),
            dd2,
            front->GetDirectDrawSurface(),
            front->GetDescription(),
            dsound
        )) {
        MovieOpenFlags openFlags = m_isInterlaced ? MOVIE_OPEN_INTERLACED : MOVIE_OPEN_DEFAULT;
        if (player.Open(m_strMoviePath, entryId, MOVIE_TILE, openFlags, NULL, NULL)) {
            m_modalBusy = true;
            player.Pump(MOVIE_PUMP_SKIP_ON_KEY, 1);
            m_modalBusy = false;
        }
    }
    player.Teardown();
    return true;
}

RVA(0x0008fea0, 0x6d)
CFecMgr::CFecMgr() {
    m_openGate = false;
    m_readOpen = false;
    m_writeOpen = false;
    m_nextIndex = 0;
    srand(time(NULL));
}

RVA(0x0008ff30, 0x20c)
CString CGruntzMgr::GetDvdMoviePath(i32 movieId) {
    CString name;

    switch (static_cast<MovieId>(movieId)) {
        case MOVIE_LOGO:
            name = "Logo.vob";
            break;
        case MOVIE_GRUNTZ0:
            name = "Gruntz0.vob";
            break;
        case MOVIE_GRUNTZ1:
            name = "Gruntz1.vob";
            break;
        case MOVIE_GRUNTZ2:
            name = "Gruntz2.vob";
            break;
        case MOVIE_GRUNTZ3:
            name = "Gruntz3.vob";
            break;
        case MOVIE_GRUNTZ4:
            name = "Gruntz4.vob";
            break;
        case MOVIE_GRUNTZ5:
            name = "Gruntz5.vob";
            break;
        case MOVIE_GRUNTZ6:
            name = "Gruntz6.vob";
            break;
        case MOVIE_GRUNTZ7:
            name = "Gruntz7.vob";
            break;
        case MOVIE_GRUNTZ8:
            name = "Gruntz8.vob";
            break;
    }

    if (name.IsEmpty()) {
        return name;
    }

    CString path;
    char szDir[GRUNTZ_PATH_BUFFER_SIZE];

    if (GetCurrentDirectoryA(GRUNTZ_PATH_BUFFER_MAX_CHARS, szDir)) {
        path.Format("%s\\%s", szDir, static_cast<LPCTSTR>(name));
        if (!FileExists(path)) {
            path.Empty();
        }
    }

    if (path.IsEmpty()) {
        path.Format("%c:\\Movies\\%s", GetGruntzDriveLetter(), static_cast<LPCTSTR>(name));
        if (path.IsEmpty()) {
            return path;
        }
    }

    if (!FileExists(path)) {
        path.Empty();
        return path;
    }

    return path;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000901d0, 0x16)
b32 CGruntzMgr::IsMoviePathValid() {
    return FileExists(m_strMoviePath) != false;
}

RVA(0x00090200, 0x8)
b32 CGruntzMgr::PlayLogoMovie() {
    return PlayMovie(IDX(MOVIE_ENTRY_LOGO));
}

RVA(0x00090220, 0x2f)
void CGruntzMgr::Post(i32 level) {
    if (level > 0 && level <= IDX(QUESTLEVEL_POST_LAST)) {
        i32 start = (level == IDX(QUESTLEVEL_RESTART)) ? IDX(QUESTLEVEL_FIRST) : level;
        PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_LOAD_WORLD), start);
    }
}

RVA(0x00090260, 0x13e)
i32 CGruntzMgr::DoDialog(const char* tmpl, DLGPROC dlgProc, b32 notify) {
    if (tmpl == NULL) {
        return 0;
    }
    if (dlgProc == NULL) {
        return 0;
    }
    if (m_voiceManager) {
        VoiceMgr()->StopAll();
    }
    if (m_triggerMgr && IsSoundEnabled()) {
        m_triggerMgr->DestroyAllAnims();
    }
    if (m_world) {
        if (notify && m_curState && m_curState->GetType() != GAMESTATE_MENU) {
            m_curState->ShadeAndPresentScreen(50);
        } else {
            notify = false;
        }

        CDirectDrawMgr* deviceManager = World()->GetDeviceManager();
        deviceManager->FlipToGDISurface();
    }

    i32 shown = ShowCursor(true);
    while (ShowCursor(true) < 0) {
    }

    m_modalBusy = true;
    i32 result = DialogBoxA(m_owner->m_hInstance, tmpl, m_gameWnd->GetHwnd(), dlgProc);
    NetLobby::g_curDlg = NULL;
    m_modalBusy = false;
    if (m_curState && notify) {
        m_curState->OnRebuild();
    }
    if (shown <= 0) {
        while (ShowCursor(false) >= 0) {
        }
    }

    RefreshGameClock();
    CPlay* play = static_cast<CPlay*>(GetCurState());
    if (play) {
        if (play->m_statusBar) {
            play->m_statusBar->Redraw();
        }
        play->FinishSelectionDrag();
    }
    return result;
}

RVA(0x000903f0, 0x10c)
i32 CGruntzMgr::RunMfcDialog(CDialog* dlg, b32 notify) {
    if (m_voiceManager) {
        VoiceMgr()->StopAll();
    }
    if (m_triggerMgr && IsSoundEnabled()) {
        m_triggerMgr->DestroyAllAnims();
    }
    if (m_world) {
        if (notify && m_curState && m_curState->GetType() != GAMESTATE_MENU) {
            m_curState->ShadeAndPresentScreen(50);
        } else {
            notify = false;
        }

        CDirectDrawMgr* deviceManager = World()->GetDeviceManager();
        deviceManager->FlipToGDISurface();
    }

    i32 shown = ShowCursor(true);
    while (ShowCursor(true) < 0) {
    }

    m_modalBusy = true;
    i32 result = dlg->DoModal();
    NetLobby::g_curDlg = NULL;
    m_modalBusy = false;
    if (m_curState && notify) {
        m_curState->OnRebuild();
    }

    if (shown <= 0) {
        while (ShowCursor(false) >= 0) {
        }
    }

    RefreshGameClock();

    CPlay* play = static_cast<CPlay*>(GetCurState());
    if (play) {
        if (play->m_statusBar) {
            play->m_statusBar->Redraw();
        }
        play->FinishSelectionDrag();
    }
    return result;
}

RVA(0x00090550, 0x1e6)
b32 __stdcall GetPortalPath(char* path) {
    DWORD bufSize;
    char portalPath[256];
    CRegMgr reg;

    if (!reg.Init("Monolith Productions", "Portal", "1.0", NULL, HKEY_LOCAL_MACHINE, NULL)) {
        return false;
    }
    portalPath[0] = 0;
    bufSize = 222;
    if (!reg.Get("filedir", portalPath, bufSize, NULL)) {
        return false;
    }
    i32 len = strlen(portalPath);
    if (len < 1) {
        return false;
    }
    if (portalPath[len - 1] != '\\') {
        strcat(portalPath, "\\");
    }
    strcat(portalPath, "portal.exe");
    if (!FileExists(portalPath)) {
        return false;
    }
    if (path != NULL) {
        strcpy(path, portalPath);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000907c0, 0x77)
b32 CGruntzMgr::LaunchPortal(b32 quitAfter) {
    char path[256];
    path[0] = 0;
    if (!GetPortalPath(path)) {
        return false;
    }
    if (path[0] == 0) {
        return false;
    }
    if (!LaunchApp(path, NULL)) {
        return false;
    }
    if (quitAfter) {
        DelayedQuit();
    }
    return true;
}

RVA(0x00090860, 0xd3)
b32 CGruntzMgr::LaunchApp(const char* sApp, const char* sPath) {
    char sLaunch[256];
    STARTUPINFOA startInfo;
    PROCESS_INFORMATION processInfo;
    memset(&startInfo, 0, sizeof(startInfo));
    startInfo.cb = sizeof(startInfo);
    if (sPath && *sPath) {
        i32 len = strlen(sPath);
        if (len > 0 && sPath[len - 1] == '\\') {
            wsprintfA(sLaunch, "%s%s", sPath, sApp);
        } else {
            wsprintfA(sLaunch, "%s\\%s", sPath, sApp);
        }
    } else {
        wsprintfA(sLaunch, "%s", sApp);
    }
    if (sPath && *sPath == 0) {
        sPath = NULL;
    }
    return CreateProcessA(
        NULL,
        sLaunch,
        NULL,
        NULL,
        false,
        0,
        NULL,
        sPath,
        &startInfo,
        &processInfo
    );
}

RVA(0x00090980, 0x18)
CState* CGruntzMgr::GetPrevState() {
    if (m_stateStack.GetSize() <= 0) {
        return NULL;
    }
    return static_cast<CState*>(m_stateStack.GetAt(m_stateStack.GetUpperBound()));
}

RVA(0x000909b0, 0x1b)
void CGruntzMgr::AddPrevState(CState* state) {
    if (!state) {
        return;
    }
    m_stateStack.Add(state);
}

RVA(0x000909e0, 0x46)
b32 CGruntzMgr::RemovePrevState(CState* state) {
    if (!state) {
        return false;
    }
    i32 count = m_stateStack.GetSize();
    if (count <= 0) {
        return false;
    }
    CState* top = static_cast<CState*>(m_stateStack.GetAt(count - 1));
    m_stateStack.RemoveAt(count - 1, 1);
    return top == state;
}

RVA(0x00090a50, 0x40)
void CGruntzMgr::ClearStateStack() {
    for (i32 i = 0; i < m_stateStack.GetSize(); i++) {
        CState* state = static_cast<CState*>(m_stateStack.GetAt(i));
        if (state) {
            delete state;
        }
    }
    m_stateStack.RemoveAll();
}

RVA(0x00090aa0, 0x10)
b32 CGruntzMgr::CanPlayMovies() {
    return FileExists(m_strMoviePath);
}

RVA(0x00090ac0, 0x1cc)
void CGruntzMgr::ReportWorldStatus(WorldInitReportTag tag) {
    if (m_world == NULL) {
        ReportError(IDX(IDS_INITIALIZE_GAME), IDX(tag));
    }
    GZ_ENUM_STORAGE(WorldInitError, u32) status = World()->m_lastError;
    if (status == WORLDERR_NONE) {
        ReportError(IDX(IDS_INITIALIZE_GAME), IDX(tag));
    }
    switch (status) {
        case WORLDERR_CREATE_PAGES:
            ReportError(IDX(IDS_WORLD_CREATE_PAGES), IDX(WORLDERR_CREATE_PAGES));
            return;
        case WORLDERR_SOUND_OUTPUT:
            ReportError(IDX(IDS_WORLD_SOUND_OUTPUT), IDX(WORLDERR_SOUND_OUTPUT));
            return;
        case WORLDERR_SOUND_REGISTRY:
            ReportError(IDX(IDS_WORLD_SOUND_REGISTRY), IDX(WORLDERR_SOUND_REGISTRY));
            return;
        case WORLDERR_FRONT_SURFACE:
            ReportError(IDX(IDS_WORLD_FRONT_SURFACE), IDX(WORLDERR_FRONT_SURFACE));
            return;
        case WORLDERR_BACK_SURFACE:
            ReportError(IDX(IDS_WORLD_BACK_SURFACE), IDX(WORLDERR_BACK_SURFACE));
            return;
        case WORLDERR_OVERLAY_SURFACE:
            ReportError(IDX(IDS_WORLD_OVERLAY_SURFACE), IDX(WORLDERR_OVERLAY_SURFACE));
            return;
        case WORLDERR_CREATE_DEVICE:
            ReportError(IDX(IDS_WORLD_CREATE_DEVICE), IDX(WORLDERR_CREATE_DEVICE));
            return;
        case WORLDERR_CREATE_PALETTE_SURFACE:
            ReportError(IDX(IDS_WORLD_CREATE_PALETTE_SURFACE), IDX(status));
            return;
        case WORLDERR_DDRAW_CREATE:
            ReportError(IDX(IDS_WORLD_DDRAW_CREATE), IDX(WORLDERR_DDRAW_CREATE));
            return;
        case WORLDERR_DDRAW_COOPERATIVE_LEVEL:
            ReportError(IDX(IDS_WORLD_DDRAW_COOPERATIVE_LEVEL), IDX(status));
            return;
        case WORLDERR_DDRAW_CAPABILITIES:
            ReportError(IDX(IDS_WORLD_DDRAW_CAPABILITIES), IDX(status));
            return;
        case WORLDERR_DDRAW_DISPLAY_MODE:
            ReportError(IDX(IDS_WORLD_DDRAW_DISPLAY_MODE), IDX(status));
            return;
        case WORLDERR_DDRAW_COLOR_MASKS:
            ReportError(IDX(IDS_WORLD_DDRAW_COLOR_MASKS), IDX(status));
            return;
        default:
            ReportError(IDX(IDS_WORLD_UNKNOWN), IDX(status));
            return;
    }
}

RVA(0x00090d10, 0x18e)
b32 CGruntzMgr::ToggleMonolithOverlay() {
    if (m_curState == NULL) {
        return false;
    }
    if (m_curState->GetType() != GAMESTATE_PLAY) {
        return false;
    }
    if (m_world == NULL) {
        return false;
    }

    CImageSet* set = m_world->FindImageSet("GAME_MONOLITH");
    if (set == NULL) {
        return false;
    }
    i32 frameIndex = set->GetMinIndex();
    CImage* frame = IMAGE_SET_FRAME_AT_UNCHECKED(set, frameIndex);
    if (frame == NULL) {
        return false;
    }
    i32 width = frame->GetWidth();
    i32 height = frame->GetHeight();
    CLevelPlane* plane = m_world->GetLevel()->FindPlaneByName("MONOLITH");
    if (plane == NULL) {
        CLevelPlane* newPlane =
            m_world->GetLevel()->ReadObjectPlane(32, 32, width, height, -25, -25, "MONOLITH");
        if (newPlane == NULL) {
            return false;
        }
        newPlane->m_imageSets.SetAtGrow(0, set);
        newPlane->AddFlags(IDX(WWD_PLANE_FLAG_X_WRAPPING | WWD_PLANE_FLAG_Y_WRAPPING));
        newPlane->m_zCoord = 1000001;
        b32 covered = true;
        for (i32 i = 0; i < newPlane->GetTileRows(); i++) {
            for (i32 j = 0; j < newPlane->GetTileColumns(); j++) {
                i32 tile = covered ? frameIndex : s_tileInvisible;
                covered ^= 1;
                SET_LEVEL_PLANE_CELL(newPlane, j, i, tile);
            }
            covered ^= 1;
        }
        g_monolithOverlayVisible = true;
        return true;
    }
    if (plane->m_flags & IDX(WWD_PLANE_FLAG_NO_DRAW)) {
        plane->ClearFlags(IDX(WWD_PLANE_FLAG_NO_DRAW));
        g_monolithOverlayVisible = true;
    } else {
        plane->AddFlags(IDX(WWD_PLANE_FLAG_NO_DRAW));
        g_monolithOverlayVisible = false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00090f10, 0x151)
b32 CGruntzMgr::DoDevHeadsCheat() {
    if (m_curState == NULL) {
        return false;
    }
    if (m_curState->GetType() != GAMESTATE_PLAY) {
        return false;
    }
    if (m_world == NULL) {
        return false;
    }
    CImageSet* devHeads = World()->FindImageSet("GAME_DEVHEADS");
    if (devHeads == NULL) {
        return false;
    }
    SetTreasureImage(devHeads, "GAME_TREASURE_GECKOS_RED", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_GECKOS_GREEN", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_GECKOS_BLUE", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_GECKOS_PURPLE", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_SCEPTERS_RED", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_SCEPTERS_GREEN", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_SCEPTERS_BLUE", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_SCEPTERS_PURPLE", 0);
    SetTreasureImage(devHeads, "GAME_TREASURE_CROSSES_RED", 1);
    SetTreasureImage(devHeads, "GAME_TREASURE_CROSSES_GREEN", 1);
    SetTreasureImage(devHeads, "GAME_TREASURE_CROSSES_BLUE", 1);
    SetTreasureImage(devHeads, "GAME_TREASURE_CROSSES_PURPLE", 1);
    SetTreasureImage(devHeads, "GAME_TREASURE_CHALICES_RED", 2);
    SetTreasureImage(devHeads, "GAME_TREASURE_CHALICES_GREEN", 2);
    SetTreasureImage(devHeads, "GAME_TREASURE_CHALICES_BLUE", 2);
    SetTreasureImage(devHeads, "GAME_TREASURE_CHALICES_PURPLE", 2);
    return true;
}

RVA(0x000910d0, 0x75)
b32 CGruntzMgr::SetTreasureImage(CImageSet* devHeads, const char* treasureKey, i32 headIndex) {
    if (devHeads && treasureKey) {
        CImageSet* treasure = World()->FindImageSet(treasureKey);
        if (treasure) {
            CImage* dst = IMAGE_SET_FRAME_AT_UNCHECKED(treasure, treasure->GetMinIndex());
            if (dst) {
                CImage* src = devHeads->GetAt(headIndex);
                if (src) {
                    dst->CopyFrom(src);
                    return true;
                }
            }
        }
    }
    return false;
}

RVA(0x00091170, 0xad)
b32 CGruntzMgr::ConfigureSurfaceColorKey(ColorDepth depth) {
    if (depth != BPP_PALETTED_8 && depth != BPP_RGB_16 && depth != BPP_RGB_24) {
        return false;
    }
    if (m_world == NULL) {
        return false;
    }
    switch (depth) {
        case BPP_RGB_24:
            g_surfaceColorKey = 0xff0084;
            return true;

        case BPP_RGB_16:
            g_surfaceColorKey = PackRgb16(0xff, 0, 0x84);
            return true;

        case BPP_PALETTED_8:
            g_surfaceColorKey = 0;
            return true;
    }
    return true;
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091250, 0x100)
void CGruntzMgr::DoSpookyGruntz() {
    if (m_curState && m_curState->GetType() == GAMESTATE_PLAY && m_world) {
        CImageSet* set = World()->FindImageSet("Gruntz");
        if (set) {
            CImage* frame = IMAGE_SET_FRAME_AT_UNCHECKED(set, set->GetMinIndex());
            if (frame) {
                CDDrawShadeBlit* blitter = frame->GetShadeBlitter();
                if (blitter) {
                    switch (blitter->m_drawType) {
                        case SHADE_DST_BY_SRC:
                            set->SetAllShadeModes(SHADE_COPY);
                            AppendChatMessage("Back from the dead?");
                            break;
                        default:
                            set->SetAllShadeModes(SHADE_DST_BY_SRC);
                            AppendChatMessage("You're scaring me...");
                            break;
                    }
                    PlayRegistryCueIfElapsed(World()->SoundRegistry(), "GAME_MINORCHEAT");
                }
            }
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091390, 0x11d)
void CGruntzMgr::DoShadowGruntz() {
    if (m_curState && m_curState->GetType() == GAMESTATE_PLAY && m_world) {
        CImageSet* set = World()->FindImageSet("Gruntz");
        if (set) {
            CImage* frame = IMAGE_SET_FRAME_AT_UNCHECKED(set, set->GetMinIndex());
            if (frame) {
                CDDrawShadeBlit* blitter = frame->GetShadeBlitter();
                if (blitter) {
                    if (blitter->m_drawType != SHADE_DST_BY_LEVEL) {
                        set->SetAllShadeModes(SHADE_DST_BY_LEVEL);
                        set->SetAllLightLevels(GetRandom(255));
                        AppendChatMessage("Me and my...");
                    } else {
                        set->SetAllShadeModes(SHADE_COPY);
                        AppendChatMessage("Where did the sun go?");
                    }
                    PlayRegistryCueIfElapsed(World()->SoundRegistry(), "GAME_MINORCHEAT");
                }
            }
        }
    }
}

RVA(0x00091500, 0x42)
b32 CGruntzMgr::OnPaint() {
    if (m_curState == NULL) {
        return false;
    }
    CGameApp* app = m_owner;
    if (app == NULL) {
        return false;
    }
    if (!app->m_appActive) {
        return false;
    }
    if (m_modalBusy) {
        return false;
    }
    return m_curState->OnPaint() != false;
}

// @identity-TODO: placement by the music controls is the only evidence for the hook's name.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091570, 0x1)
void CGruntzMgr::OnMusicMuteBegin() {}

// @identity-TODO: placement by the music controls is the only evidence for the hook's name.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091590, 0x1)
void CGruntzMgr::OnMusicMuteEnd() {}

// @identity-TODO: placement by the music controls is the only evidence for the hook's name.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000915b0, 0x3)
void CGruntzMgr::OnMusicFadeStep(i32 value) {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000915d0, 0x3f)
void CGruntzMgr::FadeOutMusic(i32 durationMs) {
    if (m_midi == NULL) {
        return;
    }
    if (!IsMusicEnabled()) {
        return;
    }
    if (!m_midi->IsCurrentPlaying()) {
        return;
    }
    m_midi->SetCurrentVolumePercent(0, durationMs);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091620, 0x3f)
void CGruntzMgr::FadeInMusic(i32 durationMs) {
    if (m_midi == NULL) {
        return;
    }
    if (!IsMusicEnabled()) {
        return;
    }
    if (!m_midi->IsCurrentPlaying()) {
        return;
    }
    m_midi->SetCurrentVolumePercent(VOLUME_PCT_MAX, durationMs);
}

RVA(0x00091670, 0x2ac)
b32 CGruntzMgr::MakeRezPath() {
    char cwd[GRUNTZ_PATH_BUFFER_SIZE];
    if (!GetCurrentDirectoryA(GRUNTZ_PATH_BUFFER_MAX_CHARS, cwd)) {
        return false;
    }

    char drive = GetGruntzDriveLetter();
    m_runsFromCd = (drive == cwd[0]);
    b32 rezFound = true;

    CString rez("Gruntz.REZ");
    m_rezOnCd = false;
    m_strRezPath.Format("%s\\%s", cwd, static_cast<LPCTSTR>(rez));
    if (!FileExists(m_strRezPath)) {
        if (drive) {
            m_strRezPath.Format("%c:\\DATA\\%s", drive, static_cast<LPCTSTR>(rez));
            if (FileExists(m_strRezPath)) {
                m_rezOnCd = true;
            } else {
                rezFound = false;
            }
        } else {
            rezFound = false;
        }
    }

    b32 movieFound = true;
    CString fecHi("Gruntz.FEC");
    CString fecLo("GruntzLo.FEC");
    CString fec(g_enableHqMovie ? fecHi : fecLo);

    m_moviezOnCd = false;
    m_strMoviePath.Format("%s\\%s", cwd, static_cast<LPCTSTR>(fecHi));
    if (!m_runsFromCd && !FileExists(m_strMoviePath)) {
        movieFound = false;
        if (!g_enableHqMovie) {
            m_strMoviePath.Format("%s\\%s", cwd, static_cast<LPCTSTR>(fecLo));
            if (FileExists(m_strMoviePath)) {
                movieFound = true;
            }
        }
    }
    if (!movieFound && drive) {
        m_strMoviePath.Format("%c:\\MOVIEZ\\%s", drive, static_cast<LPCTSTR>(fec));
        if (FileExists(m_strMoviePath)) {
            m_moviezOnCd = true;
        }
    }

    if (!rezFound) {
        ReportError(IDX(IDS_LOAD_RESOURCE_FILE), 1086);
        return false;
    }
    return true;
}

RVA(0x000919d0, 0x30)
void CGruntzMgr::SetSoundVolume(i32 volume) {
    m_soundVolume = volume;
    if (m_world && World()->SoundRegistry()) {
        g_soundVolumePercent = volume;
    }
    CAmbientSoundMgr* worldSounds = m_worldSounds;
    if (worldSounds) {
        worldSounds->SetMasterVolume(volume);
    }
}

RVA(0x00091a10, 0x17)
i32 CGruntzMgr::SetVoiceVolume(i32 volume) {
    m_voiceVolume = volume;
    CVoiceMgr* voiceManager = m_voiceManager;
    if (voiceManager) {
        voiceManager->SetVolume(volume);
    }
    return volume;
}

RVA(0x00091a40, 0x2f9)
b32 CGruntzMgr::ReinitializeWorldForColorDepth(ColorDepth depth) {
    if (m_world == NULL) {
        return false;
    }
    if (m_colorDepth == depth) {
        return true;
    }
    if (depth != BPP_PALETTED_8 && depth != BPP_RGB_16) {
        return false;
    }

    SAFE_DELETE(m_worldSounds)
    SAFE_DELETE(m_resourceArchive)
    m_colorDepth = depth;
    g_enableTrueColor = false;
    g_enableHiColor = false;
    if (m_colorDepth == BPP_RGB_16) {
        g_enableHiColor = true;
    }

    m_world->Cleanup();
    i32 flags = IDX(SURFACEMGR_SKIP_OVERLAY);
    if (g_disableAudio) {
        flags = IDX(SURFACEMGR_SKIP_OVERLAY | SURFACEMGR_DISABLE_SOUND);
    }
    if (!m_world->Init(m_gameWnd->GetHwnd(), SCREEN_W_PX, SCREEN_H_PX, m_colorDepth, flags)) {
        ReportWorldStatus(WORLD_REPORT_COLOR_DEPTH_REINIT);
        return false;
    }

    m_world->SetRestoreHandler(&RestoreGameGraphics);
    CGameLevel* view = m_world->GetLevel();
    view->m_maxStepX = 14;
    view->m_maxStepY = 14;
    RegisterGameObjectLogicTypes(m_world);
    if (!MakeRezPath()) {
        return false;
    }

    SAFE_DELETE(m_resourceArchive)
    m_resourceArchive = new CRezMgr;
    if (!m_resourceArchive->Open(GetRezPath(), true, false)) {
        ReportError(IDX(IDS_LOAD_RESOURCE_FILE), 1089);
        return false;
    }

    ConfigureSurfaceColorKey(m_colorDepth);

    SAFE_DELETE(m_worldSounds)
    m_worldSounds = new CAmbientSoundMgr;
    if (!m_worldSounds->Init(m_world->SoundRegistry(), m_soundVolume)) {
        ReportError(IDX(IDS_INITIALIZE_GAME), 1090);
        return false;
    }
    m_worldSounds->SetEnabled(m_isAmbientEnabled);
    SetSoundVolume(m_soundVolume);
    return true;
}

// @identity-TODO: placement after ReinitializeWorldForColorDepth is the only evidence for the hook's name.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091e00, 0x3)
void CGruntzMgr::OnWorldModeLoaded(ColorDepth mode) {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00091e20, 0x17d)
b32 CGruntzMgr::ToggleColorDepth() {
    if (m_curState == NULL) {
        return true;
    }
    GameStateId stateId = static_cast<GameStateId>(m_curState->GetType());
    if (stateId != GAMESTATE_MENU && stateId != GAMESTATE_ATTRACT) {
        return true;
    }

    m_modalBusy = true;
    m_renderSuspended = true;
    SAFE_DELETE(m_curState)

    while (ShowCursor(true) < 0) {
    }

    CWaitCursor waitCursor;

    if (m_colorDepth == BPP_PALETTED_8) {
        if (!ReinitializeWorldForColorDepth(BPP_RGB_16)) {
            ReportError(IDX(IDS_CHANGE_COLOR_DEPTH), 1091);
            return false;
        }
    } else {
        if (!ReinitializeWorldForColorDepth(BPP_PALETTED_8)) {
            ReportError(IDX(IDS_CHANGE_COLOR_DEPTH), 1092);
            return false;
        }
    }

    while (ShowCursor(false) >= 0) {
    }
    SetGameState(stateId, 1, false, 0);
    m_modalBusy = false;
    m_renderSuspended = false;
    return true;
}

RVA(0x00092000, 0x16)
void CGruntzMgr::PauseMusicIfEnabled() {
    if (m_midi && IsMusicEnabled()) {
        m_midi->PauseCurrent();
    }
}

RVA(0x00092030, 0x18)
void CGruntzMgr::ResumeMusicIfEnabled() {
    if (m_midi && IsMusicEnabled()) {
        m_midi->ResumeCurrent(false);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092060, 0x3c)
b32 CGruntzMgr::SetAssetRoot(char* path) {
    if (path == NULL) {
        return false;
    }
    CSplashState::s_titleName = path;
    PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_SHOW_STATE0), 0);
    return true;
}

RVA(0x000920b0, 0x1c)
b32 CGruntzMgr::UpdateGameplayInput() {
    g_inputMgr->PollAll();
    g_gameplayInput->Update();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000920e0, 0x32)
b32 CGruntzMgr::PostAddPlayerCommand(i32 player) {
    if (player < 0 || player >= PLAYER_SLOT_COUNT) {
        return false;
    }
    PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, CMD_ADD_PLAYER, player);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092130, 0x32)
b32 CGruntzMgr::PostMenuPlayerCommand(i32 player) {
    if (player < 0 || player >= PLAYER_SLOT_COUNT) {
        return false;
    }
    PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, CMD_MENU_PLAYER, player);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092180, 0x98)
i32 CGruntzMgr::ScanObjectsInRadius(
    i32 x,
    i32 y,
    i32 radius,
    WwdObjectType mask,
    ScanCb cb,
    i32 user
) {
    if (cb == NULL) {
        return 0;
    }
    i32 r2 = SQR(radius);
    i32 count = 0;
    CDynamicMgr* children = World()->ChildGroup();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->NextChild(pos);
        if (HAS(obj->m_objectType, mask)) {
            i32 adx = abs(obj->m_screenX - x);
            i32 ady = abs(obj->m_screenY - y);
            if (SQR(adx) + ady + ady < r2) {
                count++;
                if (!cb(obj, user)) {
                    return count;
                }
            }
        }
    }
    return count;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092250, 0xba)
i32 CGruntzMgr::ScanObjectsInRect(
    i32 offX,
    i32 offY,
    RECT* rect,
    WwdObjectType mask,
    ScanCb cb,
    i32 user
) {
    if (cb == NULL) {
        return 0;
    }
    if (rect == NULL) {
        return 0;
    }
    CRect box(rect->left + offX, rect->top + offY, rect->right + offX, rect->bottom + offY);
    i32 count = 0;
    CDynamicMgr* children = World()->ChildGroup();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->NextChild(pos);
        if (HAS(obj->m_objectType, mask)) {
            i32 ox = obj->m_screenX;
            if (ox >= box.left && ox <= box.right) {
                i32 oy = obj->m_screenY;
                if (oy >= box.top && oy <= box.bottom) {
                    count++;
                    if (!cb(obj, user)) {
                        return count;
                    }
                }
            }
        }
    }
    return count;
}

RVA(0x00092340, 0x49)
void CGruntzMgr::SetSound(b32 enabled) {
    if (enabled == IsSoundEnabled()) {
        return;
    }
    m_soundEnabled = enabled;
    if (m_world == NULL) {
        return;
    }
    SoundStream* soundStream = World()->SoundRegistry()->GetSoundStream();
    if (soundStream) {
        soundStream->StopAllStreams();
    }
    b32 soundEnabled = IsSoundEnabled();
    g_soundEnabled = soundEnabled;
    if (IsSoundEnabled()) {
        m_worldSounds->Resume();
    } else {
        m_worldSounds->StopAll();
    }
}

RVA(0x000923b0, 0x47)
void CGruntzMgr::SetMusic(b32 enabled) {
    if (enabled == IsMusicEnabled()) {
        return;
    }
    m_musicEnabled = enabled;
    CMidiMgr* midi = m_midi;
    if (midi == NULL) {
        return;
    }
    if (enabled) {
        MidiSequence* sequence = midi->m_currentSequence;
        if (sequence == NULL) {
            return;
        }
        if (sequence->m_looping) {
            midi->RestartCurrent(true);
        } else if (midi->m_currentSequence != NULL) {
            midi->ResumeCurrent(true);
        }
        return;
    }
    midi->PauseCurrent();
}

RVA(0x00092420, 0xa4)
b32 CGruntzMgr::DoSaveDialog() {
    if (GetCheatMgr()->HasUsedCheats()) {
        CString message;
        message.LoadString(IDS_CHEATED_CANNOT_SAVE);
        DisplayMessage(message);
    } else if (DoDialog("GAME_SAVE", SaveMgr_SaveDlg, false) == true) {
        DoDialog("GAME_SAVEMSG", SaveMgr_MsgDlg, false);
    }
    return true;
}

RVA(0x00092500, 0x17)
b32 CGruntzMgr::DoLoadDialog() {
    DoDialog("GAME_LOAD", SaveMgr_LoadDlg, false);
    return true;
}

RVA(0x00092530, 0x17c)
b32 CGruntzMgr::DoQuickSave() {
    if (m_saveGame == NULL) {
        return false;
    }
    if (m_curState->GetType() != GAMESTATE_PLAY) {
        return false;
    }
    if (GetCheatMgr()->HasUsedCheats()) {
        CString message;
        message.LoadString(IDS_CHEATED_CANNOT_SAVE);
        DisplayMessage(message);
        return true;
    }
    if (m_saveInfoRec == NULL || !(m_saveInfoRec->m_flags & SAVESLOT_PRESENT)) {
        return DoSaveDialog();
    }

    if (&static_cast<CPlay*>(m_curState)->m_saveSlot == NULL) {
        return false;
    }
    if (m_voiceManager) {
        VoiceMgr()->StopAll();
    }
    FillSaveInfo(m_saveInfoRec, NULL);

    if (!g_gameReg->m_saveGame->Save(m_saveInfoRec->m_savePath, IDX(IDS_QUICKSAVING_GAME))) {
        DisplayMessage("ERROR - Cannot Save Game.");
        return true;
    }
    ChatLog()->AddMessage("Game Quicksaved successfully.", GAME_TEXT_FLAGS_NONE, 17);
    return true;
}

RVA(0x00092710, 0x77)
b32 CGruntzMgr::DoQuickLoad() {
    if (m_saveGame == NULL) {
        return false;
    }
    if (m_voiceManager) {
        VoiceMgr()->StopAll();
    }
    if (m_saveInfoRec && (m_saveInfoRec->m_flags & SAVESLOT_PRESENT)) {
        if (!m_saveGame->VerifySlot(m_saveInfoRec)) {
            return true;
        }
        PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_LOAD_SAVED_GAME), 0);
        ChatLog()->AddMessage("Game Quickloaded successfully.", GAME_TEXT_FLAGS_NONE, 17);
        return true;
    }
    return DoLoadDialog();
}

RVA(0x000927b0, 0xc4)
b32 CGruntzMgr::FillSaveInfo(SaveSlot* slot, const char* name) {
    if (slot == NULL) {
        return false;
    }
    CPlay* play = FindPlayState();
    if (play == NULL) {
        return false;
    }

    strcpy(slot->m_levelName, GetWorldFileName());
    slot->m_isBattlez = (m_gameMode == GAMEMODE_BATTLEZ);
    slot->m_isCustom = m_isCustomLevel;

    m_saveGame->CopySlot(slot, &play->m_saveSlot);
    m_saveInfoRec = slot;
    if (name) {
        strncpy(slot->m_name, name, sizeof(slot->m_name) - 1);
    }
    return true;
}

RVA(0x00092900, 0x6e)
CState* CGruntzMgr::FindState(i32 stateId) {
    if (m_curState && m_curState->GetType() == stateId) {
        return m_curState;
    }
    for (i32 i = 0; i < m_stateStack.GetSize(); i++) {
        CState* state = static_cast<CState*>(m_stateStack.GetAt(i));
        if (state && state->GetType() == stateId) {
            return state;
        }
    }
    return NULL;
}

RVA(0x00092990, 0x8)
CPlay* CGruntzMgr::FindPlayState() {
    return static_cast<CPlay*>(FindState(GAMESTATE_PLAY));
}

RVA(0x000929b0, 0x19)
CState* CGruntzMgr::GetCurState() {
    CState* state = FindState(GAMESTATE_MULTI);
    if (state) {
        return state;
    }
    return FindState(GAMESTATE_PLAY);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000929e0, 0x32)
b32 CGruntzMgr::SetGruntType() {
    i32 result = false;
    if (m_curState->GetType() == GAMESTATE_PLAY) {
        result = DoDialog("DEBUG_GRUNTTYPE", Debug_GruntTypeDlg, true);
    }
    return result != false;
}

RVA(0x00092a30, 0x52)
BOOL CALLBACK PsycheDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, false);
                return true;
            }
            if (wParam == IDOK) {
                EndDialog(hDlg, true);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x00092ab0, 0x20d)
BOOL CALLBACK Debug_GruntTypeDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_PLAYER, g_nGPlayer, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_TOOL, g_nGTool, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_TOY, g_nGToy, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_AI_TYPE, g_nGAIType, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_COL, g_nGCol, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_ROW, g_nGRow, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_COLOR, g_nGColor, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_RADIUS, g_nGRadius, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_LEFT, g_debugGruntMoveLeft, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_RIGHT, g_debugGruntMoveRight, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_TOP, g_debugGruntMoveTop, false);
            SetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_BOTTOM, g_debugGruntMoveBottom, false);
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, false);
                return true;
            }
            if (wParam == IDOK) {
                g_nGPlayer = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_PLAYER, NULL, false);
                g_nGTool = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_TOOL, NULL, false);
                g_nGToy = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_TOY, NULL, false);
                g_nGAIType = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_AI_TYPE, NULL, false);
                g_nGCol = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_COL, NULL, false);
                g_nGRow = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_ROW, NULL, false);
                g_nGColor = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_COLOR, NULL, false);
                g_nGRadius = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_RADIUS, NULL, false);
                g_debugGruntMoveLeft = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_LEFT, NULL, false);
                g_debugGruntMoveRight = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_RIGHT, NULL, false);
                g_debugGruntMoveTop = GetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_TOP, NULL, false);
                g_debugGruntMoveBottom =
                    GetDlgItemInt(hDlg, IDC_GRUNTTYPE_MOVE_BOTTOM, NULL, false);
                EndDialog(hDlg, true);
                return true;
            }
            break;
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092d50, 0x3c)
b32 CGruntzMgr::SetInactivePlayerName(i32 slot, i32, i32, i32, i32, const CString& val, i32) {
    if (IsPlayState()) {
        if (!m_players[slot].IsActive()) {
            m_players[slot].m_name = val;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092da0, 0x3a)
b32 CGruntzMgr::RemovePlayer(u32 slot) {
    if (slot >= PLAYER_SLOT_COUNT) {
        return false;
    }
    CPlayerSlot* player = &m_players[slot];
    if (player == NULL) {
        return false;
    }
    if (!player->IsActive()) {
        return false;
    }
    return player->Reset();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00092df0, 0x24)
void CGruntzMgr::RemoveAllPlayers() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &m_players[i];
        if (player != NULL) {
            player->Reset();
        }
    }
}

RVA(0x00092e30, 0x39)
i32 CGruntzMgr::CountActivePlayers(b32 includeComputerPlayers) {
    i32 count = 0;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* slot = &m_players[i];
        if (slot && slot->IsActive() && (includeComputerPlayers || slot->IsHumanControlled())) {
            count++;
        }
    }
    return count;
}

RVA(0x00092e80, 0x25)
CPlayerSlot* CGruntzMgr::FindPlayerByNetworkId(i32 networkPlayerId) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* slot = &m_players[i];
        if (slot && slot->GetNetworkPlayerId() == networkPlayerId) {
            return slot;
        }
    }
    return NULL;
}

RVA(0x00092ec0, 0x24)
void CGruntzMgr::ResetPlayers() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &m_players[i];
        if (player != NULL) {
            player->m_active = false;
            player->SetEliminated(false);
        }
    }
}

RVA(0x00092f00, 0x1ef)
b32 CGruntzMgr::DoBattlezLevel() {
    CBattlezDlg dlg(this, NULL);
    GameStateId state = static_cast<GameStateId>(m_curState->GetType());
    if (state != GAMESTATE_MENU && state != GAMESTATE_ATTRACT && state != GAMESTATE_PLAY
        && state != GAMESTATE_DEMO) {
        return false;
    }
    ResetPlayerColorAvailability();
    if (RunMfcDialog(&dlg, true) != IDOK) {
        return false;
    }
    if (dlg.m_usesCustomMap) {
        m_isBuiltInBattlezLevel = false;
        m_strWorldFile = "custom\\" + dlg.m_worldName;
    } else {
        m_isBuiltInBattlezLevel = true;
        m_strWorldFile = dlg.m_worldName;
    }
    if (m_strWorldFile.IsEmpty()) {
        return false;
    }
    PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_START_BATTLEZ_GAME), 0);
    return true;
}

RVA(0x00093170, 0x1e3)
b32 CGruntzMgr::SetupBattlez() {
    b32 training = false;
    CString trainingWorld;
    if (trainingWorld.LoadString(0x81ab)) {
        if (trainingWorld == m_strWorldFile) {
            training = true;
        }
    }
    srand(time(NULL));
    g_battlezTurnPlayerIndex = 0;

    i32 slot = 0;
    for (i32 i = 0; i < m_computerPlayerCount; i++) {
        BattlezDifficulty difficulty;
        if (slot == g_curPlayer) {
            m_players[slot].SetHumanControlled(true);
            difficulty = m_players[slot].GetDifficulty();
            if (training) {
                difficulty = BZDIFF_EASY;
            }
            if (!m_players[slot].GetBattlezAiController()->Init(this, slot, difficulty)) {
                return false;
            }
            m_players[slot].GetBattlezAiController()->Deactivate();
            slot++;
            m_players[slot].SetHumanControlled(false);
            difficulty = m_players[slot].GetDifficulty();
            if (training) {
                difficulty = BZDIFF_EASY;
            }
            if (!m_players[slot].GetBattlezAiController()->Init(this, slot, difficulty)) {
                return false;
            }
        } else {
            m_players[slot].SetHumanControlled(false);
            difficulty = m_players[slot].GetDifficulty();
            if (training) {
                difficulty = BZDIFF_EASY;
            }
            if (!m_players[slot].GetBattlezAiController()->Init(this, slot, difficulty)) {
                return false;
            }
        }
        slot++;
    }
    return true;
}

RVA(0x000933e0, 0x5e)
b32 CGruntzMgr::UpdateBattlez() {
    i32 turn = (g_battlezTurnPlayerIndex + 1) & (PLAYER_SLOT_COUNT - 1);
    g_battlezTurnPlayerIndex = turn;
    for (i32 i = 0; i < m_computerPlayerCount + 1; i++) {
        CPlayerSlot* slot = &m_players[i];
        if (turn == i && !slot->IsHumanControlled() && slot->IsActive()) {
            slot->GetBattlezAiController()->Update();
            turn = g_battlezTurnPlayerIndex;
        }
    }
    return true;
}

RVA(0x00093460, 0x15c)
b32 CGruntzMgr::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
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
            VoiceMgr()->ClearVoiceSprites();
            break;
    }

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CPlayerSlot* player = &m_players[i];
        if (player == NULL || !player->Archive(ar, mode, typeId, payload)) {
            return false;
        }
    }

    if (!m_triggerMgr->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    if (!FindPlayState()->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    if (!m_commandMgr->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    if (!m_tileGrid->Archive(ar, mode, typeId, payload)) {
        return false;
    }
    if (!SerializeScrollState(
            ar,
            static_cast<SerialMode>(mode),
            static_cast<LogicTypeId>(typeId),
            payload
        )) {
        return false;
    }
    return m_gameStats->Archive(ar, mode, typeId, payload) != false;
}

RVA(0x00093620, 0x254)
b32 CGruntzMgr::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (m_world == NULL) {
        return false;
    }
    g_serialCounter++;

    char buf[SERIAL_NAME_LEN];
    memset(buf, 0, SERIAL_NAME_LEN);
    strcpy(buf, m_strWorldFile);
    ar->Write(buf, SERIAL_NAME_LEN);

    ar->Write(&m_loadingSaveGame, sizeof(m_loadingSaveGame));
    ar->Write(&m_soundVolume, sizeof(m_soundVolume));
    ar->Write(&m_isBuiltInBattlezLevel, sizeof(m_isBuiltInBattlezLevel));
    ar->Write(&m_isBuiltInMultiplayerLevel, sizeof(m_isBuiltInMultiplayerLevel));
    ar->Write(&m_isCustomLevel, sizeof(m_isCustomLevel));
    ar->Write(&m_gameMode, sizeof(m_gameMode));
    ar->Write(&m_computerPlayerCount, sizeof(m_computerPlayerCount));
    ar->Write(&m_viewBounds, sizeof(m_viewBounds));
    ar->Write(&g_lastNow, sizeof(g_lastNow));
    ar->Write(&g_frameDelta, sizeof(g_frameDelta));
    ar->Write(&g_frameTime, sizeof(g_frameTime));
    ar->Write(&g_frameTicks, sizeof(g_frameTicks));
    ar->Write(&g_period50CountdownMs, sizeof(g_period50CountdownMs));
    ar->Write(&g_period100CountdownMs, sizeof(g_period100CountdownMs));
    ar->Write(&g_period200CountdownMs, sizeof(g_period200CountdownMs));
    ar->Write(&g_period400CountdownMs, sizeof(g_period400CountdownMs));
    ar->Write(&g_period500CountdownMs, sizeof(g_period500CountdownMs));
    ar->Write(&g_traitorMode, sizeof(g_traitorMode));
    ar->Write(&g_gruntCreation, sizeof(g_gruntCreation));
    ar->Write(&g_gruntDestruction, sizeof(g_gruntDestruction));
    ar->Write(&g_gooPuddlez, sizeof(g_gooPuddlez));
    ar->Write(&g_explosionz, sizeof(g_explosionz));
    ar->Write(&m_isEasyMode, sizeof(m_isEasyMode));
    ar->Write(&g_monolithOverlayVisible, sizeof(g_monolithOverlayVisible));
    ar->Write(&g_screenShakeAmplitudeX, sizeof(g_screenShakeAmplitudeX));
    ar->Write(&g_screenShakeAmplitudeY, sizeof(g_screenShakeAmplitudeY));
    ar->Write(&g_screenShakeMinDelayMs, sizeof(g_screenShakeMinDelayMs));
    ar->Write(&g_screenShakeMaxDelayMs, sizeof(g_screenShakeMaxDelayMs));
    ar->Write(&g_warpX, sizeof(g_warpX));
    ar->Write(&g_warpY, sizeof(g_warpY));
    return true;
}

RVA(0x00093920, 0x22f)
b32 CGruntzMgr::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    g_serialCounter++;

    char buf[SERIAL_NAME_LEN];
    ar->Read(buf, SERIAL_NAME_LEN);
    m_strWorldFile = buf;

    ar->Read(&m_loadingSaveGame, sizeof(m_loadingSaveGame));
    ar->Read(&m_soundVolume, sizeof(m_soundVolume));
    ar->Read(&m_isBuiltInBattlezLevel, sizeof(m_isBuiltInBattlezLevel));
    ar->Read(&m_isBuiltInMultiplayerLevel, sizeof(m_isBuiltInMultiplayerLevel));
    ar->Read(&m_isCustomLevel, sizeof(m_isCustomLevel));
    ar->Read(&m_gameMode, sizeof(m_gameMode));
    ar->Read(&m_computerPlayerCount, sizeof(m_computerPlayerCount));
    ar->Read(&m_viewBounds, sizeof(m_viewBounds));
    ar->Read(&g_lastNow, sizeof(g_lastNow));
    ar->Read(&g_frameDelta, sizeof(g_frameDelta));
    ar->Read(&g_frameTime, sizeof(g_frameTime));
    ar->Read(&g_frameTicks, sizeof(g_frameTicks));
    ar->Read(&g_period50CountdownMs, sizeof(g_period50CountdownMs));
    ar->Read(&g_period100CountdownMs, sizeof(g_period100CountdownMs));
    ar->Read(&g_period200CountdownMs, sizeof(g_period200CountdownMs));
    ar->Read(&g_period400CountdownMs, sizeof(g_period400CountdownMs));
    ar->Read(&g_period500CountdownMs, sizeof(g_period500CountdownMs));
    ar->Read(&g_traitorMode, sizeof(g_traitorMode));
    ar->Read(&g_gruntCreation, sizeof(g_gruntCreation));
    ar->Read(&g_gruntDestruction, sizeof(g_gruntDestruction));
    ar->Read(&g_gooPuddlez, sizeof(g_gooPuddlez));
    ar->Read(&g_explosionz, sizeof(g_explosionz));
    ar->Read(&m_isEasyMode, sizeof(m_isEasyMode));
    ar->Read(&g_monolithOverlayVisible, sizeof(g_monolithOverlayVisible));
    ar->Read(&g_screenShakeAmplitudeX, sizeof(g_screenShakeAmplitudeX));
    ar->Read(&g_screenShakeAmplitudeY, sizeof(g_screenShakeAmplitudeY));
    ar->Read(&g_screenShakeMinDelayMs, sizeof(g_screenShakeMinDelayMs));
    ar->Read(&g_screenShakeMaxDelayMs, sizeof(g_screenShakeMaxDelayMs));
    ar->Read(&g_warpX, sizeof(g_warpX));
    ar->Read(&g_warpY, sizeof(g_warpY));
    return true;
}

RVA(0x00093be0, 0x107)
b32 CGruntzMgr::IsCustomBattlezLevel(CString path) {
    CFile file;
    char header[sizeof(WwdHeader)];
    if (file.Open(path, CFile::modeRead, NULL)) {
        if (file.GetLength() < sizeof(header)) {
            file.Close();
            return false;
        }
        file.Read(header, sizeof(header));
        file.Close();
        if (strstr(header + offsetof(WwdHeader, m_levelName), "Battlez")) {
            return true;
        }
    }
    return false;
}

// @early-stop
RVA(0x00093d40, 0x473)
unsigned long CGruntzMgr::GetLevelCRC(
    b32 useDirectLevelReference,
    b32 isBattlez,
    b32 isCustom,
    i32 levelId,
    CString levelName
) {
    if (isCustom) {
        WwdHeader header;
        CFile file;
        CString path;
        if (!useDirectLevelReference && !isBattlez) {
            path = "custom\\" + levelName;
        } else {
            path = levelName;
        }
        if (file.Open(path, CFile::modeRead, NULL)) {
            if (file.GetLength() < sizeof(header)) {
                file.Close();
            } else {
                file.Read(&header, sizeof(header));
                file.Close();
                return header.m_checksum;
            }
        }
        return 0;
    }

    if (!useDirectLevelReference) {
        if (isBattlez) {
            WwdHeader header;
            CRezDir* dir = m_resourceArchive->GetDirFromPath("GAME_BATTLEZ");
            if (dir == NULL) {
                return 0;
            }
            CRezItm* item = dir->GetRez(levelName, REZ_TAG_WWD);
            if (item == NULL) {
                return 0;
            }
            u8* data = item->Load();
            if (data == NULL) {
                return 0;
            }
            memcpy(&header, data, sizeof(header));
            item->UnLoad();
            return header.m_checksum;
        } else {
            WwdHeader header;
            CRezDir* dir = m_resourceArchive->GetDirFromPath("GAME_MULTI");
            if (dir == NULL) {
                return 0;
            }
            CRezItm* item = dir->GetRez(levelName, REZ_TAG_WWD);
            if (item == NULL) {
                return 0;
            }
            u8* data = item->Load();
            if (data == NULL) {
                return 0;
            }
            memcpy(&header, data, sizeof(header));
            item->UnLoad();
            return header.m_checksum;
        }
    } else {
        WwdHeader header;
        char name[32];
        sprintf(name, "AREA%i_WORLDZ", IDX(LevelAreaForLevel(levelId)));
        CRezDir* dir = m_resourceArchive->GetDirFromPath(name);
        if (dir == NULL) {
            return 0;
        }
        if (levelId > 36) {
            sprintf(name, "TRAINING%i", levelId % 36);
        } else {
            sprintf(name, "LEVEL%i", levelId);
        }
        CRezItm* item = dir->GetRez(name, REZ_TAG_WWD);
        if (item == NULL) {
            return 0;
        }
        u8* data = item->Load();
        if (data == NULL) {
            return 0;
        }
        memcpy(&header, data, sizeof(header));
        item->UnLoad();
        return header.m_checksum;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000942e0, 0x18)
void BeginLog() {
    g_logFile = fopen("c:\\foo.log", "wb");
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00094310, 0x1d)
void EndLog() {
    if (g_logFile != NULL) {
        fclose(g_logFile);
        g_logFile = NULL;
    }
}

RVA_COMPGEN(0x00094340, 0x17, ??0?$CArray@PAUPLAYLISTINFOSTRUCT@@PAU1@@@QAE@XZ)
