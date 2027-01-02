#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntMgr.h>
#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/PixelShift.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActionOptions.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/BlockedMaskPreset.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BrickzLogic.h>
#include <Gruntz/BrickzNeighborMacros.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/EffectLogic.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/HazardConstants.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/PlayInline.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/String.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileTriggerErrorMacros.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/ToggleTileId.h>
#include <Gruntz/ToolCursorId.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Lith/BDefs.h>
#include <Logic/UserLogic.h>
#include <RectMacros.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap/Dynamic.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/DynamicMgrLookupInline.h>
#include <Wwd/Logic.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>

DATA(0x00244c54)
i32 g_curPlayer;
DATA(0x00244ca4)
i32 g_defaultGruntColorIndex = 0;

static inline CPoint TileCenterAt(i32 x, i32 y) {
    CPoint center((x & ~TILE_MASK_PX) + TILE_HALF_PX, (y & ~TILE_MASK_PX) + TILE_HALF_PX);
    return center;
}

RVA(0x0006b640, 0x2f)
b32 CGruntMgr::Init(CWap* world) {
    if (world == NULL) {
        return false;
    }
    m_world = world;
    m_cameraTrackingActive = false;
    m_localWarlord = NULL;
    m_finishCheckActive = true;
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
    DeleteSelected();
    RemoveAllGroups();
}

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
        CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr();
        i32 tx = x >> TILE_SHIFT_PX;
        i32 ty = y >> TILE_SHIFT_PX;
        i32 attr = grid->CellFlagsAt(tx, ty);
        if ((attr & BLOCKED_MASK_PLAYER_QUESTZ) != 0 && (passableFlags & attr) == 0) {
            goto fail;
        }
        if ((attr & IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW)) != 0) {
            goto fail;
        }
        if ((attr & IDX(CELL_FLAG_SPIKEZ)) != 0) {
            goto fail;
        }

        b32 inWater;
        if (hasToob != false && (attr & IDX(CELL_FLAG_WATER)) != 0) {
            inWater = true;
        } else {
            inWater = false;
        }
        if (inWater != false && mode != GRUNT_ENTRANCE_NONE) {
            goto fail;
        }

        i32 unitIndex = 0;
        while (m_units[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] != NULL) {
            if (unitIndex >= TM_UNITS_PER_PLAYER) {
                goto fail;
            }
            unitIndex++;
        }
        if (unitIndex >= TM_UNITS_PER_PLAYER) {
            goto fail;
        }

        CSprite* sprite =
            GetDynamicMgr()->CreateSprite(0, x, y, z, "Grunt", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
        if (sprite == NULL) {
            goto fail;
        }
        sprite->GetLogicRecord()->Dispatch(sprite);
        CGrunt* logic = static_cast<CGrunt*>(sprite->GetLogicRecord()->UserLogic());
        CGruntzMgr* game = g_pGruntzMgr;

        i32 colorIndex;
        if (game->GetGameMode() == GAMEMODE_QUESTZ) {
            switch (aiType) {
                case IDX(AI_DUMBCHASER):
                    colorIndex = IDX(TINT_GREEN);
                    break;
                case IDX(AI_SMARTCHASER):
                    colorIndex = IDX(TINT_DKGREEN);
                    break;
                case IDX(AI_CHEAPCHASER):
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
                case IDX(AI_WANDGRUNT):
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

        // Retail bug: when the player has all the gruntz allowed, the sprite made above stays in
        // the world. It should be deleted as it is below when Init fails, or not be made.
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
                return TM_UNIT_NONE;
            }

            if (mode == GRUNT_ENTRANCE_WORMHOLE) {
                CSprite* hole =
                    GetDynamicMgr()
                        ->CreateSprite(0, x, y, 0, "Wormhole", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
                if (hole == NULL) {
                    logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    return TM_UNIT_NONE;
                }
                hole->SetSmarts(g_ButeMgr.GetInt("Wormhole", "EntranceColor", 0xe));
            } else if (mode == GRUNT_ENTRANCE_RESURRECT || mode == GRUNT_ENTRANCE_DROP) {

                if (mode == GRUNT_ENTRANCE_RESURRECT) {
                    logic->SetHealth(HEALTH_RESPAWN);
                }
            } else {
                if (inWater != false) {
                    logic->SetToobWaterMode(true);
                }
                StepOnTile(logic, CPoint(x, y));
            }

            m_units[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] = logic;
            m_unitCountByPlayer[playerIndex]++;
            m_unitExited[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] = false;
            g_pGruntzMgr->GetStatsMgr()->IncreaseSpawnedGruntz(playerIndex);
            return unitIndex;
        }
    }
fail:
    return TM_UNIT_NONE;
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
    CWorldMgr* level = m_world->GetLevel();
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
    // Retail bug: with keepSelected a grunt that is selected already is entered a second time.
    // Only one entry goes when it dies, and the next order follows the other one to no grunt at
    // all.
    CPoint* slot = g_coordPool.PopCopy(CPoint(playerIndex, unitIndex));
    m_selectedUnitIds.AddTail(slot);

    return grunt->Select();
}

RVA(0x0006c130, 0xe38)
b32 CGruntMgr::StepOnTile(CGrunt* g, CPoint px) {

    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());

    if (g != NULL) {
        g->SetNeighborScanEnabled(true);
    }

    CWorldMgr* level = m_world->GetLevel();
    TileCollisionKind tag = level->GetTileAttribute(px.x, px.y);

    CTileTriggerSwitchLogic* sw;
    POSITION pos;
    b32 found;
    b32 stop;

    switch (tag) {
        case TILEKIND_TIME_SWITCH:
            sw = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_TIME_SWITCH
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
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
                    px.x,
                    px.y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_TIME_TRIGGER
                );
                return false;
            }
            return true;

        case TILEKIND_SECRET_SWITCH:
            sw = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_SECRET_SWITCH
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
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
                    px.x,
                    px.y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_SECRET_TRIGGER
                );
                return false;
            }
            g_pGruntzMgr->GetStatsMgr()->RecordSecretFound();
            m_world->GetSoundMgr()->PlaySound("GAME_SECRETSWITCH");
            if (g != NULL) {
                if (::PtInRect(
                        g_pGruntzMgr->GetViewBounds(),
                        g->GetSpriteObject()->m_screenX,
                        g->GetSpriteObject()->m_screenY
                    )) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                        g,
                        VOICE_SECRETSWITCH,
                        VOICE_ANY_VARIANT,
                        false,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                }
            } else if (::PtInRect(g_pGruntzMgr->GetViewBounds(), px.x, px.y)) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    NULL,
                    VOICE_SECRETSWITCH,
                    VOICE_ANY_VARIANT,
                    true,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            return true;

        case TILEKIND_TOGGLE_SWITCH:
        case TILEKIND_HOLD_SWITCH:
        case TILEKIND_ONCE_ONLY_SWITCH:
            sw = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_ANY
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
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
                    px.x,
                    px.y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_WIRE_TRIGGER
                );
                return false;
            }
            return true;

        case TILEKIND_MULTI_SWITCH:
            sw = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_MULTI_SWITCH
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_MULTI_SWITCH
                );
                return false;
            }
            found = false;
            sw->SetDown();
            if (static_cast<CTileMultiTriggerSwitchLogic*>(sw)->IsEverySwitchDown() != false) {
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
                        px.x,
                        px.y,
                        TRIGERR_LINK_BROKEN,
                        TRIGSITE_WIRE_MULTI_TRIGGER
                    );
                    return false;
                }
            }
            return true;

        case TILEKIND_EXCLUSIVE_SWITCH:
            sw = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_EXCLUSIVE_SWITCH
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_EXCLUSIVE_SWITCH
                );
                return false;
            }
            found = false;
            if (sw->SetDown() != false) {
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
                        px.x,
                        px.y,
                        TRIGERR_LINK_BROKEN,
                        TRIGSITE_WIRE_EXCLUSIVE_TRIGGER
                    );
                    return false;
                }
            }
            return true;

        case TILEKIND_ARROW_UP:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_UP:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->SetFinalDestination(
                CPoint(px.x, px.y - TILE_SIZE_PX),
                ARRIVAL_ACTION_NONE,
                BLOCKED_MASK_OWN,
                true,
                0
            );
            return true;

        case TILEKIND_ARROW_RIGHT:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_RIGHT:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->SetFinalDestination(
                CPoint(px.x + TILE_SIZE_PX, px.y),
                ARRIVAL_ACTION_NONE,
                BLOCKED_MASK_OWN,
                true,
                0
            );
            return true;

        case TILEKIND_ARROW_DOWN:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_DOWN:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->SetFinalDestination(
                CPoint(px.x, px.y + TILE_SIZE_PX),
                ARRIVAL_ACTION_NONE,
                BLOCKED_MASK_OWN,
                true,
                0
            );
            return true;

        case TILEKIND_ARROW_LEFT:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_LEFT:
            if (g == NULL || g->IsDeathAnimationStarted() != false) {
                return true;
            }
            g->SetBusy(true);
            g->SetFinalDestination(
                CPoint(px.x - TILE_SIZE_PX, px.y),
                ARRIVAL_ACTION_NONE,
                BLOCKED_MASK_OWN,
                true,
                0
            );
            return true;

        case TILEKIND_ARROW_ANY_DIRECTION:
            if (g != NULL && g->IsDeathAnimationStarted() == false) {
                g->SetBusy(true);
                switch (g->m_facing.m_direction) {
                    case DIR_NORTH:
                        g->SetFinalDestination(
                            CPoint(px.x, px.y - TILE_SIZE_PX),
                            ARRIVAL_ACTION_NONE,
                            BLOCKED_MASK_OWN,
                            true,
                            0
                        );
                        return true;
                    case DIR_EAST:
                        g->SetFinalDestination(
                            CPoint(px.x + TILE_SIZE_PX, px.y),
                            ARRIVAL_ACTION_NONE,
                            BLOCKED_MASK_OWN,
                            true,
                            0
                        );
                        return true;
                    case DIR_SOUTH:
                        g->SetFinalDestination(
                            CPoint(px.x, px.y + TILE_SIZE_PX),
                            ARRIVAL_ACTION_NONE,
                            BLOCKED_MASK_OWN,
                            true,
                            0
                        );
                        return true;
                    case DIR_WEST:
                        g->SetFinalDestination(
                            CPoint(px.x - TILE_SIZE_PX, px.y),
                            ARRIVAL_ACTION_NONE,
                            BLOCKED_MASK_OWN,
                            true,
                            0
                        );
                        return true;
                    default:
                        g->SetFinalDestination(
                            CPoint(px.x, px.y),
                            ARRIVAL_ACTION_NONE,
                            BLOCKED_MASK_OWN,
                            true,
                            0
                        );
                        return true;
                }
            }

        // Retail bug: the arrow above has no return for a rolling ball or a dying grunt, so it
        // runs in here and crumbles into water. The other arrows do nothing for them.
        case TILEKIND_CRUMBLEWATERBRIDGE: {
            CTileTriggerLogic* logic = play->GetTileTriggers()->AddTrigger(
                tag,
                TRIGID_CRUMBLE_TRIGGER,
                px.x >> TILE_SHIFT_PX,
                px.y >> TILE_SHIFT_PX,
                0,
                IDX(CRUMBLEDTILE_WATER),
                0,
                g_ButeMgr.GetDword("Hazardz", "CrumbleTileDelay"),
                0
            );
            if (logic != NULL) {
                logic->Start();
            }
            return true;
        }

        case TILEKIND_CRUMBLEDEATHBRIDGE: {
            i32 tileX = px.x >> TILE_SHIFT_PX;
            i32 tileY = px.y >> TILE_SHIFT_PX;
            i32 tileToken = IDX(CRUMBLEDTILE_DEATH_A);
            if (play->GetLevelArea() > AREA_TILESET_A_LAST) {
                tileToken = IDX(CRUMBLEDTILE_DEATH_B);
            }
            CTileTriggerLogic* logic = play->GetTileTriggers()->AddTrigger(
                tag,
                TRIGID_CRUMBLE_TRIGGER,
                tileX,
                tileY,
                0,
                tileToken,
                0,
                g_ButeMgr.GetDword("Hazardz", "CrumbleTileDelay"),
                0
            );
            if (logic != NULL) {
                logic->Start();
            }
            return true;
        }

        case TILEKIND_CHECKPOINT:
            if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ || g == NULL
                || g->GetPlayerIndex() != g_curPlayer) {
                return false;
            }
            sw = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_CHECKPOINT_SWITCH
            );
            if (sw == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for plate at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_WIRE_CHECKPOINT
                );
                return false;
            }
            if (sw->GetRequiredPickupType() == IDX(PICKUP_NONE)) {
                sw->SetDown();
            } else {
                if (sw->GetRequiredPickupType() == IDX(ACTIVE_OR_SAVED_TOOL(g))
                    || sw->GetRequiredPickupType() == IDX(g->GetCarriedToyType())) {
                    sw->SetDown();
                } else {
                    g->PlayVoiceInView(VOICE_CHECKPOINT_BAD);
                }
            }
            found = false;
            if (static_cast<CCheckpointTriggerSwitchLogic*>(sw)->IsEverySwitchDown() == false) {
                return false;
            }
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
                    px.x,
                    px.y,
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
b32 CGruntMgr::StepOffTile(CGrunt* g, CPoint px) {
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    CWorldMgr* view = m_world->GetLevel();
    TileCollisionKind kind = view->GetTileAttribute(px.x, px.y);
    switch (kind) {
        case TILEKIND_TIME_SWITCH_DOWN: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_TIME_SWITCH
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_TIME_SWITCH
                );
                return false;
            }
            obj->SetUp();
            return true;
        }
        case TILEKIND_TOGGLE_SWITCH_DOWN: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_ANY
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_TOGGLE_SWITCH
                );
                return false;
            }
            obj->SetUp();
            return true;
        }
        case TILEKIND_HOLD_SWITCH_DOWN: {
            CTileTriggerSwitchLogic* obj = play->GetTileTriggers()->GetTriggerSwitchFromID(
                CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                TRIGID_ANY
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_HOLD_SWITCH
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
                    px.x,
                    px.y,
                    TRIGERR_LINK_BROKEN,
                    TRIGSITE_APPLY_HOLD_TRIGGER
                );
                return false;
            }
            return true;
        }
        case TILEKIND_MULTI_SWITCH_DOWN: {
            CTileMultiTriggerSwitchLogic* obj = static_cast<CTileMultiTriggerSwitchLogic*>(
                play->GetTileTriggers()->GetTriggerSwitchFromID(
                    CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                    TRIGID_MULTI_SWITCH
                )
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_MULTI_SWITCH
                );
                return false;
            }
            b32 found = false;
            if (obj->IsEverySwitchDown() != false) {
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
                        px.x,
                        px.y,
                        TRIGERR_LINK_BROKEN,
                        TRIGSITE_APPLY_MULTI_TRIGGER
                    );
                    return false;
                }
            }
            obj->SetUp();
            return true;
        }
        case TILEKIND_CHECKPOINT_DOWN: {

            if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                return false;
            }
            if (g == NULL) {
                return false;
            }
            if (g->GetPlayerIndex() != g_curPlayer) {
                return false;
            }
            CCheckpointTriggerSwitchLogic* obj = static_cast<CCheckpointTriggerSwitchLogic*>(
                play->GetTileTriggers()->GetTriggerSwitchFromID(
                    CellKey(px.x >> TILE_SHIFT_PX, px.y >> TILE_SHIFT_PX),
                    TRIGID_CHECKPOINT_SWITCH
                )
            );
            if (obj == NULL) {
                REPORT_TILE_TRIGGER_ERROR(
                    "No switch logic found for switch at: x=%d, y=%d",
                    px.x,
                    px.y,
                    TRIGERR_LOOKUP_MISS,
                    TRIGSITE_APPLY_CHECKPOINT
                );
                return false;
            }
            if (obj->IsEverySwitchDown() != false) {
                return false;
            }
            obj->SetUp();
            return false;
        }
    }
    return false;
}

RVA(0x0006da60, 0x27)
void CGruntMgr::SetPlayerDefender(i32 playerIndex, i32 unitIndex) {
    g_pGruntzMgr->GetCommandMgr()->BeginGuard(playerIndex, unitIndex);
}

RVA(0x0006daa0, 0x27)
void CGruntMgr::ClearPlayerDefender(i32 playerIndex, i32 unitIndex) {
    g_pGruntzMgr->GetCommandMgr()->EndGuard(playerIndex, unitIndex);
}

RVA(0x0006dae0, 0x4f9)
i32 CGruntMgr::UseTool(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY) {
    i32 hitPlayerIndex;
    i32 hitUnitIndex;
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return UNIT_ACTION_REFUSED;
    }
    i32 argTileX = worldX >> TILE_SHIFT_PX;
    i32 argTileY = worldY >> TILE_SHIFT_PX;
    i32 cellTileX = grunt->TilePx().x >> TILE_SHIFT_PX;
    i32 cellTileY = grunt->TilePx().y >> TILE_SHIFT_PX;
    if (!IsGruntAtSavedScreenPos(grunt)) {
        return UNIT_ACTION_OUT_OF_RANGE;
    }
    {
        PickupType k = grunt->GetEquippedToolType();
        if (k == PICKUP_WAND && grunt->CanUseItem() != false) {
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
            if (grunt->CanUseItem() != false) {
                grunt->SetUsingItem(argTileX, argTileY);
                return UNIT_ACTION_DONE;
            }
            return UNIT_ACTION_REFUSED;
        }
        PickupType kDiag = grunt->GetEquippedToolType();
        if (kDiag == PICKUP_BOMB) {

            if (cellTileY != argTileY && cellTileX != argTileX) {
                i32 distanceX = abs(argTileX - cellTileX);
                i32 distanceY = abs(argTileY - cellTileY);
                if (distanceY != distanceX) {
                    return UNIT_ACTION_OUT_OF_RANGE;
                }
            }
            if (grunt->CanUseItem() == false) {
                return UNIT_ACTION_REFUSED;
            }
            grunt->SetUsingItem(argTileX, argTileY);
            return UNIT_ACTION_DONE;
        }
        i32 bx = (worldX & ~TILE_MASK_PX) + TILE_HALF_PX;
        i32 by = (worldY & ~TILE_MASK_PX) + TILE_HALF_PX;
        if (grunt->IsPtInToolAA(bx, by) == false) {
            return UNIT_ACTION_OUT_OF_RANGE;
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
        if (grunt->CanUseItem() == false) {
            return UNIT_ACTION_REFUSED;
        }
        TileCollisionKind collision =
            g_pGruntzMgr->GetMapMgr()->CellTypeAt(bx >> TILE_SHIFT_PX, by >> TILE_SHIFT_PX);
        PickupType kind = grunt->GetEquippedToolType();

        switch (kind) {
            case PICKUP_GAUNTLETZ:
                if (collision == TILEKIND_ROCK_A || collision == TILEKIND_ROCK_B
                    || collision == TILEKIND_GIANT_ROCK || collision == TILEKIND_BRICKZ_1_HIGH
                    || collision == TILEKIND_BRICKZ_2_HIGH || collision == TILEKIND_BRICKZ_3_HIGH) {
                    grunt->SetUsingItem(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_SHOVEL:
                if (collision == TILEKIND_MOUND || collision == TILEKIND_HOLE) {
                    grunt->SetUsingItem(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_GOOBER: {
                POSITION pos = GetPuddleHeadPosition();
                while (pos != NULL) {
                    CGruntPuddle* cand = GetNextPuddle(pos);
                    if (cand->IsPending() == false && cand->GetTileX() == (worldX >> TILE_SHIFT_PX)
                        && cand->GetTileY() == (worldY >> TILE_SHIFT_PX)) {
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
                if (collision == TILEKIND_BRICK_PAD || collision == TILEKIND_BRICKZ_1_HIGH
                    || collision == TILEKIND_BRICKZ_2_HIGH) {
                    grunt->SetUsingItem(argTileX, argTileY);
                    return UNIT_ACTION_DONE;
                }
                return UNIT_ACTION_REFUSED;
            case PICKUP_BOOMERANG:
                return grunt->ThrowProjectile(bx, by) != false;
            case PICKUP_GUNHAT:
            case PICKUP_NERFGUN:
            case PICKUP_ROCK:
                return grunt->ThrowProjectile(bx, by) != false;
            case PICKUP_TIMEBOMB:
                return grunt->ThrowProjectile(bx, by) != false;
            case PICKUP_WELDER:
            case PICKUP_WINGZ:
                return grunt->ThrowProjectile(bx, by) != false;
            case PICKUP_WARPSTONE: {
                if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                    return UNIT_ACTION_REFUSED;
                }
                i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(argTileX, argTileY);
                if ((flags & (BLOCKED_MASK_TERRAIN | IDX(CELL_FLAG_OBJECT))) != 0
                    || (flags & IDX(CELL_FLAG_DEATH)) != 0) {
                    return UNIT_ACTION_REFUSED;
                }
                AddInGameIcon(PICKUP_WARPSTONE, bx, by, 0, grunt->GetWarpstoneAnchorIndex(), 0);
                grunt->TurnToFace(bx, by);
                grunt->FinishCombat();
                grunt->GiveItem(PICKUP_NONE, true, 0, false);
                return UNIT_ACTION_DONE;
            }
        }
        return UNIT_ACTION_REFUSED;
    }
}

#define CANCEL_UNIT_TOOL_EFFECTS(unit, player, index)                                              \
    {                                                                                              \
        if ((unit)->IsAnimationAct("I")) {                                                         \
            GruntUsingItem(                                                                        \
                (player),                                                                          \
                (index),                                                                           \
                (unit)->ToolTargetTile().x,                                                        \
                (unit)->ToolTargetTile().y,                                                        \
                (unit)->m_activePickupType,                                                        \
                ANIM_EVENT_NO_ANIMATION                                                            \
            );                                                                                     \
        }                                                                                          \
    }

RVA(0x0006e120, 0x552)
i32 CGruntMgr::UseToy(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY) {
    CPoint destination;
    CGrunt* hit;
    i32 scrollSpell;
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false || grunt->IsBusy() != false) {
        return UNIT_ACTION_REFUSED;
    }
    i32 argTileX = worldX >> TILE_SHIFT_PX;
    i32 argTileY = worldY >> TILE_SHIFT_PX;
    i32 cellTileX = grunt->TilePx().x >> TILE_SHIFT_PX;
    i32 cellTileY = grunt->TilePx().y >> TILE_SHIFT_PX;
    if (!IsGruntAtSavedScreenPos(grunt)) {
        return UNIT_ACTION_OUT_OF_RANGE;
    }

    if (cellTileX == argTileX && cellTileY == argTileY
        && grunt->GetCarriedToyType() != PICKUP_SCROLL && g_traitorMode == false) {
        return UNIT_ACTION_REFUSED;
    }
    destination =
        CPoint((worldX & ~TILE_MASK_PX) + TILE_HALF_PX, (worldY & ~TILE_MASK_PX) + TILE_HALF_PX);
    if (grunt->IsPtInToyAA(destination.x, destination.y) == false) {
        return UNIT_ACTION_OUT_OF_RANGE;
    }

    grunt->ClearArrivalAction();
    i32 hitPlayerIndex;
    i32 hitUnitIndex;
    hit = PickGruntAtWorldPoint(worldX, worldY, &hitPlayerIndex, &hitUnitIndex, PLAYER_SLOT_ALL);
    if (hit == NULL) {
        CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr();
        i32 flags = grid->CellFlagsAt(worldX >> TILE_SHIFT_PX, worldY >> TILE_SHIFT_PX);
        if ((flags & (BLOCKED_MASK_TERRAIN | IDX(CELL_FLAG_OBJECT))) != 0
            || (flags & IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW)) != 0) {
            return UNIT_ACTION_REFUSED;
        }

        PickupType kind = grunt->GetCarriedToyType();
        i32 scrollSpell = 0;
        if (kind == PICKUP_SCROLL) {
            scrollSpell = grunt->GetScrollSpell();
        }
        if (SpawnToyBox(destination.x, destination.y, playerIndex, kind, scrollSpell) == false) {
            return UNIT_ACTION_REFUSED;
        }

        CANCEL_UNIT_TOOL_EFFECTS(grunt, playerIndex, unitIndex);
        grunt->TurnToFace(destination.x, destination.y);
        if (grunt->IsInCombat() != false && grunt->IsAttackQueued() == false) {
            grunt->SetBusy(false);
            grunt->SetAttackWindupActive(false);
            grunt->SetAttackQueued(false);
            grunt->SetInCombat(false);
            grunt->SetIdle(true, false, false);
        }
        grunt->AcquireToy(IDX(PICKUP_NONE));
        return UNIT_ACTION_DONE;
    }

    CPoint hitTile = hit->TilePx();
    if (hitTile != destination) {
        CPoint hitCommit = hit->m_previousTilePx;
        if (hitCommit != destination) {
            return UNIT_ACTION_REFUSED;
        }
    }

    if (hit->IsAnimationAct("G") || hit->IsAnimationAct("L") || hit->IsAnimationAct("P")) {
        return UNIT_ACTION_REFUSED;
    }

    scrollSpell = 0;
    if (grunt->GetCarriedToyType() == PICKUP_SCROLL) {
        scrollSpell = grunt->GetScrollSpell();
    }
    grunt->TurnToFace(destination.x, destination.y);
    grunt->SetAttackQueued(false);
    if (grunt->IsInCombat() != false) {
        grunt->SetBusy(false);
        grunt->SetAttackWindupActive(false);
        grunt->SetAttackQueued(false);
        grunt->SetInCombat(false);
        grunt->SetIdle(true, false, false);
    }

    CANCEL_UNIT_TOOL_EFFECTS(grunt, playerIndex, unitIndex);
    if (hit->GiveItem(grunt->GetCarriedToyType(), true, scrollSpell, false) != false) {
        grunt->AcquireToy(IDX(PICKUP_NONE));

        if (hit->GetPlayerIndex() != playerIndex) {
            grunt->PlayVoiceInView(VOICE_GIVETOY);
        }
        return UNIT_ACTION_DONE;
    }
    return UNIT_ACTION_REFUSED;
}

RVA(0x0006e7e0, 0x5)
CGrunt* CGruntMgr::GetClosestGrunt(i32 x, i32 y) {
    return NULL;
}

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
    CPoint target = TileCenterAt(worldX, worldY);
    return grunt->SetFinalDestination(target, arrivalAction, BLOCKED_MASK_OWN, true, 0) != false;
}

RVA(0x0006ea00, 0x125)
void CGruntMgr::CheckExitLevel(i32 x, i32 y, const RECT* tileExtents) {
    i32 playerIndex;
    i32 unitIndex;
    CGrunt* grunt = FindGruntInArea(x, y, tileExtents, &playerIndex, &unitIndex, NULL);
    if (grunt == NULL || playerIndex != g_curPlayer) {
        return;
    }
    if (grunt->IsNotAnimationAct("B") && grunt->GetEquippedToolType() == PICKUP_WARPSTONE) {
        CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
        g_pGruntzMgr->GetStatsMgr()->AddElapsedTime(play->GetLevelTimer()->GetElapsedMs());
        play->GetLevelTimer()->Stop();
        play->CancelDefeatCountdown();
        ExitGruntz(g_curPlayer);
    }
}

RVA(0x0006eb80, 0x5ef)
b32 CGruntMgr::Update(unsigned long deltaMs) {
    if (g_pGruntzMgr->IsSoundEnabled()) {

        if (m_rollingballWanted) {
            if (!m_rollingballLoop) {
                CSound* out = g_pGruntzMgr->World()->GetSoundMgr()->GetSound("LEVEL_ROLLINGBALL");
                if (out && out->GetSound()) {
                    m_rollingballLoop =
                        static_cast<CDirectSoundBuffer*>(out->GetSound()->AcquireInstance());
                    if (m_rollingballLoop) {
                        m_rollingballLoop->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
                    }
                }
            }
        } else if (m_rollingballLoop) {
            m_rollingballLoop->Stop();
            m_rollingballLoop = NULL;
        }

        if (m_teleportWanted) {
            if (!m_teleportLoop) {
                CSound* out = g_pGruntzMgr->World()->GetSoundMgr()->GetSound("GAME_TELEPORTLOOP");
                if (out && out->GetSound()) {
                    m_teleportLoop =
                        static_cast<CDirectSoundBuffer*>(out->GetSound()->AcquireInstance());
                    if (m_teleportLoop) {
                        m_teleportLoop->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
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
    for (i32 k = 0; k < PLAYER_SLOT_COUNT; k++) {
        pslot = &g_pGruntzMgr->GetPlayer(k);
        if (pslot->HasJoinedRound() && !pslot->HasDropped() && !pslot->IsEliminated()) {
            count++;
        }
    }
    if (count <= 1) {
        CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
        if (m_finishState == FINISH_STATE_DEFEAT && play->GetStatusBar()->IsDialogActive() == false
            && play->GetStatusBar()->IsQuitDialogActive() == false && m_localWarlord == NULL) {
            if (m_finishDelayTiming.Expired()) {
                play->OpenLevelOverlay(false);
            }
        }
    }

    if (m_finishCheckActive == false) {
        return false;
    }

    if (m_finishState == FINISH_STATE_DEFEAT) {
        if (m_localWarlord != NULL) {
            return false;
        }
        if (m_finishDelayTiming.Expired()) {
            if (g_pGruntzMgr->GetGameMode() == GAMEMODE_MULTIPLAYER) {

                (static_cast<CMulti*>(g_pGruntzMgr->GetCurrentState()))->SetRoundComplete(true);
            }
            (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->OpenLevelOverlay(false);
            m_finishCheckActive = false;
            return false;
        }
        return false;
    }

    if (m_finishState == FINISH_STATE_VICTORY) {
        if (!m_finishDelayTiming.Expired()) {
            goto done;
        }
        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ && m_localWarlord != NULL) {
            return false;
        }
        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->OpenLevelOverlay(false);
        m_finishCheckActive = false;
        return false;
    }

    {
        CPlay* obj = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
        if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
            i32 idx = obj->CheckAllWarpStones();
            if (idx != IDX(PLAYER_SLOT_NONE)) {
                // Retail bug: this is the fourth player, where the loop above ended, and not the
                // winner. The winner's warlord and gruntz celebrate only if the fourth player is
                // still in the game, and then it is the fourth player's warlord that does.
                CPlayerSlot* lastSlot = pslot;
                i32 i;
                for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                    if (i != idx) {
                        if (g_curPlayer == i) {
                            BeginLevelFinish(FINISH_REASON_FORTRESS_OVERTAKEN);
                        }
                        CPlayerSlot* slot = &g_pGruntzMgr->GetPlayer(i);
                        if (slot && slot->HasJoinedRound() && !slot->HasDropped()
                            && !slot->IsEliminated()) {
                            slot->SetEliminated(true);
                            CDynamic* out = g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(
                                slot->GetWarlordObjectId()
                            );
                            if (out) {
                                if (out->GetLogicRecord()->UserLogic()) {
                                    (static_cast<CWarlord*>(out->GetLogicRecord()->UserLogic()))
                                        ->SetDeath();
                                }
                            }
                            StartPlayerDefeatSequence(i);
                        }
                    } else {
                        if (g_curPlayer == i) {
                            g_pGruntzMgr->GetGruntMgr()->BeginLevelFinish(
                                FINISH_REASON_ALL_FORTRESSES_OVERTAKEN
                            );
                        }
                        if (lastSlot && lastSlot->HasJoinedRound() && !lastSlot->HasDropped()
                            && !lastSlot->IsEliminated()) {
                            CDynamic* out = g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(
                                lastSlot->GetWarlordObjectId()
                            );
                            if (out) {
                                if (out->GetLogicRecord()->UserLogic()) {
                                    (static_cast<CWarlord*>(out->GetLogicRecord()->UserLogic()))
                                        ->SetJoy();
                                }
                            }
                            ExitGruntz(i);
                        }
                    }
                }
                // Retail bug: i is 4 behind the loop and no player, so the capture is recorded in
                // the row of the next player, and for the fourth one in the table of collected
                // tools.
                g_pGruntzMgr->GetStatsMgr()->RecordFlagCapture(idx, i);
                return false;
            }
        }

        if (m_actionOptionsMenu) {
            m_actionOptionsMenu->Update(deltaMs);
        }
        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_BATTLEZ) {
            if (obj->IsLevelTimeExpired() != false && m_unitCountByPlayer[g_curPlayer] == 0) {
                BeginLevelFinish(FINISH_REASON_TIME_EXPIRED);
                return false;
            }
        }
        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
            if (m_unitCountByPlayer[g_curPlayer] != 0) {
                return false;
            }
            if (obj->IsLevelTimeExpired() != false) {
                BeginLevelFinish(FINISH_REASON_TIME_EXPIRED);
            } else {
                BeginLevelFinish(FINISH_REASON_LOST_ALL_GRUNTZ);
            }
            return false;
        }

        if (m_gooTimer.Expired()) {
            obj->GetStatusBar()->AddWellGoo(1);
            m_gooTimer.Start(g_ButeMgr.GetDword("Multiplayer", "TimePerGoo", 0x258));
        }

        if (m_resourceTimer.Expired()) {
            obj->GetStatusBar()->StartGruntMachine();
            m_resourceTimer.Start(g_ButeMgr.GetDword("Multiplayer", "TimePerResource", 0x7530));
        }

        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            if (i == g_curPlayer) {
                continue;
            }
            CPlayerSlot* slot = &g_pGruntzMgr->GetPlayer(i);
            if (slot->HasJoinedRound() && !slot->HasDropped() && !slot->IsEliminated()) {
                return false;
            }
        }
        BeginLevelFinish(FINISH_REASON_ALL_FORTRESSES_OVERTAKEN);
    }
done:
    return false;
}

#define TRY_DETOUR_STEP(stepX, stepY, direction)                                                   \
    {                                                                                              \
        *pCell = CPoint(stepX, stepY);                                                             \
        i32 cell = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(                                         \
            pCell->x >> TILE_SHIFT_PX,                                                             \
            pCell->y >> TILE_SHIFT_PX                                                              \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            return direction;                                                                      \
        }                                                                                          \
    }

#define TRY_DETOUR_DIAGONAL(stepX, stepY, direction)                                               \
    {                                                                                              \
        *pCell = CPoint(stepX, stepY);                                                             \
        i32 cell = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(                                         \
            pCell->x >> TILE_SHIFT_PX,                                                             \
            pCell->y >> TILE_SHIFT_PX                                                              \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            ySide = CPoint(lastX, stepY);                                                          \
            xSide = CPoint(stepX, lastY);                                                          \
            sideY = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(                                        \
                ySide.x >> TILE_SHIFT_PX,                                                          \
                ySide.y >> TILE_SHIFT_PX                                                           \
            );                                                                                     \
            i32 sideX = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(                                    \
                xSide.x >> TILE_SHIFT_PX,                                                          \
                xSide.y >> TILE_SHIFT_PX                                                           \
            );                                                                                     \
            if ((sideY & IDX(CELL_FLAG_NO_DIAGONAL)) && (sideX & IDX(CELL_FLAG_NO_DIAGONAL))) {    \
                return direction;                                                                  \
            }                                                                                      \
        }                                                                                          \
    }

// @early-stop
RVA(0x0006f2f0, 0x5248)
CDirection CGruntMgr::FindDetourStep(
    CGrunt* grunt,
    i32 goalX,
    i32 goalY,
    i32 unusedX,
    i32 unusedY,
    GruntDirection dir,
    CPoint* pCell,
    i32* pFlags
) {
    CPoint ySide;
    CPoint xSide;
    i32 sideY;
    if (grunt->GetFinalDestination() == CPoint(goalX, goalY)) {
        return None;
    }
    i32 blockedMask = grunt->m_blockedMask | IDX(CELL_FLAG_OCCUPIED);
    i32 lastX = grunt->m_tilePx.x;
    i32 lastY = grunt->m_tilePx.y;
    i32 passableMask = grunt->m_passableMask;
    switch (dir) {
        case DIR_NORTH:
            if (grunt->GetFinalDestination().x < goalX) {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                return None;
            } else if (grunt->GetFinalDestination().x > goalX) {
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                return None;
            } else {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                return None;
            }
            break;
        case DIR_SOUTH:
            if (grunt->GetFinalDestination().x < goalX) {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                return None;
            } else if (grunt->GetFinalDestination().x > goalX) {
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                return None;
            } else {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                return None;
            }
            break;
        case DIR_EAST:
            if (grunt->GetFinalDestination().y < goalY) {
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                return None;
            } else if (grunt->GetFinalDestination().y > goalY) {
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                return None;
            } else {
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                return None;
            }
            break;
        case DIR_WEST:
            if (grunt->GetFinalDestination().y < goalY) {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                return None;
            } else if (grunt->GetFinalDestination().y > goalY) {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                return None;
            } else {
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                return None;
            }
            break;
        case DIR_NORTHEAST: {
            i32 deltaY = goalY - grunt->GetFinalDestination().y;
            i32 deltaX = grunt->GetFinalDestination().x - goalX;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                return None;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                return None;
            } else {
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                return None;
            }
            break;
        }
        case DIR_SOUTHEAST: {
            i32 deltaY = grunt->GetFinalDestination().y - goalY;
            i32 deltaX = grunt->GetFinalDestination().x - goalX;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                return None;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                return None;
            } else {
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_STEP(lastX + TILE_SIZE_PX, lastY, E);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                return None;
            }
            break;
        }
        case DIR_NORTHWEST: {
            i32 deltaY = goalY - grunt->GetFinalDestination().y;
            i32 deltaX = goalX - grunt->GetFinalDestination().x;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                return None;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                return None;
            } else {
                TRY_DETOUR_STEP(lastX, lastY - TILE_SIZE_PX, N);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX, NE);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX, SW);
                return None;
            }
            break;
        }
        case DIR_SOUTHWEST: {
            i32 deltaY = grunt->GetFinalDestination().y - goalY;
            i32 deltaX = goalX - grunt->GetFinalDestination().x;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                return None;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                return None;
            } else {
                TRY_DETOUR_STEP(lastX, lastY + TILE_SIZE_PX, S);
                TRY_DETOUR_STEP(lastX - TILE_SIZE_PX, lastY, W);
                TRY_DETOUR_DIAGONAL(lastX + TILE_SIZE_PX, lastY + TILE_SIZE_PX, SE);
                TRY_DETOUR_DIAGONAL(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX, NW);
                return None;
            }
            break;
        }
        default:
            break;
    }
    return None;
}

RVA_COMPGEN(0x00075a10, 0x12, ??0CPoint@@QAE@HH@Z)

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
    CGruntzMapMgr* tileGrid = g_pGruntzMgr->GetMapMgr();
    i32 packedIdentity = tileGrid->OccupantAt(tileX, tileY);
    if (packedIdentity == GRUNT_IDENTITY_NONE) {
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
        queryBounds.left = worldX - GRUNT_BODY_HALF_PX;
        queryBounds.top = worldY - GRUNT_BODY_HALF_PX;
        queryBounds.right = worldX + GRUNT_BODY_HALF_PX;
        queryBounds.bottom = worldY + GRUNT_BODY_HALF_PX;
        RECT gruntBounds;
        gruntBounds.left = object->m_screenX - GRUNT_BODY_HALF_PX;
        gruntBounds.top = object->m_screenY - GRUNT_BODY_HALF_PX;
        gruntBounds.right = gruntBounds.left + GRUNT_BODY_HALF_PX * 2;
        gruntBounds.bottom = gruntBounds.top + GRUNT_BODY_HALF_PX * 2;
        if (queryBounds.left > gruntBounds.right || queryBounds.right < gruntBounds.left
            || queryBounds.top > gruntBounds.bottom || queryBounds.bottom < gruntBounds.top) {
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
    const RECT* tileExtents,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    const RECT* collisionBounds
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

    // Retail bug: the ends are compared without a sign. In the first column x begins at -1 and
    // nothing is searched, and the same goes for the first row below.
    if (static_cast<u32>(x) <= static_cast<u32>(xEnd)) {
        do {
            i32 y = trow - tileExtents->top - 1;
            i32 yEnd = tileExtents->bottom + trow + 1;
            for (; static_cast<u32>(y) <= static_cast<u32>(yEnd); y++) {
                if (static_cast<u32>(x)
                    >= static_cast<u32>(g_pGruntzMgr->GetMapMgr()->GetWidth())) {
                    continue;
                }
                if (static_cast<u32>(y)
                    >= static_cast<u32>(g_pGruntzMgr->GetMapMgr()->GetHeight())) {
                    continue;
                }
                i32 val = g_pGruntzMgr->GetMapMgr()->OccupantAt(x, y);
                if (val == GRUNT_IDENTITY_NONE) {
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

RVA(0x00075e90, 0x1400)
b32 CGruntMgr::GruntUsingItem(
    i32 playerIndex,
    i32 unitIndex,
    i32 tileX,
    i32 tileY,
    i32 toolType,
    i32 cue
) {
    CGrunt* unit = UnitAt(playerIndex, unitIndex);
    CPlay* state = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    TileCollisionKind cellType = m_world->GetLevel()->LookupTile(tileX, tileY);

    i32 px = tileX * TILE_SIZE_PX + TILE_HALF_PX;
    i32 py = tileY * TILE_SIZE_PX + TILE_HALF_PX;

    switch (toolType) {
        case PICKUP_SHOVEL:
            if (cue == ANIM_EVENT_NO_ANIMATION) {
                return true;
            }
            if (cue == ANIM_EVENT_EFFECT_FRAME) {
                CPoint pt(px, py);
                if (PtInRect(g_pGruntzMgr->GetViewBounds(), pt)) {
                    CreateParticlez(m_world->GetDynamicMgr(), px, py, "LEVEL_DIRT", "GAME_DIRT");
                }
                return true;
            }
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return true;
            }

            if (cellType == TILEKIND_MOUND) {
                CCoveredPowerupLogic* found =
                    static_cast<CCoveredPowerupLogic*>(state->GetTileTriggers()->GetTriggerFromID(
                        CellKey(tileX, tileY),
                        TRIGID_COVERED_POWERUP
                    ));
                if (found != NULL) {
                    found->Destroy(TILEKIND_MOUND);
                    state->GetTileTriggers()->RemoveTrigger(found);
                    return true;
                }
                i32 uncovered = m_world->GetLevel()->GetMainPlane()->GetValue(tileX, tileY) + 1;
                g_pGruntzMgr->ChangeTile(tileX, tileY, uncovered);
                return true;
            }
            if (cellType == TILEKIND_HOLE) {
                i32 recovered = m_world->GetLevel()->GetMainPlane()->GetValue(tileX, tileY) - 1;
                g_pGruntzMgr->ChangeTile(tileX, tileY, recovered);
                return true;
            }
            return false;

        case PICKUP_GAUNTLETZ:
            if (cue == ANIM_EVENT_NO_ANIMATION) {
                return true;
            }
            if (cue == ANIM_EVENT_EFFECT_FRAME) {
                CPoint pt(px, py);
                if (PtInRect(g_pGruntzMgr->GetViewBounds(), pt)) {
                    switch (cellType) {
                        case TILEKIND_ROCK_A:
                        case TILEKIND_ROCK_B:
                        case TILEKIND_GIANT_ROCK:
                            m_world->GetSoundMgr()->PlaySound("LEVEL_GAUNTLETROCK1");
                            return true;
                        case TILEKIND_BRICKZ_1_HIGH:
                        case TILEKIND_BRICKZ_2_HIGH:
                        case TILEKIND_BRICKZ_3_HIGH:
                            m_world->GetSoundMgr()->PlaySound("GAME_GAUNTLETBRICK1");
                            return true;
                    }
                    return false;
                }
                return true;
            }
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return true;
            }

            if (cellType == TILEKIND_ROCK_A || cellType == TILEKIND_ROCK_B) {
                CCoveredPowerupLogic* found =
                    static_cast<CCoveredPowerupLogic*>(state->GetTileTriggers()->GetTriggerFromID(
                        CellKey(tileX, tileY),
                        TRIGID_COVERED_POWERUP
                    ));
                if (found != NULL) {
                    found->Destroy(cellType);
                    state->GetTileTriggers()->RemoveTrigger(found);
                } else if (cellType == TILEKIND_ROCK_A) {
                    g_pGruntzMgr->ChangeTile(tileX, tileY, IDX(ROCKTILE_A_BROKEN));
                } else {
                    g_pGruntzMgr->ChangeTile(tileX, tileY, IDX(ROCKTILE_B_BROKEN));
                }
            } else if (cellType == TILEKIND_GIANT_ROCK) {
                CGiantRockLogic* rock = state->GetTileTriggers()->GetGiantRock(tileX, tileY);
                if (rock == NULL) {
                    CString diag;
                    diag.Format("No giant rock logic found at: x=%d, y=%d", px, py);
                    g_pGruntzMgr->DisplayMessage(static_cast<const char*>(diag));
                    g_pGruntzMgr->ReportError(
                        IDX(TRIGERR_LOOKUP_MISS),
                        IDX(TRIGSITE_ARRIVAL_GIANT_ROCK)
                    );
                    return false;
                }
                rock->Destroy();
                state->GetTileTriggers()->RemoveTrigger(rock);
                return true;
            } else if (cellType == TILEKIND_BRICKZ_1_HIGH || cellType == TILEKIND_BRICKZ_2_HIGH
                       || cellType == TILEKIND_BRICKZ_3_HIGH) {
                CBrickzLogic* event = state->GetTileTriggers()->FindBrickStackAt(tileX, tileY);
                if (event->Destroy(unit) != false) {
                    state->GetTileTriggers()->RemoveBrickz(event);
                }
                return true;
            } else {
                return false;
            }

            {
                CPoint pt(px, py);
                if (PtInRect(g_pGruntzMgr->GetViewBounds(), pt)) {
                    CSprite* particle = m_world->GetDynamicMgr()->CreateSprite(
                        0,
                        px,
                        py,
                        SORTKEY_ACTOR_BEHIND,
                        "Particlez",
                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                    );
                    if (particle != NULL) {
                        particle->SetImageSetByName("LEVEL_ROCKBREAK");
                        particle->SetAnimationByName("LEVEL_ROCKBREAK", false);
                        m_world->GetSoundMgr()->PlaySound("LEVEL_ROCKBREAK");
                    }
                }
            }
            return true;

        case PICKUP_GOOBER: {
            if (cue != ANIM_EVENT_TOOL_APPLIES && cue != ANIM_EVENT_NO_ANIMATION) {
                return true;
            }
            i32 gaugePoints = GRUNTPUDDLE_GAUGE_POINTS;
            POSITION pos = GetPuddleHeadPosition();
            b32 removed = false;
            while (removed == false && pos != NULL) {
                POSITION current = pos;
                CGruntPuddle* puddle = GetNextPuddle(pos);
                if (puddle->GetTileX() == tileX && puddle->GetTileY() == tileY) {
                    if (cue == ANIM_EVENT_NO_ANIMATION) {
                        puddle->Show();
                        puddle->SetBute("B");
                        puddle->m_placed = true;
                        puddle->m_pending = false;
                        puddle->SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2", 0);
                        return true;
                    }
                    gaugePoints = puddle->GetGaugePoints();
                    puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    RemovePuddleAt(current);
                    removed = true;
                }
            }
            if (removed != false) {
                if (playerIndex != g_curPlayer) {
                    return true;
                }
                static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())
                    ->GetStatusBar()
                    ->AddWellGoo(gaugePoints);
                return true;
            }
            return true;
        }

        case PICKUP_SPY: {
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return true;
            }
            for (i32 ring = 0; ring < 2; ring++) {
                i32 dx = -ring - 1;
                for (i32 col = 0; col < ring * 2 + 3; col++) {
                    i32 x = tileX + dx;
                    i32 y = tileY - ring - 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != false
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->GetDynamicMgr(),
                            x * TILE_SIZE_PX + TILE_HALF_PX,
                            y * TILE_SIZE_PX + TILE_HALF_PX,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            LMCT_GREEN,
                            true
                        );
                    }

                    i32 objectId = g_pGruntzMgr->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped =
                            g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(objectId);
                        if (mapped == NULL) {
                            // Retail bug: this clears the cell the spy stands on. The object that
                            // is gone was read from (x, y), and that is the cell to clear.
                            g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetSmarts() == IDX(PICKUP_TOYBOX)) {
                                icon->SetScore(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->GetDynamicMgr(),
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        LMCT_GREEN,
                                        true
                                    );
                                    CSprite* peek = m_world->GetDynamicMgr()->CreateSprite(
                                        0,
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_GRUNT_SPRITE,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(icon->GetPoints());
                                    }
                                }
                            }
                        }
                    }

                    y = tileY + ring + 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != false
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->GetDynamicMgr(),
                            x * TILE_SIZE_PX + TILE_HALF_PX,
                            y * TILE_SIZE_PX + TILE_HALF_PX,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            LMCT_GREEN,
                            true
                        );
                    }

                    dx++;
                    objectId = g_pGruntzMgr->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped =
                            g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(objectId);
                        if (mapped == NULL) {
                            // Retail bug: this clears the cell the spy stands on. The object that
                            // is gone was read from (x, y), and that is the cell to clear.
                            g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetSmarts() == IDX(PICKUP_TOYBOX)) {
                                icon->SetScore(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->GetDynamicMgr(),
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        LMCT_GREEN,
                                        true
                                    );
                                    CSprite* peek = m_world->GetDynamicMgr()->CreateSprite(
                                        0,
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_GRUNT_SPRITE,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(icon->GetPoints());
                                    }
                                }
                            }
                        }
                    }
                }

                i32 dy = -ring;
                for (i32 row = 0; row < ring * 2 + 1; row++) {
                    i32 x = tileX - ring - 1;
                    i32 y = tileY + dy;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != false
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->GetDynamicMgr(),
                            x * TILE_SIZE_PX + TILE_HALF_PX,
                            y * TILE_SIZE_PX + TILE_HALF_PX,
                            SORTKEY_GRUNT_SPRITE,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            LMCT_GREEN,
                            true
                        );
                    }

                    i32 objectId = g_pGruntzMgr->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped =
                            g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(objectId);
                        if (mapped == NULL) {
                            // Retail bug: this clears the cell the spy stands on. The object that
                            // is gone was read from (x, y), and that is the cell to clear.
                            g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetSmarts() == IDX(PICKUP_TOYBOX)) {
                                icon->SetScore(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->GetDynamicMgr(),
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        LMCT_GREEN,
                                        true
                                    );
                                    CSprite* peek = m_world->GetDynamicMgr()->CreateSprite(
                                        0,
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_OVERLAY,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(icon->GetPoints());
                                    }
                                }
                            }
                        }
                    }

                    x = tileX + ring + 1;
                    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != false
                        && playerIndex == g_curPlayer) {
                        CreateLightFx(
                            m_world->GetDynamicMgr(),
                            x * TILE_SIZE_PX + TILE_HALF_PX,
                            y * TILE_SIZE_PX + TILE_HALF_PX,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_HIDDENITEM",
                            "GAME_HIDDENITEM",
                            LMCT_GREEN,
                            true
                        );
                    }

                    dy++;
                    objectId = g_pGruntzMgr->GetMapMgr()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CDynamic* mapped =
                            g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(objectId);
                        if (mapped == NULL) {
                            // Retail bug: this clears the cell the spy stands on. The object that
                            // is gone was read from (x, y), and that is the cell to clear.
                            g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            CInGameIcon* icon =
                                static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
                            if (icon->GetSmarts() == IDX(PICKUP_TOYBOX)) {
                                icon->SetScore(playerIndex);
                                icon->SetColor();
                                if (playerIndex == g_curPlayer) {
                                    CreateLightFx(
                                        m_world->GetDynamicMgr(),
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_OVERLAY,
                                        "GAME_LIGHTING_HIDDENITEM",
                                        "GAME_HIDDENITEM",
                                        LMCT_GREEN,
                                        true
                                    );
                                    CSprite* peek = m_world->GetDynamicMgr()->CreateSprite(
                                        0,
                                        x * TILE_SIZE_PX + TILE_HALF_PX,
                                        y * TILE_SIZE_PX + TILE_HALF_PX,
                                        SORTKEY_OVERLAY,
                                        "ToyPeek",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                    if (peek != NULL) {
                                        peek->SetSmarts(icon->GetPoints());
                                    }
                                }
                            }
                        }
                    }
                }
            }
            return true;
        }

        case PICKUP_BRICK:
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return true;
            }
            if (cellType == TILEKIND_BRICK_PAD) {
                BrickTileId brickTile;
                switch (unit->GetBrickPickupType()) {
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
                    return false;
                }
                unit->SetBrickPickupType(PICKUP_BROWNBRICK);
                unit->SetPendingPickupType(PICKUP_INVALID);
                unit->m_pendingTriggerPx = CPoint(px, py);
                unit->m_pendingTrigger = true;
                return true;
            }
            if (cellType == TILEKIND_BRICKZ_1_HIGH || cellType == TILEKIND_BRICKZ_2_HIGH) {
                CBrickzLogic* event = state->GetTileTriggers()->FindBrickStackAt(tileX, tileY);
                if (event
                        ->AddBrick(unit->GetBrickPickupType(), static_cast<PlayerSlot>(playerIndex))
                    == false) {
                    return false;
                }
                unit->SetBrickPickupType(PICKUP_BROWNBRICK);
                unit->SetPendingPickupType(PICKUP_INVALID);
                if (cellType == TILEKIND_BRICKZ_1_HIGH) {
                    unit->m_pendingTriggerPx = CPoint(px, py);
                    unit->m_pendingTrigger = true;
                }
                return true;
            }
            return false;

        case PICKUP_TOOB: {
            if (cue != ANIM_EVENT_TOOL_APPLIES) {
                return true;
            }
            CSprite* sprite = unit->GetSpriteObject();
            if (::PtInRect(g_pGruntzMgr->GetViewBounds(), sprite->m_screenX, sprite->m_screenY)) {
                CSprite* splash = m_world->GetDynamicMgr()->CreateSprite(
                    0,
                    sprite->m_screenX,
                    sprite->m_screenY,
                    SORTKEY_ACTOR_BEHIND,
                    "Particlez",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                if (splash != NULL) {
                    splash->SetImageSetByName("GAME_WATER");
                    splash->SetAnimationByName("GAME_WATER", false);
                    m_world->GetSoundMgr()->PlaySound("GAME_WATERSPLASH");
                }
            }
            return true;
        }
    }
    return false;
}

// @early-stop
RVA(0x00077df0, 0x13d)
CGrunt* CGruntMgr::GetClosestEnemyGrunt(CGrunt* w) {
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    CPoint lastTilePx = w->TilePx();
    i32 tileX = lastTilePx.x >> TILE_SHIFT_PX;
    i32 tileY = lastTilePx.y >> TILE_SHIFT_PX;
    i32 i = 0;
    CGrunt** rowPtr = m_units;
    for (; i < PLAYER_SLOT_COUNT; i++, rowPtr += TM_UNITS_PER_PLAYER) {
        if (i != w->GetPlayerIndex()) {
            CGrunt** colPtr = rowPtr;
            i32 j = TM_UNITS_PER_PLAYER;
            do {
                CGrunt* cell = *colPtr;
                if (cell && cell->IsEntranceCommitted() != false
                    && cell->GetPowerupType() != PICKUP_GHOST) {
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
    i32 reach = w->GetDefenderRadius() + w->m_toolAA.right + 1;
    CRect box(
        w->GetCurLocation().x - reach,
        w->GetCurLocation().y - reach,
        w->GetCurLocation().x + reach + 1,
        w->GetCurLocation().y + reach + 1
    );
    if (best != NULL) {
        CPoint tile = best->GetCurLocation();
        if (!box.PtInRect(CPoint(tile.x, tile.y))) {
            best = NULL;
        }
    }
    return best;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00077f80, 0xab)
CGrunt* CGruntMgr::GetClosestFriendlyGrunt(CGrunt* g) {
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    CPoint lastTilePx = g->TilePx();
    i32 playerIndex = g->GetPlayerIndex();
    i32 tileX = lastTilePx.x >> TILE_SHIFT_PX;
    i32 tileY = lastTilePx.y >> TILE_SHIFT_PX;
    for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
        CGrunt* candidate = UnitAt(playerIndex, unitIndex);
        // Retail bug: the grunt itself is among the candidates and always the closest one.
        if (candidate != NULL) {
            i32 dx = candidate->GetCurLocation().x - tileX;
            i32 dy = candidate->GetCurLocation().y - tileY;
            i32 d = SquaredDistance(dx, dy);
            // Retail bug: d is the square of the distance, and the radius is doubled here instead
            // of squared.
            if (d < bestDist && d < g->GetDefenderRadius() * 2) {
                best = candidate;
                bestDist = d;
            }
        }
    }
    return best;
}

RVA(0x00078060, 0x18d)
void CGruntMgr::SelectGruntzInRect(CRect selectionRect, b32 preserveSelection) {
    CPoint topLeft =
        m_world->GetLevel()->ViewportToWorld(CPoint(selectionRect.left, selectionRect.top));
    selectionRect.left = topLeft.x;
    selectionRect.top = topLeft.y;
    CPoint bottomRight =
        m_world->GetLevel()->ViewportToWorld(CPoint(selectionRect.right, selectionRect.bottom));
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

RVA(0x00078260, 0x165)
b32 CGruntMgr::DeselectGrunt(i32 playerIndex, i32 unitIndex, b32 removeFromGroups) {
    if (removeFromGroups != false) {
        for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
            POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
            while (pos != NULL) {
                POSITION cur = pos;
                CPoint* p = static_cast<CPoint*>(m_selectionGroups[groupIndex].GetNext(pos));
                if (p->x == playerIndex && p->y == unitIndex) {
                    g_coordPool.Push(p);
                    m_selectionGroups[groupIndex].RemoveAt(cur);
                }
            }
        }
    }
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CPoint* p = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        if (p->x == playerIndex && p->y == unitIndex) {
            if (m_selectedUnitIds.GetCount() == 1) {
                ResetActionCursor();
            }
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt != NULL) {
                grunt->Deselect();
            }
            CPoint removedIdentity = *p;
            if (m_cameraTargetIdentity == removedIdentity) {
                StopCameraTracking();
            }
            CActionOptions* menu = m_actionOptionsMenu;
            if (menu != NULL) {
                CPoint selectedIdentity = *p;
                CPoint menuIdentity(menu->GetPlayerIndex(), menu->GetUnitIndex());
                if (menuIdentity == selectedIdentity) {
                    ActionOptionsOff();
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
        CPoint* payload = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(payload->x, payload->y);
        if (grunt != NULL) {
            grunt->Deselect();
            g_coordPool.Push(payload);
        }
    }
    m_selectedUnitIds.RemoveAll();
    ResetActionCursor();
    // Retail bug: only the camera's picture goes; the view keeps following the grunt that was
    // deselected, even when it dies. DeselectGrunt calls StopCameraTracking.
    ClearCameraSprite();
}

RVA(0x000784d0, 0x3a)
b32 CGruntMgr::IsGruntSelected(i32 playerIndex, i32 unitIndex) {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        CPoint* p = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        if (p->x == playerIndex && p->y == unitIndex) {
            return true;
        }
    }
    return false;
}

RVA(0x00078520, 0x106)
void CGruntMgr::MoveSelectedGruntzToLocation(b32 isLocalCommand, i32 targetX, i32 targetY) {
    if (m_playerControlEnabled == false) {
        return;
    }
    u8 count = 0;
    u8 playerIndex; // only the loop writes it
    u8 unitIndices[0x80];
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        CPoint* selection = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(selection->x, selection->y);
        playerIndex = static_cast<u8>(selection->x);
        if (grunt->GetPlayerIndex() == g_curPlayer && grunt->IsBusy() == false) {
            unitIndices[count] = static_cast<u8>(selection->y);
            count++;
        }
    }
    if (count == 1) {
        g_pGruntzMgr->GetCommandMgr()
            ->Move(isLocalCommand, playerIndex, unitIndices[0], targetX, targetY);
    } else {
        g_pGruntzMgr->GetCommandMgr()
            ->Move(isLocalCommand, playerIndex, count, unitIndices, targetX, targetY);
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
        CPoint* selection = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(selection->x, selection->y);
        playerIndex = static_cast<u8>(selection->x);
        if (grunt->GetPlayerIndex() == g_curPlayer && grunt->IsBusy() == false) {
            unitIndices[count] = static_cast<u8>(selection->y);
            count++;
        }
    }
    if (count == 1) {
        if (targetIsGrunt != false) {
            g_pGruntzMgr->GetCommandMgr()
                ->UseToolOnGrunt(isLocalCommand, playerIndex, unitIndices[0], targetX, targetY);
        } else {
            g_pGruntzMgr->GetCommandMgr()
                ->UseToolAtPoint(isLocalCommand, playerIndex, unitIndices[0], targetX, targetY);
        }
    } else {
        if (targetIsGrunt != false) {
            g_pGruntzMgr->GetCommandMgr()
                ->UseToolOnGrunt(isLocalCommand, playerIndex, count, unitIndices, targetX, targetY);
        } else {
            g_pGruntzMgr->GetCommandMgr()
                ->UseToolAtPoint(isLocalCommand, playerIndex, count, unitIndices, targetX, targetY);
        }
    }
}

RVA(0x00078880, 0x3c)
void CGruntMgr::DeleteSelected() {
    RecycleCoordList(m_selectedUnitIds);
    m_selectedUnitIds.RemoveAll();
}

RVA(0x000788d0, 0x64)
b32 CGruntMgr::UpdateCameraTracking() {
    CDynamic* targetObject =
        UnitAt(m_cameraTargetIdentity.x, m_cameraTargetIdentity.y)->GetSpriteObject();
    i32 y = targetObject->m_screenY;
    i32 x = targetObject->m_screenX;
    CPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
    mainPlane->SetScrollPosition(x, y);
    return true;
}

RVA(0x00078960, 0x9b)
b32 CGruntMgr::AddCameraSprite() {
    if (m_cameraSprite != NULL) {
        return false;
    }

    i32 width = g_pGruntzMgr->m_modeSize.cx;
    i32 height = g_pGruntzMgr->m_modeSize.cy;
    i32 x, y;
    switch ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->GetStatusBar()->GetPos()) {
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

    CDynamicMgr* children = m_world->GetDynamicMgr();
    CSprite* spr =
        children
            ->CreateSprite(0, x, y, SORTKEY_OVERLAY, "DoNothing", IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    m_cameraSprite = spr;
    spr->GetLogicRecord()->Dispatch(spr);
    m_cameraSprite->SetImageSetByName("GAME_CAMERASPRITE");
    return true;
}

RVA(0x00078a30, 0x10)
void CGruntMgr::ActionOptionsOff() {
    CActionOptions* menu = m_actionOptionsMenu;
    if (menu) {
        menu->TurnOff();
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
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    if (m_targetingCursorId == IDX(CURSOR_POINTER)) {

        if (grunt->CanUseItem() == false) {
            play->SetCursor(IDX(CURSOR_POINTER), false);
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
    if (targetingCursorId >= IDX(CURSOR_TOOL_FIRST) + IDX(PICKUP_TOYZ_FIRST)) {
        PickupType toyType = grunt->GetCarriedToyType();
        if (targetsGrunt != false) {
            play->SetCursor(IDX(toyType) + IDX(CURSOR_TOOL_FIRST), true);
        } else {
            CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr();
            i32 flags = grid->CellFlagsAt(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX);
            if ((flags & BLOCKED_MASK_TERRAIN) != 0 || (flags & IDX(CELL_FLAG_DEATH)) != 0) {
                play->SetCursor(targetingCursorId, false);
            } else {
                play->SetCursor(IDX(toyType) + IDX(CURSOR_TOOL_FIRST), true);
            }
        }
        return true;
    }

    PickupType toolType = SAVED_OR_ACTIVE_TOOL(grunt);

    if (targetsGrunt != false) {
        if (targetingCursorId != IDX(CURSOR_POINTER)) {
            if (toolType != PICKUP_ROCK && toolType != PICKUP_WELDER && toolType != PICKUP_BOOMERANG
                && toolType != PICKUP_GUNHAT && toolType != PICKUP_NERFGUN
                && toolType != PICKUP_WINGZ) {
                play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
            } else {
                LONG sourceX = grunt->GetSpriteObject()->m_screenX;
                LONG sourceY = grunt->GetSpriteObject()->m_screenY;
                LONG targetX = x;
                LONG targetY = y;
                m_world->GetLevel()->WorldToViewport(&sourceX, &sourceY);
                m_world->GetLevel()->WorldToViewport(&targetX, &targetY);
                u16 color;
                if (grunt->IsPtInToolAA(x, y)) {
                    color = PackRgb16(0xff, 0, 0);
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                } else {
                    color = PackRgb16(0x20, 0x20, 0x20);
                    play->SetCursor(m_targetingCursorId, false);
                }
                play->ShowPathPreview(sourceX, sourceY, targetX, targetY, color);
                return true;
            }
        } else {
            play->SetCursor(IDX(CURSOR_POINTER), false);
        }
        return true;
    } else {
        switch (toolType) {
            case PICKUP_GAUNTLETZ:
                if (collision == TILEKIND_ROCK_A || collision == TILEKIND_ROCK_B
                    || collision == TILEKIND_GIANT_ROCK || collision == TILEKIND_BRICKZ_1_HIGH
                    || collision == TILEKIND_BRICKZ_2_HIGH || collision == TILEKIND_BRICKZ_3_HIGH) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    return true;
                }
                break;

            case PICKUP_SHOVEL:
                if (collision == TILEKIND_MOUND || collision == TILEKIND_HOLE) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    return true;
                }
                break;

            case PICKUP_GOOBER: {
                POSITION pos = GetPuddleHeadPosition();
                while (pos != NULL) {
                    CGruntPuddle* cand = GetNextPuddle(pos);
                    if (cand->GetTileX() == tx && cand->GetTileY() == ty
                        && cand->IsPending() == false) {
                        play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                        return true;
                    }
                }
                break;
            }
            case PICKUP_BRICK:
                if (collision == TILEKIND_BRICK_PAD || collision == TILEKIND_BRICKZ_1_HIGH
                    || collision == TILEKIND_BRICKZ_2_HIGH) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    return true;
                }
                break;

            case PICKUP_BOMB:
                if (targetingCursorId != IDX(CURSOR_POINTER)) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                } else {
                    play->SetCursor(IDX(CURSOR_POINTER), false);
                }
                return true;

            case PICKUP_WARPSTONE:
                if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                    if (targetingCursorId != IDX(CURSOR_POINTER)) {
                        play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    } else {
                        play->SetCursor(IDX(CURSOR_POINTER), false);
                    }
                    return true;
                }
                break;
            case PICKUP_SPRING:
                if (targetingCursorId != IDX(CURSOR_POINTER)) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                } else {
                    play->SetCursor(IDX(CURSOR_POINTER), false);
                }
                return true;

            case PICKUP_SPY: {
                CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr();
                if (targetingCursorId != IDX(CURSOR_POINTER) || collision == TILEKIND_ROCK_A
                    || collision == TILEKIND_ROCK_B || collision == TILEKIND_GIANT_ROCK
                    || collision == TILEKIND_BRICKZ_1_HIGH || collision == TILEKIND_BRICKZ_2_HIGH
                    || collision == TILEKIND_BRICKZ_3_HIGH) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    return true;
                }
                i32 occupantId = grid->ObjectIdAt(tx, ty);
                if (occupantId != 0) {
                    CDynamic* occupant =
                        g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(occupantId);
                    if (occupant != NULL) {
                        CInGameIcon* icon =
                            static_cast<CInGameIcon*>(occupant->GetLogicRecord()->UserLogic());
                        if (icon != NULL && icon->GetSmarts() == IDX(PICKUP_TOYBOX)) {
                            play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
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
                if (targetingCursorId != IDX(CURSOR_POINTER)) {
                    LONG sourceX = grunt->GetSpriteObject()->m_screenX;
                    LONG sourceY = grunt->GetSpriteObject()->m_screenY;
                    LONG targetX = x;
                    LONG targetY = y;
                    m_world->GetLevel()->WorldToViewport(&sourceX, &sourceY);
                    m_world->GetLevel()->WorldToViewport(&targetX, &targetY);
                    u16 color;
                    if (grunt->IsPtInToolAA(x, y)) {
                        color = PackRgb16(0xff, 0, 0);
                        play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    } else {
                        color = PackRgb16(0x20, 0x20, 0x20);
                        play->SetCursor(m_targetingCursorId, false);
                    }
                    play->ShowPathPreview(sourceX, sourceY, targetX, targetY, color);
                    return true;
                }
                break;

            case PICKUP_TIMEBOMB: {
                if (targetingCursorId == IDX(CURSOR_POINTER)) {
                    break;
                }
                CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr();
                i32 flags = grid->CellFlagsAt(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX);
                if ((flags & BLOCKED_MASK_TERRAIN) == 0 && (flags & IDX(CELL_FLAG_DEATH)) == 0) {
                    play->SetCursor(IDX(toolType) + IDX(CURSOR_TOOL_FIRST), true);
                    return true;
                }
                break;
            }
        }
    }

    play->SetCursor(m_targetingCursorId, false);
    return true;
}

// @early-stop
RVA(0x00079520, 0x2e3)
b32 CGruntMgr::OnAction(
    i32 targetX,
    i32 targetY,
    i32 pointerX,
    i32 pointerY,
    b32 unusedFromPointer,
    i32 selector,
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
            targetKind = static_cast<TargetSelectionKind>(selector);
        } else if (hit != NULL) {
            if (hit == selectedGrunt) {
                m_targetingCursorId = IDX(CURSOR_POINTER);
                (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                    ->SetCursor(IDX(CURSOR_POINTER), false);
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
            this->MoveSelectedGruntzToLocation(true, targetX, targetY);
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->GetDynamicMgr(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                LMCT_GREEN,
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
                    PickupType v = ACTIVE_OR_SAVED_TOOL(hit);
                    if (v != PICKUP_SPY) {
                        PickupType pickupType = ACTIVE_OR_SAVED_TOOL(hit);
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
                m_world->GetDynamicMgr(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                LMCT_RED,
                true
            );
            return true;
        case TARGET_SELECTION_TOY:
            if (hit != NULL) {
                if (hit->GetPlayerIndex() == g_curPlayer && g_traitorMode == false
                    && (selectedGrunt != hit || hit->GetCarriedToyType() != PICKUP_SCROLL)) {
                    break;
                }
                g_pGruntzMgr->GetCommandMgr()->UseToyOnGrunt(
                    selectedGrunt->GetPlayerIndex(),
                    selectedGrunt->GetUnitIndex(),
                    hit->GetPlayerIndex(),
                    hit->GetUnitIndex()
                );
            } else {
                g_pGruntzMgr->GetCommandMgr()->UseToyAtPoint(
                    selectedGrunt->GetPlayerIndex(),
                    selectedGrunt->GetUnitIndex(),
                    targetX,
                    targetY
                );
            }
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->GetDynamicMgr(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                LMCT_BLUE,
                true
            );
            return true;
        default:
            return true;
    }

    g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
        selectedGrunt,
        VOICE_ACKNOWLEDGE_BADCOMMAND,
        VOICE_ANY_VARIANT,
        false,
        VOICE_DEFAULT_PRIORITY,
        VOICE_DEFAULT_PERCENT
    );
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
            g_pGruntzMgr->ReportError(IDX(IDS_INITIALIZE_GAME), 1023);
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
    CWorldMgr* view = m_world->GetLevel();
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
void CGruntMgr::FoundWarpStone(i32 worldX, i32 worldY) {
    if (m_levelWarpStoneCollected != false || g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    CString name;
    name.Format("Level%i", play->GetLevelIndex());
    WarpStonePiece fragment =
        static_cast<WarpStonePiece>(g_ButeMgr.GetInt("WarpStone", static_cast<const char*>(name)));
    if (worldX >= g_pGruntzMgr->GetViewBounds()->right
        || worldX < g_pGruntzMgr->GetViewBounds()->left
        || worldY >= g_pGruntzMgr->GetViewBounds()->bottom
        || worldY < g_pGruntzMgr->GetViewBounds()->top) {
        play->SetViewCenter(worldX, worldY);
    }

    CWorldMgr* level = g_pGruntzMgr->World()->GetLevel();
    LONG viewportX = worldX;
    LONG viewportY = worldY;
    level->WorldToViewport(&viewportX, &viewportY);
    CGruntzStatusBar* statusBar = play->GetStatusBar();
    if (statusBar->IsLayoutLocked() == false) {
        if (statusBar->GetPos() == STATUSBAR_HIDDEN) {
            statusBar->Restore();
        }
        if (statusBar->GetActiveTab() != TAB_GAME) {
            statusBar->SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
        }
        statusBar->SetGameTabContent(GAME_TAB_MENU, true);
        statusBar->Redraw();
    }
    if (play->GetStatusBar()->AddFlyingWarpStone(viewportX, viewportY, fragment) != false) {
        play->GetStatusBar()->SetLayoutLocked(true);
    } else {
        AddWarpStoneFragment(fragment);
    }
    m_levelWarpStoneCollected = true;
}

RVA(0x00079d90, 0xc5)
void CGruntMgr::LostWarpStone() {
    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    if (m_levelWarpStoneCollected == false) {
        return;
    }
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    CGruntzStatusBar* statusBar = play->GetStatusBar();
    SAFE_DELETE(statusBar->m_warpStoneFly);
    play->GetStatusBar()->SetLayoutLocked(false);
    if (m_collectedWarpStoneFragments.GetSize() > 0) {
        // Retail bug: a piece that is still flying to the status bar is not in the list yet, and
        // the last piece of an earlier level is taken away in its place.
        m_collectedWarpStoneFragments.RemoveAt(m_collectedWarpStoneFragments.GetUpperBound(), 1);
        statusBar = play->GetStatusBar();
        if (statusBar->GetPos() != STATUSBAR_HIDDEN && statusBar->GetActiveTab() == TAB_GAME) {
            statusBar->RemoveAllItems(false);
            play->GetStatusBar()->RestoreAllItems();
        }
    }
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        CWarlord* warlord = m_localWarlord;
        if (warlord != NULL) {
            warlord->SetDeath();
        }
    }
    this->BeginLevelFinish(FINISH_REASON_LOST_WARPSTONE);
}

RVA(0x00079ea0, 0xc2)
b32 CGruntMgr::PlaceWarpStone(i32 x, i32 y, i32 anchorIndex) {
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        return false;
    }
    CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr();
    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;
    i32 tile = grid->CellFlagsAt(tx, ty);
    if ((tile & (BLOCKED_MASK_TERRAIN | IDX(CELL_FLAG_OBJECT))) == 0
        && (tile & IDX(CELL_FLAG_DEATH)) == 0) {
        this->AddInGameIcon(
            PICKUP_WARPSTONE,
            (tx << TILE_SHIFT_PX) + TILE_HALF_PX,
            (ty << TILE_SHIFT_PX) + TILE_HALF_PX,
            0,
            anchorIndex,
            0
        );
    } else {
        CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
        i32 idx = anchorIndex - 1;
        POINT* rec =
            (idx < 0 || idx >= WARPSTONE_PIECE_COUNT) ? NULL : &play->m_warpStonePositions[idx];
        if (rec != NULL) {
            this->AddInGameIcon(PICKUP_WARPSTONE, rec->x, rec->y, 0, anchorIndex, 0);
        }
    }
    return true;
}

RVA(0x00079fb0, 0x169)
void CGruntMgr::UnregisterUnit(i32 playerIndex, i32 unitIndex, b32 exitedLevel) {
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL) {
        return;
    }
    if (grunt->IsUnregisteredFromBoard() != false) {
        return;
    }
    if (grunt->IsBetweenTiles() == false) {
        StepOffTile(grunt, grunt->TilePx());
    }
    g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(
        grunt->TilePx().x >> TILE_SHIFT_PX,
        grunt->TilePx().y >> TILE_SHIFT_PX
    );
    m_units[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] = NULL;
    m_unitCountByPlayer[playerIndex]--;

    if (exitedLevel != false) {
        m_unitExited[playerIndex * TM_UNITS_PER_PLAYER + unitIndex] = true;
        m_gruntzExitedByPlayer[playerIndex]++;
        if (grunt->GetEquippedToolType() == PICKUP_WARPSTONE) {
            if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                if (m_localWarlord != NULL) {
                    m_localWarlord->SetJoy();
                }
            }
            this->BeginLevelFinish(FINISH_REASON_WARPSTONE_PIECE_RECOVERED);
        }
    } else {
        if (grunt->GetEquippedToolType() == PICKUP_WARPSTONE) {
            this->LostWarpStone();
        }
        m_gruntzLostByPlayer[playerIndex]++;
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
    CDynamicMgr* childGroup = m_world->GetDynamicMgr();
    CSprite* sprite = childGroup->CreateSprite(
        0,
        x,
        y,
        SORTKEY_GRUNT_PUDDLE,
        "GruntPuddle",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (sprite == NULL) {

        g_pGruntzMgr->ReportError(IDX(IDS_CONTINUE_GAME), 1024);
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
        gaugePoints = GRUNTPUDDLE_GAUGE_POINTS;
    }
    if (puddle->Init(sprite->GetSmarts(), sprite->GetScore(), animatePlacement, gaugePoints)
        == false) {
        puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        g_pGruntzMgr->ReportError(IDX(IDS_CONTINUE_GAME), 1025);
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
    CDynamicMgr* children = m_world->GetDynamicMgr();
    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;

    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->GetNextObject(pos);
        LogicDispatchFn dispatch = obj->GetLogicRecord()->GetDispatch();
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
        SORTKEY_INGAME_ICON,
        "InGameIcon",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (!spr) {
        g_pGruntzMgr->ReportError(IDX(IDS_CONTINUE_GAME), 1026);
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

    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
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
                id = grunt->GetSpriteObject()->GetObjectId();
                world->GetDynamicMgr()->GetObjectById(id);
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
        ar->Write(m_selectedUnitIds.GetNext(pos), sizeof(CPoint));
    }
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        n = static_cast<u32>(m_selectionGroups[groupIndex].GetCount());
        ar->Write(&n, sizeof(n));
        pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            ar->Write(m_selectionGroups[groupIndex].GetNext(pos), sizeof(CPoint));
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
    ar->Write(m_unusedSaved, sizeof(m_unusedSaved));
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
        world->GetDynamicMgr()->GetObjectById(objId);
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
    ar->Write(&m_finishCheckActive, sizeof(m_finishCheckActive));
    ar->Write(&m_finishReason, sizeof(m_finishReason));
    ar->Write(&m_playerControlEnabled, sizeof(m_playerControlEnabled));
    ar->Write(&g_curPlayer, sizeof(g_curPlayer));
    ar->Write(&g_defaultGruntColorIndex, sizeof(g_defaultGruntColorIndex));
    ar->Write(&m_targetingCursorId, sizeof(m_targetingCursorId));
    ar->Write(&m_lastRecalledGroup, sizeof(m_lastRecalledGroup));
    return true;
}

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
                CDynamic* found = world->GetDynamicMgr()->GetObjectById(objectId);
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
    DeleteSelected();

    ar->Read(&count, sizeof(count));
    for (i = 0; i < count; i++) {
        CPoint* node = g_coordPool.Pop();
        ar->Read(node, sizeof(CPoint));
        m_selectedUnitIds.AddTail(node);
    }

    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        ar->Read(&count, sizeof(count));
        for (i = 0; i < count; i++) {
            CPoint* node = g_coordPool.Pop();
            ar->Read(node, sizeof(CPoint));
            m_selectionGroups[groupIndex].AddTail(node);
        }
    }

    ar->Read(&objectId, sizeof(objectId));
    if (objectId != 0) {
        CSprite* obj = world->GetDynamicMgr()->GetSpriteById(objectId);
        m_cameraSprite = obj;
        if (obj == NULL) {
            return false;
        }
    }

    ar->Read(&objectId, sizeof(objectId));
    if (objectId != 0) {
        CDynamic* found = world->GetDynamicMgr()->GetObjectById(objectId);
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

    ar->Read(m_unusedSaved, sizeof(m_unusedSaved));
    m_puddles.RemoveAll();
    ar->Read(&count, sizeof(count));
    for (i = 0; i < count; i++) {
        ar->Read(&objectId, sizeof(objectId));
        if (objectId == 0) {
            return false;
        }
        CDynamic* found = world->GetDynamicMgr()->GetObjectById(objectId);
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
    ar->Read(&m_finishCheckActive, sizeof(m_finishCheckActive));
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
    m_targetingCursorId = IDX(CURSOR_POINTER);
    if (menu == NULL || menu->IsActive() == false) {
        return false;
    }
    CGrunt* grunt = SoleSelectedGrunt();
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    ActionOptionHit kind = static_cast<ActionOptionHit>(menu->GetAction(x, y));
    if (kind == ACTIONOPTION_HIT_TOOL) {
        PickupType alt = grunt->GetEquippedToolType();
        if (alt == PICKUP_WAND) {
            g_pGruntzMgr->GetGruntMgr()->OnAction(
                grunt->TilePx().x,
                grunt->TilePx().y,
                0,
                0,
                false,
                TARGET_SELECTION_GRUNT,
                true
            );
        } else {
            i32 v = IDX(alt) + IDX(CURSOR_TOOL_FIRST);
            m_targetingCursorId = v;
            play->SetCursor(v, false);
        }
    } else if (kind == ACTIONOPTION_HIT_TOY) {

        PickupType alt = grunt->GetCarriedToyType();
        if (alt == PICKUP_SCROLL) {
            CDynamic* o = grunt->GetSpriteObject();
            g_pGruntzMgr->GetGruntMgr()
                ->OnAction(o->m_screenX, o->m_screenY, 0, 0, false, TARGET_SELECTION_TOY, true);
        } else if (alt != PICKUP_NONE) {
            i32 v = IDX(alt) + IDX(CURSOR_TOOL_FIRST);
            m_targetingCursorId = v;
            play->SetCursor(v, false);
        }
    }
    this->ActionOptionsOff();
    this->OnMouseMove(x, y);
    return true;
}

RVA(0x0007b330, 0xc6)

b32 CGruntMgr::MakeExplosion(i32 x, i32 y, i32 killerPlayerIndex, i32 animationVariant) {
    CDynamicMgr* children = m_world->GetDynamicMgr();
    CSprite* spr =
        children->CreateSprite(0, x, y, 0, "Explosion", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    if (spr) {
        if (animationVariant == EXPLOSION_ANIM_ANY) {
            animationVariant = GetRandom(1, 1);
        }
        CString key;
        key.Format("GAME_EXPLOSION%d", animationVariant);
        spr->SetAnimationByName(key, false);
        spr->SetSmarts(killerPlayerIndex);
        spr->SetScore(EXPLOSION_HITS_AREA);
    }
    return spr != NULL;
}

RVA(0x0007b440, 0x3f0)
b32 CGruntMgr::ExplodeBomb(i32 centerX, i32 centerY, i32 radiusTiles, i32 killerPlayerIndex) {
    AffectGruntzInRadius(
        centerX,
        centerY,
        radiusTiles,
        GRUNT_AREA_EFFECT_EXPLODE,
        killerPlayerIndex
    );

    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    i32 tileCx = centerX >> TILE_SHIFT_PX;
    i32 tileCy = centerY >> TILE_SHIFT_PX;
    for (i32 tx = tileCx - radiusTiles; tx <= tileCx + radiusTiles; tx++) {
        for (i32 ty = tileCy - radiusTiles; ty <= tileCy + radiusTiles; ty++) {
            if (TileCenterPixel(tx) < TILE_HALF_PX || TileCenterPixel(ty) < TILE_HALF_PX) {
                continue;
            }
            // Retail bug: tile numbers are held against the size of the level in pixels, so no
            // tile behind the right or the lower edge is ever left out.
            if (tx >= m_world->GetLevel()->m_mainPlane->GetPlanePixelWidth()
                || ty >= m_world->GetLevel()->m_mainPlane->GetPlanePixelHeight()) {
                continue;
            }
            TileCollisionKind type = m_world->GetLevel()->LookupTile(tx, ty);

            if (type != TILEKIND_ROCK_A && type != TILEKIND_ROCK_B) {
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
                    gr->Destroy();
                    play->GetTileTriggers()->RemoveTrigger(gr);
                    continue;
                }
                if (type != TILEKIND_BRICKZ_1_HIGH && type != TILEKIND_BRICKZ_2_HIGH
                    && type != TILEKIND_BRICKZ_3_HIGH) {
                    continue;
                }
                CBrickzLogic* o = play->GetTileTriggers()->FindBrickStackAt(tx, ty);
                if (o->Destroy(NULL)) {
                    play->GetTileTriggers()->RemoveBrickz(o);
                }
                continue;
            }

            CCoveredPowerupLogic* lo = static_cast<CCoveredPowerupLogic*>(
                play->GetTileTriggers()->GetTriggerFromID(CellKey(tx, ty), TRIGID_COVERED_POWERUP)
            );
            if (lo != NULL) {
                lo->Destroy(type);
                play->GetTileTriggers()->RemoveTrigger(lo);
            } else {
                if (type == TILEKIND_ROCK_A) {
                    g_pGruntzMgr->ChangeTile(tx, ty, IDX(ROCKTILE_A_BROKEN));
                } else {
                    g_pGruntzMgr->ChangeTile(tx, ty, IDX(ROCKTILE_B_BROKEN));
                }
            }

            CPoint pt(TileCenterPixel(tx), TileCenterPixel(ty));
            if (!PtInRect(g_pGruntzMgr->GetViewBounds(), pt)) {
                continue;
            }
            CSprite* spr = m_world->GetDynamicMgr()->CreateSprite(
                0,
                TileCenterPixel(tx),
                TileCenterPixel(ty),
                SORTKEY_ACTOR_BEHIND,
                "Particlez",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (spr == NULL) {
                continue;
            }
            spr->SetImageSetByName("LEVEL_ROCKBREAK");
            spr->SetAnimationByName("LEVEL_ROCKBREAK", false);

            m_world->GetSoundMgr()->PlaySound("LEVEL_ROCKBREAK");
        }
    }
    return true;
}

RVA(0x0007b930, 0x3e0)
b32 CGruntMgr::AffectGruntzInRadius(
    i32 x,
    i32 y,
    i32 radiusTiles,
    GZ_ENUM_PARAM(GruntAreaEffectKind, i32) effect,
    i32 killerPlayerIndex
) {
    RECT area;
    SET_RECT_XY_EXTENTS(
        area,
        x - radiusTiles * TILE_SIZE_PX - GRUNT_BODY_HALF_PX,
        x + radiusTiles * TILE_SIZE_PX + GRUNT_BODY_HALF_PX,
        y - radiusTiles * TILE_SIZE_PX - GRUNT_BODY_HALF_PX,
        y + radiusTiles * TILE_SIZE_PX + GRUNT_BODY_HALF_PX
    );
    i32 maxTileX = m_world->GetLevel()->m_mainPlane->GetTilesWide() - 2;
    i32 maxTileY = m_world->GetLevel()->m_mainPlane->GetTilesHigh() - 2;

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
                    case GRUNT_AREA_EFFECT_REMOVE:
                        if (grunt->GetPowerupType() != PICKUP_INVULNERABILITY) {
                            RemoveGrunt(playerIndex, unitIndex, DEATH_REMOVE, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_EXPLODE:
                        if (grunt->GetPowerupType() != PICKUP_INVULNERABILITY) {
                            RemoveGrunt(playerIndex, unitIndex, DEATH_EXPLODE, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_SQUASH:
                        if (grunt->GetPowerupType() != PICKUP_INVULNERABILITY) {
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
                                    g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                                        0,
                                        gruntX,
                                        gruntY,
                                        SORTKEY_OVERLAY,
                                        "LightFx",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                flashObject->GetLogicRecord()->Dispatch(flashObject);
                                (static_cast<CLightFx*>(flashObject->GetLogicRecord()->UserLogic()))
                                    ->Init("GAME_LIGHTING_FLASH", "GAME_FLASH", LMCT_BLUE, true);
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
                            g_pGruntzMgr->World()->GetDynamicMgr(),
                            gruntX,
                            gruntY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            LMCT_GREEN,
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
                        grunt->GiveItem(toy, true, 0, false);
                        CreateLightFx(
                            g_pGruntzMgr->World()->GetDynamicMgr(),
                            gruntX,
                            gruntY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            LMCT_PURPLE,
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
                            g_pGruntzMgr->World()->GetDynamicMgr(),
                            object->m_screenX,
                            object->m_screenY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            LMCT_GREY,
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
void CGruntMgr::ResetActionCursor() {
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    if (m_targetingCursorId == IDX(CURSOR_POINTER) && play->IsCursorTargetValid() == false) {
        return;
    }
    play->SetCursor(IDX(CURSOR_POINTER), false);
    m_targetingCursorId = IDX(CURSOR_POINTER);
}

RVA(0x0007be60, 0x21e)
b32 CGruntMgr::RessurectGruntzInRadius(i32 centerX, i32 centerY, i32 radiusTiles) {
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
        // Retail bug: a rectangle does not hold its right and its lower edge, so the puddles on
        // those two sides stay where they are. The rectangle should end at the radius + 1.
        if (!rect.PtInRect(pt)) {
            continue;
        }

        i32 playerIndex = puddle->GetPlayerIndex();
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(playerIndex);
        i32 aiType = 0;
        i32 aiRadius = 0;
        b32 resurrected = false;

        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
            if (player->IsHumanControlled() == false) {
                aiType = g_ButeMgr.GetInt("Grunt", "RessurectAIType");
                aiRadius = g_ButeMgr.GetInt("Grunt", "RessurectAIRadius");
            }
            if (AddGrunt(
                    playerIndex,
                    (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                    SORTKEY_SCREEN_Y_BASE,
                    GRUNT_ENTRANCE_RESURRECT,
                    puddle->GetColorIndex(),
                    IDX(PICKUP_NONE),
                    IDX(PICKUP_NONE),
                    aiType,
                    aiRadius,
                    0,
                    0,
                    NULL
                )
                != TM_UNIT_NONE) {
                resurrected = true;
            }
        } else if (player->IsActive() != false && player->HasDropped() == false
                   && player->IsEliminated() == false) {
            if (player->IsHumanControlled() != false) {
                if (AddGrunt(
                        playerIndex,
                        (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                        (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                        SORTKEY_SCREEN_Y_BASE,
                        GRUNT_ENTRANCE_RESURRECT,
                        puddle->GetColorIndex(),
                        IDX(PICKUP_NONE),
                        IDX(PICKUP_NONE),
                        IDX(AI_NONE),
                        0,
                        0,
                        0,
                        NULL
                    )
                    != TM_UNIT_NONE) {
                    resurrected = true;
                }
            } else if (player->GetCompConAI()->ResurrectGrunt(tileX, tileY) != false) {
                resurrected = true;
            }
        }

        if (resurrected) {
            puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));

            RemovePuddleAt(cur);
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_ORANGE,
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
    DECLARE_TILE_CENTER(sourceObject, spawnX, spawnY)
    PickupType toolType = SAVED_OR_ACTIVE_TOOL(sourceGrunt);
    PickupType carriedToyType = sourceGrunt->GetCarriedToyType();
    this->RemoveGrunt(srcPlayerIndex, srcUnitIndex, DEATH_REMOVE, dstPlayerIndex);
    CDynamicMgr* spriteGroup = m_world->GetDynamicMgr();
    CSprite* sprite = spriteGroup->CreateSprite(
        0,
        spawnX,
        spawnY,
        SORTKEY_SCREEN_Y_BASE,
        "Grunt",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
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
    m_unitCountByPlayer[dstPlayerIndex]++;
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
                        if (grunt->GetSavedColorIndex() == TINT_NONE) {
                            grunt->SetSavedColorIndex(IDX(grunt->GetColorIndex()));
                        }
                        grunt->SetColor(colorIndex);
                        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                            ->DoRandomColors(true);
                    } else if (grunt->GetSavedColorIndex() != TINT_NONE) {
                        grunt->SetColor(grunt->GetSavedColorIndex());
                        grunt->SetSavedColorIndex(TINT_NONE);
                    }
                }
            }
        }
    }
    return true;
}

RVA(0x0007c3d0, 0x1d0)
void CGruntMgr::BeginLevelFinish(FinishLevelReason reason) {
    switch (reason) {
        case FINISH_REASON_WARPSTONE_PIECE_RECOVERED:
            if (m_finishState != FINISH_STATE_DEFEAT) {
                StartFinishDelay(
                    m_world->GetSoundMgr()
                        ->GetSound("GAME_FINISHLEVEL")
                        ->GetSound()
                        ->GetDurationMs()
                    + 500
                );
                m_world->GetSoundMgr()->PlaySound("GAME_FINISHLEVEL");
                m_finishState = FINISH_STATE_VICTORY;
            }
            break;
        case FINISH_REASON_LOST_WARPSTONE:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_ALL_FORTRESSES_OVERTAKEN:
            m_finishState = FINISH_STATE_VICTORY;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_TIME_EXPIRED:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_LOST_ALL_GRUNTZ:
            if (m_finishState == FINISH_STATE_ACTIVE) {
                m_finishState = FINISH_STATE_DEFEAT;
                if (m_localWarlord != NULL) {
                    m_localWarlord->SetDeath();
                }
            }
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_FORTRESS_OVERTAKEN:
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
b32 CGruntMgr::AddInGameIcon(
    i32 pickupType,
    i32 x,
    i32 y,
    unsigned long faceDirection,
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
            if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {

                CState* state = g_pGruntzMgr->GetCurrentState();
                CString levelKey;
                levelKey.Format("Level%i", state->GetLevelIndex());
                imageSetName.Format(
                    "GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ%i",
                    g_ButeMgr.GetInt("WarpStone", static_cast<const char*>(levelKey))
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
            CDynamic* timeBomb = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                0,
                x,
                y,
                SORTKEY_PROJECTILE,
                "TimeBomb",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (timeBomb) {
                timeBomb->SetDamage(g_ButeMgr.GetDword("Powerupz", "CoveredTimeBombTime", 0x7d0));
            }
            return timeBomb != NULL;
        }
        default:
            return false;
    }

    CSprite* pickup = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        x,
        y,
        SORTKEY_INGAME_ICON,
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
    pickup->SetDirection(0);
    pickup->m_faceDirection = faceDirection;
    return true;
}

RVA(0x0007cc60, 0xa7)
b32 CGruntMgr::GroupSelectedGruntz(i32 idx) {
    POSITION pos = m_selectionGroups[idx].GetHeadPosition();
    while (pos != NULL) {
        CPoint* payload = static_cast<CPoint*>(m_selectionGroups[idx].GetNext(pos));
        if (payload != NULL) {
            g_coordPool.Push(payload);
        }
    }
    m_selectionGroups[idx].RemoveAll();
    pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        CPoint* src = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        CPoint* dst = g_coordPool.Pop();
        *dst = *src;
        m_selectionGroups[idx].AddTail(dst);
    }
    m_lastRecalledGroup = SELECTION_GROUP_NONE;
    return true;
}

RVA(0x0007cd40, 0x18f)
b32 CGruntMgr::SelectGroup(i32 slot) {
    DeselectAllGruntz();
    CActionOptions* menu = m_actionOptionsMenu;
    if (menu != NULL && menu->IsActive() != false) {
        ActionOptionsOff();
    }
    POSITION pos = m_selectionGroups[slot].GetHeadPosition();
    if (pos == NULL) {
        m_lastRecalledGroup = SELECTION_GROUP_NONE;
        return false;
    }

    RECT bbox;
    bbox.right = 0;
    bbox.bottom = 0;
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    bbox.left = plane->GetPlanePixelWidth() - 1;
    bbox.top = plane->GetPlanePixelHeight() - 1;
    do {
        POSITION cur = pos;
        CPoint* payload = static_cast<CPoint*>(m_selectionGroups[slot].GetNext(pos));
        CGrunt* grunt = UnitAt(payload->x, payload->y);
        if (grunt != NULL) {
            SelectGrunt(payload->x, payload->y, true, false);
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
        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
            ->SetViewCenter(
                bbox.left + (bbox.right - bbox.left) / 2,
                bbox.top + (bbox.bottom - bbox.top) / 2
            );
        m_lastRecalledGroup = SELECTION_GROUP_NONE;
        return true;
    }
    m_lastRecalledGroup = slot;
    return true;
}

RVA(0x0007cf40, 0x12e)
b32 CGruntMgr::CenterOnGruntz(b32 trackUnit) {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    if (pos == NULL) {
        return false;
    }
    RECT bbox;
    i32 count = 0;
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    bbox.left = plane->GetPlanePixelWidth() - 1;
    bbox.top = plane->GetPlanePixelHeight() - 1;
    bbox.right = 0;
    bbox.bottom = 0;
    do {
        CPoint* identity = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(identity->x, identity->y);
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
    (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->SetViewCenter(cx, cy);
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
            CPoint* payload = static_cast<CPoint*>(m_selectionGroups[groupIndex].GetNext(pos));
            if (payload != NULL) {
                g_coordPool.Push(payload);
            }
        }
        m_selectionGroups[groupIndex].RemoveAll();
    }
    m_lastRecalledGroup = SELECTION_GROUP_NONE;
}

RVA(0x0007d140, 0x61)
b32 CGruntMgr::ExitGruntz(i32 playerIndex) {
    for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
        CGrunt* unit = UnitAt(playerIndex, unitIndex);
        if (unit != NULL && unit->IsDeathAnimationStarted() == false) {
            unit->SetExit();
        }
    }
    if (playerIndex == g_curPlayer) {
        m_playerControlEnabled = false;
    }
    (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->ResetCursor();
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
            CPoint* payload = static_cast<CPoint*>(m_selectionGroups[groupIndex].GetNext(pos));
            if (payload->x == playerIndex && payload->y == unitIndex) {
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
void CGruntMgr::RestartLoopingSounds() {
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt != NULL) {
                grunt->StopAllLoopingSounds();
            }
        }
    }

    CDynamicMgr* children = m_world->GetDynamicMgr();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->GetNextObject(pos);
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
    CState* state = g_pGruntzMgr->GetCurState();
    if (state != NULL) {
        CGruntzStatusBar* statusBar = (static_cast<CPlay*>(state))->GetStatusBar();
        if (statusBar != NULL) {
            CDirectSoundBuffer* destructWarningSound = statusBar->GetDestructWarningSound();
            if (destructWarningSound != NULL) {
                destructWarningSound->Stop();
                statusBar->SetDestructWarningSound(NULL);
            }
        }
    }
}

RVA(0x0007d450, 0x112)
b32 CGruntMgr::ToggleToolTargeting() {
    if (m_targetingCursorId != IDX(CURSOR_POINTER)) {
        m_targetingCursorId = IDX(CURSOR_POINTER);
        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
            ->SetCursor(IDX(CURSOR_POINTER), false);
        return false;
    }
    m_targetingCursorId = IDX(CURSOR_POINTER);

    CGrunt* grunt = SoleSelectedGrunt();
    if (grunt != NULL && grunt->GetPlayerIndex() == g_curPlayer) {
        if (grunt->CanUseItem() == false) {
            ActionOptionsOff();
        } else {
            PickupType v = grunt->GetEquippedToolType();
            if (v == PICKUP_WAND) {
                g_pGruntzMgr->GetGruntMgr()->OnAction(
                    grunt->TilePx().x,
                    grunt->TilePx().y,
                    0,
                    0,
                    false,
                    TARGET_SELECTION_GRUNT,
                    true
                );
            } else {
                m_targetingCursorId = IDX(v) + IDX(CURSOR_TOOL_FIRST);
                (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                    ->SetCursor(IDX(v) + IDX(CURSOR_TOOL_FIRST), false);
            }
            ActionOptionsOff();
        }
    }
    return true;
}

RVA(0x0007d5c0, 0xdc)
b32 CGruntMgr::ToggleToyTargeting() {
    if (m_targetingCursorId != IDX(CURSOR_POINTER)) {
        m_targetingCursorId = IDX(CURSOR_POINTER);
        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
            ->SetCursor(IDX(CURSOR_POINTER), false);
        return false;
    }
    m_targetingCursorId = IDX(CURSOR_POINTER);
    CGrunt* grunt = SoleSelectedGrunt();
    if (grunt != NULL && grunt->GetPlayerIndex() == g_curPlayer) {
        if (grunt->GetActivePickupType() >= PICKUP_TOYZ_FIRST) {
            ActionOptionsOff();
        } else {
            PickupType kind = grunt->GetCarriedToyType();
            if (kind == PICKUP_SCROLL) {
                CDynamic* o = grunt->GetSpriteObject();
                g_pGruntzMgr->GetGruntMgr()
                    ->OnAction(o->m_screenX, o->m_screenY, 0, 0, false, TARGET_SELECTION_TOY, true);
            } else if (kind != PICKUP_NONE) {
                m_targetingCursorId = IDX(kind) + IDX(CURSOR_TOOL_FIRST);
                (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                    ->SetCursor(IDX(kind) + IDX(CURSOR_TOOL_FIRST), false);
            }
            ActionOptionsOff();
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
            CPoint* identity = static_cast<CPoint*>(m_selectedUnitIds.GetNext(pos));

            CGrunt* grunt = UnitAt(identity->x, identity->y);
            playerIndex = static_cast<char>(identity->x);
            if (grunt->GetPlayerIndex() == localPlayerIndex && grunt->IsBusy() == false) {
                unitIndices[count] = static_cast<u8>(identity->y);
                count++;
            }
        } while (pos != NULL);
    }
    if (count == 1) {
        g_pGruntzMgr->GetCommandMgr()->Stop(playerIndex, unitIndices[0]);
    } else {
        g_pGruntzMgr->GetCommandMgr()->Stop(playerIndex, count, unitIndices);
    }
    return true;
}
