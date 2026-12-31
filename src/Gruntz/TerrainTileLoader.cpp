#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/LogicRecord.h>
#include <Globals.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/UserLogic.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>

static inline void
RevealSpyTile(CTriggerMgr* triggers, CPlay* state, i32 x, i32 y, i32 playerIndex, i32 layer) {
    if (state->GetTileTriggers()->RevealTileContents(x, y, playerIndex) != 0
        && playerIndex == g_curPlayer) {
        CreateLightFx(
            triggers->m_world->ChildGroup(),
            TileCenterPixel(x),
            TileCenterPixel(y),
            layer,
            "GAME_LIGHTING_HIDDENITEM",
            "GAME_HIDDENITEM",
            2,
            true
        );
    }
}

static inline CGameObject* LookupSpyObject(i32 objectId) {
    CGameObject* found = NULL;
    CGameObject* object = NULL;
    if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(objectId, found)) {
        object = found;
    }
    return object;
}

static inline void
ShowSpyToy(CTriggerMgr* triggers, CGameObject* mapped, i32 x, i32 y, i32 playerIndex, i32 layer) {
    CInGameIcon* icon = static_cast<CInGameIcon*>(mapped->GetLogicRecord()->UserLogic());
    if (icon->GetPickupType() == PICKUP_TOYBOX) {
        icon->SetPlayerIndex(playerIndex);
        icon->ApplyPickupPalette();
        if (playerIndex == g_curPlayer) {
            CreateLightFx(
                triggers->m_world->ChildGroup(),
                TileCenterPixel(x),
                TileCenterPixel(y),
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_HIDDENITEM",
                "GAME_HIDDENITEM",
                2,
                true
            );
            CWwdSpriteObject* peek = triggers->m_world->ChildGroup()->CreateSprite(
                0,
                TileCenterPixel(x),
                TileCenterPixel(y),
                layer,
                "ToyPeek",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (peek != NULL) {
                peek->SetSmarts(IDX(icon->GetToyType()));
            }
        }
    }
}

RVA(0x00075e90, 0x1400)
i32 CTriggerMgr::HandleToolAnimationCue(
    i32 playerIndex,
    i32 unitIndex,
    i32 tileX,
    i32 tileY,
    PickupType toolType,
    AnimationEventCode cue
) {
    CGrunt* unit = UnitAt(playerIndex, unitIndex);
    CPlay* state = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CGameLevel* grid = m_world->GetLevel();

    TileCollisionKind cellType = LookupTileOriginCollisionDirect(grid, tileX, tileY);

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
                    state->GetTileTriggers()->RemoveIdleLogic(found);
                    return 1;
                }
                CGruntzMgr* reg = g_gameReg;
                i32 uncovered = m_world->m_level->m_mainPlane->m_tileHandles
                                    [m_world->m_level->m_mainPlane->m_tileRowOffsets[tileY] + tileX]
                                + 1;
                reg->m_world->m_level->m_mainPlane->SetCell(tileX, tileY, uncovered);
                reg->GetTileGrid()->ComputeCellFlags(tileX, tileY, uncovered);
                return 1;
            }
            if (cellType == TILEKIND_REVEALED_POWERUP) {
                i32 recovered = m_world->m_level->m_mainPlane->m_tileHandles
                                    [m_world->m_level->m_mainPlane->m_tileRowOffsets[tileY] + tileX]
                                - 1;
                SetMainPlaneTile(g_gameReg, tileX, tileY, recovered);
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
                            m_world->SoundRegistry()->PlayCue("LEVEL_GAUNTLETROCK1");
                            return 1;
                        case TILEKIND_GAUNTLET_BRICK_A:
                        case TILEKIND_GAUNTLET_BRICK_B:
                        case TILEKIND_GAUNTLET_BRICK_C:
                            m_world->SoundRegistry()->PlayCue("GAME_GAUNTLETBRICK1");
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
                    state->GetTileTriggers()->RemoveIdleLogic(found);
                } else if (cellType == TILEKIND_GAUNTLET_ROCK_A) {
                    SetMainPlaneTile(g_gameReg, tileX, tileY, 0x5a);
                } else {
                    SetMainPlaneTile(g_gameReg, tileX, tileY, 0x5b);
                }
            } else if (cellType == TILEKIND_GIANT_ROCK) {
                CGiantRockLogic* rock = state->GetTileTriggers()->FindNearbyGiantRock(tileX, tileY);
                if (rock == NULL) {
                    CString diag;
                    diag.Format("No giant rock logic found at: x=%d, y=%d", px, py);
                    g_gameReg->ShowModalMessage(static_cast<const char*>(diag));
                    g_gameReg->ReportError(
                        IDX(TRIGERR_LOOKUP_MISS),
                        IDX(TRIGSITE_ARRIVAL_GIANT_ROCK)
                    );
                    return 0;
                }
                rock->BreakRock();
                state->GetTileTriggers()->RemoveIdleLogic(rock);
                return 1;
            } else if (cellType == TILEKIND_GAUNTLET_BRICK_A
                       || cellType == TILEKIND_GAUNTLET_BRICK_B
                       || cellType == TILEKIND_GAUNTLET_BRICK_C) {
                CBrickStack* event = state->GetTileTriggers()->FindBrickStackAt(tileX, tileY);
                if (event->BreakTopBrick(unit) != 0) {
                    state->GetTileTriggers()->RemoveBrickStack(event);
                }
                return 1;
            } else {
                return 0;
            }

            {
                POINT pt;
                SET_POINT_COMPONENTS(pt, px, py);
                if (PtInRect(g_gameReg->GetViewBounds(), pt)) {
                    CWwdSpriteObject* particle = m_world->ChildGroup()->CreateSprite(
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
                        m_world->SoundRegistry()->PlayCue("LEVEL_ROCKBREAK");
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
                    ->m_statusBar->AdvanceGruntWell(gaugePoints);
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
                    RevealSpyTile(this, state, x, y, playerIndex, SORTKEY_OVERLAY);

                    i32 objectId = g_gameReg->GetTileGrid()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CGameObject* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetTileGrid()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            ShowSpyToy(this, mapped, x, y, playerIndex, SORTKEY_GRUNT_HUD);
                        }
                    }

                    y = tileY + ring + 1;
                    RevealSpyTile(this, state, x, y, playerIndex, SORTKEY_OVERLAY);

                    objectId = g_gameReg->GetTileGrid()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CGameObject* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetTileGrid()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            ShowSpyToy(this, mapped, x, y, playerIndex, SORTKEY_GRUNT_HUD);
                        }
                    }
                }

                for (i32 row = 0; row < span; row++) {
                    i32 y = firstRow + row;
                    i32 x = tileX - ring - 1;
                    RevealSpyTile(this, state, x, y, playerIndex, SORTKEY_GRUNT_HUD);

                    i32 objectId = g_gameReg->GetTileGrid()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CGameObject* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetTileGrid()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            ShowSpyToy(this, mapped, x, y, playerIndex, SORTKEY_OVERLAY);
                        }
                    }

                    x = tileX + ring + 1;
                    RevealSpyTile(this, state, x, y, playerIndex, SORTKEY_OVERLAY);

                    objectId = g_gameReg->GetTileGrid()->ObjectIdAt(x, y);
                    if (objectId != 0) {
                        CGameObject* mapped = LookupSpyObject(objectId);
                        if (mapped == NULL) {
                            g_gameReg->GetTileGrid()->SetObjectIdAt(tileX, tileY, 0);
                        } else {
                            ShowSpyToy(this, mapped, x, y, playerIndex, SORTKEY_OVERLAY);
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
                if (state->GetTileTriggers()->AddPlayerBrickStack(
                        brickTile,
                        tileX,
                        tileY,
                        CellKey(tileX, tileY),
                        playerIndex
                    )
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
                CBrickStack* event = state->GetTileTriggers()->FindBrickStackAt(tileX, tileY);
                if (event
                        ->AddTopBrick(unit->m_brickPickupType, static_cast<PlayerSlot>(playerIndex))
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
            CGameObject* sprite = unit->GetSpriteObject();
            i32 waterX = sprite->m_screenX;
            i32 waterY = sprite->m_screenY;
            if (::PtInRect(g_gameReg->GetViewBounds(), waterX, waterY)) {
                CWwdSpriteObject* splash = m_world->ChildGroup()->CreateSprite(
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
                    PlayRegistryCueIfElapsed(m_world->SoundRegistry(), "GAME_WATERSPLASH");
                }
            }
            return 1;
        }
    }
    return 0;
}
