#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/InGameIcon.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InGameText.h>
#include <Gruntz/LogicFnTable.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/ToyPeek.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/WapSerializationInline.h>
#include <Gruntz/WarpStoneFragment.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/LogicRecordEvent.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <string.h>

GZ_ENUM_CONST_BEGIN(ToyPeekConstants)
    TOY_PEEK_RISE_PX = 24,
    TOY_PEEK_DURATION_MS = 5000
GZ_ENUM_CONST_END(ToyPeekConstants)

RVA(0x00095750, 0xf4)
i32 DispatchInGameIconLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CInGameIcon)
}

RVA(0x00095890, 0xf1)
i32 DispatchInGameTextLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CInGameText)
}

RVA(0x000959d0, 0xf1)
i32 DispatchToyPeekLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CToyPeek)
}

// @early-stop
RVA(0x00095b10, 0x15f0)
CInGameIcon::CInGameIcon(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SNAP_OBJECT_TO_TILE_CENTER_COPY(m_object, snapX, snapY)
    m_object->SetSortKey(SORTKEY_INGAME_INFO);

    SET_ANIMATION_ACT("A");
    SwitchAnimationByName("GAME_CYCLE100", false);

    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SetPickupSoundCue(NULL);

    m_glitterSprite = NULL;
    m_colorCycleTimer.Clear();

    InGameIconGlitter glitter = ICON_GLITTER_NONE;
    CImageSet* imageSet = m_wwdObject->GetImageSet();
    if (imageSet != NULL) {
        CString name;
        name = imageSet->GetName();

        if (name.Compare("GAME_INGAMEICONZ_TOOLZ_BOMBZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BOMB));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_BOOMERANGZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BOOMERANG));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_BRICKZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BRICK));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_CLUBZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_CLUB));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_GAUNTLETZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GAUNTLETZ));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_GLOVEZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GLOVEZ));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_GOOBERZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GOOBER));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_GRAVITYBOOTZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GRAVITYBOOTZ));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_GUNHATZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GUNHAT));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_NERFGUNZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_NERFGUN));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_ROCKZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_ROCK));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_SHIELDZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SHIELD));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_SHOVELZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SHOVEL));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_SPRINGZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SPRING));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_SPYZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SPY));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_SWORDZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SWORD));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_TIMEBOMBZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_TIMEBOMB));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_TOOBZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_TOOB));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WANDZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WAND));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ1") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WARPSTONE));
            m_object->SetHealth(IDX(WARPSTONE_FRAGMENT_FIRST));
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            play->m_anchors[0].m_x = m_object->m_screenX;
            play->m_anchors[0].m_y = m_object->m_screenY;
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ2") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WARPSTONE));
            m_object->SetHealth(IDX(WARPSTONE_FRAGMENT_SECOND));
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            play->m_anchors[1].m_x = m_object->m_screenX;
            play->m_anchors[1].m_y = m_object->m_screenY;
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ3") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WARPSTONE));
            m_object->SetHealth(IDX(WARPSTONE_FRAGMENT_THIRD));
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            play->m_anchors[2].m_x = m_object->m_screenX;
            play->m_anchors[2].m_y = m_object->m_screenY;
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ4") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WARPSTONE));
            m_object->SetHealth(IDX(WARPSTONE_FRAGMENT_FOURTH));
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            play->m_anchors[3].m_x = m_object->m_screenX;
            play->m_anchors[3].m_y = m_object->m_screenY;
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WELDERZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WELDER));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOOLZ_WINGZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_WINGZ));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_BABYWALKERZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BABYWALKER));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_BEACHBALLZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BEACHBALL));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_BIGWHEELZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BIGWHEEL));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_GOKARTZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GOKART));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_JACKINTHEBOXZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_JACKINTHEBOX));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_JUMPROPEZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_JUMPROPE));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_POGOSTICKZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_POGOSTICK));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_SCROLLZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SCROLL));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_SQUEAKTOYZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SQUEAKTOY));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_TOYZ_YOYOZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_YOYO));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_MEGAPHONEZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_MEGAPHONE));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_HEALTH1") == 0) {
            m_object->SetSmarts(IDX(PICKUP_HEALTH1));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_HEALTH2") == 0) {
            m_object->SetSmarts(IDX(PICKUP_HEALTH2));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_HEALTH3") == 0) {
            m_object->SetSmarts(IDX(PICKUP_HEALTH3));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_CONVERSION") == 0) {
            m_object->SetSmarts(IDX(PICKUP_CONVERSION));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_DEATHTOUCH") == 0) {
            m_object->SetSmarts(IDX(PICKUP_DEATHTOUCH));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_GHOST") == 0) {
            m_object->SetSmarts(IDX(PICKUP_GHOST));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_INVULNERABILITY") == 0) {
            m_object->SetSmarts(IDX(PICKUP_INVULNERABILITY));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_REACTIVEARMOR") == 0) {
            m_object->SetSmarts(IDX(PICKUP_REACTIVEARMOR));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_ROIDZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_ROIDZ));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_SUPERSPEED") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SUPERSPEED));
            SetPickupSoundCue("GAME_POWERUP");
            glitter = ICON_GLITTER_POWERUP_RED;
        } else if (name.Compare("GAME_INGAMEICONZ_SECRETW") == 0) {
            if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return;
            }
            m_object->SetSmarts(IDX(PICKUP_W));
            SetPickupSoundCue("GAME_POWERUP");
        } else if (name.Compare("GAME_INGAMEICONZ_SECRETA") == 0) {
            if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return;
            }
            m_object->SetSmarts(IDX(PICKUP_A));
            SetPickupSoundCue("GAME_POWERUP");
        } else if (name.Compare("GAME_INGAMEICONZ_SECRETR") == 0) {
            if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return;
            }
            m_object->SetSmarts(IDX(PICKUP_R));
            SetPickupSoundCue("GAME_POWERUP");
        } else if (name.Compare("GAME_INGAMEICONZ_SECRETP") == 0) {
            if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return;
            }
            m_object->SetSmarts(IDX(PICKUP_P));
            SetPickupSoundCue("GAME_POWERUP");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_STOPWATCH") == 0) {
            m_object->SetSmarts(IDX(PICKUP_STOPWATCH));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_COIN") == 0) {
            m_object->SetSmarts(IDX(PICKUP_COIN));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_TOYBOX") == 0) {
            m_object->SetSmarts(IDX(PICKUP_TOYBOX));
            SetPickupSoundCue("GAME_TREASURE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_MINICAM") == 0) {
            m_object->SetSmarts(IDX(PICKUP_MINICAM));
            glitter = ICON_GLITTER_CURSE_GREEN;
            SetPickupSoundCue("GAME_CURSE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_SCREENSHAKE") == 0) {
            m_object->SetSmarts(IDX(PICKUP_SCREENSHAKE));
            glitter = ICON_GLITTER_CURSE_GREEN;
            SetPickupSoundCue("GAME_CURSE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_RANDOMCOLORZ") == 0) {
            m_object->SetSmarts(IDX(PICKUP_RANDOMCOLORZ));
            glitter = ICON_GLITTER_CURSE_GREEN;
            SetPickupSoundCue("GAME_CURSE");
        } else if (name.Compare("GAME_INGAMEICONZ_POWERUPZ_BLACKSCREEN") == 0) {
            m_object->SetSmarts(IDX(PICKUP_BLACKSCREEN));
            glitter = ICON_GLITTER_CURSE_GREEN;
            SetPickupSoundCue("GAME_CURSE");
        }
    }

    if (GetPickupType() == PICKUP_WARPSTONE && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        CString levelTag;
        levelTag.Format("Level%i", play->m_levelIndex);
        CString imageSetName;
        i32 fragment = g_buteMgr.GetInt("WarpStone", levelTag);
        imageSetName.Format("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ%i", fragment);
        m_object->SetImageSetByName(imageSetName);
        m_object->SetHealth(fragment);
    }

    if (glitter != ICON_GLITTER_NONE) {
        m_glitterSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            m_object->m_screenX,
            m_object->m_screenY,
            SORTKEY_INGAME_INFO_FX,
            "SimpleAnimation",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (glitter == ICON_GLITTER_POWERUP_RED) {
            m_glitterSprite->SetImageSetByName("GAME_GLITTERRED");
        }
        if (glitter == ICON_GLITTER_CURSE_GREEN) {
            m_glitterSprite->SetImageSetByName("GAME_GLITTERGREEN");
        }
        m_glitterSprite->SetAnimationByName("GAME_CYCLE100", false);
    }

    if (ApplyPickupPalette() == false) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return;
    }

    g_gameReg->m_tileGrid->SetObjectIdAt(
        m_object->m_screenX >> TILE_SHIFT_PX,
        m_object->m_screenY >> TILE_SHIFT_PX,
        m_object->GetObjectId()
    );
    m_object->Show();
}

RVA(0x00097680, 0x110)
b32 CInGameIcon::ApplyPickupPalette() {
    PickupType pickupType = GetPickupType();
    CShadeTable* palette;
    if (pickupType == PICKUP_TOYBOX) {
        i32 playerIndex = GetPlayerIndex();
        PickupType toyType = GetToyType();
        if (toyType < PICKUP_TOYZ_FIRST || toyType > PICKUP_TOYZ_LAST) {
            return false;
        }
        i32 colorIndex = IDX(g_gameReg->GetPlayer(playerIndex).GetColor());
        if (colorIndex < 0 || colorIndex >= TINT_COUNT) {
            colorIndex = IDX(TINT_ORANGE);
        }
        palette = g_gameReg->GruntPalettes()->GetShadeTable(colorIndex, false);
        if (palette == NULL) {
            palette = g_gameReg->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
        }
    } else if (pickupType == PICKUP_SCROLL || pickupType == PICKUP_WAND) {
        i32 colorIndex;
        switch (static_cast<SpellId>(m_object->GetFaceDirection())) {
            case SPELL_FREEZE:
                colorIndex = IDX(TINT_WHITE);
                break;
            case SPELL_HEALTH:
                colorIndex = IDX(TINT_GREEN);
                break;
            case SPELL_RESURRECTION:
                colorIndex = IDX(TINT_ORANGE);
                break;
            case SPELL_RANDOM_TOYZ:
                colorIndex = IDX(TINT_PINK);
                break;
            case SPELL_TELEPORT:
                colorIndex = IDX(TINT_BLUE);
                break;
            case SPELL_ROLLING_BALLZ:
                colorIndex = IDX(TINT_RED);
                break;
            default:
                colorIndex = IDX(TINT_BLACK);
                break;
        }
        palette = g_gameReg->GruntPalettes()->GetShadeTable(colorIndex, false);
        if (palette == NULL) {
            palette = g_gameReg->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
        }
    } else {
        return true;
    }
    m_object->SetDrawFill(SHADE_PAL_16, palette);
    return true;
}

RVA_DYNINIT(0x000977e0, 0xa, CActRegPool<CInGameIcon>::s_table)
RVA_DYNINIT(0x00097800, 0x15, CActRegPool<CInGameIcon>::s_table)
RVA_DYNINIT(0x00097830, 0xe, CActRegPool<CInGameIcon>::s_table)
RVA_DYNINIT(0x00097850, 0x1f, CActRegPool<CInGameIcon>::s_table)
template<> DATA(0x002458b0)
CActReg CActRegPool<CInGameIcon>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00097880, 0x102)
void CInGameIcon::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000979e0, 0x2ac)
void RegisterIconActions() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CInGameIcon>::s_table[id] =
        static_cast<CActHandler>(&CInGameIcon::UpdateAvailablePickup);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CInGameIcon>::s_table[id2] = static_cast<CActHandler>(&CInGameIcon::UpdateRespawn);
}

RVA_DYNINIT(0x00097d40, 0xa, CActRegPool<CToyPeek>::s_table)
RVA_DYNINIT(0x00097d60, 0x15, CActRegPool<CToyPeek>::s_table)
RVA_DYNINIT(0x00097d90, 0xe, CActRegPool<CToyPeek>::s_table)
RVA_DYNINIT(0x00097db0, 0x1f, CActRegPool<CToyPeek>::s_table)
template<> DATA(0x00245928)
CActReg CActRegPool<CToyPeek>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00097de0, 0x102)
void CToyPeek::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x00097f40, 0x18d)
void RegisterIconState() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CToyPeek>::s_table[id] = static_cast<CActHandler>(&CToyPeek::Update);
}

// @early-stop
RVA(0x00098140, 0x18e)
CToyPeek::CToyPeek(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    m_object->m_screenY -= TOY_PEEK_RISE_PX;
    m_object->SetSortKey(SORTKEY_GRUNT_HUD);
    SetImageFrameByName("GAME_STATUSBAR_TABZ_STATZTAB_SMALLICONZ", m_object->GetSmarts());
    m_countdownTiming.Start(TOY_PEEK_DURATION_MS);
    SET_ANIMATION_ACT("A");
}

RVA(0x00098340, 0x71)
i32 CToyPeek::Update() {
    i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
    i32 tileY = (m_object->m_screenY + TOY_PEEK_RISE_PX) >> TILE_SHIFT_PX;
    if (!m_countdownTiming.Expired() && g_gameReg->GetTileGrid()->ObjectIdAt(tileX, tileY) != 0) {
        return 0;
    }
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return 0;
}

RVA(0x000983e0, 0x98)
b32 CToyPeek::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)

    m_countdownTiming.Serialize(ar, mode, typeId, object);
    return true;
}

RVA(0x000984b0, 0x186)
i32 CInGameIcon::UpdateAvailablePickup() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    PickupType pickupType = GetPickupType();
    if (pickupType == PICKUP_TOYBOX) {
        CMapMgr* tileGrid = g_gameReg->GetTileGrid();
        i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
        i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
        i32 cellFlags = tileGrid->CellFlagsAt(tileX, tileY);
        if ((cellFlags & BRICKZ_BLOCKED_MASK) != 0 || (cellFlags & IDX(CELL_FLAG_SPECIAL)) != 0) {
            g_gameReg->GetTileGrid()->SetObjectIdAt(tileX, tileY, 0);
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    } else if ((pickupType == PICKUP_WAND || pickupType == PICKUP_SCROLL)
               && m_object->GetFaceDirection() == IDX(SPELL_RANDOM)
               && m_colorCycleTimer.Expired()) {
        m_object->SetDrawFill(
            SHADE_PAL_16,
            g_gameReg->GruntPalettes()->GetShadeTable(GetRandomNumber() % TINT_COUNT, false)
        );
        m_colorCycleTimer.Start(250);
    }
    return 0;
}

static inline b32 GivePickup(
    CTriggerMgr* triggerMgr,
    i32 playerIndex,
    i32 unitIndex,
    PickupType type,
    b32 fresh,
    i32 param,
    b32 countStats
) {
    CGrunt* grunt = triggerMgr->UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return false;
    }
    return grunt->BeginPickupAnimation(type, fresh, 0, param, countStats);
}

RVA(0x000986b0, 0x30c)
b32 CInGameIcon::TryGivePickupToGrunt(i32 playerIndex, i32 unitIndex) {
    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ || playerIndex == g_curPlayer
        || GetPickupType() == PICKUP_TOYBOX) {
        PickupType pickupType = GetPickupType();
        if (pickupType == PICKUP_TOYBOX) {
            PickupType toyType = GetToyType();
            b32 animate = false;
            b32 fresh = true;
            if (GetPlayerIndex() == playerIndex) {
                animate = true;
                fresh = false;
            }
            i32 scrollSpell = m_object->m_faceDirection;
            CGrunt* grunt = g_gameReg->GetTriggerMgr()->UnitAt(playerIndex, unitIndex);
            b32 given;
            if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
                given = false;
            } else if (animate != false) {
                given = grunt->BeginPickupAnimation(toyType, fresh, 0, scrollSpell, false);
            } else {
                given = grunt->ApplyPickup(toyType, fresh, scrollSpell, false);
            }
            if (given != false) {
                if (m_pickupSoundCue != NULL
                    && ::PtInRect(
                        &g_gameReg->m_viewBounds,
                        m_object->m_screenX,
                        m_object->m_screenY
                    )) {
                    m_pickupSoundCue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
                }
                ClearTileBit(g_gameReg, m_object);
                m_wwdObject->m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE);
                return true;
            }
        } else {
            i32 scrollSpell = m_object->m_faceDirection;
            b32 given = GivePickup(
                g_gameReg->GetTriggerMgr(),
                playerIndex,
                unitIndex,
                pickupType,
                false,
                scrollSpell,
                true
            );
            if (given != false) {
                if (pickupType == PICKUP_WARPSTONE) {
                    CGrunt* grunt = g_gameReg->GetTriggerMgr()->UnitAt(playerIndex, unitIndex);
                    if (grunt != NULL) {
                        grunt->m_warpstoneAnchorIndex = m_object->m_health;
                    }
                }
                if (m_pickupSoundCue != NULL
                    && ::PtInRect(
                        &g_gameReg->m_viewBounds,
                        m_object->m_screenX,
                        m_object->m_screenY
                    )) {
                    m_pickupSoundCue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
                }
                ClearTileBit(g_gameReg, m_object);
                if (m_wwdObject->m_damage > 0) {
                    m_wwdObject->Hide();
                    SET_ANIMATION_ACT("B");
                    m_respawnTimer.Start(m_wwdObject->m_damage);
                    return true;
                }
                if (m_glitterSprite != NULL) {
                    m_glitterSprite->m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE);
                    m_glitterSprite = NULL;
                }
                m_wwdObject->m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE);
                return true;
            }
        }
    }
    return false;
}

// @early-stop
RVA(0x00098a90, 0x18d)
i32 CInGameIcon::UpdateRespawn() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_respawnTimer.Expired()) {
        Show();
        SET_ANIMATION_ACT("A");

        i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
        i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
        i32 occupantId = g_gameReg->GetTileGrid()->ObjectIdAt(tileX, tileY);
        if (occupantId != 0) {
            CGameObject* occupant = NULL;
            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(occupantId, occupant)
                && occupant != NULL) {
                occupant->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            }
            g_gameReg->GetTileGrid()->SetObjectIdAt(tileX, tileY, 0);
        }
        g_gameReg->GetTileGrid()->SetObjectIdAt(
            m_object->m_screenX >> TILE_SHIFT_PX,
            m_object->m_screenY >> TILE_SHIFT_PX,
            m_object->GetObjectId()
        );
    }
    return 0;
}

RVA(0x00098c90, 0x382)
b32 CInGameIcon::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (ar == NULL) {
        return false;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)

    m_respawnTimer.Serialize(ar, mode, typeId, object);
    m_colorCycleTimer.Serialize(ar, mode, typeId, object);

    switch (mode) {
        case SERIAL_SAVE: {
            char name[SERIAL_NAME_LEN];
            memset(name, 0, sizeof(name));
            if (m_pickupSoundCue != NULL) {
                strcpy(
                    name,
                    m_ownerLogicRecord->GetWorld()->SoundRegistry()->FindCueKey(m_pickupSoundCue)
                );
            }
            ar->Write(name, SERIAL_NAME_LEN);
            SERIAL_WRITE_OBJECT_REF(ar, m_glitterSprite);
            break;
        }
        case SERIAL_LOAD: {
            char name[SERIAL_NAME_LEN];
            ar->Read(name, SERIAL_NAME_LEN);
            if (strlen(name) != 0) {
                m_pickupSoundCue = m_ownerLogicRecord->GetWorld()->SoundRegistry()->FindCue(name);
            } else {
                m_pickupSoundCue = NULL;
            }
            SERIAL_READ_OBJECT_REF(ar, m_ownerLogicRecord->GetWorld(), m_glitterSprite);
            break;
        }
        case SERIAL_POSTLOAD:
            if (ApplyPickupPalette() == false) {
                return false;
            }
            break;
    }
    return true;
}

// @early-stop
RVA(0x00099110, 0x215)
CInGameText::CInGameText(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    if (g_gameReg->GetGameMode() == GAMEMODE_MULTIPLAYER) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return;
    }
    SET_ANIMATION_ACT("A");
    SwitchAnimationByName("GAME_CYCLE100", false);
    SetImageSetByName("GAME_HELPBOX");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));

    InGameTextVisibility visibilityMode = static_cast<InGameTextVisibility>(m_object->GetHealth());
    if (visibilityMode == INGAME_TEXT_EASY_ONLY) {
        if (g_gameReg->GetEasyMode() == false || g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            return;
        }
    } else if (visibilityMode == INGAME_TEXT_NORMAL_ONLY) {
        if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            return;
        }
    }

    SNAP_OBJECT_TO_TILE_CENTER(m_object)
    m_object->SetSortKey(SORTKEY_INGAME_INFO);
    m_lastReaderPlayerIndex = -1;
    m_lastReaderUnitIndex = -1;
}

RVA_DYNINIT(0x000993c0, 0xa, CActRegPool<CInGameText>::s_table)
RVA_DYNINIT(0x000993e0, 0x15, CActRegPool<CInGameText>::s_table)
RVA_DYNINIT(0x00099410, 0xe, CActRegPool<CInGameText>::s_table)
RVA_DYNINIT(0x00099430, 0x1f, CActRegPool<CInGameText>::s_table)
template<> DATA(0x00245950)
CActReg CActRegPool<CInGameText>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00099460, 0x102)
void CInGameText::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000995c0, 0x18d)
void RegisterTextLogic() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CInGameText>::s_table[id] = static_cast<CActHandler>(&CInGameText::UpdateHelpBook);
}

RVA(0x000997c0, 0x1e7)
i32 CInGameText::UpdateHelpBook() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    i32 playerIndex;
    i32 unitIndex;
    CGrunt* reader = g_gameReg->GetTriggerMgr()->FindGruntAtPoint(
        m_object->m_screenX,
        m_object->m_screenY,
        &playerIndex,
        &unitIndex,
        true
    );

    if (reader != NULL) {
        if (playerIndex != g_curPlayer) {
            return 0;
        }
        if (m_lastReaderUnitIndex != -1 && playerIndex == m_lastReaderPlayerIndex
            && unitIndex == m_lastReaderUnitIndex) {
            return 0;
        }
        if (reader->GetAnimationActName() == "K") {
            return 0;
        }
        if (!reader->BeginPickupAnimation(PICKUP_HELPBOX, false, m_object->GetSmarts(), 0, true)) {
            return 0;
        }

        i32 screenY = m_object->m_screenY;
        i32 screenX = m_object->m_screenX;
        CGruntzMgr* gameMgr = g_gameReg;
        if (::PtInRect(&gameMgr->m_viewBounds, screenX, screenY)) {
            PlayRegistryCueIfElapsed(gameMgr->World()->SoundRegistry(), "GAME_HELPBOOK");
        }

        m_lastReaderPlayerIndex = playerIndex;
        m_lastReaderUnitIndex = unitIndex;
        Hide();
        return 0;
    }
    m_lastReaderUnitIndex = -1;
    Show();
    return 0;
}

RVA(0x00099a30, 0xaa)
b32 CInGameText::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (ar == NULL) {
        return false;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_lastReaderPlayerIndex, sizeof(m_lastReaderPlayerIndex));
            ar->Write(&m_lastReaderUnitIndex, sizeof(m_lastReaderUnitIndex));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_lastReaderPlayerIndex, sizeof(m_lastReaderPlayerIndex));
            ar->Read(&m_lastReaderUnitIndex, sizeof(m_lastReaderUnitIndex));
            break;
    }
    return true;
}

RVA(0x00099b10, 0x36)
void CInGameIcon::SetPickupSoundCue(const char* soundKey) {
    if (soundKey != NULL) {
        m_pickupSoundCue = g_gameReg->World()->SoundRegistry()->FindCue(soundKey);
    } else {
        m_pickupSoundCue = NULL;
    }
}
