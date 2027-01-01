#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzMgrCmd.h>

#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/GameMode.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GameText.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzCommandMacros.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MovieEntryId.h>
#include <Gruntz/Multi.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/StartUpPrompt.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/VideoConfig.h>
#include <Gruntz/Warlord.h>
#include <Gruntz/WorldSoundSet.h>
#include <Ints.h>
#include <MidiMgr/MidiMgr.h>
#include <Utils/MapTyped.h>
#include <Wwd/WwdGameObjectFamily.h>

#include <string.h>

RVA(0x000862f0, 0x4369)
b32 CGruntzMgr::HandleCommand(i32 notifyCode, GruntzCommandId nID, i32 lParam) {
    switch (nID) {
        case CMD_NEW_GAME:
        case CMD_NEW_GAME_ALT:
            m_gameMode = GAMEMODE_QUESTZ;
            if (!LoadLevel(1, false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1054);
            }
            return true;
        case CMD_LOAD_WORLD:
            m_gameMode = GAMEMODE_QUESTZ;
            m_strWorldFile.Empty();
            if (!LoadLevel(lParam, false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1055);
            }
            return true;
        case CMD_CONTINUE_AT_MAX_LEVEL:
            m_gameMode = GAMEMODE_QUESTZ;
            m_strWorldFile.Empty();
            if (!LoadLevel(IDX(m_saveGame->m_progress.m_maxLevel), false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1055);
            }
            return true;
        case CMD_START_BATTLEZ_GAME:
            m_gameMode = GAMEMODE_BATTLEZ;
            if (!LoadLevel(1, false, 1)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1056);
            }
            return true;
        case CMD_OPEN_BATTLEZ_SETUP:
            OpenBattlezSetup();
            // fall through
        default:
            if (m_curState->GetStateId() == GAMESTATE_PLAY) {
                switch (static_cast<GruntzCommandId>(LOWORD(IDX(nID)))) {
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
                        g_profileTextLine1.Empty();
                        g_profileTextLine2.Empty();
                        PLAY_CUE("GAME_MINORCHEAT");
                        break;
                    case CHEAT_BRICK_TEXT_ALT_DISPLAY:
                        g_debugDisplayFlags ^= DEBUG_DISPLAY_TIMING_ALTERNATE;
                        g_debugDisplayFlags &= ~DEBUG_DISPLAY_TIMING;
                        g_profileTextLine1.Empty();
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
                        CPlay* play = PickPlayOrPausedState();
                        if (play && ToggleMonolithOverlay()) {
                            PLAY_CUE("GAME_MONOLITH");
                            AppendChatMessage("Monolith Rulez...");
                            if (IsMusicEnabled()) {
                                if (g_monolithOverlayVisible) {
                                    m_midi->PlaySequence("MONOLITH", true);
                                } else {
                                    char sequenceName[128];
                                    wsprintfA(sequenceName, "AMBIENT%d", play->GetMusicVariant());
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
                        if (!PickPlayOrPausedState()) {
                            return false;
                        }
                        m_triggerMgr->StartPlayerDefeatSequence(IDX(PLAYER_SLOT_ALL));
                        i32 warlordId = g_gameReg->GetPlayer(0).GetWarlordObjectId();
                        if (warlordId) {
                            CGameObject* object = NULL;
                            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(
                                    warlordId,
                                    object
                                )
                                && object) {
                                CWarlord* warlord =
                                    static_cast<CWarlord*>(object->GetLogicRecord()->UserLogic());
                                if (warlord) {
                                    warlord->ResolveDeathAnimation();
                                }
                            }
                        }
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Global thermal nuclear war!");
                        return true;
                    }
                    case CHEAT_KILL_TIMER: {
                        CPlay* play = PickPlayOrPausedState();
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
                        if (!PickPlayOrPausedState()) {
                            return false;
                        }
                        m_triggerMgr->SetRandomGruntColors(-1, true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("How about a little color in your Gruntz?");
                        return true;
                    case CHEAT_REGION_MONITOR: {
                        CPlay* play = PickPlayOrPausedState();
                        if (!play) {
                            return false;
                        }
                        play->SetMonitorCurse(true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("Whoah... you should get this monitor fixed.");
                        return true;
                    }
                    case CHEAT_REGION_DARK: {
                        CPlay* play = PickPlayOrPausedState();
                        if (!play) {
                            return false;
                        }
                        play->SetDarknessCurse(true);
                        PLAY_CUE("GAME_MAJORCHEAT");
                        AppendChatMessage("Is is dark in here?");
                        return true;
                    }
                    case CHEAT_REGION_WINDOW: {
                        CPlay* play = PickPlayOrPausedState();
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
                            SoundCue* cue = static_cast<SoundCue*>(
                                m_world->SoundRegistry()->Lookup("GAME_WAWA")
                            );
                            if (cue) {
                                cue->PlayIfElapsed(VOLUME_PCT_MAX, 0, 0, false);
                            }
                        }
                        AppendChatMessage("WA WA WA WA WA WA!");
                        return true;
                    case CHEAT_KEVIN_LAMBERT:
                    case CHEAT_KEVIN_LAMBERT_ALT:
                    case CHEAT_KEVIN_LAMBERT_ALT2: {
                        CPlay* play = PickPlayOrPausedState();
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
                        CPlay* play = PickPlayOrPausedState();
                        if (!play) {
                            return false;
                        }
                        if (!play->m_statusBar) {
                            return false;
                        }
                        play->m_statusBar->AdvanceGruntWell(GRUNT_WELL_FULL);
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
                            m_saveGame->SetCurLevel(QUESTLEVEL_CAMPAIGN_LAST);
                            m_saveGame->SetMagic();
                        }
                        AppendChatMessage(
                            "They should call you Cheat Cheatelson from "
                            "Cheatstown Virginia who lives at 1105 Cheat Circle "
                            "just behind the CheatMart superstore."
                        );
                        return true;
                    case CHEAT_PSYCHE:
                        RunModalDialog("PSYCHE", PsycheDialogProc, false);
                        return true;
                    case CHEAT_CLEAR_CHEATS:
                        PLAY_CUE("GAME_MAJORCHEAT");
                        m_cheatMgr->m_cheatsUsed = false;
                        AppendChatMessage("Cheatz cleared");
                        return true;
                    case CHEAT_WARP_TROPICZ:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to Trouble in the Tropicz activated!");
                        m_saveGame->SetCurLevel(QUESTLEVEL_AREA2_STAGE4);
                        return true;
                    case CHEAT_WARP_SWEETZ:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to High on Sweetz activated!");
                        m_saveGame->SetCurLevel(QUESTLEVEL_AREA3_STAGE4);
                        return true;
                    case CHEAT_WARP_ROLLERZ:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to High Rollerz activated!");
                        m_saveGame->SetCurLevel(QUESTLEVEL_AREA4_STAGE4);
                        return true;
                    case CHEAT_WARP_HONEY_SHRUNK:
                        PLAY_CUE("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to Honey, I Shrunk the Gruntz activated!");
                        m_saveGame->SetCurLevel(QUESTLEVEL_AREA5_STAGE4);
                        return true;
                    case CHEAT_WARP_MINIATURE_MASTERZ:
                        m_world->SoundRegistry()->PlayCue("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to The Miniature Masterz activated!");
                        m_saveGame->SetCurLevel(QUESTLEVEL_AREA6_STAGE4);
                        return true;
                    case CHEAT_WARP_GRUNTZ_IN_SPACE:
                        m_world->SoundRegistry()->PlayCue("GAME_MINORCHEAT");
                        AppendChatMessage("Warp to Gruntz in Space activated!");
                        m_saveGame->SetCurLevel(QUESTLEVEL_AREA7_STAGE4);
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
                if (!LoadLevel(slot->m_levelId, false, 1)) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1057);
                }
                if (!RestoreGameFromFile(this, slot->m_savePath)) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1125);
                }
                ApplySavedVideoMode();
                m_loadingSaveGame = false;
            }
            return true;
        }
        case CMD_NO_OP80_8:
            return true;
        case CMD_MULTI_LOAD_LEVEL:
            if (m_curState && m_curState->GetStateId() == GAMESTATE_MULTI) {
                static_cast<CMulti*>(m_curState)->LoadAndSynchronizeLevel(lParam);
            }
            return true;
        case CMD_LOAD_GAME_DIALOG:
            if (m_curState->GetStateId() == GAMESTATE_PLAY
                || m_curState->GetStateId() == GAMESTATE_MENU) {
                if (!g_cdPromptResult) {
                    RunLoadGameDialog();
                }
            }
            return true;
        case CMD_QUICK_SAVE_PROMPT:
            if (m_curState->GetStateId() == GAMESTATE_PLAY) {
                CPlay* play = PickPlayOrPausedState();
                if (play->CanQuickSave()) {
                    RunSaveGameDialog();
                }
            }
            return true;
        case CMD_QUICK_SAVE:
            if (m_curState->GetStateId() == GAMESTATE_PLAY) {
                CPlay* play = PickPlayOrPausedState();
                if (play->CanQuickSave()) {
                    Quicksave();
                }
            }
            return true;
        case CMD_QUICK_LOAD:
            if (m_curState->GetStateId() == GAMESTATE_PLAY
                || m_curState->GetStateId() == GAMESTATE_MENU) {
                if (!g_cdPromptResult) {
                    Quickload();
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
            if (m_curState->GetStateId() == GAMESTATE_MENU
                || m_curState->GetStateId() == GAMESTATE_ATTRACT) {
                while (ShowCursor(true) < 0) {
                }
                LaunchWebBrowser("http://www.gruntzgoo.com/");
            }
            return true;
        case CMD_MULTI_JOIN:
            m_gameMode = GAMEMODE_MULTIPLAYER;
            g_hostServicesMode = false;
            if (!TransitionState(GAMESTATE_MULTI, 1, false, 0)
                && !TransitionState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1060);
            }
            return true;
        case CMD_MULTI_HOST:
            m_gameMode = GAMEMODE_MULTIPLAYER;
            g_hostServicesMode = true;
            if (!TransitionState(GAMESTATE_MULTI, 1, false, 0)
                && !TransitionState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1061);
            }
            return true;
        case CMD_MAIN_MENU:
            if (!TransitionState(GAMESTATE_MENU, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1062);
            }
            return true;
        case CMD_SHOW_CREDITS:
            if (!TransitionState(GAMESTATE_CREDITS_OVER_CURRENT, 1, true, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1063);
            }
            return true;
        case CMD_SHOW_BOOTY:
            if (!TransitionState(GAMESTATE_BOOTY_OVER_CURRENT, 1, true, lParam)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1064);
            }
            return true;
        case CMD_NEXT_STATE:
            if (!SwitchToNextState()) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1065);
            }
            return true;
        case CMD_SHOW_HELP:
            if (!TransitionState(GAMESTATE_CREDITS, 1, false, 0)
                && !TransitionState(GAMESTATE_MENU, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1066);
            }
            return true;
        case CMD_ATTRACT:
            if (!TransitionState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1067);
            }
            return true;
        case CMD_RETURN_TO_ATTRACT:
            if (!TransitionState(GAMESTATE_ATTRACT, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1068);
            } else {
                PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
            }
            return true;
        case CMD_SHOW_STATE0:
            if (!TransitionState(GAMESTATE_SPLASH, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1069);
            }
            return true;
        case CMD_SHOW_STATE07:
            if (!TransitionState(GAMESTATE_DEMO, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1070);
            }
            return true;
        case CMD_PAUSE_TOGGLE: {
            if (m_curState->GetStateId() == GAMESTATE_PLAY
                || m_curState->GetStateId() == GAMESTATE_MULTI) {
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
            if (m_curState->GetStateId() == GAMESTATE_PLAY
                || m_curState->GetStateId() == GAMESTATE_MULTI) {
                FinishLevel(ToggleFrameGate(), false);
            }
            return true;
        }
        case CMD_PRESENT_WORLD:
            if (CheckPlayState()) {
                if (!static_cast<CPlay*>(m_curState)->DrawWorldPresent()) {
                    ReportError(IDX(IDS_SET_GAME_STATE), 1071);
                }
            }
            return true;
        case CMD_LOBBY_RESET:
            m_lobbyProbed = false;
            PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, 0x8025, 0);
            return true;
        case CMD_EXIT_TO_ATTRACT:
            if (CheckPlayState()) {
                if (!m_curState->CompleteLevel()) {
                    if (!TransitionState(GAMESTATE_ATTRACT, 1, false, 0)) {
                        ReportError(IDX(IDS_SET_GAME_STATE), 1072);
                    } else {
                        PostMessageA(m_gameWnd->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
                    }
                }
            }
            return true;
        case CMD_CAPTURE_WORLD:
            if (!g_cdPromptResult) {
                CaptureWorldFile();
            }
            return true;
        case CMD_NEXT_LEVEL:
            if (!GoToNextLevel()) {
                ReportError(IDX(IDS_CHANGE_LEVEL), 1073);
            }
            return true;
        case CMD_PREV_LEVEL:
            if (m_curState->GetStateId() == GAMESTATE_PLAY
                || m_curState->GetStateId() == GAMESTATE_MULTI) {
                GoToPrevLevel();
                return true;
            }
            // fall through
        case CMD_RETURN_TO_MENU:
            m_curState->m_returningToMenu = true;
            if (!TransitionState(GAMESTATE_MENU, 1, false, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1074);
            }
            return true;
        case CMD_QUIT:
            DelayedQuit();
            return true;
        case CMD_SHOW_BOOTY_STATE: {
            if (m_curState->GetStateId() == GAMESTATE_HELP
                || m_curState->GetStateId() == GAMESTATE_BOOTY_OVER_CURRENT
                || m_curState->GetStateId() == GAMESTATE_RESERVED_0F
                || m_curState->GetStateId() == GAMESTATE_SPLASH
                || m_curState->GetStateId() == GAMESTATE_CREDITS
                || m_curState->GetStateId() == GAMESTATE_BOOTY
                || m_curState->GetStateId() == GAMESTATE_MULTIBOOTY
                || m_curState->GetStateId() == GAMESTATE_MULTI) {
                return true;
            }
            if (!TransitionState(GAMESTATE_HELP, 1, true, 0)) {
                ReportError(IDX(IDS_SET_GAME_STATE), 1075);
            }
            return true;
        }
        case CMD_CONFIG_SETTINGS: {
            GameStateId state = m_curState->GetStateId();
            CMenuState* menu;
            if (state == GAMESTATE_MENU) {
                menu = static_cast<CMenuState*>(m_curState);
                static_cast<CMenuState*>(m_curState)->StopMusicChain();
            } else {
                menu = NULL;
            }
            RunModalDialog("CONFIG_SETTINGS", GameOptionsDlgProc, false);
            if (menu) {
                menu->StartMusic();
            }
            return true;
        }
        case CMD_TOGGLE_MUSIC: {
            if (!GetFrameGate()) {
                m_musicEnabled ^= 1;
                b32 enabled = IsMusicEnabled();
                if (CheckPlayState() || m_curState->GetStateId() == GAMESTATE_CREDITS_OVER_CURRENT
                    || m_curState->GetStateId() == GAMESTATE_MENU) {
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
            b32 soundEnabled = IsSoundEnabled();
            if (soundEnabled != false) {
                m_worldSounds->Resume();
            } else {
                m_worldSounds->Stop();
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
                TryNextResolution();
            }
            return true;
        case CMD_PREVIOUS_RESOLUTION:
            if (IsInPlayState()) {
                TryPreviousResolution();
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
            if (PickPlayOrPausedState()) {
                m_strWorldFile = m_strWorldFile;
                if (!LoadLevel(m_curState->m_levelIndex, false, 1)) {
                    ReportError(IDX(IDS_CHANGE_LEVEL), 1076);
                }
            }
            return true;
        }
    }
    return false;
}
