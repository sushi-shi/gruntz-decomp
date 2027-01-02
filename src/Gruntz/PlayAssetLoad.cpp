#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDPalette.h>
#include <DDrawMgr/DDSurface.h>
#include <DinMgr2/DirectInputMgr.h>
#include <DinMgr2/InputMgrPtr.h>
#include <Enums.h>
#include <Font/FontSel.h>
#include <Gruntz/ActionOptions.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Gruntz/BankMgr.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ChatBox.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/DrawDebugStats.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntPaletteTable.h>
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
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/PlayStringId.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/String.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/View.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WwdGameReg.h>
#include <Ints.h>
#include <Logic/UserLogic.h>
#include <MidiMgr/MidiMgr.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap/AniMgr.h>
#include <Wap/CImage.h>
#include <Wap/Dynamic.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/EngStr.h>
#include <Wap32/Object.h>
#include <Wap32/ScreenGeometry.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/PageMgr.h>
#include <Wwd/Plane.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdFlags.h>

#include <ddraw.h>
#include <new>
#include <stdio.h>
#include <string.h>

class CImage;

RVA(0x000db600, 0x8f)
b32 CPlay::LoadLevelTiles(b32 force) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if (!force
        && (static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
               ->HasWithPrefix("ACTION")) {
        return true;
    }

    (static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))->RemoveWithPrefix("ACTION", "");
    (static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))->RemoveWithPrefix("BACK", "");
    g_imagesInSystemMemory = false;

    CRezDir* tiles = (self->m_levelResources)->GetDirFromPath("TILEZ");
    if (!tiles) {
        return false;
    }
    self->m_world->GetImageRegistry()->LoadImageSetsFromTree(tiles, "", "_");
    return true;
}

RVA(0x000db6c0, 0x70)
b32 CPlay::LoadLevelSounds(b32 force) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if (!force && (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))->HasWithPrefix("LEVEL")) {
        return true;
    }

    (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))->RemoveWithPrefix("LEVEL", "_");

    CRezDir* sounds = (self->m_levelResources)->GetDirFromPath("SOUNDZ");
    if (!sounds) {
        return false;
    }
    (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
        ->LoadFromTree(static_cast<CRezDir*>(sounds), "LEVEL", "_");
    return true;
}

RVA(0x000db750, 0x70)
b32 CPlay::LoadLevelAnis(b32 force) {
    if (m_world == NULL) {
        return false;
    }
    if (force == false) {
        if (m_world->m_aniMgr->HasWithPrefix("LEVEL") != false) {
            return true;
        }
    }
    m_world->m_aniMgr->RemoveWithPrefix("LEVEL", "_");
    CRezDir* e = m_levelResources->GetDirFromPath("ANIZ");
    if (e == NULL) {
        return false;
    }
    m_world->m_aniMgr->LoadFromTree(static_cast<CRezDir*>(e), "LEVEL", "_");
    return true;
}

RVA(0x000db7e0, 0x84)
b32 CPlay::LoadLevelImages(b32 force) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if (!force
        && (static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
               ->HasWithPrefix("LEVEL")) {
        return true;
    }

    (static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))->RemoveWithPrefix("LEVEL", "_");
    g_imagesInSystemMemory = false;

    CRezDir* images = (self->m_levelResources)->GetDirFromPath("IMAGEZ");
    if (!images) {
        return false;
    }
    self->m_world->GetImageRegistry()->LoadImageSetsFromTree(images, "LEVEL", "_");
    g_imagesInSystemMemory = false;
    return true;
}

RVA(0x000db8a0, 0x67)
b32 CPlay::LoadGameImages(b32 force) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if ((static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))->HasWithPrefix("GAME")) {
        return true;
    }

    g_imagesInSystemMemory = true;
    CRezDir* images = (self->m_gameResources)->GetDirFromPath("IMAGEZ");
    if (!images) {
        return false;
    }
    self->m_world->GetImageRegistry()->LoadImageSetsFromTree(images, "GAME", "_");
    g_imagesInSystemMemory = false;
    return true;
}

RVA(0x000db930, 0x53)
b32 CPlay::LoadGameSounds(b32 force) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if ((static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))->HasWithPrefix("GAME")) {
        return true;
    }

    CRezDir* sounds = (self->m_gameResources)->GetDirFromPath("SOUNDZ");
    if (!sounds) {
        return false;
    }
    (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
        ->LoadFromTree(static_cast<CRezDir*>(sounds), "GAME", "_");
    return true;
}

RVA(0x000db9b0, 0x53)
b32 CPlay::LoadGameAnis(b32 force) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if (self->m_world->GetAniMgr()->HasWithPrefix("GAME")) {
        return true;
    }

    CRezDir* anims = (self->m_gameResources)->GetDirFromPath("ANIZ");
    if (!anims) {
        return false;
    }
    self->m_world->GetAniMgr()->LoadFromTree(static_cast<CRezDir*>(anims), "GAME", "_");
    return true;
}

RVA(0x000dba30, 0x1ca)
b32 CPlay::LoadMusic(i32) {
    m_mgr->GetMidiMgr()->ClearSequences();

    CRezDir* levelSet = m_levelResources->GetDirFromPath("MIDIZ");
    if (levelSet) {
        CRezItm* e = levelSet->GetRez("AMBIENT0", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "AMBIENT0");
            }
        }
        e = levelSet->GetRez("AMBIENT1", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "AMBIENT1");
            }
        }
        e = levelSet->GetRez("INTRO0", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "INTRO0");
            }
        }
        e = levelSet->GetRez("INTRO1", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "INTRO1");
            }
        }
    }

    CRezDir* gameSet = m_gameResources->GetDirFromPath("MIDIZ");
    if (gameSet) {
        CRezItm* e = gameSet->GetRez("POWERUP", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "POWERUP");
            }
        }
        e = gameSet->GetRez("CURSE", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "CURSE");
            }
        }
        e = gameSet->GetRez("MONOLITH", REZ_TAG_XMI);
        if (e) {
            u8* res = e->Load();
            if (res) {
                m_mgr->GetMidiMgr()->LoadBuffer(res, e->GetSize(), "MONOLITH");
            }
        }
    }
    return true;
}

RVA(0x000dbc80, 0x309)
b32 CPlay::LoadWorld(i32 unused) {
    m_world->GetLevel()->ReleaseChildren();
    if (!m_mgr->m_strWorldFile.IsEmpty()) {
        if (m_mgr->IsBuiltInBattlezLevel() != false) {
            CString key = "BATTLEZ_" + m_mgr->GetExternalWorld();
            CRezItm* node = m_gameResources->GetRezFromPath(key, REZ_TAG_WWD);
            if (node == NULL) {
                return false;
            }
            if (m_world->GetLevel()->LoadFromSource(node) == false) {
                return false;
            }
        } else if (m_mgr->IsBuiltInMultiplayerLevel() != false) {
            CString key = "MULTI_" + m_mgr->GetExternalWorld();
            CRezItm* node = m_gameResources->GetRezFromPath(key, REZ_TAG_WWD);
            if (node == NULL) {
                return false;
            }
            if (m_world->GetLevel()->LoadFromSource(node) == false) {
                return false;
            }
        } else {
            if (m_world->GetLevel()->LoadFromFile(m_mgr->GetExternalWorld()) == false) {
                return false;
            }
        }
    } else {
        CString key;
        i32 sel = m_levelIndex;
        if (g_isSecretLevel != false) {
            sel += QUESTLEVEL_SECRET_OFFSET;
        }
        if (sel > IDX(QUESTLEVEL_AREA_LAST) && sel <= IDX(QUESTLEVEL_TRAINING_LAST)) {
            key.Format("WORLDZ\\TRAINING%i", sel % IDX(QUESTLEVEL_AREA_LAST));
        } else {
            key.Format("WORLDZ\\LEVEL%i", sel);
        }
        CRezItm* node = m_levelResources->GetRezFromPath(key, REZ_TAG_WWD);
        if (node == NULL) {
            return false;
        }
        if (m_world->GetLevel()->LoadFromSource(node) == false) {
            return false;
        }
    }
    m_world->GetLevel()->ResolveFillColors();
    m_world->GetLevel()->AddFlags(IDX(WWD_FLAG_NO_GRAVITY));
    g_backView = m_world->GetLevel()->FindPlaneByName("BACK");
    return true;
}

RVA(0x000dc060, 0x51b)
b32 CPlay::SetSoundDelays() {
    CSound* cue;
    cue = m_world->GetSoundMgr()->GetSound("GAME_PYRAMIDMOVE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GAME_TELEPORTEROPEN");
    if (cue != NULL) {
        cue->m_replayDelayMs = 1000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GAME_TELEPORTERCLOSE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 1000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GAME_TELEPORTERALL");
    if (cue != NULL) {
        cue->m_replayDelayMs = 4000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GAME_BRICKBREAK");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_DEATHBRIDGEMOVE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_WATERBRIDGEMOVE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_ROCKBREAK");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_LAVAGEYSER");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_TRAPDOORCLOSE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_TRAPDOOROPEN");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_CANDLEIGNITE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_CANDLEUP");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_CANDLEDOWN");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_GOLFBALLAIR2");
    if (cue != NULL) {
        cue->m_replayDelayMs = 250;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_GOLFBALLHOLE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 250;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_GOLFBALLSINK");
    if (cue != NULL) {
        cue->m_replayDelayMs = 250;
    }
    cue = m_world->GetSoundMgr()->GetSound("GAME_EXPLOSION1");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_OUTLETHAZARD");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_DEATHZFREEZE1A");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_DEATHZFREEZE2A");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_DEATHZUNFREEZE1A");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_DEATHZUNFREEZE1A");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_RESSURECT");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_DEATHZSQUASH1A");
    if (cue != NULL) {
        cue->m_replayDelayMs = 100;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_CLOUDHAZARDMOVE");
    if (cue != NULL) {
        cue->m_replayDelayMs = 10000;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_CLOUDHAZARDKILL");
    if (cue != NULL) {
        cue->m_replayDelayMs = 3000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_DEATHZ_DEATHZELECTROCUTE1A");
    if (cue != NULL) {
        cue->m_replayDelayMs = 1000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_NERFGUNGRUNT_NERFGUNZGRUNTP1AS1");
    if (cue != NULL) {
        cue->m_replayDelayMs = 1000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_GUNHATGRUNT_GUNHATGRUNTP1AS1");
    if (cue != NULL) {
        cue->m_replayDelayMs = 1000;
    }
    cue = m_world->GetSoundMgr()->GetSound("GRUNTZ_WELDERGRUNT_WELDERZGRUNTP1AS1");
    if (cue != NULL) {
        cue->m_replayDelayMs = 1000;
    }
    cue = m_world->GetSoundMgr()->GetSound("LEVEL_PLANEHAZARDFLY");
    if (cue != NULL) {
        cue->m_replayDelayMs = 5000;
    }
    return true;
}

RVA(0x000dc6d0, 0x2e0)
b32 CPlay::LoadGrunt(
    i32 gruntType,
    b32 loadAssets,
    b32 showLoadingText,
    CMulti* multiplayerSession
) {
    CString resourceGroup("NORMALGRUNT");
    switch (gruntType) {
        case PICKUP_BOMB:
            resourceGroup = "BOMBGRUNT";
            break;
        case PICKUP_BOOMERANG:
            resourceGroup = "BOOMERANGGRUNT";
            break;
        case PICKUP_BRICK:
            resourceGroup = "BRICKGRUNT";
            break;
        case PICKUP_CLUB:
            resourceGroup = "CLUBGRUNT";
            break;
        case PICKUP_GAUNTLETZ:
            resourceGroup = "GAUNTLETZGRUNT";
            break;
        case PICKUP_GLOVEZ:
            resourceGroup = "GLOVEZGRUNT";
            break;
        case PICKUP_GOOBER:
            resourceGroup = "GOOBERGRUNT";
            break;
        case PICKUP_GRAVITYBOOTZ:
            resourceGroup = "GRAVITYBOOTZGRUNT";
            break;
        case PICKUP_GUNHAT:
            resourceGroup = "GUNHATGRUNT";
            break;
        case PICKUP_NERFGUN:
            resourceGroup = "NERFGUNGRUNT";
            break;
        case PICKUP_ROCK:
            resourceGroup = "ROCKGRUNT";
            break;
        case PICKUP_SHIELD:
            resourceGroup = "SHIELDGRUNT";
            break;
        case PICKUP_SHOVEL:
            resourceGroup = "SHOVELGRUNT";
            break;
        case PICKUP_SPRING:
            resourceGroup = "SPRINGGRUNT";
            break;
        case PICKUP_SPY:
            resourceGroup = "SPYGRUNT";
            break;
        case PICKUP_SWORD:
            resourceGroup = "SWORDGRUNT";
            break;
        case PICKUP_TIMEBOMB:
            resourceGroup = "TIMEBOMBGRUNT";
            break;
        case PICKUP_TOOB:
            resourceGroup = "TOOBGRUNT";
            if (LoadGrunt(resourceGroup, loadAssets, showLoadingText, multiplayerSession)
                == false) {
                return false;
            }
            resourceGroup = "TOOBWATERGRUNT";
            return LoadGrunt(resourceGroup, loadAssets, showLoadingText, multiplayerSession);
        case PICKUP_WAND:
            resourceGroup = "WANDGRUNT";
            break;
        case PICKUP_WARPSTONE:
            resourceGroup = "WARPSTONEGRUNT";
            break;
        case PICKUP_WELDER:
            resourceGroup = "WELDERGRUNT";
            break;
        case PICKUP_WINGZ:
            resourceGroup = "WINGZGRUNT";
            break;
        case PICKUP_BABYWALKER:
            resourceGroup = "BABYWALKERGRUNT";
            break;
        case PICKUP_BEACHBALL:
            resourceGroup = "BEACHBALLGRUNT";
            break;
        case PICKUP_BIGWHEEL:
            resourceGroup = "BIGWHEELGRUNT";
            break;
        case PICKUP_GOKART:
            resourceGroup = "GOKARTGRUNT";
            break;
        case PICKUP_JACKINTHEBOX:
            resourceGroup = "JACKINTHEBOXGRUNT";
            break;
        case PICKUP_JUMPROPE:
            resourceGroup = "JUMPROPEGRUNT";
            break;
        case PICKUP_POGOSTICK:
            resourceGroup = "POGOSTICKGRUNT";
            break;
        case PICKUP_SCROLL:
            resourceGroup = "SCROLLGRUNT";
            break;
        case PICKUP_SQUEAKTOY:
            resourceGroup = "SQUEAKTOYGRUNT";
            break;
        case PICKUP_YOYO:
            resourceGroup = "YOYOGRUNT";
            break;
        case PICKUP_CONVERSION:
            resourceGroup = "HAREKRISHNAGRUNT";
            break;
        case PICKUP_DEATHTOUCH:
            resourceGroup = "REAPERGRUNT";
            break;
    }
    return LoadGrunt(resourceGroup, loadAssets, showLoadingText, multiplayerSession);
}

RVA(0x000dca70, 0x4a4)
b32 CPlay::LoadGrunt(
    CString& resourceGroup,
    b32 loadAssets,
    b32 showLoadingText,
    CMulti* multiplayerSession
) {
    b32 result;
    if (loadAssets != false) {
        if (m_world->GetImageRegistry()->HasWithPrefix("GRUNTZ_" + resourceGroup) == false) {
            g_pGruntzMgr->GetVoiceMgr()->StopAll();
            (static_cast<CGruntMgr*>(g_pGruntzMgr->GetGruntMgr()))->RestartLoopingSounds();
            if (showLoadingText != false) {
                CString cs;
                cs.LoadString(IDS_LOADING);
                RECT r = g_pGruntzMgr->World()->GetLevel()->GetViewportRect();
                RECT r2;
                CopyRect(&r2, &r);
                DrawTextToFrontSurface(
                    g_pGruntzMgr->World(),
                    &cs,
                    &r2,
                    IDX(FONTSEL_LARGE),
                    true,
                    255,
                    255,
                    0,
                    true
                );
            }
            g_imagesInSystemMemory = true;
            CRezDir* tree = m_gruntResources->GetDirFromPath("IMAGEZ_" + resourceGroup);
            if (tree == NULL) {
                result = false;
                goto done;
            }
            m_world->GetImageRegistry()
                ->LoadImageSetsFromTree(tree, "GRUNTZ_" + resourceGroup, "_");
            g_imagesInSystemMemory = false;
            if (multiplayerSession != NULL) {
                multiplayerSession->SendKeepAliveMessage();
            }
        }
        if (m_world->GetSoundMgr()->HasWithPrefix("GRUNTZ_" + resourceGroup) == false) {
            CRezDir* tree = m_gruntResources->GetDirFromPath("SOUNDZ_" + resourceGroup);
            if (tree != NULL) {

                m_world->GetSoundMgr()
                    ->LoadFromTree(static_cast<CRezDir*>(tree), "GRUNTZ_" + resourceGroup, "_");
            }
        }
        if (m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_" + resourceGroup) == false) {
            CRezDir* tree = m_gruntResources->GetDirFromPath("ANIZ_" + resourceGroup);
            if (tree == NULL) {
                result = false;
                goto done;
            }
            m_world->GetAniMgr()
                ->LoadFromTree(static_cast<CRezDir*>(tree), "GRUNTZ_" + resourceGroup, "_");
        }
        result = true;
        goto done;
    }

    if (m_world->GetImageRegistry()->HasWithPrefix("GRUNTZ_" + resourceGroup)) {
        m_world->GetImageRegistry()->RemoveWithPrefix("GRUNTZ_" + resourceGroup, "_");
        if (multiplayerSession != NULL) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (m_world->GetSoundMgr()->HasWithPrefix("GRUNTZ_" + resourceGroup)) {
        m_world->GetSoundMgr()->RemoveWithPrefix("GRUNTZ_" + resourceGroup, "_");
    }
    if (m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_" + resourceGroup)) {
        m_world->GetAniMgr()->RemoveWithPrefix("GRUNTZ_" + resourceGroup, "_");
    }
    result = true;
done:
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000dd050, 0x24b)
b32 CPlay::LoadGruntz(CMulti* multiplayerSession) {
    CString s;
    s = "NORMALGRUNT";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    s = "DEATHZ";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    s = "ENTRANCEZ";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    s = "EXITZ";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    s = "GRUNTPUDDLE";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    s = "PICKUPS";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    s = "BOMBGRUNT";
    if (!LoadGrunt(s, true, false, multiplayerSession)) {
        return false;
    }
    return true;
}

RVA(0x000dd340, 0x189)
b32 CPlay::UnloadGruntz(CMulti* multiplayerSession) {
    for (i32 id = IDX(PICKUP_BOOMERANG); id <= IDX(PICKUP_TOYZ_LAST); id++) {
        if (!LoadGrunt(static_cast<PickupType>(id), false, false, NULL)) {
            return false;
        }
    }
    if (!LoadGrunt(PICKUP_CONVERSION, false, false, multiplayerSession)) {
        return false;
    }
    if (!LoadGrunt(PICKUP_DEATHTOUCH, false, false, multiplayerSession)) {
        return false;
    }
    CString s("WARLORDZ_NAPOLEAN");
    if (!LoadGrunt(s, false, false, multiplayerSession)) {
        return false;
    }
    s = "WARLORDZ_VIKING";
    if (!LoadGrunt(s, false, false, multiplayerSession)) {
        return false;
    }
    s = "WARLORDZ_PATTON";
    if (!LoadGrunt(s, false, false, multiplayerSession)) {
        return false;
    }
    return true;
}

RVA(0x000dd540, 0x241)
b32 CPlay::LoadGruntzImages(CMulti* multiplayerSession) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    g_imagesInSystemMemory = true;
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_NORMALGRUNT")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_NORMALGRUNT");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_NORMALGRUNT", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_DEATHZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_DEATHZ");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_DEATHZ", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_ENTRANCEZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_ENTRANCEZ");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_ENTRANCEZ", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_EXITZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_EXITZ");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_EXITZ", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_GRUNTPUDDLE")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_GRUNTPUDDLE");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_GRUNTPUDDLE", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_PICKUPS")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_PICKUPS");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_PICKUPS", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CImageSetMgr*>(self->m_world->GetImageRegistry()))
             ->HasWithPrefix("GRUNTZ_BOMBGRUNT")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("IMAGEZ_BOMBGRUNT");
        if (!s) {
            return false;
        }
        self->m_world->GetImageRegistry()->LoadImageSetsFromTree(s, "GRUNTZ_BOMBGRUNT", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    g_imagesInSystemMemory = false;
    return true;
}

RVA(0x000dd830, 0x1e3)
b32 CPlay::LoadGruntzSounds(CMulti* multiplayerSession) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }

    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
             ->HasWithPrefix("GRUNTZ_NORMALGRUNT")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_NORMALGRUNT");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_NORMALGRUNT", "_");
        }
    }
    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))->HasWithPrefix("GRUNTZ_DEATHZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_DEATHZ");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_DEATHZ", "_");
        }
    }
    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
             ->HasWithPrefix("GRUNTZ_ENTRANCEZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_ENTRANCEZ");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_ENTRANCEZ", "_");
        }
    }
    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))->HasWithPrefix("GRUNTZ_EXITZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_EXITZ");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_EXITZ", "_");
        }
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
             ->HasWithPrefix("GRUNTZ_GRUNTPUDDLE")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_GRUNTPUDDLE");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_GRUNTPUDDLE", "_");
        }
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))->HasWithPrefix("GRUNTZ_PICKUPS")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_PICKUPS");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_PICKUPS", "_");
        }
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!(static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
             ->HasWithPrefix("GRUNTZ_BOMBGRUNT")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("SOUNDZ_BOMBGRUNT");
        if (s) {
            (static_cast<CSoundMgr*>(self->m_world->GetSoundMgr()))
                ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_BOMBGRUNT", "_");
        }
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    return true;
}

RVA(0x000ddaa0, 0x228)
b32 CPlay::LoadGruntzAnis(CMulti* multiplayerSession) {
    CPlay* self = this;
    if (!self->m_world) {
        return false;
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_NORMALGRUNT")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_NORMALGRUNT");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()
            ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_NORMALGRUNT", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_DEATHZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_DEATHZ");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_DEATHZ", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_ENTRANCEZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_ENTRANCEZ");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_ENTRANCEZ", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_EXITZ")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_EXITZ");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_EXITZ", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_GRUNTPUDDLE")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_GRUNTPUDDLE");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()
            ->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_GRUNTPUDDLE", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_PICKUPS")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_PICKUPS");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_PICKUPS", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    if (!self->m_world->GetAniMgr()->HasWithPrefix("GRUNTZ_BOMBGRUNT")) {
        CRezDir* s = (self->m_gruntResources)->GetDirFromPath("ANIZ_BOMBGRUNT");
        if (!s) {
            return false;
        }
        self->m_world->GetAniMgr()->LoadFromTree(static_cast<CRezDir*>(s), "GRUNTZ_BOMBGRUNT", "_");
        if (multiplayerSession) {
            multiplayerSession->SendKeepAliveMessage();
        }
    }
    return true;
}
