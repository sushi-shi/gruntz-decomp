#include <Gruntz/StdAfx.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActionOptionsMenuBar.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ArrivalFlagsPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStats.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntzCmdMgr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayDefeatCountdown.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileGrid.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerErrorMacros.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/Timer.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>

#include <stddef.h>

RVA(0x0006b640, 0x2f)
b32 CTriggerMgr::SetWorld(CGameWorld* world) {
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
void CTriggerMgr::Cleanup() {
    CActionOptionsMenuBar* menu = m_actionOptionsMenu;
    if (menu != NULL) {
        menu->Clear();
        delete menu;
        m_actionOptionsMenu = NULL;
    }
    ClearSelectedUnitIds();
    ClearSelectionGroups();
}

// @early-stop
RVA(0x0006b6d0, 0x434)
i32 CTriggerMgr::SpawnGrunt(
    i32 playerIndex,
    i32 x,
    i32 y,
    i32 z,
    GruntEntranceMode mode,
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
        CGruntzMapMgr* grid = g_gameReg->GetTileGrid();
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

        CWwdSpriteObject* sprite =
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
            if (logic->Place(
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
                CWwdSpriteObject* hole =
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
b32 CTriggerMgr::StartUnitDeathForObject(
    CGrunt* unit,
    i32 playerSelector,
    GruntDeathType deathType,
    i32 killerPlayerIndex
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
            if (units[unitIndex] == unit) {
                return StartUnitDeath(playerIndex, unitIndex, deathType, killerPlayerIndex);
            }
        }
    }
    return false;
}

RVA(0x0006bcb0, 0x6a)
b32 CTriggerMgr::StartUnitDeath(
    i32 playerIndex,
    i32 unitIndex,
    GruntDeathType deathType,
    i32 killerPlayerIndex
) {
    CGrunt* unit = UnitAt(playerIndex, unitIndex);
    if (unit == NULL) {
        return false;
    }
    if (unit->IsDeathAnimationStarted() != false) {
        UnregisterUnit(playerIndex, unitIndex, false);
        return false;
    }

    if (deathType == DEATH_EXIT) {
        unit->StartExitAnimation();
    } else {
        unit->StartDeath(deathType, killerPlayerIndex);
    }
    return true;
}

RVA(0x0006bd40, 0xb3)
b32 CTriggerMgr::RemovePlayerUnitsImmediately(i32 playerSelector) {
    i32 firstPlayerIndex, lastPlayerIndex;
    if (playerSelector == PLAYER_SLOT_ALL) {
        firstPlayerIndex = 0;
        lastPlayerIndex = PLAYER_SLOT_COUNT - 1;
    } else {
        lastPlayerIndex = playerSelector;
        firstPlayerIndex = playerSelector;
    }
    ClearSelection();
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
    ClearSelectionGroups();
    return true;
}

RVA(0x0006be30, 0x47)
CGrunt* CTriggerMgr::PickGruntAtScreenPoint(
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
CGrunt* CTriggerMgr::PickGruntAtWorldPoint(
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
                CWwdSpriteObject* object = grunt->GetSpriteObject();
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
b32 CTriggerMgr::SelectUnit(i32 playerIndex, i32 unitIndex, b32 extendSelection, b32 keepSelected) {
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return false;
    }
    if (playerIndex != g_curPlayer) {

        grunt->CreateHealthSprite();
        grunt->CreateStaminaSprite();
        grunt->CreateToySprite();
        grunt->StartHudRetireTimer();
        return false;
    }
    if (extendSelection == false) {

        ClearSelection();
    } else if (keepSelected == false) {
        if (RemoveUnitFromSelection(playerIndex, unitIndex, false) != false) {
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
b32 CTriggerMgr::WireTileSwitchLogic(CGrunt* g, i32 x, i32 y) {

    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());

    if (g != NULL) {
        g->m_neighborScanEnabled = true;
    }

    CGameLevel* level = m_world->GetLevel();
    TileCollisionKind tag;
    PROBE_TILE(level, x, y, tag);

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
            sw->SwitchDown();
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
                    el->StartTimedSequence();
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
            sw->SwitchDown();
            found = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    el->StartTimedSequence();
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
            m_world->SoundRegistry()->PlayCue("GAME_SECRETSWITCH");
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
            sw->SwitchDown();
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Tick() == false) {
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
            sw->SwitchDown();
            if (sw->AreMultiSwitchLinksActive() == false) {
                return true;
            }
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Tick() == false) {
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
            if (sw->SwitchDown() == false) {
                return true;
            }
            found = false;
            stop = false;
            pos = play->GetTileTriggers()->GetIdleHeadPosition();
            while (pos != NULL && stop == false) {
                CTileTriggerLogic* el = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (el->HasLinkKey(sw->GetCellKey()) != false) {
                    if (el->Tick() == false) {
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
            CTileTriggerLogic* logic = play->GetTileTriggers()->AddLogicDefaults(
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
                logic->StartTimedSequence();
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
            CTileTriggerLogic* logic = play->GetTileTriggers()->AddLogicDefaults(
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
                logic->StartTimedSequence();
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
                sw->SwitchDown();
            } else {
                PickupType gruntKind = g->GetEquippedToolType();
                if (IDX(gruntKind) == sw->m_requiredPickupType
                    || sw->m_requiredPickupType == IDX(g->GetCarriedToyType())) {
                    sw->SwitchDown();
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
                    if (el->Tick() == false) {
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
b32 CTriggerMgr::ApplySwitch(CGrunt* g, i32 sx, i32 sy) {
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CGameLevel* view = m_world->GetLevel();
    TileCollisionKind kind;
    PROBE_TILE(view, sx, sy, kind);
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
            obj->SwitchUp();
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
            obj->SwitchUp();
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
            obj->SwitchUp();

            POSITION pos = play->GetTileTriggers()->GetIdleHeadPosition();
            b32 found = false;
            b32 stop = false;
            while (pos != NULL) {
                if (stop != false) {
                    break;
                }
                CTileTriggerLogic* child = play->GetTileTriggers()->GetNextIdleLogic(pos);
                if (child->HasLinkKey(obj->GetCellKey()) != false) {
                    if (child->Tick() == false) {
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
                        if (child->Tick() == false) {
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
            obj->SwitchUp();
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
            obj->SwitchUp();
            return false;
        }
    }
    return false;
}

RVA(0x0006da60, 0x27)
void CTriggerMgr::EnqueueGuardBegin(i32 playerIndex, i32 unitIndex) {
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
void CTriggerMgr::EnqueueGuardEnd(i32 playerIndex, i32 unitIndex) {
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
i32 CTriggerMgr::UseEquippedToolAt(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY) {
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
    CGameObject* o = grunt->GetSpriteObject();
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
            grunt->StartToolUseAnimation(cellTileX, cellTileY + 1);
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
            grunt->StartToolUseAnimation(cellTileX, cellTileY);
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
            grunt->StartToolUseAnimation(argTileX, argTileY);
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
        CGruntzMapMgr* grid = g_gameReg->GetTileGrid();
        TileCollisionKind collision = grid->CellTypeAt(bx >> TILE_SHIFT_PX, by >> TILE_SHIFT_PX);
        PickupType kind = grunt->GetEquippedToolType();

        switch (kind) {
            case PICKUP_GAUNTLETZ:
                if (collision == TILEKIND_GAUNTLET_ROCK_A || collision == TILEKIND_GAUNTLET_ROCK_B
                    || collision == TILEKIND_GIANT_ROCK || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B
                    || collision == TILEKIND_GAUNTLET_BRICK_C) {
                    grunt->StartToolUseAnimation(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_SHOVEL:
                if (collision == TILEKIND_COVERED_POWERUP
                    || collision == TILEKIND_REVEALED_POWERUP) {
                    grunt->StartToolUseAnimation(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_GOOBER: {
                POSITION pos = GetPuddleHeadPosition();
                while (pos != NULL) {
                    CGruntPuddle* cand = GetNextPuddle(pos);
                    if (cand->IsPending() == false && cand->GetTileX() == argTileX
                        && cand->GetTileY() == argTileY) {
                        grunt->StartToolUseAnimation(argTileX, argTileY);
                        cand->SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE3", 0);
                        cand->m_pending = true;
                        return UNIT_ACTION_DONE;
                    }
                }
                return UNIT_ACTION_REFUSED;
            }
            case PICKUP_SPY:
                grunt->StartToolUseAnimation(cellTileX, cellTileY);
                return UNIT_ACTION_DONE;
            case PICKUP_BRICK:
                if (collision == TILEKIND_HIDDEN_POWERUP || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B) {
                    grunt->StartToolUseAnimation(argTileX, argTileY);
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
                grunt->ApplyPickup(PICKUP_NONE, 1, 0, 0);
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
            HandleToolAnimationCue(                                                                \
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
i32 CTriggerMgr::UseToyAt(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY) {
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
    CGameObject* o = grunt->m_object;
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
        CGruntzMapMgr* grid = g_gameReg->GetTileGrid();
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
    if (hit->ApplyPickup(grunt->GetCarriedToyType(), 1, scrollSpell, 0) != false) {
        grunt->SetCarriedToy(PICKUP_NONE);

        if (hit->GetPlayerIndex() != playerIndex) {
            CGameObject* obj = grunt->m_object;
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
CGrunt* CTriggerMgr::FindAtPixel(i32 x, i32 y) {
    return NULL;
}

// @early-stop
RVA(0x0006e800, 0x189)
b32 CTriggerMgr::MoveUnitTo(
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
void CTriggerMgr::CheckWarpStoneExit(i32 x, i32 y, RECT* tileExtents) {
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
