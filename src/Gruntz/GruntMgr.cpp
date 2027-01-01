#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntMgr.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/PixelShift.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActionOptions.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ArrivalFlagsPreset.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BrickzNeighborMacros.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgrCameraInline.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntNeighborhoodInline.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayDefeatCountdown.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/String.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileTriggerErrorMacros.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/Timer.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/Warlord.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <RectMacros.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdGameObjectFamily.h>

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>

DATA(0x00244c54)
i32 g_curPlayer;
DATA(0x00244ca4)
i32 g_defaultGruntColorIndex = 0;

RVA(0x0006b640, 0x2f)
b32 CGruntMgr::Init(CWap* world) {
    if (world == NULL) {
        return false;
    }
    m_world = world;
    m_cameraTrackingActive = false;
    m_localWarlord = NULL;
    m_countdownActive = true;
    return true;
}

RVA(0x0006b680, 0x39)
void CGruntMgr::Term() {
    CActionOptions* menu = m_actionOptionsMenu;
    if (menu != NULL) {
        menu->Term();
        delete menu;
        m_actionOptionsMenu = NULL;
    }
    ClearSelectedUnitIds();
    RemoveAllGroups();
}

// @early-stop
RVA(0x0006b6d0, 0x434)
i32 CGruntMgr::AddGrunt(
    i32 playerIndex,
    i32 x,
    i32 y,
    i32 z,
    i32 mode,
    i32 defaultColorIndex,
    i32 toolType,
    i32 carriedToyType,
    i32 aiType,
    i32 defenderRadiusMinusOne,
    i32 defenderQueuePosition,
    i32 defenderPickupType,
    RECT* span
) {

    {
        if (m_world == NULL) {
            goto fail;
        }
        b32 hasToob = false;
        i32 passableFlags = 0;
        if (static_cast<PickupType>(toolType) == PICKUP_TOOB) {
            passableFlags = IDX(CELL_FLAG_WATER);
            hasToob = true;
        }
        CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
        i32 tx = x >> TILE_SHIFT_PX;
        i32 ty = y >> TILE_SHIFT_PX;
        i32 attr = grid->CellFlagsAt(tx, ty);
        if ((attr & ARRIVAL_FLAGS_PLAYER_SINGLE) != 0 && (passableFlags & attr) == 0) {
            goto fail;
        }
        if ((attr & IDX(CELL_FLAG_SPECIAL | CELL_FLAG_ARROW)) != 0) {
            goto fail;
        }
        if ((attr & IDX(CELL_FLAG_SPIKES)) != 0) {
            goto fail;
        }

        i32 unitIndex = 0;
        b32 inWater;
        if (hasToob != false && (attr & IDX(CELL_FLAG_WATER)) != 0) {
            inWater = true;
            if (mode != GRUNT_ENTRANCE_NONE) {
                goto fail;
            }
        } else {
            inWater = false;
        }

        i32 base = playerIndex * TM_UNITS_PER_PLAYER;
        while (m_units[base + unitIndex] != NULL) {
            if (unitIndex >= TM_UNITS_PER_PLAYER) {
                goto fail;
            }
            unitIndex++;
        }
        if (unitIndex >= TM_UNITS_PER_PLAYER) {
            goto fail;
        }

        CSprite* sprite =
            m_world->ChildGroup()
                ->CreateSprite(0, x, y, z, "Grunt", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
        if (sprite == NULL) {
            goto fail;
        }
        sprite->GetLogicRecord()->Dispatch(sprite);
        CGrunt* logic = static_cast<CGrunt*>(sprite->GetLogicRecord()->UserLogic());
        CGruntzMgr* game = g_gameReg;

        i32 colorIndex;
        if (game->GetGameMode() == GAMEMODE_QUESTZ) {
            switch (aiType) {
                case IDX(AI_DUMBCHASER):
                    colorIndex = IDX(TINT_GREEN);
                    break;
                case IDX(AI_SMARTCHASER):
                    colorIndex = IDX(TINT_DKGREEN);
                    break;
                case IDX(AI_HITANDRUNNER):
                    colorIndex = IDX(TINT_YELLOW);
                    break;
                case IDX(AI_DEFENDER):
                    colorIndex = IDX(TINT_PURPLE);
                    break;
                case IDX(AI_POSTGUARD):
                    colorIndex = IDX(TINT_PINK);
                    break;
                case IDX(AI_OBJECTGUARD):
                    colorIndex = IDX(TINT_HOTPINK);
                    break;
                case IDX(AI_BOMBER):
                    colorIndex = IDX(TINT_RED);
                    toolType = IDX(PICKUP_BOMB);
                    break;
                case IDX(AI_BRICKLAYER):
                    colorIndex = IDX(TINT_DKBLUE);
                    toolType = IDX(PICKUP_BRICK);
                    break;
                case IDX(AI_GOOSUCKER):
                    colorIndex = IDX(TINT_CYAN);
                    toolType = IDX(PICKUP_GOOBER);
                    break;
                case IDX(AI_DIGGER):
                    colorIndex = IDX(TINT_TURQ);
                    toolType = IDX(PICKUP_SHOVEL);
                    break;
                case IDX(AI_GAUNTLETZGRUNT):
                    colorIndex = IDX(TINT_BLUE);
                    toolType = IDX(PICKUP_GAUNTLETZ);
                    break;
                case IDX(AI_TOOLTHIEF):
                    colorIndex = IDX(TINT_BLACK);
                    break;
                case IDX(AI_TOYER):
                    colorIndex = IDX(TINT_WHITE);
                    break;
                case IDX(AI_TIMEBOMBER):
                    colorIndex = IDX(TINT_DKRED);
                    toolType = IDX(PICKUP_TIMEBOMB);
                    break;
                case IDX(AI_MAGICWANDGRUNT):
                    colorIndex = IDX(TINT_DKYELLOW);
                    toolType = IDX(PICKUP_WAND);
                    break;
                case IDX(AI_SCROLLGRUNT):
                    colorIndex = IDX(TINT_DKYELLOW);
                    carriedToyType = IDX(PICKUP_SCROLL);
                    break;
                default:
                    colorIndex = defaultColorIndex;
                    break;
            }
        } else {
            colorIndex = defaultColorIndex;
        }

        if (m_unitCountByPlayer[playerIndex] < game->GetPlayer(playerIndex).GetMaxGruntz()) {
            if (game->GetPlayer(playerIndex).IsActive() != false
                || (playerIndex != g_curPlayer
                    && colorIndex == IDX(game->GetPlayer(g_curPlayer).GetColor()))) {
                colorIndex = IDX(game->GetPlayer(playerIndex).GetColor());
            }
            if (playerIndex == g_curPlayer && aiType != IDX(AI_NONE)) {
                aiType = IDX(AI_NONE);
            }
            if (logic->Init(
                    this,
                    playerIndex,
                    unitIndex,
                    static_cast<PickupType>(colorIndex),
                    static_cast<PickupType>(toolType),
                    carriedToyType,
                    static_cast<EnemyAiType>(aiType),
                    defenderRadiusMinusOne,
                    defenderQueuePosition,
                    defenderPickupType,
                    span,
                    mode
                )
                == false) {
                logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return -1;
            }

            if (mode == GRUNT_ENTRANCE_WORMHOLE) {
                CSprite* hole =
                    m_world->ChildGroup()
                        ->CreateSprite(0, x, y, 0, "Wormhole", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
                if (hole == NULL) {
                    logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    return -1;
                }
                hole->SetSmarts(g_buteMgr.GetInt("Wormhole", "EntranceColor", 0xe));
            } else if (mode == GRUNT_ENTRANCE_RESURRECT || mode == GRUNT_ENTRANCE_DROP) {

                if (mode == GRUNT_ENTRANCE_RESURRECT) {
                    logic->SetHealth(HEALTH_RESPAWN);
                }
            } else {
                if (inWater != false) {
                    logic->SetToobWaterMode(true);
                }
                WireTileSwitchLogic(logic, x, y);
            }

            m_units[base + unitIndex] = logic;
            m_unitCountByPlayer[playerIndex] += 1;
            m_unitExited[base + unitIndex] = false;
            game->GetGameStats()->m_gruntzSpawnedByPlayer[playerIndex] += 1;
            return unitIndex;
        }
    }
fail:
    return -1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0006bc20, 0x6f)
b32 CGruntMgr::RemoveGrunt(CGrunt* unit, i32 playerSelector, i32 deathType, i32 killerPlayerIndex) {
    i32 lastPlayerIndex;
    if (playerSelector == PLAYER_SLOT_ALL) {
        playerSelector = 0;
        lastPlayerIndex = PLAYER_SLOT_COUNT - 1;
    } else {
        lastPlayerIndex = playerSelector;
    }
    for (i32 playerIndex = playerSelector; playerIndex <= lastPlayerIndex; playerIndex++) {
        CGrunt** units = PlayerUnits(playerIndex);
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            if (units[unitIndex] == unit) {
                return RemoveGrunt(playerIndex, unitIndex, deathType, killerPlayerIndex);
            }
        }
    }
    return false;
}

RVA(0x0006bcb0, 0x6a)
b32 CGruntMgr::RemoveGrunt(i32 playerIndex, i32 unitIndex, i32 deathType, i32 killerPlayerIndex) {
    CGrunt* unit = UnitAt(playerIndex, unitIndex);
    if (unit == NULL) {
        return false;
    }
    if (unit->IsDeathAnimationStarted() != false) {
        UnregisterUnit(playerIndex, unitIndex, false);
        return false;
    }

    if (deathType == DEATH_EXIT) {
        unit->SetExit();
    } else {
        unit->SetDeath(deathType, killerPlayerIndex);
    }
    return true;
}

RVA(0x0006bd40, 0xb3)
b32 CGruntMgr::RemoveAllGruntz(i32 playerSelector) {
    i32 firstPlayerIndex, lastPlayerIndex;
    if (playerSelector == PLAYER_SLOT_ALL) {
        firstPlayerIndex = 0;
        lastPlayerIndex = PLAYER_SLOT_COUNT - 1;
    } else {
        lastPlayerIndex = playerSelector;
        firstPlayerIndex = playerSelector;
    }
    DeselectAllGruntz();
    for (i32 playerIndex = firstPlayerIndex; playerIndex <= lastPlayerIndex; playerIndex++) {
        CGrunt** units = PlayerUnits(playerIndex);
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* unit = units[unitIndex];
            if (unit != NULL) {
                unit->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                units[unitIndex] = NULL;
                m_unitExited[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] = false;
            }
        }
        m_unitCountByPlayer[playerIndex] = 0;
        m_gruntzExitedByPlayer[playerIndex] = 0;
        m_gruntzLostByPlayer[playerIndex] = 0;
    }
    RemoveAllGroups();
    return true;
}

RVA(0x0006be30, 0x47)
CGrunt* CGruntMgr::PickGruntAtScreenPoint(
    i32 screenX,
    i32 screenY,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    i32 playerSelector
) {
    CGameLevel* level = m_world->GetLevel();
    CPoint worldPoint = level->ViewportToWorld(CPoint(screenX, screenY));
    i32 worldX = worldPoint.x;
    i32 worldY = worldPoint.y;
    return PickGruntAtWorldPoint(worldX, worldY, outPlayerIndex, outUnitIndex, playerSelector);
}

RVA(0x0006bea0, 0xe2)
CGrunt* CGruntMgr::PickGruntAtWorldPoint(
    i32 worldX,
    i32 worldY,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    i32 playerSelector
) {
    i32 lastPlayerIndex;
    if (playerSelector == PLAYER_SLOT_ALL) {
        playerSelector = 0;
        lastPlayerIndex = PLAYER_SLOT_COUNT - 1;
    } else {
        lastPlayerIndex = playerSelector;
    }

    for (i32 playerIndex = playerSelector; playerIndex <= lastPlayerIndex; playerIndex++) {
        CGrunt** units = PlayerUnits(playerIndex);
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = units[unitIndex];
            if (grunt != NULL && grunt->IsEntranceCommitted() != false) {
                CSprite* object = grunt->GetSpriteObject();
                if (object->GetFrameImage() != NULL) {
                    RECT hitBox;
                    hitBox.left = object->m_screenX - GRUNT_PICK_HALF_PX;
                    hitBox.top = object->m_screenY - GRUNT_PICK_HALF_PX;
                    hitBox.right = hitBox.left + GRUNT_PICK_HALF_PX * 2;
                    hitBox.bottom = hitBox.top + GRUNT_PICK_HALF_PX * 2;
                    if (::PtInRect(&hitBox, worldX, worldY)) {
                        if (outPlayerIndex != NULL) {
                            *outPlayerIndex = playerIndex;
                        }
                        if (outUnitIndex != NULL) {
                            *outUnitIndex = unitIndex;
                        }
                        return PlayerUnits(playerIndex)[unitIndex];
                    }
                }
            }
        }
    }
    return NULL;
}

RVA(0x0006bfd0, 0x106)
b32 CGruntMgr::SelectGrunt(i32 playerIndex, i32 unitIndex, b32 extendSelection, b32 keepSelected) {
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return false;
    }
    if (playerIndex != g_curPlayer) {

        grunt->ShowHealthSprite();
        grunt->ShowStaminaSprite();
        grunt->ShowToySprite();
        grunt->StartHudRetireTimer();
        return false;
    }
    if (extendSelection == false) {

        DeselectAllGruntz();
    } else if (keepSelected == false) {
        if (DeselectGrunt(playerIndex, unitIndex, false) != false) {
            return true;
        }
    }
    Coord identity;
    Coord* slot = g_coordPool.PopCopy(*identity.Set(playerIndex, unitIndex));
    m_selectedUnitIds.AddTail(slot);

    return grunt->Select();
}

// @early-stop
RVA(0x0006c130, 0xe38)
b32 CGruntMgr::WireTileSwitchLogic(CGrunt* g, i32 x, i32 y) {

    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());

    if (g != NULL) {
        g->m_neighborScanEnabled = true;
    }

    CGameLevel* level = m_world->GetLevel();
    TileCollisionKind tag = level->AxisProbe(x, y);

    CTileTriggerSwitchLogic* sw;
    POSITION pos;
    b32 found;
    b32 stop;

    switch (tag) {
        case TILEKIND_TIME_SWITCH:
            sw = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX),
                TRIGID_TIME_SWITCH_7
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_TIME_SWITCH
                );
                return false;
            }
            sw->SetDown();
            found = false;
            pos = play->GetTileTriggers()->GetTimedHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextTimedLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    return true;
                }
            }
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    el->Start();
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_TIME_TRIGGER
                );
                return false;
            }
            return true;

        case TILEKIND_SECRET_SWITCH:
            sw = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX),
                TRIGID_SECRET_SWITCH_6
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_SECRET_SWITCH
                );
                return false;
            }
            sw->SetDown();
            found = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    el->Start();
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_SECRET_TRIGGER
                );
                return false;
            }
            g_gameReg->GetGameStats()->RecordSecretFound();
            m_world->SoundRegistry()->PlaySound("GAME_SECRETSWITCH");
            if (g != NULL) {
                i32 cueX = g->GetSpriteObject()->m_screenX;
                i32 cueY = g->GetSpriteObject()->m_screenY;
                if (::PtInRect(g_gameReg->GetViewBounds(), cueX, cueY)) {
                    g_gameReg->VoiceMgr()->PlayVoice(g, 0x3f2, -1, 0, -1, -1);
                }
            } else if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                g_gameReg->VoiceMgr()->PlayVoice(NULL, 0x3f2, -1, 1, -1, -1);
            }
            return true;

        case TILEKIND_SWITCH_A:
        case TILEKIND_SWITCH_B:
        case TILEKIND_SWITCH_C:
            sw = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX),
                TRIGID_ANY
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_SWITCH
                );
                return false;
            }
            sw->SetDown();
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Toggle() == false) {
                        stop = true;
                    }
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_TRIGGER
                );
                return false;
            }
            return true;

        case TILEKIND_MULTI_SWITCH:
            sw = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX),
                TRIGID_MULTI_SWITCH_3
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_MULTI_SWITCH
                );
                return false;
            }
            sw->SetDown();
            if (sw->AreMultiSwitchLinksActive() == false) {
                return true;
            }
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Toggle() == false) {
                        stop = true;
                    }
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_MULTI_TRIGGER
                );
                return false;
            }
            return true;

        case TILEKIND_EXCLUSIVE_SWITCH:
            sw = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX),
                TRIGID_EXCLUSIVE_SWITCH_4
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_EXCLUSIVE_SWITCH
                );
                return false;
            }
            if (sw->SetDown() == false) {
                return true;
            }
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Toggle() == false) {
                        stop = true;
                    }
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for switch at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_EXCLUSIVE_TRIGGER
                );
                return false;
            }
            return true;

        case TILEKIND_ARROW_UP_A:
        case TILEKIND_ARROW_UP_B:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->MoveTo(x, y - TILE_SIZE_PX, ARRIVAL_ACTION_NONE, -1, 1, 0);
            return true;

        case TILEKIND_ARROW_RIGHT_A:
        case TILEKIND_ARROW_RIGHT_B:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->MoveTo(x + TILE_SIZE_PX, y, ARRIVAL_ACTION_NONE, -1, 1, 0);
            return true;

        case TILEKIND_ARROW_DOWN_A:
        case TILEKIND_ARROW_DOWN_B:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->MoveTo(x, y + TILE_SIZE_PX, ARRIVAL_ACTION_NONE, -1, 1, 0);
            return true;

        case TILEKIND_ARROW_LEFT_A:
        case TILEKIND_ARROW_LEFT_B:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->MoveTo(x - TILE_SIZE_PX, y, ARRIVAL_ACTION_NONE, -1, 1, 0);
            return true;

        case TILEKIND_ARROW_CURRENT:
            if (g != NULL && g->IsDeathAnimationStarted() == false) {
                g->SetBusy(true);
                switch (g->m_facing.m_direction) {
                    case DIR_NORTH:
                        g->MoveTo(x, y - TILE_SIZE_PX, ARRIVAL_ACTION_NONE, -1, 1, 0);
                        break;
                    case DIR_EAST:
                        g->MoveTo(x + TILE_SIZE_PX, y, ARRIVAL_ACTION_NONE, -1, 1, 0);
                        break;
                    case DIR_SOUTH:
                        g->MoveTo(x, y + TILE_SIZE_PX, ARRIVAL_ACTION_NONE, -1, 1, 0);
                        break;
                    case DIR_WEST:
                        g->MoveTo(x - TILE_SIZE_PX, y, ARRIVAL_ACTION_NONE, -1, 1, 0);
                        break;
                    default:
                        g->MoveTo(x, y, ARRIVAL_ACTION_NONE, -1, 1, 0);
                        break;
                }
                return true;
            }

        case TILEKIND_CRUMBLEWATERBRIDGE: {
            CTileTriggerLogic* logic = play->GetTileTriggers()->AddTrigger(
                tag,
                TRIGID_TILE_TRIGGER_24,
                x >> TILE_SHIFT_PX,
                y >> TILE_SHIFT_PX,
                0,
                0x9d,
                0,
                g_buteMgr.GetDword("Hazardz", "CrumbleTileDelay"),
                0
            );
            if (logic != NULL) {
                logic->Start();
            }
            return true;
        }

        case TILEKIND_CRUMBLEDEATHBRIDGE: {
            i32 tileX = x >> TILE_SHIFT_PX;
            i32 tileY = y >> TILE_SHIFT_PX;
            i32 tileToken = 0x75;
            if (play->GetLevelArea() > AREA_TILESET_A_LAST) {
                tileToken = 0x72;
            }
            CTileTriggerLogic* logic = play->GetTileTriggers()->AddTrigger(
                tag,
                TRIGID_TILE_TRIGGER_24,
                tileX,
                tileY,
                0,
                tileToken,
                0,
                g_buteMgr.GetDword("Hazardz", "CrumbleTileDelay"),
                0
            );
            if (logic != NULL) {
                logic->Start();
            }
            return true;
        }

        case TILEKIND_CHECKPOINT:
            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ || g == NULL
                || g->GetPlayerIndex() != g_curPlayer) {
                return false;
            }
            sw = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX),
                TRIGID_CHECKPOINT_SWITCH_8
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for plate at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_CHECKPOINT
                );
                return false;
            }
            if (sw->m_requiredPickupType == 0) {
                sw->SetDown();
            } else {
                PickupType gruntKind = g->GetEquippedToolType();
                if (IDX(gruntKind) == sw->m_requiredPickupType
                    || sw->m_requiredPickupType == IDX(g->GetCarriedToyType())) {
                    sw->SetDown();
                } else {
                    i32 gx = g->GetSpriteObject()->m_screenX;
                    i32 gy = g->GetSpriteObject()->m_screenY;
                    if (::PtInRect(
                            g_gameReg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(),
                            gx,
                            gy
                        )) {
                        g_gameReg->VoiceMgr()->PlayVoice(g, 0x335, -1, 0, -1, -1);
                    }
                }
            }
            if (sw->AreCheckpointSwitchLinksActive() == false) {
                return false;
            }
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Toggle() == false) {
                        stop = true;
                    }
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for plate at: x=%d, y=%d",
                    x,
                    y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_CHECKPOINT_TRIGGER
                );
            }
            return false;
    }
    return false;
}

// @early-stop
RVA(0x0006d300, 0x5db)
b32 CGruntMgr::ApplySwitch(CGrunt* g, i32 sx, i32 sy) {
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CGameLevel* view = m_world->GetLevel();
    TileCollisionKind kind = view->AxisProbe(sx, sy);
    switch (kind) {
        case TILEKIND_TIME_SWITCH_UP: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(sx >> TILE_SHIFT_PX, sy >> TILE_SHIFT_PX),
                TRIGID_TIME_SWITCH_7
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    sx,
                    sy,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_SWITCH_40
                );
                return false;
            }
            obj->SetUp();
            return true;
        }
        case TILEKIND_SWITCH_A_UP: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(sx >> TILE_SHIFT_PX, sy >> TILE_SHIFT_PX),
                TRIGID_ANY
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    sx,
                    sy,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_SWITCH_34
                );
                return false;
            }
            obj->SetUp();
            return true;
        }
        case TILEKIND_SWITCH_B_UP: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(sx >> TILE_SHIFT_PX, sy >> TILE_SHIFT_PX),
                TRIGID_ANY
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    sx,
                    sy,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_SWITCH_36
                );
                return false;
            }
            obj->SetUp();

            POSITION pos = play->GetTileTriggers()->GetIdleHeadPosition();
            b32 found = false;
            b32 stop = false;
            while (pos != NULL) {
                if (stop != false) {
                    break;
                }
                CTileTriggerLogic* child = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (child->HasLinkKey(obj->GetCellKey()) != false) {
                    if (child->Toggle() == false) {
                        stop = true;
                    }
                    found = true;
                }
            }
            if (found == false) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No trigger logic found for switch at: x=%d, y=%d",
                    sx,
                    sy,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_APPLY_TRIGGER_36
                );
                return false;
            }
            return true;
        }
        case TILEKIND_MULTI_SWITCH_UP: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(sx >> TILE_SHIFT_PX, sy >> TILE_SHIFT_PX),
                TRIGID_MULTI_SWITCH_3
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    sx,
                    sy,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_SWITCH_38
                );
                return false;
            }
            b32 found = false;
            if (obj->AreMultiSwitchLinksActive() != false) {
                POSITION pos = play->GetTileTriggers()->GetIdleHeadPosition();
                b32 stop = false;
                while (pos != NULL) {
                    if (stop != false) {
                        break;
                    }
                    CTileTriggerLogic* child = play->GetTileTriggers()->GetNextIdleLogic(pos);
                    if (child->HasLinkKey(obj->GetCellKey()) != false) {
                        if (child->Toggle() == false) {
                            stop = true;
                        }
                        found = true;
                    }
                }
                if (found == false) {
                    REPORT_TILE_TRIGGER_ERROR(
                        "No trigger logic found for switch at: x=%d, y=%d",
                        sx,
                        sy,
                        TRIGERR_LINK_BROKEN,
                        TRIGSITE_APPLY_TRIGGER_38
                    );
                    return false;
                }
            }
            obj->SetUp();
            return true;
        }
        case TILEKIND_CHECKPOINT_UP: {

            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                return false;
            }
            if (g == NULL) {
                return false;
            }
            if (g->GetPlayerIndex() != g_curPlayer) {
                return false;
            }
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->FindSwitchLogic(
                CellKey(sx >> TILE_SHIFT_PX, sy >> TILE_SHIFT_PX),
                TRIGID_CHECKPOINT_SWITCH_8
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    sx,
                    sy,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_SWITCH_42
                );
                return false;
            }
            if (obj->AreCheckpointSwitchLinksActive() != false) {
                return false;
            }
            obj->SetUp();
            return false;
        }
    }
    return false;
}

RVA(0x0006da60, 0x27)
void CGruntMgr::EnqueueGuardBegin(i32 playerIndex, i32 unitIndex) {
    g_gameReg->GetCommandMgr()->EnqueueSingle(
        true,
        playerIndex,
        unitIndex,
        static_cast<char>(IDX(PLAYERCMD_GUARD_BEGIN)),
        0,
        0,
        0,
        0
    );
}

RVA(0x0006daa0, 0x27)
void CGruntMgr::EnqueueGuardEnd(i32 playerIndex, i32 unitIndex) {
    g_gameReg->GetCommandMgr()->EnqueueSingle(
        true,
        playerIndex,
        unitIndex,
        static_cast<char>(IDX(PLAYERCMD_GUARD_END)),
        0,
        0,
        0,
        0
    );
}

RVA(0x0006dae0, 0x4f9)
i32 CGruntMgr::UseTool(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY) {
    i32 hitPlayerIndex;
    i32 hitUnitIndex;
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return UNIT_ACTION_REFUSED;
    }
    i32 cellTileX = grunt->LastTilePx().m_x >> TILE_SHIFT_PX;
    i32 cellTileY = grunt->LastTilePx().m_y >> TILE_SHIFT_PX;
    i32 argTileX = worldX >> TILE_SHIFT_PX;
    i32 argTileY = worldY >> TILE_SHIFT_PX;
    CDynamic* o = grunt->GetSpriteObject();
    if (o->m_screenX != grunt->m_lastTilePx.m_x) {
        goto outOfRange;
    }
    {
        if (o->m_screenY != grunt->m_lastTilePx.m_y) {
            return UNIT_ACTION_OUT_OF_RANGE;
        }
        PickupType k = grunt->GetEquippedToolType();
        if (k == PICKUP_WAND && grunt->CanShowStamina() != false) {
            if (cellTileX != argTileX || cellTileY != argTileY) {
                return UNIT_ACTION_REFUSED;
            }
            grunt->SetUsingItem(cellTileX, cellTileY + 1);
            return UNIT_ACTION_DONE;
        }
        if (cellTileX == argTileX && cellTileY == argTileY) {
            PickupType kSame = grunt->GetEquippedToolType();
            if (kSame != PICKUP_SPY) {
                return UNIT_ACTION_REFUSED;
            }
            if (grunt->CanShowStamina() == false) {
                return UNIT_ACTION_REFUSED;
            }
            grunt->SetUsingItem(cellTileX, cellTileY);
            return UNIT_ACTION_DONE;
        }
        PickupType kDiag = grunt->GetEquippedToolType();
        if (kDiag == PICKUP_BOMB) {

            if (cellTileY != argTileY && cellTileX != argTileX) {
                i32 distanceX = abs(argTileX - cellTileX);
                i32 distanceY = abs(argTileY - cellTileY);
                if (distanceX != distanceY) {
                    return UNIT_ACTION_OUT_OF_RANGE;
                }
            }
            if (grunt->CanShowStamina() == false) {
                return UNIT_ACTION_REFUSED;
            }
            grunt->SetUsingItem(argTileX, argTileY);
            return UNIT_ACTION_DONE;
        }
        i32 by = (worldY & ~TILE_MASK_PX) + TILE_HALF_PX;
        i32 bx = (worldX & ~TILE_MASK_PX) + TILE_HALF_PX;
        if (grunt->IsWithinReach(bx, by) == false) {
            goto outOfRange;
        }
        grunt->ClearArrivalAction();
        CGrunt* hit =
            PickGruntAtWorldPoint(worldX, worldY, &hitPlayerIndex, &hitUnitIndex, PLAYER_SLOT_ALL);
        if (hit != NULL) {
            if (hit->GetPlayerIndex() == grunt->GetPlayerIndex() && g_traitorMode == false) {
                return UNIT_ACTION_REFUSED;
            }
            return grunt->AttackGrunt(hitPlayerIndex, hitUnitIndex, bx, by) != false;
        }
        if (grunt->CanShowStamina() == false) {
            return UNIT_ACTION_REFUSED;
        }
        CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
        TileCollisionKind collision = grid->CellTypeAt(bx >> TILE_SHIFT_PX, by >> TILE_SHIFT_PX);
        PickupType kind = grunt->GetEquippedToolType();

        switch (kind) {
            case PICKUP_GAUNTLETZ:
                if (collision == TILEKIND_GAUNTLET_ROCK_A || collision == TILEKIND_GAUNTLET_ROCK_B
                    || collision == TILEKIND_GIANT_ROCK || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B
                    || collision == TILEKIND_GAUNTLET_BRICK_C) {
                    grunt->SetUsingItem(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_SHOVEL:
                if (collision == TILEKIND_COVERED_POWERUP
                    || collision == TILEKIND_REVEALED_POWERUP) {
                    grunt->SetUsingItem(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_GOOBER: {
                POSITION pos = GetPuddleHeadPosition();
                while (pos != NULL) {
                    CGruntPuddle* cand = GetNextPuddle(pos);
                    if (cand->IsPending() == false && cand->GetTileX() == argTileX
                        && cand->GetTileY() == argTileY) {
                        grunt->SetUsingItem(argTileX, argTileY);
                        cand->SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE3", 0);
                        cand->m_pending = true;
                        return UNIT_ACTION_DONE;
                    }
                }
                return UNIT_ACTION_REFUSED;
            }
            case PICKUP_SPY:
                grunt->SetUsingItem(cellTileX, cellTileY);
                return UNIT_ACTION_DONE;
            case PICKUP_BRICK:
                if (collision == TILEKIND_HIDDEN_POWERUP || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B) {
                    grunt->SetUsingItem(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_BOOMERANG:
                return grunt->BeginAttack(bx, by) != false;
            case PICKUP_GUNHAT:
            case PICKUP_NERFGUN:
            case PICKUP_ROCK:
                return grunt->BeginAttack(bx, by) != false;
            case PICKUP_TIMEBOMB:
                return grunt->BeginAttack(bx, by) != false;
            case PICKUP_WELDER:
            case PICKUP_WINGZ:
                return grunt->BeginAttack(bx, by) != false;
            case PICKUP_WARPSTONE: {
                if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                    return UNIT_ACTION_REFUSED;
                }
                i32 flags = grid->CellFlagsAt(argTileX, argTileY);
                if ((flags & (BRICKZ_BLOCKED_MASK | IDX(CELL_FLAG_OBJECT))) != 0
                    || (flags & IDX(CELL_FLAG_SPECIAL)) != 0) {
                    return UNIT_ACTION_REFUSED;
                }
                SpawnPickup(PICKUP_WARPSTONE, bx, by, 0, grunt->m_warpstoneAnchorIndex, 0);
                grunt->FaceTowardPixel(bx, by);
                if (grunt->IsInCombat() != false && grunt->IsAttackQueued() == false) {
                    RESET_GRUNT_COMBAT_STATE(grunt)
                }
                grunt->GiveItem(PICKUP_NONE, 1, 0, 0);
                return UNIT_ACTION_DONE;
            }
        }
        return UNIT_ACTION_REFUSED;
    }
outOfRange:
    return UNIT_ACTION_OUT_OF_RANGE;
}

#define CANCEL_UNIT_TOOL_EFFECTS(unit, player, index)                                              \
    {                                                                                              \
        if ((unit)->IsAnimationAct("I")) {                                                         \
            GruntUsingItem(                                                                        \
                (player),                                                                          \
                (index),                                                                           \
                (unit)->ToolTargetTile().m_x,                                                      \
                (unit)->ToolTargetTile().m_y,                                                      \
                (unit)->m_activePickupType,                                                        \
                ANIM_EVENT_NO_ANIMATION                                                            \
            );                                                                                     \
        }                                                                                          \
    }

RVA(0x0006e120, 0x552)
i32 CGruntMgr::UseToy(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY) {
    Coord destination;
    CGrunt* hit;
    i32 scrollSpell;
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false || grunt->IsBusy() != false) {
        return UNIT_ACTION_REFUSED;
    }
    i32 argTileX = worldX >> TILE_SHIFT_PX;
    i32 argTileY = worldY >> TILE_SHIFT_PX;
    i32 cellTileX = grunt->LastTilePx().m_x >> TILE_SHIFT_PX;
    i32 cellTileY = grunt->LastTilePx().m_y >> TILE_SHIFT_PX;
    CDynamic* o = grunt->m_object;
    if (o->m_screenX != grunt->LastTilePx().m_x) {
        goto outOfRange;
    }
    if (o->m_screenY != grunt->LastTilePx().m_y) {
        return UNIT_ACTION_OUT_OF_RANGE;
    }

    if (cellTileX == argTileX && cellTileY == argTileY
        && grunt->GetCarriedToyType() != PICKUP_SCROLL && g_traitorMode == false) {
        return UNIT_ACTION_REFUSED;
    }
    destination.Set(
        (worldX & ~TILE_MASK_PX) + TILE_HALF_PX,
        (worldY & ~TILE_MASK_PX) + TILE_HALF_PX
    );
    if (grunt->IsInToyUseRange(destination.m_x, destination.m_y) == false) {
        goto outOfRange;
    }

    grunt->ClearArrivalAction();
    i32 hitPlayerIndex;
    i32 hitUnitIndex;
    hit = PickGruntAtWorldPoint(worldX, worldY, &hitPlayerIndex, &hitUnitIndex, PLAYER_SLOT_ALL);
    if (hit == NULL) {
        CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
        i32 flags = grid->CellFlagsAt(argTileX, argTileY);
        if ((flags & (BRICKZ_BLOCKED_MASK | IDX(CELL_FLAG_OBJECT))) != 0
            || (flags & IDX(CELL_FLAG_SPECIAL | CELL_FLAG_ARROW)) != 0) {
            return UNIT_ACTION_REFUSED;
        }

        PickupType kind = grunt->GetCarriedToyType();
        i32 scrollSpell = 0;
        if (kind == PICKUP_SCROLL) {
            scrollSpell = grunt->m_scrollSpell;
        }
        if (SpawnToyBox(destination.m_x, destination.m_y, playerIndex, kind, scrollSpell)
            == false) {
            return UNIT_ACTION_REFUSED;
        }

        CANCEL_UNIT_TOOL_EFFECTS(grunt, playerIndex, unitIndex);
        grunt->FaceTowardPixel(destination.m_x, destination.m_y);
        if (grunt->IsInCombat() != false && grunt->IsAttackQueued() == false) {
            RESET_GRUNT_COMBAT_STATE(grunt)
        }
        grunt->SetCarriedToy(PICKUP_NONE);
        return UNIT_ACTION_DONE;
    }

    Coord hitTile = hit->LastTilePx();
    if (hitTile != destination) {
        Coord hitCommit = hit->m_commitPx;
        if (hitCommit != destination) {
            return UNIT_ACTION_REFUSED;
        }
    }

    if (hit->IsAnimationAct("G") || hit->IsAnimationAct("L") || hit->IsAnimationAct("P")) {
        return UNIT_ACTION_REFUSED;
    }

    scrollSpell = 0;
    if (grunt->GetCarriedToyType() == PICKUP_SCROLL) {
        scrollSpell = grunt->m_scrollSpell;
    }
    grunt->FaceTowardPixel(destination.m_x, destination.m_y);
    grunt->m_attackQueued = false;
    if (grunt->IsInCombat() != false) {
        RESET_GRUNT_COMBAT_STATE(grunt)
    }

    CANCEL_UNIT_TOOL_EFFECTS(grunt, playerIndex, unitIndex);
    if (hit->GiveItem(grunt->GetCarriedToyType(), 1, scrollSpell, 0) != false) {
        grunt->SetCarriedToy(PICKUP_NONE);

        if (hit->GetPlayerIndex() != playerIndex) {
            CDynamic* obj = grunt->m_object;
            i32 sy = obj->m_screenY;
            i32 sx = obj->m_screenX;
            RECT* vr = g_gameReg->World()->m_level->m_mainPlane->GetPlaneViewRect();
            if (::PtInRect(vr, sx, sy)) {
                g_gameReg->VoiceMgr()->PlayVoice(grunt, 0x38e, -1, 0, -1, -1);
            }
        }
        return UNIT_ACTION_DONE;
    }
    return UNIT_ACTION_REFUSED;
outOfRange:
    return UNIT_ACTION_OUT_OF_RANGE;
}

RVA(0x0006e7e0, 0x5)
CGrunt* CGruntMgr::FindAtPixel(i32 x, i32 y) {
    return NULL;
}

// @early-stop
RVA(0x0006e800, 0x189)
b32 CGruntMgr::MoveUnitTo(
    i32 playerIndex,
    i32 unitIndex,
    i32 worldX,
    i32 worldY,
    i32 arrivalAction
) {
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return false;
    }
    if (grunt->IsGuarding() != false) {
        END_GUARD(grunt);
    }
    if (grunt->IsBusy() != false) {
        return false;
    }
    CANCEL_UNIT_TOOL_EFFECTS(grunt, playerIndex, unitIndex);
    grunt->m_coordRetryCount = 0;
    return grunt->MoveTo(
               (worldX & ~TILE_MASK_PX) + TILE_HALF_PX,
               (worldY & ~TILE_MASK_PX) + TILE_HALF_PX,
               arrivalAction,
               -1,
               1,
               0
           )
           != false;
}

RVA(0x0006ea00, 0x125)
void CGruntMgr::CheckExit(i32 x, i32 y, RECT* tileExtents) {
    i32 playerIndex;
    i32 unitIndex;
    CGrunt* grunt = FindGruntInArea(x, y, tileExtents, &playerIndex, &unitIndex, NULL);
    if (grunt == NULL || playerIndex != g_curPlayer) {
        return;
    }
    if (grunt->IsNotAnimationAct("B") && grunt->GetEquippedToolType() == PICKUP_WARPSTONE) {
        CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        g_gameReg->m_gameStats->m_elapsedTimeMs += play->m_levelTimer->m_stamp.Elapsed();
        play->m_levelTimer->Stop();
        play->CancelDefeatCountdown();
        StartPlayerVictorySequence(g_curPlayer);
    }
}

// @early-stop
RVA(0x0006eb80, 0x5ef)
i32 CGruntMgr::Update(unsigned long deltaMs) {
    if (g_gameReg->IsSoundEnabled()) {

        if (m_rollingballWanted) {
            if (!m_rollingballLoop) {
                CSound* out = g_gameReg->World()->SoundRegistry()->GetSound("LEVEL_ROLLINGBALL");
                if (out && out->GetSound()) {
                    m_rollingballLoop =
                        static_cast<CDirectSoundBuffer*>(out->GetSound()->AcquireInstance());
                    if (m_rollingballLoop) {
                        m_rollingballLoop->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
                    }
                }
            }
        } else if (m_rollingballLoop) {
            m_rollingballLoop->Stop();
            m_rollingballLoop = NULL;
        }

        if (m_teleportWanted) {
            if (!m_teleportLoop) {
                CSound* out = g_gameReg->World()->SoundRegistry()->GetSound("GAME_TELEPORTLOOP");
                if (out && out->GetSound()) {
                    m_teleportLoop =
                        static_cast<CDirectSoundBuffer*>(out->GetSound()->AcquireInstance());
                    if (m_teleportLoop) {
                        m_teleportLoop->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
                    }
                }
            }
        } else if (m_teleportLoop) {
            m_teleportLoop->Stop();
            m_teleportLoop = NULL;
        }
    }
    m_rollingballWanted = false;
    m_teleportWanted = false;

    i32 count = 0;
    CPlayerSlot* pslot = NULL;
    for (i32 k = 0; k < 4; k++) {
        pslot = &g_gameReg->GetPlayer(k);
        if (pslot->HasJoinedRound() && !pslot->HasDropped() && !pslot->IsEliminated()) {
            count++;
        }
    }
    if (count <= 1) {
        CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        if (m_finishState == FINISH_STATE_DEFEAT && play->m_statusBar->m_levelOverlayActive == false
            && play->m_statusBar->m_quitConfirmationActive == false && m_localWarlord == NULL) {
            if (m_finishDelayTiming.Expired()) {
                play->OpenLevelOverlay(false);
            }
        }
    }

    if (m_countdownActive == false) {
        return 0;
    }

    if (m_finishState == FINISH_STATE_DEFEAT) {
        if (m_localWarlord != NULL) {
            return 0;
        }
        if (m_finishDelayTiming.Expired()) {
            if (g_gameReg->GetGameMode() == GAMEMODE_MULTIPLAYER) {

                (static_cast<CMulti*>(g_gameReg->GetCurrentState()))->m_roundComplete = true;
            }
            (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->OpenLevelOverlay(false);
            m_countdownActive = false;
            return 0;
        }
        return 0;
    }

    if (m_finishState == FINISH_STATE_VICTORY) {
        if (!m_finishDelayTiming.Expired()) {
            goto done;
        }
        if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ && m_localWarlord != NULL) {
            return 0;
        }
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->OpenLevelOverlay(false);
        m_countdownActive = false;
        return 0;
    }

    {
        CPlay* obj = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
            i32 idx = obj->ClearPlacedObjects();
            if (idx != -1) {
                CPlayerSlot* lastSlot = pslot;
                i32 i;
                for (i = 0; i < 4; i++) {
                    if (i != idx) {
                        if (g_curPlayer == i) {
                            BeginLevelFinish(FINISH_REASON_BATTLEZ_DEFEAT);
                        }
                        CPlayerSlot* slot = &g_gameReg->GetPlayer(i);
                        if (slot && slot->HasJoinedRound() && !slot->HasDropped()
                            && !slot->IsEliminated()) {
                            slot->SetEliminated(true);
                            CDynamic* out = NULL;
                            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(
                                    slot->GetWarlordObjectId(),
                                    out
                                )
                                && out) {
                                if (out->GetLogicRecord()->UserLogic()) {
                                    (static_cast<CWarlord*>(out->GetLogicRecord()->UserLogic()))
                                        ->SetDeath();
                                }
                            }
                            StartPlayerDefeatSequence(i);
                        }
                    } else {
                        if (g_curPlayer == i) {
                            g_gameReg->GetTriggerMgr()->BeginLevelFinish(
                                FINISH_REASON_BATTLEZ_VICTORY
                            );
                        }
                        if (lastSlot && lastSlot->HasJoinedRound() && !lastSlot->HasDropped()
                            && !lastSlot->IsEliminated()) {
                            CDynamic* out = NULL;
                            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(
                                    lastSlot->GetWarlordObjectId(),
                                    out
                                )
                                && out) {
                                if (out->GetLogicRecord()->UserLogic()) {
                                    (static_cast<CWarlord*>(out->GetLogicRecord()->UserLogic()))
                                        ->SetJoy();
                                }
                            }
                            StartPlayerVictorySequence(i);
                        }
                    }
                }
                g_gameReg->GetGameStats()->RecordFlagCapture(idx, i);
                return 0;
            }
        }

        if (m_actionOptionsMenu) {
            m_actionOptionsMenu->RefreshIfActive(deltaMs);
        }
        if (g_gameReg->GetGameMode() == GAMEMODE_BATTLEZ) {
            if (obj->m_levelTimeExpired != false && m_unitCountByPlayer[g_curPlayer] == 0) {
                BeginLevelFinish(FINISH_REASON_TIME_EXPIRED);
                return 0;
            }
        }
        if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
            if (m_unitCountByPlayer[g_curPlayer] != 0) {
                return 0;
            }
            if (obj->m_levelTimeExpired != false) {
                BeginLevelFinish(FINISH_REASON_TIME_EXPIRED);
            } else {
                BeginLevelFinish(FINISH_REASON_NO_GRUNTZ_REMAIN);
            }
            return 0;
        }

        if (m_gooTimer.Expired()) {
            obj->m_statusBar->AddWellGoo(1);
            m_gooTimer.Start(g_buteMgr.GetDword("Multiplayer", "TimePerGoo", 0x258));
        }

        if (m_resourceTimer.Expired()) {
            obj->m_statusBar->StartGruntMachine();
            m_resourceTimer.Start(g_buteMgr.GetDword("Multiplayer", "TimePerResource", 0x7530));
        }

        for (i32 i = 0; i < 4; i++) {
            if (i == g_curPlayer) {
                continue;
            }
            CPlayerSlot* slot = &g_gameReg->GetPlayer(i);
            if (slot->HasJoinedRound() && !slot->HasDropped() && !slot->IsEliminated()) {
                return 0;
            }
        }
        BeginLevelFinish(FINISH_REASON_BATTLEZ_VICTORY);
    }
done:
    return 0;
}

#define TRY_DETOUR_STEP(step, x, y, direction)                                                     \
    {                                                                                              \
        *pCell = *step.Set(x, y);                                                                  \
    }                                                                                              \
    {                                                                                              \
        i32 cell = g_gameReg->GetMapMgr()->CellFlagsAt(                                            \
            pCell->m_x >> TILE_SHIFT_PX,                                                           \
            pCell->m_y >> TILE_SHIFT_PX                                                            \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            return direction;                                                                      \
        }                                                                                          \
    }

#define TRY_DETOUR_DIAGONAL(step, ySide, xSide, x, y, direction)                                   \
    {                                                                                              \
        *pCell = *step.Set(x, y);                                                                  \
    }                                                                                              \
    {                                                                                              \
        i32 cell = g_gameReg->GetMapMgr()->CellFlagsAt(                                            \
            pCell->m_x >> TILE_SHIFT_PX,                                                           \
            pCell->m_y >> TILE_SHIFT_PX                                                            \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            ySide.Set(lastX, y);                                                                   \
            xSide.Set(x, lastY);                                                                   \
            sideY = g_gameReg->GetMapMgr()->CellFlagsAt(                                           \
                ySide.m_x >> TILE_SHIFT_PX,                                                        \
                ySide.m_y >> TILE_SHIFT_PX                                                         \
            );                                                                                     \
            i32 sideX = g_gameReg->GetMapMgr()->CellFlagsAt(                                       \
                xSide.m_x >> TILE_SHIFT_PX,                                                        \
                xSide.m_y >> TILE_SHIFT_PX                                                         \
            );                                                                                     \
            if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0                                             \
                && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {                                       \
                return direction;                                                                  \
            }                                                                                      \
        }                                                                                          \
    }

#define TRY_DETOUR_DIAGONAL_COPY(step, ySide, xSide, x, y, direction)                              \
    {                                                                                              \
        *pCell = *step.Set(x, y);                                                                  \
    }                                                                                              \
    {                                                                                              \
        i32 cell = g_gameReg->GetMapMgr()->CellFlagsAt(                                            \
            pCell->m_x >> TILE_SHIFT_PX,                                                           \
            pCell->m_y >> TILE_SHIFT_PX                                                            \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            Coord sideYStep = *ySide.Set(lastX, y);                                                \
            Coord sideXStep = *xSide.Set(x, lastY);                                                \
            sideY = g_gameReg->GetMapMgr()->CellFlagsAt(                                           \
                sideYStep.m_x >> TILE_SHIFT_PX,                                                    \
                sideYStep.m_y >> TILE_SHIFT_PX                                                     \
            );                                                                                     \
            i32 sideX = g_gameReg->GetMapMgr()->CellFlagsAt(                                       \
                sideXStep.m_x >> TILE_SHIFT_PX,                                                    \
                sideXStep.m_y >> TILE_SHIFT_PX                                                     \
            );                                                                                     \
            if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0                                             \
                && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {                                       \
                return direction;                                                                  \
            }                                                                                      \
        }                                                                                          \
    }

// @early-stop
RVA(0x0006f2f0, 0x5248)
GruntDirectionCell __stdcall FindDetourStep(
    CGrunt* grunt,
    i32 goalX,
    i32 goalY,
    i32 unusedX,
    i32 unusedY,
    GruntDirection dir,
    Coord* pCell,
    i32* pFlags
) {
    Coord northEastGoalNorthWestStep;
    Coord northEastGoalWestStep;
    Coord northEastGoalNorthEastStep;
    Coord northEastGoalEastStep;
    Coord northWestGoalNorthEastStep;
    Coord northWestGoalEastStep;
    Coord northWestGoalNorthWestStep;
    Coord northWestGoalWestStep;
    Coord northAlignedGoalNorthWestStep;
    Coord northAlignedGoalNorthEastStep;
    Coord northAlignedGoalWestStep;
    Coord northAlignedGoalEastStep;
    Coord southEastGoalSouthWestStep;
    Coord southEastGoalWestStep;
    Coord southEastGoalSouthEastStep;
    Coord southEastGoalEastStep;
    Coord southWestGoalSouthEastStep;
    Coord southWestGoalEastStep;
    Coord southWestGoalSouthWestStep;
    Coord southWestGoalWestStep;
    Coord southAlignedGoalSouthWestStep;
    Coord southAlignedGoalSouthEastStep;
    Coord southAlignedGoalWestStep;
    Coord southAlignedGoalEastStep;
    Coord eastSouthGoalNorthEastStep;
    Coord eastSouthGoalNorthStep;
    Coord eastSouthGoalSouthEastStep;
    Coord eastSouthGoalSouthStep;
    Coord eastNorthGoalSouthEastStep;
    Coord eastNorthGoalSouthStep;
    Coord eastNorthGoalNorthEastStep;
    Coord eastNorthGoalNorthStep;
    Coord eastAlignedGoalNorthEastStep;
    Coord eastAlignedGoalSouthEastStep;
    Coord eastAlignedGoalNorthStep;
    Coord eastAlignedGoalSouthStep;
    Coord westSouthGoalNorthWestStep;
    Coord westSouthGoalNorthStep;
    Coord westSouthGoalSouthWestStep;
    Coord westSouthGoalSouthStep;
    Coord westNorthGoalSouthWestStep;
    Coord westNorthGoalSouthStep;
    Coord westNorthGoalNorthWestStep;
    Coord westNorthGoalNorthStep;
    Coord westAlignedGoalNorthWestStep;
    Coord westAlignedGoalSouthWestStep;
    Coord westAlignedGoalNorthStep;
    Coord westAlignedGoalSouthStep;
    Coord northEastXDeltaLessNorthStep;
    Coord northEastXDeltaLessNorthWestStep;
    Coord northEastXDeltaLessEastStep;
    Coord northEastXDeltaLessSouthEastStep;
    Coord northEastXDeltaGreaterEastStep;
    Coord northEastXDeltaGreaterSouthEastStep;
    Coord northEastXDeltaGreaterNorthStep;
    Coord northEastXDeltaGreaterNorthWestStep;
    Coord northEastEqualDeltasNorthStep;
    Coord northEastEqualDeltasEastStep;
    Coord northEastEqualDeltasNorthWestStep;
    Coord northEastEqualDeltasSouthEastStep;
    Coord southEastXDeltaLessSouthStep;
    Coord southEastXDeltaLessSouthWestStep;
    Coord southEastXDeltaLessEastStep;
    Coord southEastXDeltaLessNorthEastStep;
    Coord southEastXDeltaGreaterEastStep;
    Coord southEastXDeltaGreaterNorthEastStep;
    Coord southEastXDeltaGreaterSouthStep;
    Coord southEastXDeltaGreaterSouthWestStep;
    Coord southEastEqualDeltasSouthStep;
    Coord southEastEqualDeltasEastStep;
    Coord southEastEqualDeltasSouthWestStep;
    Coord southEastEqualDeltasNorthEastStep;
    Coord northWestXDeltaLessNorthStep;
    Coord northWestXDeltaLessNorthEastStep;
    Coord northWestXDeltaLessWestStep;
    Coord northWestXDeltaLessSouthWestStep;
    Coord northWestXDeltaGreaterWestStep;
    Coord northWestXDeltaGreaterSouthWestStep;
    Coord northWestXDeltaGreaterNorthStep;
    Coord northWestXDeltaGreaterNorthEastStep;
    Coord northWestEqualDeltasNorthStep;
    Coord northWestEqualDeltasWestStep;
    Coord northWestEqualDeltasNorthEastStep;
    Coord northWestEqualDeltasSouthWestStep;
    Coord southWestXDeltaLessSouthStep;
    Coord southWestXDeltaLessSouthEastStep;
    Coord southWestXDeltaLessWestStep;
    Coord southWestXDeltaLessNorthWestStep;
    Coord southWestXDeltaGreaterWestStep;
    Coord southWestXDeltaGreaterNorthWestStep;
    Coord southWestXDeltaGreaterSouthStep;
    Coord southWestXDeltaGreaterSouthEastStep;
    Coord southWestEqualDeltasSouthStep;
    Coord southWestEqualDeltasWestStep;
    Coord southWestEqualDeltasSouthEastStep;
    Coord southWestEqualDeltasNorthWestStep;
    Coord northEastGoalNorthWestNorthSide;
    Coord northEastGoalNorthWestWestSide;
    Coord northEastGoalNorthEastNorthSide;
    Coord northEastGoalNorthEastEastSide;
    Coord northWestGoalNorthEastNorthSide;
    Coord northWestGoalNorthEastEastSide;
    Coord northWestGoalNorthWestNorthSide;
    Coord northWestGoalNorthWestWestSide;
    Coord northAlignedGoalNorthWestNorthSide;
    Coord northAlignedGoalNorthWestWestSide;
    Coord northAlignedGoalNorthEastNorthSide;
    Coord northAlignedGoalNorthEastEastSide;
    Coord southEastGoalSouthWestSouthSide;
    Coord southEastGoalSouthWestWestSide;
    Coord southEastGoalSouthEastSouthSide;
    Coord southEastGoalSouthEastEastSide;
    Coord southWestGoalSouthEastSouthSide;
    Coord southWestGoalSouthEastEastSide;
    Coord southWestGoalSouthWestSouthSide;
    Coord southWestGoalSouthWestWestSide;
    Coord southAlignedGoalSouthWestSouthSide;
    Coord southAlignedGoalSouthWestWestSide;
    Coord southAlignedGoalSouthEastSouthSide;
    Coord southAlignedGoalSouthEastEastSide;
    Coord eastSouthGoalNorthEastNorthSide;
    Coord eastSouthGoalNorthEastEastSide;
    Coord eastSouthGoalSouthEastSouthSide;
    Coord eastSouthGoalSouthEastEastSide;
    Coord eastNorthGoalSouthEastSouthSide;
    Coord eastNorthGoalSouthEastEastSide;
    Coord eastNorthGoalNorthEastNorthSide;
    Coord eastNorthGoalNorthEastEastSide;
    Coord eastAlignedGoalNorthEastNorthSide;
    Coord eastAlignedGoalNorthEastEastSide;
    Coord eastAlignedGoalSouthEastSouthSide;
    Coord eastAlignedGoalSouthEastEastSide;
    Coord westSouthGoalNorthWestNorthSide;
    Coord westSouthGoalNorthWestWestSide;
    Coord westSouthGoalSouthWestSouthSide;
    Coord westSouthGoalSouthWestWestSide;
    Coord westNorthGoalSouthWestSouthSide;
    Coord westNorthGoalSouthWestWestSide;
    Coord westNorthGoalNorthWestNorthSide;
    Coord westNorthGoalNorthWestWestSide;
    Coord westAlignedGoalNorthWestNorthSide;
    Coord westAlignedGoalNorthWestWestSide;
    Coord westAlignedGoalSouthWestSouthSide;
    Coord westAlignedGoalSouthWestWestSide;
    Coord northEastXDeltaLessNorthWestNorthSide;
    Coord northEastXDeltaLessNorthWestWestSide;
    Coord northEastXDeltaLessSouthEastSouthSide;
    Coord northEastXDeltaLessSouthEastEastSide;
    Coord northEastXDeltaGreaterSouthEastSouthSide;
    Coord northEastXDeltaGreaterSouthEastEastSide;
    Coord northEastXDeltaGreaterNorthWestNorthSide;
    Coord northEastXDeltaGreaterNorthWestWestSide;
    Coord northEastEqualDeltasNorthWestNorthSide;
    Coord northEastEqualDeltasNorthWestWestSide;
    Coord northEastEqualDeltasSouthEastSouthSide;
    Coord northEastEqualDeltasSouthEastEastSide;
    Coord southEastXDeltaLessSouthWestSouthSide;
    Coord southEastXDeltaLessSouthWestWestSide;
    Coord southEastXDeltaLessNorthEastNorthSide;
    Coord southEastXDeltaLessNorthEastEastSide;
    Coord southEastXDeltaGreaterNorthEastNorthSide;
    Coord southEastXDeltaGreaterNorthEastEastSide;
    Coord southEastXDeltaGreaterSouthWestSouthSide;
    Coord southEastXDeltaGreaterSouthWestWestSide;
    Coord southEastEqualDeltasSouthWestSouthSide;
    Coord southEastEqualDeltasSouthWestWestSide;
    Coord southEastEqualDeltasNorthEastNorthSide;
    Coord southEastEqualDeltasNorthEastEastSide;
    Coord northWestXDeltaLessNorthEastNorthSide;
    Coord northWestXDeltaLessNorthEastEastSide;
    Coord northWestXDeltaLessSouthWestSouthSide;
    Coord northWestXDeltaLessSouthWestWestSide;
    Coord northWestXDeltaGreaterSouthWestSouthSide;
    Coord northWestXDeltaGreaterSouthWestWestSide;
    Coord northWestXDeltaGreaterNorthEastNorthSide;
    Coord northWestXDeltaGreaterNorthEastEastSide;
    Coord northWestEqualDeltasNorthEastNorthSide;
    Coord northWestEqualDeltasNorthEastEastSide;
    Coord northWestEqualDeltasSouthWestSouthSide;
    Coord northWestEqualDeltasSouthWestWestSide;
    Coord southWestXDeltaLessSouthEastSouthSide;
    Coord southWestXDeltaLessSouthEastEastSide;
    Coord southWestXDeltaLessNorthWestNorthSide;
    Coord southWestXDeltaLessNorthWestWestSide;
    Coord southWestXDeltaGreaterNorthWestNorthSide;
    Coord southWestXDeltaGreaterNorthWestWestSide;
    Coord southWestXDeltaGreaterSouthEastSouthSide;
    Coord southWestXDeltaGreaterSouthEastEastSide;
    Coord southWestEqualDeltasSouthEastSouthSide;
    Coord southWestEqualDeltasSouthEastEastSide;
    Coord southWestEqualDeltasNorthWestNorthSide;
    Coord southWestEqualDeltasNorthWestWestSide;

    i32 sideY;
    Coord entrance = grunt->EntrancePx();
    if (entrance.m_x == goalX && entrance.m_y == goalY) {
        return None;
    }
    i32 blockedMask = grunt->GetArrivalFlags() | BRICKZ_CELL_OCCUPIED;
    i32 lastX = grunt->m_lastTilePx.m_x;
    i32 lastY = grunt->m_lastTilePx.m_y;
    i32 passableMask = grunt->m_passableMask;
    switch (dir) {
        case DIR_NORTH:
            if (grunt->EntrancePx().m_x < goalX) {
                {
                    *pCell =
                        *northEastGoalNorthWestStep.Set(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX);
                }
                {
                    i32 cell = g_gameReg->GetMapMgr()->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        northEastGoalNorthWestNorthSide.Set(lastX, (lastY - TILE_SIZE_PX));
                        northEastGoalNorthWestWestSide.Set((lastX - TILE_SIZE_PX), lastY);
                        sideY = g_gameReg->GetMapMgr()->CellFlagsAt(
                            northEastGoalNorthWestNorthSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthWestNorthSide.m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->m_tileGrid->CellFlagsAt(
                            northEastGoalNorthWestWestSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthWestWestSide.m_y >> TILE_SHIFT_PX
                        );
                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return NW;
                        }
                    }
                }
                TRY_DETOUR_STEP(northEastGoalWestStep, lastX - TILE_SIZE_PX, lastY, W);
                {
                    *pCell =
                        *northEastGoalNorthEastStep.Set(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX);
                }
                {
                    i32 cell = g_gameReg->m_tileGrid->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        northEastGoalNorthEastNorthSide.Set(lastX, (lastY - TILE_SIZE_PX));
                        northEastGoalNorthEastEastSide.Set((lastX + TILE_SIZE_PX), lastY);
                        sideY = g_gameReg->GetMapMgr()->CellFlagsAt(
                            northEastGoalNorthEastNorthSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthEastNorthSide.m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->GetMapMgr()->CellFlagsAt(
                            northEastGoalNorthEastEastSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthEastEastSide.m_y >> TILE_SHIFT_PX
                        );
                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return NE;
                        }
                    }
                }
                TRY_DETOUR_STEP(northEastGoalEastStep, lastX + TILE_SIZE_PX, lastY, E);
                return None;
            } else if (grunt->EntrancePx().m_x > goalX) {
                TRY_DETOUR_DIAGONAL(
                    northWestGoalNorthEastStep,
                    northWestGoalNorthEastNorthSide,
                    northWestGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_STEP(northWestGoalEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(
                    northWestGoalNorthWestStep,
                    northWestGoalNorthWestNorthSide,
                    northWestGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_STEP(northWestGoalWestStep, lastX - TILE_SIZE_PX, lastY, W);
                return None;
            } else {
                TRY_DETOUR_DIAGONAL(
                    northAlignedGoalNorthWestStep,
                    northAlignedGoalNorthWestNorthSide,
                    northAlignedGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_DIAGONAL(
                    northAlignedGoalNorthEastStep,
                    northAlignedGoalNorthEastNorthSide,
                    northAlignedGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_STEP(northAlignedGoalWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_STEP(northAlignedGoalEastStep, lastX + TILE_SIZE_PX, lastY, E);
                return None;
            }
            break;
        case DIR_SOUTH:
            if (grunt->EntrancePx().m_x < goalX) {
                TRY_DETOUR_DIAGONAL(
                    southEastGoalSouthWestStep,
                    southEastGoalSouthWestSouthSide,
                    southEastGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_STEP(southEastGoalWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(
                    southEastGoalSouthEastStep,
                    southEastGoalSouthEastSouthSide,
                    southEastGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(southEastGoalEastStep, lastX + TILE_SIZE_PX, lastY, E);
                return None;
            } else if (grunt->EntrancePx().m_x > goalX) {
                TRY_DETOUR_DIAGONAL(
                    southWestGoalSouthEastStep,
                    southWestGoalSouthEastSouthSide,
                    southWestGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(southWestGoalEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(
                    southWestGoalSouthWestStep,
                    southWestGoalSouthWestSouthSide,
                    southWestGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_STEP(southWestGoalWestStep, lastX - TILE_SIZE_PX, lastY, W);
            } else {
                TRY_DETOUR_DIAGONAL(
                    southAlignedGoalSouthWestStep,
                    southAlignedGoalSouthWestSouthSide,
                    southAlignedGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_DIAGONAL(
                    southAlignedGoalSouthEastStep,
                    southAlignedGoalSouthEastSouthSide,
                    southAlignedGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(southAlignedGoalWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_STEP(southAlignedGoalEastStep, lastX + TILE_SIZE_PX, lastY, E);
            }
            break;
        case DIR_EAST:
            if (grunt->EntrancePx().m_y < goalY) {
                TRY_DETOUR_DIAGONAL(
                    eastSouthGoalNorthEastStep,
                    eastSouthGoalNorthEastNorthSide,
                    eastSouthGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_STEP(eastSouthGoalNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(
                    eastSouthGoalSouthEastStep,
                    eastSouthGoalSouthEastSouthSide,
                    eastSouthGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(eastSouthGoalSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                return None;
            } else if (grunt->EntrancePx().m_y > goalY) {
                TRY_DETOUR_DIAGONAL(
                    eastNorthGoalSouthEastStep,
                    eastNorthGoalSouthEastSouthSide,
                    eastNorthGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(eastNorthGoalSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(
                    eastNorthGoalNorthEastStep,
                    eastNorthGoalNorthEastNorthSide,
                    eastNorthGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_STEP(eastNorthGoalNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                return None;
            } else {
                TRY_DETOUR_DIAGONAL(
                    eastAlignedGoalNorthEastStep,
                    eastAlignedGoalNorthEastNorthSide,
                    eastAlignedGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_DIAGONAL(
                    eastAlignedGoalSouthEastStep,
                    eastAlignedGoalSouthEastSouthSide,
                    eastAlignedGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(eastAlignedGoalNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(eastAlignedGoalSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                return None;
            }
            break;
        case DIR_WEST:
            if (grunt->EntrancePx().m_y < goalY) {
                TRY_DETOUR_DIAGONAL(
                    westSouthGoalNorthWestStep,
                    westSouthGoalNorthWestNorthSide,
                    westSouthGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_STEP(westSouthGoalNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                {
                    *pCell =
                        *westSouthGoalSouthWestStep.Set(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX);
                }
                {
                    i32 cell = g_gameReg->GetMapMgr()->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        westSouthGoalSouthWestSouthSide.Set(lastX, (lastY + TILE_SIZE_PX));
                        westSouthGoalSouthWestWestSide.Set((lastX - TILE_SIZE_PX), lastY);
                        sideY = g_gameReg->GetMapMgr()->CellFlagsAt(
                            westSouthGoalSouthWestSouthSide.m_x >> TILE_SHIFT_PX,
                            westSouthGoalSouthWestSouthSide.m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->m_tileGrid->CellFlagsAt(
                            westSouthGoalSouthWestWestSide.m_x >> TILE_SHIFT_PX,
                            westSouthGoalSouthWestWestSide.m_y >> TILE_SHIFT_PX
                        );
                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return SW;
                        }
                    }
                }
                TRY_DETOUR_STEP(westSouthGoalSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                return None;
            } else if (grunt->EntrancePx().m_y > goalY) {
                TRY_DETOUR_DIAGONAL(
                    westNorthGoalSouthWestStep,
                    westNorthGoalSouthWestSouthSide,
                    westNorthGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_STEP(westNorthGoalSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(
                    westNorthGoalNorthWestStep,
                    westNorthGoalNorthWestNorthSide,
                    westNorthGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_STEP(westNorthGoalNorthStep, lastX, lastY - TILE_SIZE_PX, N);
            } else {
                TRY_DETOUR_DIAGONAL(
                    westAlignedGoalNorthWestStep,
                    westAlignedGoalNorthWestNorthSide,
                    westAlignedGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_DIAGONAL(
                    westAlignedGoalSouthWestStep,
                    westAlignedGoalSouthWestSouthSide,
                    westAlignedGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_STEP(westAlignedGoalNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(westAlignedGoalSouthStep, lastX, lastY + TILE_SIZE_PX, S);
            }
            break;
        case DIR_NORTHEAST: {
            i32 deltaY = goalY - grunt->EntrancePx().m_y;
            i32 deltaX = grunt->EntrancePx().m_x - goalX;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(northEastXDeltaLessNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaLessNorthWestStep,
                    northEastXDeltaLessNorthWestNorthSide,
                    northEastXDeltaLessNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_STEP(northEastXDeltaLessEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaLessSouthEastStep,
                    northEastXDeltaLessSouthEastSouthSide,
                    northEastXDeltaLessSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(northEastXDeltaGreaterEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaGreaterSouthEastStep,
                    northEastXDeltaGreaterSouthEastSouthSide,
                    northEastXDeltaGreaterSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(northEastXDeltaGreaterNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaGreaterNorthWestStep,
                    northEastXDeltaGreaterNorthWestNorthSide,
                    northEastXDeltaGreaterNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                return None;
            } else {
                TRY_DETOUR_STEP(northEastEqualDeltasNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(northEastEqualDeltasEastStep, lastX + TILE_SIZE_PX, lastY, E);
                {
                    *pCell = *northEastEqualDeltasNorthWestStep.Set(
                        lastX - TILE_SIZE_PX,
                        lastY - TILE_SIZE_PX
                    );
                }
                {
                    i32 cell = g_gameReg->GetMapMgr()->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        Coord* sideYStep = northEastEqualDeltasNorthWestNorthSide.Set(
                            lastX,
                            (lastY - TILE_SIZE_PX)
                        );
                        Coord* sideXStep = northEastEqualDeltasNorthWestWestSide.Set(
                            (lastX - TILE_SIZE_PX),
                            lastY
                        );
                        i32 sideY = g_gameReg->m_tileGrid->CellFlagsAt(
                            sideYStep->m_x >> TILE_SHIFT_PX,
                            sideYStep->m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->GetMapMgr()->CellFlagsAt(
                            sideXStep->m_x >> TILE_SHIFT_PX,
                            sideXStep->m_y >> TILE_SHIFT_PX
                        );

                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return NW;
                        }
                    }
                }
                TRY_DETOUR_DIAGONAL_COPY(
                    northEastEqualDeltasSouthEastStep,
                    northEastEqualDeltasSouthEastSouthSide,
                    northEastEqualDeltasSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
            }
            break;
        }
        case DIR_SOUTHEAST: {
            i32 deltaY = grunt->EntrancePx().m_y - goalY;
            i32 deltaX = grunt->EntrancePx().m_x - goalX;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(southEastXDeltaLessSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaLessSouthWestStep,
                    southEastXDeltaLessSouthWestSouthSide,
                    southEastXDeltaLessSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_STEP(southEastXDeltaLessEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaLessNorthEastStep,
                    southEastXDeltaLessNorthEastNorthSide,
                    southEastXDeltaLessNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                return None;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(southEastXDeltaGreaterEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaGreaterNorthEastStep,
                    southEastXDeltaGreaterNorthEastNorthSide,
                    southEastXDeltaGreaterNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_STEP(southEastXDeltaGreaterSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaGreaterSouthWestStep,
                    southEastXDeltaGreaterSouthWestSouthSide,
                    southEastXDeltaGreaterSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                return None;
            } else {
                TRY_DETOUR_STEP(southEastEqualDeltasSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_STEP(southEastEqualDeltasEastStep, lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastEqualDeltasSouthWestStep,
                    southEastEqualDeltasSouthWestSouthSide,
                    southEastEqualDeltasSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastEqualDeltasNorthEastStep,
                    southEastEqualDeltasNorthEastNorthSide,
                    southEastEqualDeltasNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
            }
            break;
        }
        case DIR_NORTHWEST: {
            i32 deltaY = goalY - grunt->EntrancePx().m_y;
            i32 deltaX = goalX - grunt->EntrancePx().m_x;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(northWestXDeltaLessNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaLessNorthEastStep,
                    northWestXDeltaLessNorthEastNorthSide,
                    northWestXDeltaLessNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_STEP(northWestXDeltaLessWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaLessSouthWestStep,
                    northWestXDeltaLessSouthWestSouthSide,
                    northWestXDeltaLessSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(northWestXDeltaGreaterWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaGreaterSouthWestStep,
                    northWestXDeltaGreaterSouthWestSouthSide,
                    northWestXDeltaGreaterSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                TRY_DETOUR_STEP(northWestXDeltaGreaterNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaGreaterNorthEastStep,
                    northWestXDeltaGreaterNorthEastNorthSide,
                    northWestXDeltaGreaterNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                return None;
            } else {
                TRY_DETOUR_STEP(northWestEqualDeltasNorthStep, lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(northWestEqualDeltasWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestEqualDeltasNorthEastStep,
                    northWestEqualDeltasNorthEastNorthSide,
                    northWestEqualDeltasNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NE
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestEqualDeltasSouthWestStep,
                    northWestEqualDeltasSouthWestSouthSide,
                    northWestEqualDeltasSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SW
                );
                return None;
            }
            break;
        }
        case DIR_SOUTHWEST: {
            i32 deltaY = grunt->EntrancePx().m_y - goalY;
            i32 deltaX = goalX - grunt->EntrancePx().m_x;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(southWestXDeltaLessSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaLessSouthEastStep,
                    southWestXDeltaLessSouthEastSouthSide,
                    southWestXDeltaLessSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_STEP(southWestXDeltaLessWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaLessNorthWestStep,
                    southWestXDeltaLessNorthWestNorthSide,
                    southWestXDeltaLessNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                return None;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(southWestXDeltaGreaterWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaGreaterNorthWestStep,
                    southWestXDeltaGreaterNorthWestNorthSide,
                    southWestXDeltaGreaterNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
                TRY_DETOUR_STEP(southWestXDeltaGreaterSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaGreaterSouthEastStep,
                    southWestXDeltaGreaterSouthEastSouthSide,
                    southWestXDeltaGreaterSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                return None;
            } else {
                TRY_DETOUR_STEP(southWestEqualDeltasSouthStep, lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_STEP(southWestEqualDeltasWestStep, lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestEqualDeltasSouthEastStep,
                    southWestEqualDeltasSouthEastSouthSide,
                    southWestEqualDeltasSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    SE
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestEqualDeltasNorthWestStep,
                    southWestEqualDeltasNorthWestNorthSide,
                    southWestEqualDeltasNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    NW
                );
            }
            break;
        }
        default:
            break;
    }
    return None;
}

// @early-stop
RVA(0x00075af0, 0x111)
CGrunt* CGruntMgr::FindGruntAtPoint(
    i32 worldX,
    i32 worldY,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    b32 requireExactPosition
) {
    i32 tileX = worldX >> TILE_SHIFT_PX;
    i32 tileY = worldY >> TILE_SHIFT_PX;
    CGruntzMapMgr* tileGrid = g_gameReg->GetMapMgr();
    i32 packedIdentity = tileGrid->OccupantAt(tileX, tileY);
    if (packedIdentity == -1) {
        return NULL;
    }
    i32 playerIndex = GruntIdentity::UnpackPlayerIndex(packedIdentity);
    i32 unitIndex = GruntIdentity::UnpackUnitIndex(packedIdentity);
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return NULL;
    }

    if (requireExactPosition == false) {
        CDynamic* object = grunt->GetSpriteObject();
        RECT queryBounds;
        queryBounds.top = worldY - GRUNT_BODY_HALF_PX;
        queryBounds.bottom = worldY + GRUNT_BODY_HALF_PX;
        queryBounds.left = worldX - GRUNT_BODY_HALF_PX;
        queryBounds.right = worldX + GRUNT_BODY_HALF_PX;
        i32 gruntLeft = object->m_screenX - GRUNT_BODY_HALF_PX;
        i32 gruntTop = object->m_screenY - GRUNT_BODY_HALF_PX;
        if (queryBounds.left > gruntLeft + GRUNT_BODY_HALF_PX * 2 || queryBounds.right < gruntLeft
            || queryBounds.top > gruntTop + GRUNT_BODY_HALF_PX * 2
            || queryBounds.bottom < gruntTop) {
            return NULL;
        }
        *outPlayerIndex = playerIndex;
        *outUnitIndex = unitIndex;
        return grunt;
    }
    CDynamic* object = grunt->GetSpriteObject();
    if (object->m_screenX != worldX || object->m_screenY != worldY) {
        return NULL;
    }
    *outPlayerIndex = playerIndex;
    *outUnitIndex = unitIndex;
    return grunt;
}

RVA(0x00075c60, 0x1ba)
CGrunt* CGruntMgr::FindGruntInArea(
    i32 worldX,
    i32 worldY,
    RECT* tileExtents,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    RECT* collisionBounds
) {
    i32 tcol = worldX >> TILE_SHIFT_PX;
    i32 trow = worldY >> TILE_SHIFT_PX;
    RECT rc;
    if (collisionBounds) {
        CopyRect(&rc, collisionBounds);
    } else {
        SetRect(
            &rc,
            worldX - tileExtents->left * TILE_SIZE_PX - GRUNT_BODY_HALF_PX,
            worldY - tileExtents->top * TILE_SIZE_PX - GRUNT_BODY_HALF_PX,
            tileExtents->right * TILE_SIZE_PX + worldX + GRUNT_BODY_HALF_PX,
            tileExtents->bottom * TILE_SIZE_PX + worldY + GRUNT_BODY_HALF_PX
        );
    }
    i32 x = tcol - tileExtents->left - 1;
    i32 xEnd = tileExtents->right + tcol + 1;

    if (static_cast<u32>(x) <= static_cast<u32>(xEnd)) {
        do {
            i32 y = trow - tileExtents->top - 1;
            i32 yEnd = tileExtents->bottom + trow + 1;
            for (; static_cast<u32>(y) <= static_cast<u32>(yEnd); y++) {
                if (static_cast<u32>(x) >= static_cast<u32>(g_gameReg->GetMapMgr()->GetWidth())) {
                    continue;
                }
                if (static_cast<u32>(y) >= static_cast<u32>(g_gameReg->GetMapMgr()->GetHeight())) {
                    continue;
                }
                i32 val = g_gameReg->GetMapMgr()->OccupantAt(x, y);
                if (val == -1) {
                    continue;
                }
                i32 playerIndex = GruntIdentity::UnpackPlayerIndex(val);
                i32 unitIndex = GruntIdentity::UnpackUnitIndex(val);
                CGrunt* g = UnitAt(playerIndex, unitIndex);
                if (!g) {
                    continue;
                }
                if (!g->IsEntranceCommitted()) {
                    continue;
                }
                i32 sx = g->GetSpriteObject()->m_screenX - GRUNT_BODY_HALF_PX;
                i32 sy = g->GetSpriteObject()->m_screenY - GRUNT_BODY_HALF_PX;
                i32 sx2 = sx + GRUNT_BODY_HALF_PX * 2;
                i32 sy2 = sy + GRUNT_BODY_HALF_PX * 2;
                if (rc.left <= sx2 && rc.right >= sx && rc.top <= sy2 && rc.bottom >= sy) {
                    *outPlayerIndex = playerIndex;
                    *outUnitIndex = unitIndex;
                    return g;
                }
            }
            x++;
        } while (static_cast<u32>(x) <= static_cast<u32>(xEnd));
    }
    return NULL;
}

static inline CDynamic* LookupSpyObject(i32 objectId) {
    CDynamic* found = NULL;
    CDynamic* object = NULL;
    if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(objectId, found)) {
        object = found;
    }
    return object;
}

RVA(0x00075e90, 0x1400)
i32 CGruntMgr::GruntUsingItem(
    i32 playerIndex,
    i32 unitIndex,
    i32 tileX,
    i32 tileY,
    i32 toolType,
    i32 cue
) {
    CGrunt* unit = UnitAt(playerIndex, unitIndex);
    CPlay* state = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CGameLevel* grid = m_world->GetLevel();

    TileCollisionKind cellType = grid->LookupTile(tileX, tileY);

    i32 px = TileCenterPixel(tileX);
    i32 py = TileCenterPixel(tileY);

    switch (toolType) {
        case PICKUP_SHOVEL:
            if (cue == ANIM_EVENT_NO_ANIMATION) {
                return 1;
            }
            if (cue == ANIM_EVENT_EFFECT_FRAME) {
                POINT pt;
                SET_POINT_COMPONENTS(pt, px, py);
                if (PtInRect(g_gameReg->GetViewBounds(), pt)) {
                    CreateParticlez(m_world->ChildGroup(), px, py, "LEVEL_DIRT", "GAME_DIRT");
                }
                return 1;
            }
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return 1;
            }

            if (cellType == TILEKIND_COVERED_POWERUP) {
                CCoveredPowerupLogic* found =
                    static_cast<CCoveredPowerupLogic*>(state->GetTileTriggers()->FindLogic(
                        CellKey(tileX, tileY),
                        TRIGID_COVERED_POWERUP_26
                    ));
                if (found != NULL) {
                    found->UncoverPickup(TILEKIND_COVERED_POWERUP);
                    state->GetTileTriggers()->RemoveTrigger(found);
                    return 1;
                }
                i32 uncovered = m_world->m_level->m_mainPlane->GetTileHandle(tileX, tileY) + 1;
                g_gameReg->SetTileHandle(tileX, tileY, uncovered);
                return 1;
            }
            if (cellType == TILEKIND_REVEALED_POWERUP) {
                i32 recovered = m_world->m_level->m_mainPlane->GetTileHandle(tileX, tileY) - 1;
                g_gameReg->SetTileHandle(tileX, tileY, recovered);
                return 1;
            }
            return 0;

        case PICKUP_GAUNTLETZ:
            if (cue == ANIM_EVENT_NO_ANIMATION) {
                return 1;
            }
            if (cue == ANIM_EVENT_EFFECT_FRAME) {
                POINT pt;
                SET_POINT_COMPONENTS(pt, px, py);
                if (PtInRect(g_gameReg->GetViewBounds(), pt)) {
                    switch (cellType) {
                        case TILEKIND_GAUNTLET_ROCK_A:
                        case TILEKIND_GAUNTLET_ROCK_B:
                        case TILEKIND_GIANT_ROCK:
                            m_world->SoundRegistry()->PlaySound("LEVEL_GAUNTLETROCK1");
                            return 1;
                        case TILEKIND_GAUNTLET_BRICK_A:
                        case TILEKIND_GAUNTLET_BRICK_B:
                        case TILEKIND_GAUNTLET_BRICK_C:
                            m_world->SoundRegistry()->PlaySound("GAME_GAUNTLETBRICK1");
                            return 1;
                    }
                    return 0;
                }
                return 1;
            }
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return 1;
            }

            if (cellType == TILEKIND_GAUNTLET_ROCK_A || cellType == TILEKIND_GAUNTLET_ROCK_B) {
                CCoveredPowerupLogic* found =
                    static_cast<CCoveredPowerupLogic*>(state->GetTileTriggers()->FindLogic(
                        CellKey(tileX, tileY),
                        TRIGID_COVERED_POWERUP_26
                    ));
                if (found != NULL) {
                    found->UncoverPickup(cellType);
                    state->GetTileTriggers()->RemoveTrigger(found);
                } else if (cellType == TILEKIND_GAUNTLET_ROCK_A) {
                    g_gameReg->SetTileHandle(tileX, tileY, 0x5a);
                } else {
                    g_gameReg->SetTileHandle(tileX, tileY, 0x5b);
                }
            } else if (cellType == TILEKIND_GIANT_ROCK) {
                CGiantRockLogic* rock = state->GetTileTriggers()->GetGiantRock(tileX, tileY);
                if (rock == NULL) {
                    CString diag;
                    diag.Format("No giant rock logic found at: x=%d, y=%d", px, py);
                    g_gameReg->DisplayMessage(static_cast<const char*>(diag));
                    g_gameReg->ReportError(
                        IDX(TRIGERR_LOOKUP_MISS),
                        IDX(TRIGSITE_ARRIVAL_GIANT_ROCK)
                    );
                    return 0;
                }
                rock->BreakRock();
                state->GetTileTriggers()->RemoveTrigger(rock);
                return 1;
            } else if (cellType == TILEKIND_GAUNTLET_BRICK_A
                       || cellType == TILEKIND_GAUNTLET_BRICK_B
                       || cellType == TILEKIND_GAUNTLET_BRICK_C) {
                CBrickzLogic* event = state->GetTileTriggers()->FindBrickStackAt(tileX, tileY);
                if (event->BreakTopBrick(unit) != 0) {
                    state->GetTileTriggers()->RemoveBrickz(event);
                }
                return 1;
            } else {
                return 0;
            }

            {
                POINT pt;
                SET_POINT_COMPONENTS(pt, px, py);
                if (PtInRect(g_gameReg->GetViewBounds(), pt)) {
                    CSprite* particle = m_world->ChildGroup()->CreateSprite(
                        0,
                        px,
                        py,
                        SORTKEY_ACTOR_BEHIND,
                        "Particlez",
                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                    );
                    if (particle != NULL) {
                        particle->SetImageSetByName("LEVEL_ROCKBREAK");
                        particle->SetAnimationByName("LEVEL_ROCKBREAK", 0);
                        m_world->SoundRegistry()->PlaySound("LEVEL_ROCKBREAK");
                    }
                }
            }
            return 1;

        case PICKUP_GOOBER: {
            if (cue != ANIM_EVENT_TOOL_APPLIES && cue != ANIM_EVENT_NO_ANIMATION) {
                return 1;
            }
            i32 gaugePoints = 25;
            i32 removed = 0;
            POSITION pos = GetPuddleHeadPosition();
            while (removed == 0 && pos != NULL) {
                POSITION current = pos;
                CGruntPuddle* puddle = GetNextPuddle(pos);
                if (puddle->GetTileX() == tileX && puddle->GetTileY() == tileY) {
                    if (cue == ANIM_EVENT_NO_ANIMATION) {
                        puddle->m_wwdObject->Show();
                        puddle->SetBute("B");
                        puddle->m_placed = true;
                        puddle->m_pending = false;
                        puddle->SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2", 0);
                        return 1;
                    }
                    gaugePoints = puddle->m_gaugePoints;
                    puddle->m_wwdObject->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    RemovePuddleAt(current);
                    removed = 1;
                }
            }
            if (removed != 0) {
                if (playerIndex != g_curPlayer) {
                    return 1;
                }
                static_cast<CPlay*>(g_gameReg->GetCurrentState())
                    ->m_statusBar->AddWellGoo(gaugePoints);
                return 1;
            }
            return 1;
        }

        case PICKUP_SPY: {
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return 1;
            }
            for (i32 ring = 0, span = 1; ring < 2; ring++, span += 2) {
                i32 firstRow = tileY - ring;
                for (i32 col = 0; col < span + 2; col++) {
                    i32 x = tileX - ring - 1 + col;
                    i32 y = firstRow - 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != 0
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->ChildGroup(),
                            TileCenterPixel(x),
                            TileCenterPixel(y),
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            2,
                            true
                        );
                    }

                    i32 objectId = g_gameReg->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetPickupType() == PICKUP_TOYBOX) {
                                icon->SetPlayerIndex(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->ChildGroup(),
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        2,
                                        true
                                    );
                                    CSprite* peek = m_world->ChildGroup()->CreateSprite(
                                        0,
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_GRUNT_HUD,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(IDX(icon->GetToyType()));
                                    }
                                }
                            }
                        }
                    }

                    y = tileY + ring + 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != 0
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->ChildGroup(),
                            TileCenterPixel(x),
                            TileCenterPixel(y),
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            2,
                            true
                        );
                    }

                    objectId = g_gameReg->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetPickupType() == PICKUP_TOYBOX) {
                                icon->SetPlayerIndex(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->ChildGroup(),
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        2,
                                        true
                                    );
                                    CSprite* peek = m_world->ChildGroup()->CreateSprite(
                                        0,
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_GRUNT_HUD,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(IDX(icon->GetToyType()));
                                    }
                                }
                            }
                        }
                    }
                }

                for (i32 row = 0; row < span; row++) {
                    i32 y = firstRow + row;
                    i32 x = tileX - ring - 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != 0
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->ChildGroup(),
                            TileCenterPixel(x),
                            TileCenterPixel(y),
                            SORTKEY_GRUNT_HUD,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            2,
                            true
                        );
                    }

                    i32 objectId = g_gameReg->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetPickupType() == PICKUP_TOYBOX) {
                                icon->SetPlayerIndex(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->ChildGroup(),
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        2,
                                        true
                                    );
                                    CSprite* peek = m_world->ChildGroup()->CreateSprite(
                                        0,
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_OVERLAY,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(IDX(icon->GetToyType()));
                                    }
                                }
                            }
                        }
                    }

                    x = tileX + ring + 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != 0
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->ChildGroup(),
                            TileCenterPixel(x),
                            TileCenterPixel(y),
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            2,
                            true
                        );
                    }

                    objectId = g_gameReg->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetPickupType() == PICKUP_TOYBOX) {
                                icon->SetPlayerIndex(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->ChildGroup(),
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        2,
                                        true
                                    );
                                    CSprite* peek = m_world->ChildGroup()->CreateSprite(
                                        0,
                                        TileCenterPixel(x),
                                        TileCenterPixel(y),
                                        SORTKEY_OVERLAY,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(IDX(icon->GetToyType()));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            return 1;
        }

        case PICKUP_BRICK:
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return 1;
            }
            if (cellType == TILEKIND_HIDDEN_POWERUP) {
                BrickTileId brickTile;
                switch (unit->m_brickPickupType) {
                    case PICKUP_REDBRICK:
                        brickTile = BRICKTILE_RED_1;
                        break;
                    case PICKUP_GOLDBRICK:
                        brickTile = BRICKTILE_GOLD_1;
                        break;
                    case PICKUP_BLUEBRICK:
                        brickTile = BRICKTILE_BLUE_1;
                        break;
                    case PICKUP_BLACKBRICK:
                        brickTile = BRICKTILE_BLACK_1;
                        break;
                    default:
                        brickTile = BRICKTILE_BROWN_1;
                        break;
                }
                if (state->GetTileTriggers()
                        ->AddBrickz(brickTile, tileX, tileY, CellKey(tileX, tileY), playerIndex)
                    == NULL) {
                    return 0;
                }
                unit->m_pendingTriggerPx.m_x = px;
                unit->m_brickPickupType = PICKUP_BROWNBRICK;
                unit->m_pendingPickupType = PICKUP_INVALID;
                unit->m_pendingTriggerPx.m_y = py;
                unit->m_pendingTrigger = true;
                return 1;
            }
            if (cellType == TILEKIND_GAUNTLET_BRICK_A || cellType == TILEKIND_GAUNTLET_BRICK_B) {
                CBrickzLogic* event = state->GetTileTriggers()->FindBrickStackAt(tileX, tileY);
                if (event->AddBrick(unit->m_brickPickupType, static_cast<PlayerSlot>(playerIndex))
                    == 0) {
                    return 0;
                }
                unit->m_brickPickupType = PICKUP_BROWNBRICK;
                unit->m_pendingPickupType = PICKUP_INVALID;
                if (cellType == TILEKIND_GAUNTLET_BRICK_A) {
                    unit->m_pendingTriggerPx.Set(px, py);
                    unit->m_pendingTrigger = true;
                }
                return 1;
            }
            return 0;

        case PICKUP_TOOB: {
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return 1;
            }
            CDynamic* sprite = unit->GetSpriteObject();
            i32 waterX = sprite->m_screenX;
            i32 waterY = sprite->m_screenY;
            if (::PtInRect(g_gameReg->GetViewBounds(), waterX, waterY)) {
                CSprite* splash = m_world->ChildGroup()->CreateSprite(
                    0,
                    waterX,
                    waterY,
                    SORTKEY_ACTOR_BEHIND,
                    "Particlez",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                if (splash != NULL) {
                    splash->SetImageSetByName("GAME_WATER");
                    splash->SetAnimationByName("GAME_WATER", 0);
                    m_world->SoundRegistry()->PlaySound("GAME_WATERSPLASH");
                }
            }
            return 1;
        }
    }
    return 0;
}

RVA(0x00077df0, 0x13d)
CGrunt* CGruntMgr::GetClosestEnemyGrunt(CGrunt* w) {
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    Coord lastTilePx = w->LastTilePx();
    i32 tileX = lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 tileY = lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 i = 0;
    CGrunt** rowPtr = m_units;
    for (; i < PLAYER_SLOT_COUNT; i++, rowPtr += TM_UNITS_PER_PLAYER) {
        if (i != w->GetPlayerIndex()) {
            CGrunt** colPtr = rowPtr;
            i32 j = TM_UNITS_PER_PLAYER;
            do {
                CGrunt* cell = *colPtr;
                if (cell && cell->IsEntranceCommitted() != false
                    && cell->GetPowerupType() != GRUNT_GHOST) {
                    i32 dx = (cell->GetSpriteObject()->m_screenX >> TILE_SHIFT_PX) - tileX;
                    i32 dy = (cell->GetSpriteObject()->m_screenY >> TILE_SHIFT_PX) - tileY;
                    i32 dist = SquaredDistance(dx, dy);
                    if (dist < bestDist) {
                        best = cell;
                        bestDist = dist;
                    }
                }
                colPtr++;
            } while (--j != 0);
        }
    }
    RECT rc = AttackTileNeighborhood(w);
    if (best) {
        Coord bestPos = ScreenPosition(best->GetSpriteObject());
        POINT pt;
        pt.x = bestPos.m_x >> TILE_SHIFT_PX;
        pt.y = bestPos.m_y >> TILE_SHIFT_PX;
        if (!PtInRect(&rc, pt)) {
            best = NULL;
        }
    }
    return best;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00077f80, 0xab)
CGrunt* CGruntMgr::GetClosestFriendlyGrunt(CGrunt* g) {
    i32 tx = g->m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 playerIndex = g->GetPlayerIndex();
    CGrunt** units = PlayerUnits(playerIndex);
    i32 ty = g->m_lastTilePx.m_y >> TILE_SHIFT_PX;
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
        CGrunt* candidate = units[unitIndex];
        if (candidate != NULL) {
            i32 dx = candidate->GetScreenTileX() - tx;
            i32 dy = candidate->GetScreenTileY() - ty;
            i32 d = SquaredDistance(dx, dy);
            if (d < bestDist && d < g->GetDefenderRadius() * 2) {
                best = candidate;
                bestDist = d;
            }
        }
    }
    return best;
}

// @early-stop
RVA(0x00078060, 0x18d)
void CGruntMgr::SelectGruntzInRect(CRect selectionRect, b32 preserveSelection) {
    CGameLevel* level = m_world->GetLevel();
    CPoint topLeft = level->ViewportToWorld(CPoint(selectionRect.left, selectionRect.top));
    selectionRect.left = topLeft.x;
    selectionRect.top = topLeft.y;
    CPoint bottomRight = level->ViewportToWorld(CPoint(selectionRect.right, selectionRect.bottom));
    selectionRect.right = bottomRight.x;
    selectionRect.bottom = bottomRight.y;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt) {
                CDynamic* object = grunt->GetSpriteObject();
                i32 centerX = object->m_screenX;
                i32 centerY = object->m_screenY;
                RECT gruntBounds;
                SetRect(
                    &gruntBounds,
                    centerX - GRUNT_PICK_HALF_PX,
                    centerY - GRUNT_PICK_HALF_PX,
                    centerX + GRUNT_PICK_HALF_PX,
                    centerY + GRUNT_PICK_HALF_PX
                );
                if (selectionRect.left <= gruntBounds.right
                    && selectionRect.right >= gruntBounds.left
                    && selectionRect.top <= gruntBounds.bottom
                    && selectionRect.bottom >= gruntBounds.top) {
                    if (playerIndex == g_curPlayer) {
                        if (preserveSelection == false && grunt->IsEntranceCommitted() != false) {
                            DeselectAllGruntz();
                            preserveSelection = true;
                        }
                        SelectGrunt(g_curPlayer, unitIndex, true, true);
                    } else {
                        grunt->ShowHealthSprite();
                        grunt->StartHudRetireTimer();
                    }
                }
            }
        }
    }
}

// @early-stop
RVA(0x00078260, 0x165)
b32 CGruntMgr::DeselectGrunt(i32 playerIndex, i32 unitIndex, b32 removeFromGroups) {
    if (removeFromGroups != false) {
        for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
            POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
            while (pos != NULL) {
                POSITION cur = pos;
                Coord* p = static_cast<Coord*>(m_selectionGroups[groupIndex].GetNext(pos));
                if (p->m_x == playerIndex && p->m_y == unitIndex) {
                    g_coordPool.Push(p);
                    m_selectionGroups[groupIndex].RemoveAt(cur);
                }
            }
        }
    }
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        Coord* p = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        if (p->m_x == playerIndex && p->m_y == unitIndex) {
            if (m_selectedUnitIds.GetCount() == 1) {
                CancelTargeting();
            }
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt != NULL) {
                grunt->Deselect();
            }
            Coord removedIdentity = *p;
            if (m_cameraTargetIdentity == removedIdentity) {
                StopCameraTracking();
            }
            CActionOptions* menu = m_actionOptionsMenu;
            if (menu != NULL) {
                Coord selectedIdentity = *p;
                if (menu->GetPlayerIndex() == selectedIdentity.m_x
                    && menu->GetUnitIndex() == selectedIdentity.m_y) {
                    CloseActionOptionsMenu();
                }
            }
            g_coordPool.Push(p);
            m_selectedUnitIds.RemoveAt(cur);
            return true;
        }
    }
    return false;
}

RVA(0x00078430, 0x7f)
void CGruntMgr::DeselectAllGruntz() {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* payload = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(payload->m_x, payload->m_y);
        if (grunt != NULL) {
            grunt->Deselect();
            g_coordPool.Push(payload);
        }
    }
    m_selectedUnitIds.RemoveAll();
    CancelTargeting();
    ClearCameraSprite();
}

RVA(0x000784d0, 0x3a)
b32 CGruntMgr::IsGruntSelected(i32 playerIndex, i32 unitIndex) {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* p = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        if (p->m_x == playerIndex && p->m_y == unitIndex) {
            return true;
        }
    }
    return false;
}

RVA(0x00078520, 0x106)
void CGruntMgr::EnqueueSelectedMove(b32 isLocalCommand, i32 targetX, i32 targetY) {
    if (m_playerControlEnabled == false) {
        return;
    }
    u8 count = 0;
    u8 playerIndex; // only the loop writes it
    u8 unitIndices[0x80];
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* selection = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(selection->m_x, selection->m_y);
        playerIndex = static_cast<u8>(selection->m_x);
        if (grunt->GetPlayerIndex() == g_curPlayer && grunt->IsBusy() == false) {
            unitIndices[count] = static_cast<u8>(selection->m_y);
            count++;
        }
    }
    if (count == 1) {
        g_gameReg->GetCommandMgr()->EnqueueSingle(
            isLocalCommand,
            playerIndex,
            unitIndices[0],
            static_cast<char>(IDX(PLAYERCMD_MOVE)),
            static_cast<i16>(targetX),
            static_cast<i16>(targetY),
            0,
            0
        );
    } else {
        g_gameReg->GetCommandMgr()->EnqueueMulti(
            isLocalCommand,
            playerIndex,
            count,
            unitIndices,
            static_cast<char>(IDX(PLAYERCMD_MOVE)),
            static_cast<i16>(targetX),
            static_cast<i16>(targetY),
            0
        );
    }
}

RVA(0x00078680, 0x189)
void CGruntMgr::EnqueueSelectedToolUse(
    b32 isLocalCommand,
    i32 targetX,
    i32 targetY,
    b32 targetIsGrunt
) {
    if (m_playerControlEnabled == false) {
        return;
    }
    u8 count = 0;
    u8 playerIndex; // only the loop writes it
    u8 unitIndices[0x80];
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* selection = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(selection->m_x, selection->m_y);
        playerIndex = static_cast<u8>(selection->m_x);
        if (grunt->GetPlayerIndex() == g_curPlayer && grunt->IsBusy() == false) {
            unitIndices[count] = static_cast<u8>(selection->m_y);
            count++;
        }
    }
    if (count == 1) {
        if (targetIsGrunt != false) {
            g_gameReg->GetCommandMgr()->EnqueueSingle(
                isLocalCommand,
                playerIndex,
                unitIndices[0],
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_ON_GRUNT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0,
                0
            );
        } else {
            g_gameReg->GetCommandMgr()->EnqueueSingle(
                isLocalCommand,
                playerIndex,
                unitIndices[0],
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_AT_POINT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0,
                0
            );
        }
    } else {
        if (targetIsGrunt != false) {
            g_gameReg->GetCommandMgr()->EnqueueMulti(
                isLocalCommand,
                playerIndex,
                count,
                unitIndices,
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_ON_GRUNT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0
            );
        } else {
            g_gameReg->GetCommandMgr()->EnqueueMulti(
                isLocalCommand,
                playerIndex,
                count,
                unitIndices,
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_AT_POINT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0
            );
        }
    }
}

RVA(0x00078880, 0x3c)
void CGruntMgr::ClearSelectedUnitIds() {
    RecycleCoordList(m_selectedUnitIds);
    m_selectedUnitIds.RemoveAll();
}

RVA(0x000788d0, 0x64)
b32 CGruntMgr::UpdateCameraTracking() {
    CDynamic* targetObject =
        UnitAt(m_cameraTargetIdentity.m_x, m_cameraTargetIdentity.m_y)->GetSpriteObject();
    i32 y = targetObject->m_screenY;
    i32 x = targetObject->m_screenX;
    CLevelPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
    mainPlane->SetScrollPosition(x, y);
    return true;
}

RVA(0x00078960, 0x9b)
b32 CGruntMgr::AddCameraSprite() {
    if (m_cameraSprite != NULL) {
        return false;
    }

    i32 width = g_gameReg->m_modeSize.cx;
    i32 height = g_gameReg->m_modeSize.cy;
    i32 x, y;
    switch ((static_cast<CPlay*>(g_gameReg->GetCurrentState()))->m_statusBar->GetDockState()) {
        case STATUSBAR_DOCK_LEFT:
        case STATUSBAR_HIDDEN:
            x = width - 40;
            y = height - 40;
            break;
        case STATUSBAR_DOCK_RIGHT:
            x = width - 200;
            y = height - 40;
            break;
    }

    CDynamicMgr* children = m_world->ChildGroup();
    CSprite* spr =
        children
            ->CreateSprite(0, x, y, SORTKEY_OVERLAY, "DoNothing", IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    m_cameraSprite = spr;
    spr->GetLogicRecord()->Dispatch(spr);
    m_cameraSprite->SetImageSetByName("GAME_CAMERASPRITE");
    return true;
}

RVA(0x00078a30, 0x10)
void CGruntMgr::CloseActionOptionsMenu() {
    CActionOptions* menu = m_actionOptionsMenu;
    if (menu) {
        menu->Deactivate();
    }
}

// @early-stop
RVA(0x00078a50, 0x8a0)
b32 CGruntMgr::OnMouseMove(i32 x, i32 y) {

    CGrunt* grunt = SoleSelectedGrunt();
    if (grunt == NULL || grunt->GetPlayerIndex() != g_curPlayer) {
        return true;
    }

    CActionOptions* menu = m_actionOptionsMenu;
    if (menu != NULL && menu->IsActive() != false) {
        menu->OnMouseMove(x, y);
        return true;
    }
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    if (m_targetingCursorId == 0) {

        if (grunt->CanShowStamina() == false) {
            play->SetCursor(0, false);
            return true;
        }
    }

    b32 targetsGrunt = false;
    if (PickGruntAtWorldPoint(x, y, NULL, NULL, PLAYER_SLOT_ALL)) {
        targetsGrunt = true;
    }

    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;
    TileCollisionKind collision = m_world->GetLevel()->LookupTile(tx, ty);

    i32 targetingCursorId = m_targetingCursorId;
    if (targetingCursorId >= kPickupCursorIdBase + IDX(PICKUP_TOYZ_FIRST)) {
        PickupType toyType = grunt->GetCarriedToyType();
        if (targetsGrunt != false) {
            play->SetCursor(IDX(toyType) + kPickupCursorIdBase, true);
        } else {
            CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
            i32 flags = grid->CellFlagsAt(tx, ty);
            if ((flags & BRICKZ_BLOCKED_MASK) != 0 || (flags & IDX(CELL_FLAG_SPECIAL)) != 0) {
                play->SetCursor(targetingCursorId, false);
            } else {
                play->SetCursor(IDX(toyType) + kPickupCursorIdBase, true);
            }
        }
        return true;
    }

    PickupType toolType = EQUIPPED_TOOL_TERNARY_GT(grunt);

    if (targetsGrunt != false) {
        if (targetingCursorId == 0) {
            play->SetCursor(0, false);
            return true;
        }
        {
            if (toolType != GRUNT_ROCK && toolType != GRUNT_WELDER && toolType != GRUNT_BOOMERANG
                && toolType != GRUNT_GUNHAT && toolType != GRUNT_NERFGUN
                && toolType != GRUNT_WINGZ) {
                play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                return true;
            }

            POINT source = {
                grunt->GetSpriteObject()->m_screenX,
                grunt->GetSpriteObject()->m_screenY
            };
            m_world->GetLevel()->m_mainPlane->WorldToViewport(&source.x, &source.y);
            POINT destination = {x, y};
            m_world->GetLevel()->m_mainPlane->WorldToViewport(&destination.x, &destination.y);
            u16 color;
            if (grunt->IsWithinReach(x, y)) {
                color = PackRgb16(0xff, 0, 0);
                play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
            } else {
                color = PackRgb16(0x20, 0x20, 0x20);
                play->SetCursor(m_targetingCursorId, false);
            }
            play->m_pathPreviewSource = source;
            play->m_pathPreviewDestination = destination;
            play->m_pathPreviewColor = color;
            play->m_drewThisFrame = true;
            return true;
        }
    } else {
        switch (toolType) {
            case PICKUP_GAUNTLETZ:
                if (collision == TILEKIND_GAUNTLET_ROCK_A || collision == TILEKIND_GAUNTLET_ROCK_B
                    || collision == TILEKIND_GIANT_ROCK || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B
                    || collision == TILEKIND_GAUNTLET_BRICK_C) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;

            case PICKUP_SHOVEL:
                if (collision == TILEKIND_COVERED_POWERUP
                    || collision == TILEKIND_REVEALED_POWERUP) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;

            case PICKUP_GOOBER: {
                POSITION pos = GetPuddleHeadPosition();
                while (pos != NULL) {
                    CGruntPuddle* cand = GetNextPuddle(pos);
                    if (cand->GetTileX() == tx && cand->GetTileY() == ty
                        && cand->IsPending() == false) {
                        play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                        return true;
                    }
                }
                break;
            }
            case PICKUP_BRICK:
                if (collision == TILEKIND_HIDDEN_POWERUP || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;

            case PICKUP_BOMB:
                if (targetingCursorId != 0) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                } else {
                    play->SetCursor(0, false);
                }
                return true;

            case PICKUP_WARPSTONE:
                if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                    if (targetingCursorId != 0) {
                        play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    } else {
                        play->SetCursor(0, false);
                    }
                    return true;
                }
                break;
            case PICKUP_SPRING:
                if (targetingCursorId != 0) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                } else {
                    play->SetCursor(0, false);
                }
                return true;

            case PICKUP_SPY: {
                CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
                if (targetingCursorId != 0 || collision == TILEKIND_GAUNTLET_ROCK_A
                    || collision == TILEKIND_GAUNTLET_ROCK_B || collision == TILEKIND_GIANT_ROCK
                    || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B
                    || collision == TILEKIND_GAUNTLET_BRICK_C) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                i32 occupantId = grid->ObjectIdAt(tx, ty);
                if (occupantId != 0) {
                    CDynamicMgr* children = g_gameReg->World()->ChildGroup();
                    CDynamic* occupant = NULL;
                    children->LookupRegisteredObject(occupantId, occupant);
                    if (occupant != NULL) {
                        CInGameIcon* icon =
                            static_cast<CInGameIcon*>(occupant->GetLogicRecord()->UserLogic());
                        if (icon != NULL && icon->GetPickupType() == PICKUP_TOYBOX) {
                            play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                            return true;
                        }
                    }
                }
                break;
            }

            case PICKUP_BOOMERANG:
            case PICKUP_GUNHAT:
            case PICKUP_NERFGUN:
            case PICKUP_ROCK:
            case PICKUP_WELDER:
            case PICKUP_WINGZ:
                if (targetingCursorId != 0) {
                    POINT source = {
                        grunt->GetSpriteObject()->m_screenX,
                        grunt->GetSpriteObject()->m_screenY
                    };
                    m_world->GetLevel()->m_mainPlane->WorldToViewport(&source.x, &source.y);
                    CLevelPlane* plane = m_world->GetLevel()->m_mainPlane;
                    i32 dx = x;
                    i32 dy = y;
                    WwdPlaneFlags wflags = static_cast<WwdPlaneFlags>(plane->m_flags);
                    if (HAS(wflags, WWD_PLANE_FLAG_X_WRAPPING)) {
                        i32 w = plane->GetPlanePixelWidth();
                        if (dx < 0) {
                            dx = dx + w;
                        } else if (dx >= w) {
                            dx = dx - w;
                        }
                        if (plane->m_planeViewRect.right >= w && dx < plane->m_planeViewRect.left
                            && dx <= plane->m_planeViewRect.right - w) {
                            dx = dx + w;
                        }
                    }
                    if (HAS(wflags, WWD_PLANE_FLAG_Y_WRAPPING)) {
                        i32 h = plane->GetPlanePixelHeight();
                        if (dy < 0) {
                            dy = dy + h;
                        } else if (dy >= h) {
                            dy = dy - h;
                        }
                        if (plane->m_planeViewRect.bottom >= h && dy < plane->m_planeViewRect.top
                            && dy <= plane->m_planeViewRect.bottom - h) {
                            dy = dy + h;
                        }
                    }
                    dx += plane->m_viewportRect.left - plane->m_planeViewRect.left;
                    dy += plane->m_viewportRect.top - plane->m_planeViewRect.top;
                    u16 color;
                    if (grunt->IsWithinReach(x, y)) {
                        color = PackRgb16(0xff, 0, 0);
                        play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    } else {
                        color = PackRgb16(0x20, 0x20, 0x20);
                        play->SetCursor(m_targetingCursorId, false);
                    }
                    play->m_pathPreviewSource = source;
                    play->m_pathPreviewDestination.x = dx;
                    play->m_pathPreviewDestination.y = dy;
                    play->m_pathPreviewColor = color;
                    play->m_drewThisFrame = true;
                    return true;
                }
                break;

            case PICKUP_TIMEBOMB: {
                if (targetingCursorId == 0) {
                    break;
                }
                CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
                i32 flags = grid->CellFlagsAt(tx, ty);
                if ((flags & BRICKZ_BLOCKED_MASK) == 0 && (flags & IDX(CELL_FLAG_SPECIAL)) == 0) {
                    play->SetCursor(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;
            }
        }
    }

    play->SetCursor(m_targetingCursorId, false);
    return true;
}

RVA(0x00079520, 0x2e3)
b32 CGruntMgr::HandleTargetSelection(
    i32 targetX,
    i32 targetY,
    i32 pointerX,
    i32 pointerY,
    b32 unusedFromPointer,
    TargetSelectionKind selector,
    b32 showCursor
) {
    static_cast<void>(unusedFromPointer);
    if (m_playerControlEnabled == false) {
        return false;
    }
    CGrunt* hit = PickGruntAtWorldPoint(targetX, targetY, NULL, NULL, PLAYER_SLOT_ALL);
    CGrunt* selectedGrunt = SoleSelectedGrunt();

    TargetSelectionKind targetKind;
    if (selectedGrunt != NULL) {
        if (selectedGrunt->GetPlayerIndex() != g_curPlayer) {
            return true;
        }
        if (selector != TARGET_SELECTION_AUTO) {
            targetKind = selector;
        } else if (hit != NULL) {
            if (hit == selectedGrunt) {
                m_targetingCursorId = 0;
                (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SetCursor(0, false);
                CDynamic* sprite = hit->GetSpriteObject();

                OpenActionOptionsMenu(sprite->m_screenX, sprite->m_screenY, pointerX, pointerY);
                return true;
            }
            targetKind = TARGET_SELECTION_GRUNT;
        } else {
            targetKind = TARGET_SELECTION_POINT;
        }
    } else {
        targetKind = (hit != NULL) ? TARGET_SELECTION_GRUNT : TARGET_SELECTION_POINT;
    }

    switch (targetKind) {
        case TARGET_SELECTION_POINT:
            this->EnqueueSelectedMove(true, targetX, targetY);
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->ChildGroup(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                2,
                true
            );
            return true;
        case TARGET_SELECTION_GRUNT:
            if (hit != NULL) {
                i32 hitPlayerIndex = hit->GetPlayerIndex();
                if (hitPlayerIndex == g_curPlayer && g_traitorMode == false) {
                    if (selectedGrunt != hit) {
                        break;
                    }
                    PickupType v = EQUIPPED_TOOL_TERNARY_LE(hit);
                    if (v != PICKUP_SPY) {
                        PickupType pickupType = EQUIPPED_TOOL_TERNARY_LE(hit);
                        if (pickupType != PICKUP_WAND) {
                            break;
                        }
                    }
                }
                this->EnqueueSelectedToolUse(true, hitPlayerIndex, hit->GetUnitIndex(), true);
            } else {
                this->EnqueueSelectedToolUse(true, targetX, targetY, false);
            }
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->ChildGroup(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                1,
                true
            );
            return true;
        case TARGET_SELECTION_TOY:
            if (hit != NULL) {
                if (hit->GetPlayerIndex() == g_curPlayer && g_traitorMode == false
                    && (selectedGrunt != hit || hit->GetCarriedToyType() != PICKUP_SCROLL)) {
                    break;
                }
                i32 hitPlayerIndex = hit->GetPlayerIndex();
                i32 hitUnitIndex = hit->GetUnitIndex();
                i32 selectedUnitIndex = selectedGrunt->GetUnitIndex();
                i32 selectedPlayerIndex = selectedGrunt->GetPlayerIndex();
                g_gameReg->GetCommandMgr()->EnqueueSingle(
                    true,
                    selectedPlayerIndex,
                    selectedUnitIndex,
                    static_cast<char>(IDX(PLAYERCMD_USE_TOY_ON_GRUNT)),
                    hitPlayerIndex,
                    hitUnitIndex,
                    0,
                    0
                );
            } else {
                i32 selectedUnitIndex = selectedGrunt->GetUnitIndex();
                i32 selectedPlayerIndex = selectedGrunt->GetPlayerIndex();
                g_gameReg->GetCommandMgr()->EnqueueSingle(
                    true,
                    selectedPlayerIndex,
                    selectedUnitIndex,
                    static_cast<char>(IDX(PLAYERCMD_USE_TOY_AT_POINT)),
                    targetX,
                    targetY,
                    0,
                    0
                );
            }
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->ChildGroup(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                3,
                true
            );
            return true;
        default:
            return true;
    }

    g_gameReg->VoiceMgr()->PlayVoice(selectedGrunt, 0x324, -1, 0, -1, -1);
    return false;
}

RVA(0x000798d0, 0x1b6)
b32 CGruntMgr::OpenActionOptionsMenu(
    i32 selectedWorldX,
    i32 selectedWorldY,
    i32 pointerX,
    i32 pointerY
) {
    if (m_actionOptionsMenu == NULL) {
        m_actionOptionsMenu = new CActionOptions;
        if (m_actionOptionsMenu->Init() == false) {
            CActionOptions* menu = m_actionOptionsMenu;
            if (menu != NULL) {
                menu->Term();
                delete menu;
                m_actionOptionsMenu = NULL;
            }
            g_gameReg->ReportError(IDX(IDS_INITIALIZE_GAME), 0x3ff);
            return false;
        }
    }
    if (m_actionOptionsMenu->IsActive() != false) {
        return false;
    }
    CGrunt* selectedGrunt = SoleSelectedGrunt();
    if (selectedGrunt == NULL) {
        return false;
    }
    if (selectedGrunt->GetPlayerIndex() != g_curPlayer) {
        return false;
    }
    if (m_actionOptionsMenu->Init(
            ACTIONOPTION_HIDDEN,
            ACTIONOPTION_HIDDEN,
            selectedWorldX,
            selectedWorldY,
            selectedGrunt->GetPlayerIndex(),
            selectedGrunt->GetUnitIndex()
        )
        == false) {
        return false;
    }
    CGameLevel* view = m_world->GetLevel();
    CPoint worldPoint = view->ViewportToWorld(CPoint(pointerX, pointerY));
    i32 worldX = worldPoint.x;
    i32 worldY = worldPoint.y;
    this->OnMouseMove(worldX, worldY);
    return true;
}

RVA(0x00079b00, 0x15)
b32 CGruntMgr::DrawActionOptions() {
    CActionOptions* menu = m_actionOptionsMenu;
    if (menu) {
        return menu->Draw();
    }
    return true;
}

RVA(0x00079b30, 0x3e)
b32 CGruntMgr::HasWarpStone(i32 fragment) {

    i32 fragmentCount = m_collectedWarpStoneFragments.GetSize();
    for (i32 fragmentIndex = 0; fragmentIndex < fragmentCount; fragmentIndex++) {
        if (IDX(fragment) == m_collectedWarpStoneFragments[fragmentIndex]) {
            return true;
        }
    }
    return false;
}

RVA(0x00079b80, 0x194)
void CGruntMgr::CollectLevelWarpStone(i32 worldX, i32 worldY) {
    if (m_levelWarpStoneCollected != false || g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CString name;
    name.Format("Level%i", play->m_levelIndex);
    WarpStoneFragment fragment = static_cast<WarpStoneFragment>(
        g_buteMgr.GetInt("WarpStone", static_cast<const char*>(name))
    );
    if (worldX >= g_gameReg->GetViewBounds()->right || worldX < g_gameReg->GetViewBounds()->left
        || worldY >= g_gameReg->GetViewBounds()->bottom
        || worldY < g_gameReg->GetViewBounds()->top) {
        play->SetCameraPosition(worldX, worldY);
    }

    CGameLevel* level = g_gameReg->World()->GetLevel();
    LONG viewportX = worldX;
    LONG viewportY = worldY;
    level->m_mainPlane->WorldToViewport(&viewportX, &viewportY);
    CGruntzStatusBar* statusBar = play->m_statusBar;
    if (statusBar->m_layoutLocked == false) {
        if (statusBar->GetDockState() == STATUSBAR_HIDDEN) {
            statusBar->Restore();
        }
        if (statusBar->GetActiveTab() != TAB_GAME) {
            statusBar->SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
        }
        statusBar->SetGameTabContent(GAME_TAB_MENU, true);
        statusBar->Redraw();
    }
    if (play->m_statusBar->AddFlyingWarpStone(viewportX, viewportY, fragment) != false) {
        play->m_statusBar->m_layoutLocked = true;
    } else {
        AddWarpStoneFragment(fragment);
    }
    m_levelWarpStoneCollected = true;
}

RVA(0x00079d90, 0xc5)
void CGruntMgr::LoseLevelWarpStone() {
    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    if (m_levelWarpStoneCollected == false) {
        return;
    }
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CGruntzStatusBar* statusBar = play->m_statusBar;
    SAFE_DELETE(statusBar->m_warpStoneFly);
    play->m_statusBar->m_layoutLocked = false;
    if (m_collectedWarpStoneFragments.GetSize() > 0) {
        m_collectedWarpStoneFragments.RemoveAt(m_collectedWarpStoneFragments.GetUpperBound(), 1);
        statusBar = play->m_statusBar;
        if (statusBar->GetDockState() != STATUSBAR_HIDDEN
            && statusBar->GetActiveTab() == TAB_GAME) {
            statusBar->RemoveAllItems(false);
            play->m_statusBar->TryActivate();
        }
    }
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        CWarlord* warlord = m_localWarlord;
        if (warlord != NULL) {
            warlord->SetDeath();
        }
    }
    this->BeginLevelFinish(FINISH_REASON_WARPSTONE_RESET);
}

RVA(0x00079ea0, 0xc2)
b32 CGruntMgr::PlaceWarpStone(i32 x, i32 y, i32 anchorIndex) {
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        return false;
    }
    CGruntzMapMgr* grid = g_gameReg->GetMapMgr();
    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;
    i32 tile = grid->CellFlagsAt(tx, ty);
    if ((tile & (BRICKZ_BLOCKED_MASK | IDX(CELL_FLAG_OBJECT))) == 0
        && (tile & IDX(CELL_FLAG_SPECIAL)) == 0) {
        this->SpawnPickup(
            PICKUP_WARPSTONE,
            (tx << TILE_SHIFT_PX) + TILE_HALF_PX,
            (ty << TILE_SHIFT_PX) + TILE_HALF_PX,
            0,
            anchorIndex,
            0
        );
    } else {
        CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        i32 idx = anchorIndex - 1;
        CPlay::Anchor* rec = (idx < 0 || idx >= 4) ? NULL : &play->m_anchors[idx];
        if (rec != NULL) {
            this->SpawnPickup(PICKUP_WARPSTONE, rec->m_x, rec->m_y, 0, anchorIndex, 0);
        }
    }
    return true;
}

// @early-stop
RVA(0x00079fb0, 0x169)
void CGruntMgr::UnregisterUnit(i32 playerIndex, i32 unitIndex, b32 exitedLevel) {
    i32 idx = playerIndex * TM_UNITS_PER_PLAYER + unitIndex;
    CGrunt* grunt = m_units[idx];
    if (grunt == NULL) {
        return;
    }
    if (grunt->IsUnregisteredFromBoard() != false) {
        return;
    }
    if (grunt->m_arrivalPending == false) {
        this->ApplySwitch(grunt, grunt->m_lastTilePx.m_x, grunt->m_lastTilePx.m_y);
    }
    g_gameReg->GetMapMgr()->ReleaseCellOccupancy(
        grunt->LastTilePx().m_x >> TILE_SHIFT_PX,
        grunt->LastTilePx().m_y >> TILE_SHIFT_PX
    );
    m_units[idx] = NULL;
    m_unitCountByPlayer[playerIndex] -= 1;

    if (exitedLevel != false) {
        m_unitExited[idx] = true;
        m_gruntzExitedByPlayer[playerIndex] += 1;
        if (grunt->GetEquippedToolType() == PICKUP_WARPSTONE) {
            if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                CWarlord* warlord = m_localWarlord;
                if (warlord != NULL) {
                    warlord->SetJoy();
                }
            }
            this->BeginLevelFinish(FINISH_REASON_WARPSTONE_EXIT);
        }
    } else {
        if (grunt->GetEquippedToolType() == PICKUP_WARPSTONE) {
            this->LoseLevelWarpStone();
        }
        m_gruntzLostByPlayer[playerIndex] += 1;
    }
    grunt->MarkUnregisteredFromBoard();
}

RVA(0x0007a180, 0x86)
b32 CGruntMgr::AddGruntPuddle(
    i32 x,
    i32 y,
    i32 playerIndex,
    i32 colorIndex,
    b32 animatePlacement,
    i32 gaugePoints
) {
    CDynamicMgr* childGroup = m_world->ChildGroup();
    CSprite* sprite = childGroup->CreateSprite(
        0,
        x,
        y,
        SORTKEY_GRUNT_PUDDLE,
        "GruntPuddle",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (sprite == NULL) {

        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x400);
        return false;
    }
    sprite->GetLogicRecord()->Dispatch(sprite);
    sprite->SetSmarts(playerIndex);
    sprite->SetScore(colorIndex);
    sprite->SetPoints(gaugePoints);
    return AddGruntPuddle(sprite, animatePlacement);
}

RVA(0x0007a240, 0x143)
b32 CGruntMgr::AddGruntPuddle(CDynamic* sprite, b32 animatePlacement) {
    CGruntPuddle* puddle = static_cast<CGruntPuddle*>(sprite->GetLogicRecord()->UserLogic());
    i32 gaugePoints = sprite->GetPoints();
    if (gaugePoints == 0) {
        gaugePoints = 0x19;
    }
    if (puddle->Init(sprite->GetSmarts(), sprite->GetScore(), animatePlacement, gaugePoints)
        == false) {
        puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x401);
        return false;
    }
    POSITION pos = GetPuddleHeadPosition();
    b32 stop = false;
    b32 overCapacity = false;
    b32 replacedExisting = false;
    if (m_puddles.GetCount() > 59) {
        overCapacity = true;
    }
    while (pos != NULL && stop == false) {
        POSITION cur = pos;
        CGruntPuddle* existing = GetNextPuddle(pos);
        if (existing->GetTileX() == puddle->GetTileX()
            && existing->GetTileY() == puddle->GetTileY()) {
            if (existing->IsPending() != false) {
                puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return false;
            }
            existing->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            RemovePuddleAt(cur);
            stop = true;
            replacedExisting = true;
        }
    }
    if (overCapacity != false && replacedExisting == false) {
        pos = GetPuddleHeadPosition();
        stop = false;
        while (pos != NULL && stop == false) {
            POSITION cur = pos;
            CGruntPuddle* existing = GetNextPuddle(pos);
            if (existing->IsPending() == false) {
                existing->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                RemovePuddleAt(cur);
                stop = true;
            }
        }
    }
    m_puddles.AddTail(puddle);
    return true;
}

RVA(0x0007a3f0, 0xd7)
b32 CGruntMgr::SpawnToyBox(i32 x, i32 y, i32 playerIndex, PickupType toyType, i32 scrollSpell) {
    CDynamicMgr* children = m_world->ChildGroup();
    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;

    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->NextChild(pos);
        LogicRecordDispatchFn dispatch = obj->GetLogicRecord()->GetDispatch();
        if (dispatch == InGameIcon || dispatch == InGameText) {
            i32 ox = obj->m_screenX >> TILE_SHIFT_PX;
            i32 oy = obj->m_screenY >> TILE_SHIFT_PX;
            if (tx == ox && ty == oy) {
                return false;
            }
        }
    }

    CSprite* spr = children->CreateSprite(
        0,
        x,
        y,
        SORTKEY_INGAME_INFO,
        "InGameIcon",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (!spr) {
        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x402);
        return false;
    }
    spr->SetImageSetByName("GAME_TOYBOX");
    spr->SetPoints(IDX(toyType));
    spr->SetScore(playerIndex);
    spr->m_faceDirection = scrollSpell;
    spr->Hide();
    return true;
}

RVA(0x0007a510, 0x9e)
b32 CGruntMgr::StartPlayerDefeatSequence(i32 playerSelector) {
    i32 firstPlayerIndex, lastPlayerIndex;
    if (playerSelector == PLAYER_SLOT_ALL) {
        firstPlayerIndex = 0;
        lastPlayerIndex = PLAYER_SLOT_COUNT - 1;
    } else {
        lastPlayerIndex = playerSelector;
        firstPlayerIndex = playerSelector;
    }
    for (i32 playerIndex = firstPlayerIndex; playerIndex <= lastPlayerIndex; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* unit = UnitAt(playerIndex, unitIndex);
            if (unit != NULL && unit->IsDeathAnimationStarted() == false) {
                unit->StartBombGruntRun();
            }
        }
    }
    if (playerSelector == g_curPlayer) {
        m_playerControlEnabled = false;
    }

    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    play->ResetCursor();
    play->CancelDefeatCountdown();
    return true;
}

RVA(0x0007a5e0, 0x121)
b32 CGruntMgr::Archive(CArchiver* ar, i32 mode, u32, long) {
    if (ar == NULL) {
        return false;
    }

    if (mode != SERIAL_SAVE) {
        if (mode == SERIAL_LOAD) {
            if (this->Load(ar) == false) {
                return false;
            }
        }
    } else {
        if (this->Save(ar) == false) {
            return false;
        }
    }

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_finishDelayTiming);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_gooTimer);
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_resourceTimer);
    return true;
}

// @early-stop
RVA(0x0007a760, 0x373)
b32 CGruntMgr::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = m_world;
    if (world == NULL) {
        return false;
    }
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            i32 id = 0;
            if (grunt != NULL) {
                CDynamic* found = NULL;
                id = grunt->GetSpriteObject()->GetObjectId();
                world->ChildGroup()->LookupRegisteredObject(id, found);
            }
            ar->Write(&id, sizeof(id));
        }
    }
    ar->Write(m_unitCountByPlayer, sizeof(m_unitCountByPlayer));
    ar->Write(m_unitExited, sizeof(m_unitExited));
    ar->Write(m_gruntzExitedByPlayer, sizeof(m_gruntzExitedByPlayer));
    ar->Write(m_gruntzLostByPlayer, sizeof(m_gruntzLostByPlayer));
    u32 n = static_cast<u32>(m_collectedWarpStoneFragments.GetSize());
    ar->Write(&n, sizeof(n));
    for (u32 i = 0; i < n; i++) {
        u8 b = m_collectedWarpStoneFragments.GetAt(i);
        ar->Write(&b, sizeof(b));
    }
    n = static_cast<u32>(m_selectedUnitIds.GetCount());
    ar->Write(&n, sizeof(n));
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        ar->Write(m_selectedUnitIds.GetNext(pos), sizeof(Coord));
    }
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        n = static_cast<u32>(m_selectionGroups[groupIndex].GetCount());
        ar->Write(&n, sizeof(n));
        pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            ar->Write(m_selectionGroups[groupIndex].GetNext(pos), sizeof(Coord));
        }
    }
    CSprite* cameraSprite = m_cameraSprite;
    i32 objId = 0;
    if (cameraSprite != NULL) {
        objId = cameraSprite->GetObjectId();
    }
    ar->Write(&objId, sizeof(objId));
    CWarlord* warlord = m_localWarlord;
    objId = 0;
    if (warlord != NULL && warlord->GetSpriteObject() != NULL) {
        objId = warlord->GetSpriteObject()->GetObjectId();
    }
    ar->Write(&objId, sizeof(objId));
    ar->Write(m_reserved274, sizeof(m_reserved274));
    n = static_cast<u32>(m_puddles.GetCount());
    ar->Write(&n, sizeof(n));
    b32 hasOv;
    pos = GetPuddleHeadPosition();
    while (pos != NULL) {
        CGruntPuddle* obj = GetNextPuddle(pos);
        if (obj == NULL) {
            return false;
        }
        objId = obj->GetSpriteObject()->GetObjectId();
        CDynamic* found = NULL;
        world->ChildGroup()->LookupRegisteredObject(objId, found);
        ar->Write(&objId, sizeof(objId));
    }
    hasOv = m_actionOptionsMenu != NULL;
    ar->Write(&hasOv, sizeof(hasOv));
    if (m_actionOptionsMenu != NULL) {
        if (m_actionOptionsMenu->Save(ar) == false) {
            return false;
        }
    }
    ar->Write(&m_cameraTrackingActive, sizeof(m_cameraTrackingActive));
    ar->Write(&m_levelWarpStoneCollected, sizeof(m_levelWarpStoneCollected));
    ar->Write(&m_finishState, sizeof(m_finishState));
    ar->Write(&m_cameraTargetIdentity, sizeof(m_cameraTargetIdentity));
    ar->Write(&m_countdownActive, sizeof(m_countdownActive));
    ar->Write(&m_finishReason, sizeof(m_finishReason));
    ar->Write(&m_playerControlEnabled, sizeof(m_playerControlEnabled));
    ar->Write(&g_curPlayer, sizeof(g_curPlayer));
    ar->Write(&g_defaultGruntColorIndex, sizeof(g_defaultGruntColorIndex));
    ar->Write(&m_targetingCursorId, sizeof(m_targetingCursorId));
    ar->Write(&m_lastRecalledGroup, sizeof(m_lastRecalledGroup));
    return true;
}

// @early-stop
RVA(0x0007abc0, 0x4b6)
b32 CGruntMgr::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = m_world;
    if (world == NULL) {
        return false;
    }
    m_rollingballLoop = NULL;
    m_teleportLoop = NULL;
    m_rollingballWanted = false;
    m_teleportWanted = false;

    i32 objectId;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            ar->Read(&objectId, sizeof(objectId));
            CGrunt* grunt = NULL;
            if (objectId != 0) {
                CDynamic* found = NULL;
                if (world->ChildGroup()->LookupRegisteredObject(objectId, found) == false) {
                    return false;
                }
                if (found == NULL) {
                    return false;
                }
                grunt = static_cast<CGrunt*>(found->GetLogicRecord()->UserLogic());
                if (grunt == NULL) {
                    return false;
                }
            }
            m_units[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] = grunt;
        }
    }

    ar->Read(m_unitCountByPlayer, sizeof(m_unitCountByPlayer));
    ar->Read(m_unitExited, sizeof(m_unitExited));
    ar->Read(m_gruntzExitedByPlayer, sizeof(m_gruntzExitedByPlayer));
    ar->Read(m_gruntzLostByPlayer, sizeof(m_gruntzLostByPlayer));

    u32 count;
    ar->Read(&count, sizeof(count));
    m_collectedWarpStoneFragments.RemoveAll();
    u32 i;
    u8 fragment;
    for (i = 0; i < count; i++) {
        ar->Read(&fragment, sizeof(fragment));
        m_collectedWarpStoneFragments.SetAtGrow(i, fragment);
    }
    ClearSelectedUnitIds();

    ar->Read(&count, sizeof(count));
    for (i = 0; i < count; i++) {
        Coord* node = g_coordPool.Pop();
        ar->Read(node, sizeof(Coord));
        m_selectedUnitIds.AddTail(node);
    }

    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        ar->Read(&count, sizeof(count));
        for (i = 0; i < count; i++) {
            Coord* node = g_coordPool.Pop();
            ar->Read(node, sizeof(Coord));
            m_selectionGroups[groupIndex].AddTail(node);
        }
    }

    ar->Read(&objectId, sizeof(objectId));
    if (objectId != 0) {
        CSprite* obj =
            LookupSpriteObjectById(world->ChildGroup()->m_registeredGameObjectsById, objectId);
        m_cameraSprite = obj;
        if (obj == NULL) {
            return false;
        }
    }

    ar->Read(&objectId, sizeof(objectId));
    if (objectId != 0) {
        CDynamic* found = NULL;
        if (world->ChildGroup()->LookupRegisteredObject(objectId, found) == false) {
            return false;
        }
        if (found == NULL) {
            return false;
        }
        CWarlord* obj = static_cast<CWarlord*>(found->GetLogicRecord()->UserLogic());
        m_localWarlord = obj;
        if (obj == NULL) {
            return false;
        }
    } else {
        m_localWarlord = NULL;
    }

    ar->Read(m_reserved274, sizeof(m_reserved274));
    m_puddles.RemoveAll();
    ar->Read(&count, sizeof(count));
    for (i = 0; i < count; i++) {
        ar->Read(&objectId, sizeof(objectId));
        if (objectId == 0) {
            return false;
        }
        CDynamic* found = NULL;
        if (world->ChildGroup()->LookupRegisteredObject(objectId, found) == false) {
            return false;
        }
        if (found == NULL) {
            return false;
        }
        CGruntPuddle* obj = static_cast<CGruntPuddle*>(found->GetLogicRecord()->UserLogic());
        if (obj == NULL) {
            return false;
        }
        m_puddles.AddTail(obj);
    }

    CActionOptions* menu = m_actionOptionsMenu;
    if (menu != NULL) {
        menu->Term();
        delete menu;
        m_actionOptionsMenu = NULL;
    }
    b32 hasMenu;
    ar->Read(&hasMenu, sizeof(hasMenu));
    if (hasMenu != false) {
        m_actionOptionsMenu = new CActionOptions;
        if (m_actionOptionsMenu->Load(ar) == false) {
            return false;
        }
    }

    ar->Read(&m_cameraTrackingActive, sizeof(m_cameraTrackingActive));
    ar->Read(&m_levelWarpStoneCollected, sizeof(m_levelWarpStoneCollected));
    ar->Read(&m_finishState, sizeof(m_finishState));
    ar->Read(&m_cameraTargetIdentity, sizeof(m_cameraTargetIdentity));
    ar->Read(&m_countdownActive, sizeof(m_countdownActive));
    ar->Read(&m_finishReason, sizeof(m_finishReason));
    ar->Read(&m_playerControlEnabled, sizeof(m_playerControlEnabled));
    ar->Read(&g_curPlayer, sizeof(g_curPlayer));
    ar->Read(&g_defaultGruntColorIndex, sizeof(g_defaultGruntColorIndex));
    ar->Read(&m_targetingCursorId, sizeof(m_targetingCursorId));
    ar->Read(&m_lastRecalledGroup, sizeof(m_lastRecalledGroup));
    return true;
}

RVA(0x0007b1b0, 0x12b)
b32 CGruntMgr::CheckActionOptions(i32 x, i32 y) {
    CActionOptions* menu = m_actionOptionsMenu;
    m_targetingCursorId = 0;
    if (menu == NULL || menu->m_active == false) {
        return false;
    }
    CGrunt* grunt = SoleSelectedGrunt();
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    ActionOptionHit kind = static_cast<ActionOptionHit>(menu->GetAction(x, y));
    if (kind == ACTIONOPTION_HIT_PRIMARY) {
        PickupType alt = grunt->GetEquippedToolType();
        if (alt == PICKUP_WAND) {
            g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                grunt->LastTilePx().m_x,
                grunt->LastTilePx().m_y,
                0,
                0,
                false,
                TARGET_SELECTION_GRUNT,
                true
            );
        } else {
            i32 v = IDX(alt) + kPickupCursorIdBase;
            m_targetingCursorId = v;
            play->SetCursor(v, false);
        }
    } else if (kind == ACTIONOPTION_HIT_SECONDARY) {

        PickupType alt = grunt->GetCarriedToyType();
        if (alt == PICKUP_SCROLL) {
            CDynamic* o = grunt->GetSpriteObject();
            g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                o->m_screenX,
                o->m_screenY,
                0,
                0,
                false,
                TARGET_SELECTION_TOY,
                true
            );
        } else if (alt != PICKUP_NONE) {
            i32 v = IDX(alt) + kPickupCursorIdBase;
            m_targetingCursorId = v;
            play->SetCursor(v, false);
        }
    }
    this->CloseActionOptionsMenu();
    this->OnMouseMove(x, y);
    return true;
}

RVA(0x0007b330, 0xc6)

b32 CGruntMgr::SpawnExplosion(i32 x, i32 y, i32 killerPlayerIndex, i32 animationVariant) {
    CDynamicMgr* children = m_world->ChildGroup();
    CSprite* spr =
        children->CreateSprite(0, x, y, 0, "Explosion", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    if (spr) {
        if (animationVariant == 0) {
            animationVariant = GetRandom(1, 1);
        }
        CString key;
        key.Format("GAME_EXPLOSION%d", animationVariant);
        spr->SetAnimationByName(key, 0);
        spr->SetSmarts(killerPlayerIndex);
        spr->SetScore(1);
    }
    return spr != NULL;
}

// @early-stop
RVA(0x0007b440, 0x3f0)
b32 CGruntMgr::ApplyExplosion(i32 centerX, i32 centerY, i32 radiusTiles, i32 killerPlayerIndex) {
    ApplyGruntAreaEffect(
        centerX,
        centerY,
        radiusTiles,
        GRUNT_AREA_EFFECT_EXPLODE,
        killerPlayerIndex
    );

    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    i32 tileCx = centerX >> TILE_SHIFT_PX;
    i32 tileCy = centerY >> TILE_SHIFT_PX;
    for (i32 tx = tileCx - radiusTiles; tx <= tileCx + radiusTiles; tx++) {
        i32 pxX = (tx << TILE_SHIFT_PX) + TILE_HALF_PX;
        for (i32 ty = tileCy - radiusTiles; ty <= tileCy + radiusTiles; ty++) {
            i32 pxY = (ty << TILE_SHIFT_PX) + TILE_HALF_PX;
            if (pxX < TILE_HALF_PX || pxY < TILE_HALF_PX) {
                continue;
            }
            if (tx >= m_world->GetLevel()->m_mainPlane->GetPlanePixelWidth()
                || ty >= m_world->GetLevel()->m_mainPlane->GetPlanePixelHeight()) {
                continue;
            }
            TileCollisionKind type = m_world->GetLevel()->LookupTile(tx, ty);

            if (type != TILEKIND_GAUNTLET_ROCK_A && type != TILEKIND_GAUNTLET_ROCK_B) {
                if (type == TILEKIND_GIANT_ROCK) {
                    CGiantRockLogic* gr = play->GetTileTriggers()->GetGiantRock(tx, ty);
                    if (gr == NULL) {
                        REPORT_TILE_TRIGGER_ERROR(
                            "No giant rock logic found around: x=%d, y=%d",
                            centerX,
                            centerY,
                            TRIGERR_LOOKUP_MISS,
                            TRIGSITE_ROCK_SCAN_MISS
                        );
                        return false;
                    }
                    gr->BreakRock();
                    play->GetTileTriggers()->RemoveTrigger(gr);
                    continue;
                }
                if (type != TILEKIND_GAUNTLET_BRICK_A && type != TILEKIND_GAUNTLET_BRICK_B
                    && type != TILEKIND_GAUNTLET_BRICK_C) {
                    continue;
                }
                CBrickzLogic* o = play->GetTileTriggers()->FindBrickStackAt(tx, ty);
                if (o->BreakTopBrick(NULL)) {
                    play->GetTileTriggers()->RemoveBrickz(o);
                }
                continue;
            }

            CCoveredPowerupLogic* lo = static_cast<CCoveredPowerupLogic*>(
                play->GetTileTriggers()->FindLogic(CellKey(tx, ty), TRIGID_COVERED_POWERUP_26)
            );
            if (lo != NULL) {
                lo->UncoverPickup(type);
                play->GetTileTriggers()->RemoveTrigger(lo);
            } else {
                if (type == TILEKIND_GAUNTLET_ROCK_A) {
                    g_gameReg->SetTileHandle(tx, ty, 0x5a);
                } else {
                    g_gameReg->SetTileHandle(tx, ty, 0x5b);
                }
            }

            CPoint pt(pxX, pxY);
            if (!PtInRect(g_gameReg->GetViewBounds(), pt)) {
                continue;
            }
            CSprite* spr = m_world->ChildGroup()->CreateSprite(
                0,
                pxX,
                pxY,
                SORTKEY_ACTOR_BEHIND,
                "Particlez",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (spr == NULL) {
                continue;
            }
            spr->SetImageSetByName("LEVEL_ROCKBREAK");
            spr->SetAnimationByName("LEVEL_ROCKBREAK", 0);

            m_world->SoundRegistry()->PlaySound("LEVEL_ROCKBREAK");
        }
    }
    return true;
}

// @early-stop
RVA(0x0007b930, 0x3e0)
b32 CGruntMgr::ApplyGruntAreaEffect(
    i32 x,
    i32 y,
    i32 radiusTiles,
    GruntAreaEffectKind effect,
    i32 killerPlayerIndex
) {
    i32 radiusPx = radiusTiles << TILE_SHIFT_PX;
    RECT area;
    SET_RECT_XY_EXTENTS(
        area,
        x - radiusPx - GRUNT_BODY_HALF_PX,
        x + radiusPx + GRUNT_BODY_HALF_PX,
        y - radiusPx - GRUNT_BODY_HALF_PX,
        y + radiusPx + GRUNT_BODY_HALF_PX
    );
    i32 maxTileX = m_world->GetLevel()->m_mainPlane->GetTileColumns() - 2;
    i32 maxTileY = m_world->GetLevel()->m_mainPlane->GetTileRows() - 2;

    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt == NULL) {
                continue;
            }
            if (grunt->IsEntranceCommitted() == false) {
                continue;
            }
            if (grunt->IsSpawnProtected() != false) {
                continue;
            }
            i32 gruntX = grunt->GetSpriteObject()->m_screenX;
            i32 gruntY = grunt->GetSpriteObject()->m_screenY;
            i32 gruntLeft = gruntX - GRUNT_BODY_HALF_PX;
            i32 gruntTop = gruntY - GRUNT_BODY_HALF_PX;
            i32 gruntRight = gruntLeft + GRUNT_BODY_HALF_PX * 2;
            i32 gruntBottom = gruntTop + GRUNT_BODY_HALF_PX * 2;
            if (area.left <= gruntRight && area.right >= gruntLeft && area.top <= gruntBottom
                && area.bottom >= gruntTop) {
                switch (effect) {
                    case GRUNT_AREA_EFFECT_DROP:
                        if (grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
                            RemoveGrunt(playerIndex, unitIndex, DEATH_DROP, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_EXPLODE:
                        if (grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
                            RemoveGrunt(playerIndex, unitIndex, DEATH_EXPLODE, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_SQUASH:
                        if (grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
                            RemoveGrunt(playerIndex, unitIndex, DEATH_SQUASH, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_TELEPORT: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        b32 placed = false;
                        do {
                            i32 tileX = GetRandom(1, maxTileX);
                            i32 tileY = GetRandom(1, maxTileY);
                            if (grunt->Teleport(tileX, tileY, false, true)) {
                                placed = true;
                                CDynamic* flashObject =
                                    g_gameReg->World()->ChildGroup()->CreateSprite(
                                        0,
                                        gruntX,
                                        gruntY,
                                        SORTKEY_OVERLAY,
                                        "LightFx",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                flashObject->GetLogicRecord()->Dispatch(flashObject);
                                (static_cast<CLightFx*>(flashObject->GetLogicRecord()->UserLogic()))
                                    ->Init("GAME_LIGHTING_FLASH", "GAME_FLASH", 3, true);
                            }
                        } while (placed == false);
                        break;
                    }
                    case GRUNT_AREA_EFFECT_HEAL: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        grunt->SetHealth(HEALTH_FULL);
                        grunt->ShowHealthSprite();
                        grunt->ArmCombatTimeout();
                        CreateLightFx(
                            g_gameReg->World()->ChildGroup(),
                            gruntX,
                            gruntY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            2,
                            true
                        );
                        break;
                    }
                    case GRUNT_AREA_EFFECT_GIVE_TOY: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        PickupType toy =
                            static_cast<PickupType>(rand() % 9 + IDX(PICKUP_TOYZ_FIRST));
                        if (toy == PICKUP_SCROLL) {
                            toy = PICKUP_YOYO;
                        }
                        grunt->GiveItem(toy, 1, 0, 0);
                        CreateLightFx(
                            g_gameReg->World()->ChildGroup(),
                            gruntX,
                            gruntY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            7,
                            true
                        );
                        break;
                    }
                    case GRUNT_AREA_EFFECT_FREEZE: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        grunt->SetFreeze();
                        CDynamic* object = grunt->GetSpriteObject();
                        CreateLightFx(
                            g_gameReg->World()->ChildGroup(),
                            object->m_screenX,
                            object->m_screenY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            9,
                            true
                        );
                        break;
                    }
                }
            }
        }
    }
    return true;
}

RVA(0x0007be10, 0x34)
void CGruntMgr::CancelTargeting() {
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    if (m_targetingCursorId == 0 && play->m_cursorTargetValid == false) {
        return;
    }
    play->SetCursor(0, false);
    m_targetingCursorId = 0;
}

// @early-stop
RVA(0x0007be60, 0x21e)
b32 CGruntMgr::ResurrectGruntsInArea(i32 centerX, i32 centerY, i32 radiusTiles) {
    i32 centerTileX = centerX >> TILE_SHIFT_PX;
    i32 centerTileY = centerY >> TILE_SHIFT_PX;
    CRect rect(
        centerTileX - radiusTiles,
        centerTileY - radiusTiles,
        centerTileX + radiusTiles,
        centerTileY + radiusTiles
    );

    POSITION pos = GetPuddleHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CGruntPuddle* puddle = GetNextPuddle(pos);
        if (puddle->IsPending() != false) {
            continue;
        }
        i32 tileX = puddle->GetTileX();
        i32 tileY = puddle->GetTileY();
        CPoint pt(tileX, tileY);
        if (!rect.PtInRect(pt)) {
            continue;
        }

        i32 playerIndex = puddle->GetPlayerIndex();
        CPlayerSlot* player = &g_gameReg->GetPlayer(playerIndex);
        i32 aiType = 0;
        b32 resurrected = false;
        i32 aiRadius = 0;

        if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
            if (player->IsHumanControlled() == false) {
                aiType = g_buteMgr.GetInt("Grunt", "RessurectAIType");
                aiRadius = g_buteMgr.GetInt("Grunt", "RessurectAIRadius");
            }
            if (AddGrunt(
                    playerIndex,
                    (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                    0x186a0,
                    GRUNT_ENTRANCE_RESURRECT,
                    puddle->GetColorIndex(),
                    0,
                    0,
                    aiType,
                    aiRadius,
                    0,
                    0,
                    NULL
                )
                != -1) {
                resurrected = true;
            }
        } else if (player->IsActive() != false && player->HasDropped() == false
                   && player->IsEliminated() == false) {
            if (player->IsHumanControlled() != false) {
                if (AddGrunt(
                        playerIndex,
                        (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                        (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                        0x186a0,
                        GRUNT_ENTRANCE_RESURRECT,
                        puddle->GetColorIndex(),
                        0,
                        0,
                        0,
                        0,
                        0,
                        0,
                        NULL
                    )
                    != -1) {
                    resurrected = true;
                }
            } else if (player->GetBattlezAiController()->TryResurrectGruntAt(tileX, tileY)
                       != false) {
                resurrected = true;
            }
        }

        if (resurrected) {
            puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));

            RemovePuddleAt(cur);
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                8,
                true
            );
        }
    }
    return true;
}

RVA(0x0007c110, 0x166)
b32 CGruntMgr::ConvertGrunt(
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 dstPlayerIndex,
    i32 colorIndex
) {
    CGrunt* sourceGrunt = UnitAt(srcPlayerIndex, srcUnitIndex);
    i32 freeUnitIndex = 0;
    i32 dstBaseIndex = dstPlayerIndex * TM_UNITS_PER_PLAYER;
    while (UnitAt(dstPlayerIndex, freeUnitIndex) != NULL) {
        if (freeUnitIndex >= TM_UNITS_PER_PLAYER) {
            return false;
        }
        freeUnitIndex++;
    }
    if (freeUnitIndex >= TM_UNITS_PER_PLAYER) {
        return false;
    }
    CDynamic* sourceObject = sourceGrunt->GetSpriteObject();
    DECLARE_SNAPPED_SCREEN_PIXEL_PAIR(sourceObject, spawnX, spawnY)
    PickupType toolType = EQUIPPED_TOOL_TERNARY_GT(sourceGrunt);
    PickupType carriedToyType = sourceGrunt->GetCarriedToyType();
    this->RemoveGrunt(srcPlayerIndex, srcUnitIndex, DEATH_DROP, dstPlayerIndex);
    CDynamicMgr* spriteGroup = m_world->ChildGroup();
    CSprite* sprite =
        spriteGroup
            ->CreateSprite(0, spawnX, spawnY, 0x186a0, "Grunt", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    if (sprite == NULL) {
        return false;
    }
    sprite->GetLogicRecord()->Dispatch(sprite);

    CGrunt* convertedGrunt = static_cast<CGrunt*>(sprite->GetLogicRecord()->UserLogic());

    if (convertedGrunt->Init(
            this,
            dstPlayerIndex,
            freeUnitIndex,
            static_cast<PickupType>(colorIndex),
            toolType,
            carriedToyType,
            AI_NONE,
            0,
            0,
            0,
            NULL,
            GRUNT_ENTRANCE_NONE
        )
        == false) {
        convertedGrunt->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return false;
    }
    m_units[dstBaseIndex + freeUnitIndex] = convertedGrunt;
    m_unitCountByPlayer[dstPlayerIndex] += 1;
    m_unitExited[dstBaseIndex + freeUnitIndex] = false;
    return true;
}

RVA(0x0007c2e0, 0xb5)
b32 CGruntMgr::DoRandomColors(i32 skipPlayerIndex, b32 enable) {
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        if (playerIndex != skipPlayerIndex) {
            for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
                CGrunt* grunt = UnitAt(playerIndex, unitIndex);
                if (grunt != NULL) {
                    if (enable != false) {
                        i32 colorIndex = GetRandom(TINT_COUNT - 1);
                        if (grunt->m_savedColorIndex == -1) {
                            grunt->m_savedColorIndex = IDX(grunt->GetColorIndex());
                        }
                        grunt->SetColor(colorIndex);
                        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->DoRandomColors(true);
                    } else if (grunt->m_savedColorIndex != -1) {
                        grunt->SetColor(grunt->m_savedColorIndex);
                        grunt->m_savedColorIndex = -1;
                    }
                }
            }
        }
    }
    return true;
}

// @early-stop
RVA(0x0007c3d0, 0x1d0)
void CGruntMgr::BeginLevelFinish(FinishLevelReason reason) {
    switch (reason) {
        case FINISH_REASON_WARPSTONE_EXIT:
            if (m_finishState != FINISH_STATE_DEFEAT) {
                CSound* p = m_world->SoundRegistry()->GetSound("GAME_FINISHLEVEL");
                StartFinishDelay(p->GetSound()->GetDurationMs() + 500);
                m_world->SoundRegistry()->PlaySound("GAME_FINISHLEVEL");
                m_finishState = FINISH_STATE_VICTORY;
                m_playerControlEnabled = false;
                m_finishReason = reason;
                return;
            }
            break;
        case FINISH_REASON_WARPSTONE_RESET:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_BATTLEZ_VICTORY:
            m_finishState = FINISH_STATE_VICTORY;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_TIME_EXPIRED:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_NO_GRUNTZ_REMAIN:
            if (m_finishState == FINISH_STATE_ACTIVE) {
                m_finishState = FINISH_STATE_DEFEAT;
                if (m_localWarlord != NULL) {
                    m_localWarlord->SetDeath();
                }
            }
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_BATTLEZ_DEFEAT:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        default:
            return;
    }
    m_playerControlEnabled = false;
    m_finishReason = reason;
}

RVA(0x0007c620, 0x500)
b32 CGruntMgr::SpawnPickup(
    PickupType pickupType,
    i32 x,
    i32 y,
    i32 faceDirection,
    i32 warpstoneVariant,
    i32 damage
) {
    if (pickupType == PICKUP_NONE) {
        return false;
    }

    CString imageSetName;
    switch (pickupType) {
        case PICKUP_BOMB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_BOMBZ";
            break;
        case PICKUP_BOOMERANG:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_BOOMERANGZ";
            break;
        case PICKUP_BRICK:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_BRICKZ";
            break;
        case PICKUP_CLUB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_CLUBZ";
            break;
        case PICKUP_GAUNTLETZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GAUNTLETZ";
            break;
        case PICKUP_GLOVEZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GLOVEZ";
            break;
        case PICKUP_GOOBER:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GOOBERZ";
            break;
        case PICKUP_GRAVITYBOOTZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GRAVITYBOOTZ";
            break;
        case PICKUP_GUNHAT:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GUNHATZ";
            break;
        case PICKUP_NERFGUN:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_NERFGUNZ";
            break;
        case PICKUP_ROCK:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_ROCKZ";
            break;
        case PICKUP_SHIELD:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SHIELDZ";
            break;
        case PICKUP_SHOVEL:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SHOVELZ";
            break;
        case PICKUP_SPRING:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SPRINGZ";
            break;
        case PICKUP_SPY:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SPYZ";
            break;
        case PICKUP_SWORD:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SWORDZ";
            break;
        case PICKUP_TIMEBOMB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_TIMEBOMBZ";
            break;
        case PICKUP_TOOB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_TOOBZ";
            break;
        case PICKUP_WAND:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_WANDZ";
            break;
        case PICKUP_WARPSTONE:
            if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {

                CState* state = g_gameReg->GetCurrentState();
                CString levelKey;
                levelKey.Format("Level%i", state->m_levelIndex);
                imageSetName.Format(
                    "GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ%i",
                    g_buteMgr.GetInt("WarpStone", static_cast<const char*>(levelKey))
                );
            } else {
                imageSetName.Format("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ%i", warpstoneVariant);
            }
            break;
        case PICKUP_WELDER:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_WELDERZ";
            break;
        case PICKUP_WINGZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_WINGZ";
            break;
        case PICKUP_BABYWALKER:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_BABYWALKERZ";
            break;
        case PICKUP_BEACHBALL:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_BEACHBALLZ";
            break;
        case PICKUP_BIGWHEEL:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_BIGWHEELZ";
            break;
        case PICKUP_GOKART:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_GOKARTZ";
            break;
        case PICKUP_JACKINTHEBOX:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_JACKINTHEBOXZ";
            break;
        case PICKUP_JUMPROPE:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_JUMPROPEZ";
            break;
        case PICKUP_POGOSTICK:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_POGOSTICKZ";
            break;
        case PICKUP_SCROLL:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_SCROLLZ";
            break;
        case PICKUP_SQUEAKTOY:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_SQUEAKTOYZ";
            break;
        case PICKUP_YOYO:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_YOYOZ";
            break;
        case PICKUP_MEGAPHONE:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_MEGAPHONEZ";
            break;
        case PICKUP_HEALTH1:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_HEALTH1";
            break;
        case PICKUP_HEALTH2:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_HEALTH2";
            break;
        case PICKUP_HEALTH3:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_HEALTH3";
            break;
        case PICKUP_CONVERSION:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_CONVERSION";
            break;
        case PICKUP_DEATHTOUCH:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_DEATHTOUCH";
            break;
        case PICKUP_GHOST:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_GHOST";
            break;
        case PICKUP_INVULNERABILITY:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_INVULNERABILITY";
            break;
        case PICKUP_REACTIVEARMOR:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_REACTIVEARMOR";
            break;
        case PICKUP_ROIDZ:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_ROIDZ";
            break;
        case PICKUP_SUPERSPEED:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_SUPERSPEED";
            break;
        case PICKUP_W:
            imageSetName = "GAME_INGAMEICONZ_SECRETW";
            break;
        case PICKUP_A:
            imageSetName = "GAME_INGAMEICONZ_SECRETA";
            break;
        case PICKUP_R:
            imageSetName = "GAME_INGAMEICONZ_SECRETR";
            break;
        case PICKUP_P:
            imageSetName = "GAME_INGAMEICONZ_SECRETP";
            break;
        case PICKUP_STOPWATCH:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_STOPWATCH";
            break;
        case PICKUP_COIN:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_COIN";
            break;
        case PICKUP_COVEREDTIMEBOMB: {
            CDynamic* timeBomb = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                x,
                y,
                SORTKEY_PROJECTILE,
                "TimeBomb",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (timeBomb) {
                timeBomb->SetDamage(g_buteMgr.GetDword("Powerupz", "CoveredTimeBombTime", 0x7d0));
            }
            return timeBomb != NULL;
        }
        default:
            return false;
    }

    CSprite* pickup = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        x,
        y,
        SORTKEY_INGAME_INFO,
        "InGameIcon",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (!pickup) {
        return false;
    }
    pickup->SetImageSetByName(imageSetName);
    pickup->SetDamage(damage);
    pickup->SetScore(0);
    pickup->SetPoints(0);
    pickup->SetSmarts(0);
    pickup->SetPowerup(0);
    pickup->SetHealth(0);
    pickup->m_direction = 0;
    pickup->m_faceDirection = faceDirection;
    return true;
}

RVA(0x0007cc60, 0xa7)
b32 CGruntMgr::SaveSelectionGroup(i32 idx) {
    POSITION pos = m_selectionGroups[idx].GetHeadPosition();
    while (pos != NULL) {
        Coord* payload = static_cast<Coord*>(m_selectionGroups[idx].GetNext(pos));
        if (payload != NULL) {
            g_coordPool.Push(payload);
        }
    }
    m_selectionGroups[idx].RemoveAll();
    pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* src = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        Coord* dst = g_coordPool.Pop();
        *dst = *src;
        m_selectionGroups[idx].AddTail(dst);
    }
    m_lastRecalledGroup = -1;
    return true;
}

RVA(0x0007cd40, 0x18f)
b32 CGruntMgr::SelectGroup(i32 slot) {
    DeselectAllGruntz();
    CActionOptions* menu = m_actionOptionsMenu;
    if (menu != NULL && menu->IsActive() != false) {
        CloseActionOptionsMenu();
    }
    POSITION pos = m_selectionGroups[slot].GetHeadPosition();
    if (pos == NULL) {
        m_lastRecalledGroup = -1;
        return false;
    }

    RECT bbox;
    bbox.right = 0;
    bbox.bottom = 0;
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    bbox.left = plane->GetPlanePixelWidth() - 1;
    bbox.top = plane->GetPlanePixelHeight() - 1;
    do {
        POSITION cur = pos;
        Coord* payload = static_cast<Coord*>(m_selectionGroups[slot].GetNext(pos));
        CGrunt* grunt = UnitAt(payload->m_x, payload->m_y);
        if (grunt != NULL) {
            SelectGrunt(payload->m_x, payload->m_y, true, false);
            if (m_lastRecalledGroup == slot) {
                CDynamic* disp = grunt->GetSpriteObject();
                i32 x = disp->m_screenX;
                i32 y = disp->m_screenY;
                bbox.left = min(x, bbox.left);
                bbox.right = max(x, bbox.right);
                bbox.top = min(y, bbox.top);
                bbox.bottom = max(y, bbox.bottom);
            }
        } else {
            g_coordPool.Push(payload);
            m_selectionGroups[slot].RemoveAt(cur);
        }
    } while (pos != NULL);
    if (m_lastRecalledGroup == slot) {
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
            ->SetCameraPosition(
                bbox.left + (bbox.right - bbox.left) / 2,
                bbox.top + (bbox.bottom - bbox.top) / 2
            );
        m_lastRecalledGroup = -1;
        return true;
    }
    m_lastRecalledGroup = slot;
    return true;
}

RVA(0x0007cf40, 0x12e)
b32 CGruntMgr::CenterOnGroup(b32 trackUnit) {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    if (pos == NULL) {
        return false;
    }
    RECT bbox;
    i32 count = 0;
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    bbox.left = plane->GetPlanePixelWidth() - 1;
    bbox.top = plane->GetPlanePixelHeight() - 1;
    bbox.right = 0;
    bbox.bottom = 0;
    do {
        Coord* identity = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(identity->m_x, identity->m_y);
        if (grunt != NULL) {
            count++;
            CDynamic* object = grunt->GetSpriteObject();
            i32 gx = object->m_screenX;
            i32 gy = object->m_screenY;
            bbox.left = min(gx, bbox.left);
            bbox.right = max(gx, bbox.right);
            bbox.top = min(gy, bbox.top);
            bbox.bottom = max(gy, bbox.bottom);
        }
    } while (pos != NULL);
    i32 cy = bbox.top + (bbox.bottom - bbox.top) / 2;
    i32 cx = bbox.left + (bbox.right - bbox.left) / 2;
    (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SetCameraPosition(cx, cy);
    if (trackUnit != false && count == 1) {
        CGrunt* selectedGrunt = SoleSelectedGrunt();
        if (selectedGrunt != NULL) {
            i32 playerIndex = selectedGrunt->GetPlayerIndex();
            i32 unitIndex = selectedGrunt->GetUnitIndex();
            if (IsGruntSelected(playerIndex, unitIndex)) {
                SetCameraTarget(playerIndex, unitIndex);
            }
        }
    }
    return true;
}

RVA(0x0007d0c0, 0x57)
void CGruntMgr::RemoveAllGroups() {
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            Coord* payload = static_cast<Coord*>(m_selectionGroups[groupIndex].GetNext(pos));
            if (payload != NULL) {
                g_coordPool.Push(payload);
            }
        }
        m_selectionGroups[groupIndex].RemoveAll();
    }
    m_lastRecalledGroup = -1;
}

RVA(0x0007d140, 0x61)
b32 CGruntMgr::StartPlayerVictorySequence(i32 playerIndex) {
    for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
        CGrunt* unit = UnitAt(playerIndex, unitIndex);
        if (unit != NULL && unit->IsDeathAnimationStarted() == false) {
            unit->SetExit();
        }
    }
    if (playerIndex == g_curPlayer) {
        m_playerControlEnabled = false;
    }
    (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->ResetCursor();
    return true;
}

RVA(0x0007d1d0, 0x9d)
i32 CGruntMgr::NearestOtherPlayerUnitDistSq(i32 skipPlayerIndex, i32 px, i32 py) {
    i32 tx = px >> TILE_SHIFT_PX;
    i32 ty = py >> TILE_SHIFT_PX;
    i32 best = INT_MAX;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        if (playerIndex != skipPlayerIndex) {
            for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
                CGrunt* g = UnitAt(playerIndex, unitIndex);
                if (g != NULL && g->IsEntranceCommitted() != false) {
                    CDynamic* o = g->GetSpriteObject();
                    i32 dx = (o->m_screenX >> TILE_SHIFT_PX) - tx;
                    i32 dy = (o->m_screenY >> TILE_SHIFT_PX) - ty;
                    i32 d = abs(SquaredDistance(dx, dy));
                    best = min(d, best);
                }
            }
        }
    }
    return best;
}

RVA(0x0007d2a0, 0x64)
i32 CGruntMgr::GetGroup(i32 playerIndex, i32 unitIndex) {
    if (playerIndex != g_curPlayer) {
        return 0;
    }
    i32 marker = 0;
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            Coord* payload = static_cast<Coord*>(m_selectionGroups[groupIndex].GetNext(pos));
            if (payload->m_x == playerIndex && payload->m_y == unitIndex) {
                if (marker != 0) {
                    return SELECTION_GROUP_MARKER_MULTIPLE;
                }
                marker = groupIndex;
            }
        }
    }
    return marker;
}

RVA(0x0007d330, 0xd3)
void CGruntMgr::DestroyAllAnims() {
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt != NULL) {
                grunt->DestroyAnims();
            }
        }
    }

    CDynamicMgr* children = m_world->ChildGroup();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->NextChild(pos);
        if (obj != NULL) {
            CLogic* record = obj->GetLogicRecord();

            if (record->GetDispatch() == Projectile) {
                (static_cast<CProjectile*>(record->UserLogic()))->m_sound = NULL;
            }
        }
    }

    CDirectSoundBuffer* rollingballSound = m_rollingballLoop;
    if (rollingballSound != NULL) {
        rollingballSound->Stop();
        m_rollingballLoop = NULL;
    }
    CDirectSoundBuffer* teleportSound = m_teleportLoop;
    if (teleportSound != NULL) {
        teleportSound->Stop();
        m_teleportLoop = NULL;
    }
    CState* state = g_gameReg->GetCurState();
    if (state != NULL) {
        CGruntzStatusBar* statusBar = (static_cast<CPlay*>(state))->m_statusBar;
        if (statusBar != NULL) {
            CDirectSoundBuffer* destructWarningSound = statusBar->m_destructWarningSound;
            if (destructWarningSound != NULL) {
                destructWarningSound->Stop();
                statusBar->m_destructWarningSound = NULL;
            }
        }
    }
}

RVA(0x0007d450, 0x112)
b32 CGruntMgr::ToggleToolTargeting() {
    if (m_targetingCursorId != 0) {
        m_targetingCursorId = 0;
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SetCursor(0, false);
        return false;
    }
    m_targetingCursorId = 0;

    CGrunt* grunt = SoleSelectedGrunt();
    if (grunt != NULL && grunt->GetPlayerIndex() == g_curPlayer) {
        if (grunt->CanShowStamina() == false) {
            CloseActionOptionsMenu();
        } else {
            PickupType v = grunt->GetEquippedToolType();
            if (v == PICKUP_WAND) {
                g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                    grunt->LastTilePx().m_x,
                    grunt->LastTilePx().m_y,
                    0,
                    0,
                    false,
                    TARGET_SELECTION_GRUNT,
                    true
                );
            } else {
                m_targetingCursorId = IDX(v) + kPickupCursorIdBase;
                (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
                    ->SetCursor(IDX(v) + kPickupCursorIdBase, false);
            }
            CloseActionOptionsMenu();
        }
    }
    return true;
}

RVA(0x0007d5c0, 0xdc)
b32 CGruntMgr::ToggleToyTargeting() {
    if (m_targetingCursorId != 0) {
        m_targetingCursorId = 0;
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SetCursor(0, false);
        return false;
    }
    m_targetingCursorId = 0;
    CGrunt* grunt = SoleSelectedGrunt();
    if (grunt != NULL && grunt->GetPlayerIndex() == g_curPlayer) {
        if (grunt->GetActivePickupType() >= PICKUP_TOYZ_FIRST) {
            CloseActionOptionsMenu();
        } else {
            PickupType kind = grunt->GetCarriedToyType();
            if (kind == PICKUP_SCROLL) {
                CDynamic* o = grunt->GetSpriteObject();
                g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                    o->m_screenX,
                    o->m_screenY,
                    0,
                    0,
                    false,
                    TARGET_SELECTION_TOY,
                    true
                );
            } else if (kind != PICKUP_NONE) {
                m_targetingCursorId = IDX(kind) + kPickupCursorIdBase;
                (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
                    ->SetCursor(IDX(kind) + kPickupCursorIdBase, false);
            }
            CloseActionOptionsMenu();
        }
    }
    return true;
}

RVA(0x0007d6e0, 0xea)
b32 CGruntMgr::StopSelectedGruntz() {
    if (m_playerControlEnabled == false) {
        return false;
    }

    u8 unitIndices[0x80];
    u8 count = 0;
    char playerIndex;
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    if (pos != NULL) {
        i32 localPlayerIndex = g_curPlayer;
        do {
            Coord* identity = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));

            CGrunt* grunt = UnitAt(identity->m_x, identity->m_y);
            playerIndex = static_cast<char>(identity->m_x);
            if (grunt->GetPlayerIndex() == localPlayerIndex && grunt->IsBusy() == false) {
                unitIndices[count] = static_cast<u8>(identity->m_y);
                count++;
            }
        } while (pos != NULL);
    }
    if (count == 1) {
        g_gameReg->GetCommandMgr()->EnqueueSingle(
            true,
            playerIndex,
            static_cast<char>(unitIndices[0]),
            static_cast<char>(IDX(PLAYERCMD_STOP)),
            0,
            0,
            0,
            0
        );
    } else {
        g_gameReg->GetCommandMgr()->EnqueueMulti(
            true,
            playerIndex,
            count,
            unitIndices,
            static_cast<char>(IDX(PLAYERCMD_STOP)),
            0,
            0,
            0
        );
    }
    return true;
}
