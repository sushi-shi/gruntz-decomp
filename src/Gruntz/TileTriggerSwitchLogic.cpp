#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/TileTriggerSwitchLogic.h>

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BrickzLogic.h>
#include <Gruntz/BridgeTileId.h>
#include <Gruntz/EffectLogic.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/ToggleTileId.h>
#include <Gruntz/TriggerMgr.h>
#include <Logic/UserLogic.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>

#include <string.h>

RVA(0x00110430, 0x1c)
CTileTriggerSwitchLogic::CTileTriggerSwitchLogic() {

    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        m_linkedSwitchKeys[i] = 0;
    }
    m_initialized = false;
}

RVA(0x001104f0, 0x56)
b32 CTileTriggerSwitchLogic::Init(
    CTriggerMgr* owner,
    i32 typeId,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    b32 active,
    unsigned long damageParam,
    i32 requiredPickupType
) {
    if (m_initialized) {
        return false;
    }
    m_typeId = static_cast<TrigLogicId>(typeId);
    m_tile.x = tileX;
    m_tile.y = tileY;
    m_cellKey = cellKey;
    m_owner = owner;
    m_damageParam = damageParam;
    m_requiredPickupType = static_cast<PickupType>(requiredPickupType);
    m_unusedZero = 0;
    m_active = active;
    m_initialized = true;
    return true;
}

RVA(0x00110570, 0xfb)
b32 CTileTriggerSwitchLogic::SetDown() {
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->GetValue(m_tile.x, m_tile.y) + 1;
    g_pGruntzMgr->ChangeTile(m_tile.x, m_tile.y, tile);

    g_pGruntzMgr->PlaySoundAtTile("GAME_SWITCHDOWN", m_tile.x, m_tile.y);
    m_active = true;
    return true;
}

RVA(0x001106b0, 0xf4)
b32 CTileTriggerSwitchLogic::SetUp() {
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->GetValue(m_tile.x, m_tile.y) - 1;
    g_pGruntzMgr->ChangeTile(m_tile.x, m_tile.y, tile);

    g_pGruntzMgr->PlaySoundAtTile("GAME_SWITCHUP", m_tile.x, m_tile.y);
    m_active = false;
    return true;
}

RVA(0x001107f0, 0x1c)
CTileTriggerLogic::CTileTriggerLogic() {

    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        m_linkKeys[i] = 0;
    }
    m_initialized = false;
}

RVA(0x00110820, 0x23)
b32 CTileTriggerLogic::HasLinkKey(i32 key) {
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        if (m_linkKeys[i] == key) {
            return true;
        }
    }
    return false;
}

RVA(0x00110860, 0x2e6)
void CTileTriggerLogic::PlaySoundA(i32 type) {
    switch (type) {
        case TILEKIND_TWO_DIRECTIONAL_ARROW_UP:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_DOWN:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_LEFT:
        case TILEKIND_TWO_DIRECTIONAL_ARROW_RIGHT:
            return;
        case TILEKIND_CHECKPOINTPYRAMID_UP:
        case TILEKIND_CHECKPOINTPYRAMID_DOWN:
        case TILEKIND_WHITEPYRAMID_UP:
        case TILEKIND_WHITEPYRAMID_DOWN:
        case TILEKIND_ORANGEPYRAMID_UP:
        case TILEKIND_ORANGEPYRAMID_DOWN:
        case TILEKIND_BLACKPYRAMID_UP:
        case TILEKIND_BLACKPYRAMID_DOWN:
        case TILEKIND_GREENPYRAMID_UP:
        case TILEKIND_GREENPYRAMID_DOWN:
        case TILEKIND_REDPYRAMID_UP:
        case TILEKIND_REDPYRAMID_DOWN:
        case TILEKIND_PURPLEPYRAMID_UP:
        case TILEKIND_PURPLEPYRAMID_DOWN: {
            g_pGruntzMgr->PlaySoundAtTile("GAME_PYRAMIDMOVE", m_tileX, m_tileY);
            return;
        }
        case TILEKIND_WATERBRIDGE_UP:
        case TILEKIND_WATERBRIDGE_DOWN: {
            g_pGruntzMgr->PlaySoundAtTile("LEVEL_WATERBRIDGEMOVE", m_tileX, m_tileY);
            return;
        }
        case TILEKIND_TOGGLEWATERBRIDGE_UP:
        case TILEKIND_TOGGLEWATERBRIDGE_DOWN: {
            g_pGruntzMgr->PlaySoundAtTile("LEVEL_WATERBRIDGEMOVE", m_tileX, m_tileY);
            return;
        }
        case TILEKIND_DEATHBRIDGE_UP:
        case TILEKIND_DEATHBRIDGE_DOWN: {
            g_pGruntzMgr->PlaySoundAtTile("LEVEL_DEATHBRIDGEMOVE", m_tileX, m_tileY);
            return;
        }
        case TILEKIND_TOGGLEDEATHBRIDGE_UP:
        case TILEKIND_TOGGLEDEATHBRIDGE_DOWN: {
            g_pGruntzMgr->PlaySoundAtTile("LEVEL_DEATHBRIDGEMOVE", m_tileX, m_tileY);
            return;
        }
        case TILEKIND_CRUMBLEWATERBRIDGE:
        case TILEKIND_CRUMBLEDEATHBRIDGE: {
            g_pGruntzMgr->PlaySoundAtTile("LEVEL_CRUMBLE", m_tileX, m_tileY);
            return;
        }
    }
}

RVA(0x00110c10, 0xeee)
b32 CTileTriggerLogic::Toggle() {
    CWap* world = g_pGruntzMgr->World();
    CTileTriggerTransition* trans = NULL;

    TileCollisionKind kind = world->GetLevel()->LookupTile(m_tileX, m_tileY);

    {
        CPoint pt(
            (m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
            (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX
        );
        if (PtInRect(g_pGruntzMgr->GetViewBounds(), pt) && kind != TILEKIND_REDPYRAMID_DOWN
            && kind != TILEKIND_REDPYRAMID_UP) {
            CDynamic* object = world->GetDynamicMgr()->CreateSprite(
                0,
                pt.x,
                pt.y,
                0,
                "TileTriggerTransition",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (object == NULL) {
                return false;
            }
            object->GetLogicRecord()->Dispatch(object);
            trans = static_cast<CTileTriggerTransition*>(object->GetLogicRecord()->UserLogic());
        }
    }

    CString imageSet;
    CString anim;

    switch (kind) {
        case TILEKIND_TWO_DIRECTIONAL_ARROW_UP: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(ARROWTILE_TWO_DIRECTIONAL_DOWN));
            break;
        }
        case TILEKIND_TWO_DIRECTIONAL_ARROW_DOWN: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(ARROWTILE_TWO_DIRECTIONAL_UP));
            break;
        }
        case TILEKIND_TWO_DIRECTIONAL_ARROW_LEFT: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(ARROWTILE_TWO_DIRECTIONAL_RIGHT));
            break;
        }
        case TILEKIND_TWO_DIRECTIONAL_ARROW_RIGHT: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(ARROWTILE_TWO_DIRECTIONAL_LEFT));
            break;
        }

        case TILEKIND_REDPYRAMID_UP:
        case TILEKIND_REDPYRAMID_DOWN: {
            for (i32 gx = 0; gx < world->GetLevel()->m_mainPlane->GetTilesWide(); gx++) {
                for (i32 gy = 0; gy < world->GetLevel()->m_mainPlane->GetTilesHigh(); gy++) {
                    b32 toggled = false;
                    if (world->GetLevel()->LookupTile(gx, gy) == TILEKIND_REDPYRAMID_DOWN) {
                        g_pGruntzMgr->ChangeTile(gx, gy, IDX(PYRAMIDTILE_RED_UP));
                        anim = "GAME_PYRAMIDUP";
                        toggled = true;
                    } else if (world->GetLevel()->LookupTile(gx, gy) == TILEKIND_REDPYRAMID_UP) {
                        g_pGruntzMgr->ChangeTile(gx, gy, IDX(PYRAMIDTILE_RED_DOWN));
                        anim = "GAME_PYRAMIDDOWN";
                        toggled = true;
                    }
                    if (toggled != false) {
                        CPoint pt(
                            (gx << TILE_SHIFT_PX) + TILE_HALF_PX,
                            (gy << TILE_SHIFT_PX) + TILE_HALF_PX
                        );
                        if (PtInRect(g_pGruntzMgr->GetViewBounds(), pt)) {
                            CDynamic* object = world->GetDynamicMgr()->CreateSprite(
                                0,
                                pt.x,
                                pt.y,
                                0,
                                "TileTriggerTransition",
                                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                            );
                            if (object == NULL) {
                                return false;
                            }
                            object->GetLogicRecord()->Dispatch(object);
                            CTileTriggerTransition* transition =
                                static_cast<CTileTriggerTransition*>(
                                    object->GetLogicRecord()->UserLogic()
                                );
                            if (!transition->Init("GAME_REDPYRAMIDZ", anim)) {
                                transition->SetObjectFlags(
                                    IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE)
                                );
                            }
                        }
                    }
                }
            }
            PlaySoundA(kind);
            return false;
        }

        // Retail bug: the sprite made above stays in the level when the tile is none of these, for
        // instance while a rock still covers it. The arrows remove it.
        default:
            return false;

        case TILEKIND_GREENPYRAMID_UP:
        case TILEKIND_GREENPYRAMID_DOWN: {
            imageSet = "GAME_GREENPYRAMIDZ";
            if (kind == TILEKIND_GREENPYRAMID_DOWN) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_GREENPYRAMID_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_GREEN_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_GREEN_DOWN));
            }
            break;
        }
        case TILEKIND_PURPLEPYRAMID_UP:
        case TILEKIND_PURPLEPYRAMID_DOWN: {
            imageSet = "GAME_PURPLEPYRAMIDZ";
            if (kind == TILEKIND_PURPLEPYRAMID_DOWN) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_PURPLEPYRAMID_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_PURPLE_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_PURPLE_DOWN));
            }
            break;
        }
        case TILEKIND_ORANGEPYRAMID_UP:
        case TILEKIND_ORANGEPYRAMID_DOWN: {
            imageSet = "GAME_ORANGEPYRAMIDZ";
            if (kind == TILEKIND_ORANGEPYRAMID_DOWN) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_ORANGEPYRAMID_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_ORANGE_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_ORANGE_DOWN));
            }
            break;
        }
        case TILEKIND_BLACKPYRAMID_UP:
        case TILEKIND_BLACKPYRAMID_DOWN: {
            imageSet = "GAME_BLACKPYRAMIDZ";
            if (kind == TILEKIND_BLACKPYRAMID_DOWN) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_BLACKPYRAMID_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_BLACK_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_BLACK_DOWN));
            }
            break;
        }
        case TILEKIND_WHITEPYRAMID_UP:
        case TILEKIND_WHITEPYRAMID_DOWN: {
            imageSet = "GAME_WHITEPYRAMIDZ";
            if (kind == TILEKIND_WHITEPYRAMID_DOWN) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_WHITEPYRAMID_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_WHITE_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_WHITE_DOWN));
            }
            break;
        }
        case TILEKIND_CHECKPOINTPYRAMID_UP:
        case TILEKIND_CHECKPOINTPYRAMID_DOWN: {
            imageSet = "GAME_CHECKPOINTPYRAMIDZ";
            if (kind == TILEKIND_CHECKPOINTPYRAMID_DOWN) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY)
                == TILEKIND_CHECKPOINTPYRAMID_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_CHECKPOINT_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(PYRAMIDTILE_CHECKPOINT_DOWN));
            }
            break;
        }
        case TILEKIND_WATERBRIDGE_UP:
        case TILEKIND_WATERBRIDGE_DOWN: {
            imageSet = "LEVEL_WATERBRIDGE";
            if (kind == TILEKIND_WATERBRIDGE_DOWN) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_WATERBRIDGE_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_WATER_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_WATER_DOWN));
            }
            break;
        }
        case TILEKIND_DEATHBRIDGE_UP:
        case TILEKIND_DEATHBRIDGE_DOWN: {
            imageSet = "LEVEL_DEATHBRIDGE";
            if (kind == TILEKIND_DEATHBRIDGE_DOWN) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_DEATHBRIDGE_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_DEATH_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_DEATH_DOWN));
            }
            break;
        }

        case TILEKIND_TOGGLEWATERBRIDGE_UP:
        case TILEKIND_TOGGLEWATERBRIDGE_DOWN: {
            imageSet = "LEVEL_TOGGLEWATERBRIDGE";
            if (kind == TILEKIND_TOGGLEWATERBRIDGE_DOWN) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY)
                == TILEKIND_TOGGLEWATERBRIDGE_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_WATER_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_WATER_DOWN));
            }
            break;
        }
        case TILEKIND_TOGGLEDEATHBRIDGE_UP:
        case TILEKIND_TOGGLEDEATHBRIDGE_DOWN: {
            imageSet = "LEVEL_TOGGLEDEATHBRIDGE";
            if (kind == TILEKIND_TOGGLEDEATHBRIDGE_DOWN) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY)
                == TILEKIND_TOGGLEDEATHBRIDGE_DOWN) {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_DEATH_UP));
            } else {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_DEATH_DOWN));
            }
            break;
        }

        case TILEKIND_CRUMBLEWATERBRIDGE: {
            imageSet = "LEVEL_CRUMBLEWATERBRIDGE";
            anim = "LEVEL_CRUMBLEBRIDGE";
            g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, GetReplacementTile());
            break;
        }
        case TILEKIND_CRUMBLEDEATHBRIDGE: {
            imageSet = "LEVEL_CRUMBLEDEATHBRIDGE";
            anim = "LEVEL_CRUMBLEBRIDGE";
            g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, GetReplacementTile());
            break;
        }
    }

    if (trans != NULL) {
        if (!trans->Init(imageSet, anim)) {
            trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }
    PlaySoundA(kind);
    return true;
}

RVA(0x00111f10, 0x12)
CTileMultiTriggerSwitchLogic::CTileMultiTriggerSwitchLogic() {}

RVA(0x00111f40, 0xc4)
b32 CTileMultiTriggerSwitchLogic::IsEverySwitchDown() {
    if (m_active == false) {
        return false;
    }

    b32 found = false;
    CTileTriggerLogic* trigger;
    POSITION pos = m_owner->GetIdleHeadPosition();
    while (pos != NULL && found == false) {
        trigger = m_owner->GetNextIdleLogic(pos);
        if (trigger != NULL && trigger->HasLinkKey(m_cellKey)) {
            found = true;
        }
    }
    if (found == false) {
        g_pGruntzMgr->ReportError(IDX(TRIGERR_LINK_BROKEN), IDX(TRIGSITE_MULTI_NO_TRIGGER));
        return false;
    }

    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        i32 key = trigger->GetLinkKeys()[i];
        if (key == 0) {
            return true;
        }
        CTileTriggerSwitchLogic* other = m_owner->GetTriggerSwitchFromID(key, TRIGID_MULTI_SWITCH);
        if (other == NULL) {
            g_pGruntzMgr->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_MULTI_KEY_MISS));
            return false;
        }
        if (other->m_active == false) {
            return false;
        }
    }
    // Retail bug: a trigger with a full list of switches gets here when all of them are down. This
    // should be true.
    return false;
}

RVA(0x00112050, 0x12)
CTileExclusiveTriggerSwitchLogic::CTileExclusiveTriggerSwitchLogic() {}

RVA(0x00112080, 0x138)
b32 CTileExclusiveTriggerSwitchLogic::SetDown() {
    b32 done = false;
    i32 toggledCount = 0;
    CTileTriggerSwitchLogic::SetDown();
    i32 i = 0;
    while (done == false && i < TILE_TRIGGER_SWITCH_MAX) {
        CTileTriggerSwitchLogic* other =
            m_owner->GetTriggerSwitchFromID(m_linkedSwitchKeys[i], TRIGID_EXCLUSIVE_SWITCH);
        if (other == NULL) {
            g_pGruntzMgr->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_EXCLUSIVE_KEY_MISS));
            return false;
        }
        if (other->GetCellKey() != m_cellKey && other->m_active != false) {
            other->SetUp();
            b32 found = false;
            POSITION pos = m_owner->GetIdleHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* trigger = m_owner->GetNextIdleLogic(pos);
                if (trigger != NULL && trigger->HasLinkKey(other->GetCellKey())) {
                    trigger->Toggle();
                    toggledCount++;
                    found = true;
                }
            }
            if (found == false) {
                g_pGruntzMgr->ReportError(
                    IDX(TRIGERR_LINK_BROKEN),
                    IDX(TRIGSITE_EXCLUSIVE_NO_TRIGGER)
                );
                return false;
            }
        }
        i++;
        if (m_linkedSwitchKeys[i] == 0) {
            done = true;
        }
    }
    return true;
}

RVA(0x00112210, 0x12)
CGiantRockLogic::CGiantRockLogic() {}

RVA(0x00112240, 0x12)
CCoveredPowerupLogic::CCoveredPowerupLogic() {}

RVA(0x00112270, 0x12)
CTileTimeTriggerLogic::CTileTimeTriggerLogic() {}

RVA(0x001122a0, 0x241)
b32 CGiantRockLogic::Destroy() {
    CWap* world = g_pGruntzMgr->World();

    b32 visible = false;
    CPoint pt((m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX, (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX);
    if (PtInRect(g_pGruntzMgr->GetViewBounds(), pt)) {
        visible = true;
    }

    for (i32 row = 0; row <= 2; row++) {
        for (i32 col = 0; col <= 2; col++) {
            i32 tile = m_replacementTiles[row * 3 + col];
            g_pGruntzMgr->ChangeTile(col + m_tileX - 1, row + m_tileY - 1, tile);
            i32 x = ((col + m_tileX) << TILE_SHIFT_PX) - TILE_HALF_PX;
            i32 y = ((row + m_tileY) << TILE_SHIFT_PX) - TILE_HALF_PX;
            if (visible) {
                CreateParticlez(world->GetDynamicMgr(), x, y, "LEVEL_ROCKBREAK", "LEVEL_ROCKBREAK");
            }
        }
    }

    DECLARE_TILE_CENTER_PIXEL_PAIR(x, y, m_tileX, m_tileY)
    g_pGruntzMgr->GetGruntMgr()
        ->AddInGameIcon(m_pickupType, x, y, static_cast<i32>(m_dutyOffSpan), 1, 0);

    if (m_textId != 0) {
        CDynamic* text = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            x,
            y,
            SORTKEY_INGAME_ICON,
            "InGameText",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (text == NULL) {
            return false;
        }
        text->SetSmarts(m_textId);
    }

    g_pGruntzMgr->PlaySoundAtTile("LEVEL_ROCKBREAK", m_tileX, m_tileY);
    return false;
}

RVA(0x00112590, 0x166)
b32 CCoveredPowerupLogic::Destroy(i32 tileKind) {
    if (m_replacementTile != 0) {
        g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, m_replacementTile);
    } else {
        switch (tileKind) {
            case TILEKIND_MOUND: {
                CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
                i32 tile = plane->GetValue(m_tileX, m_tileY) + 1;
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, tile);
                break;
            }
            case TILEKIND_ROCK_B: {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(ROCKTILE_B_BROKEN));
                break;
            }
            case TILEKIND_ROCK_A: {
                g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(ROCKTILE_A_BROKEN));
                break;
            }
            default:
                break;
        }
    }
    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
    g_pGruntzMgr->GetGruntMgr()
        ->AddInGameIcon(GetPickupType(), px, py, GetPickupFaceDirection(), 1, 0);
    if (GetTextId() != 0) {
        CDynamic* rec = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            px,
            py,
            SORTKEY_INGAME_ICON,
            "InGameText",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (rec == NULL) {
            return false;
        }
        rec->SetSmarts(GetTextId());
    }
    return true;
}

RVA(0x00112760, 0x12)
CTileSecretTriggerLogic::CTileSecretTriggerLogic() {}

RVA(0x00112790, 0x12)
CTileSecretTriggerSwitchLogic::CTileSecretTriggerSwitchLogic() {}

RVA(0x001127c0, 0x12)
CTileTimeTriggerSwitchLogic::CTileTimeTriggerSwitchLogic() {}

RVA(0x001127f0, 0x12)
CCheckpointTriggerSwitchLogic::CCheckpointTriggerSwitchLogic() {}

RVA(0x00112820, 0xc)
b32 CTileSecretTriggerSwitchLogic::SetDown() {
    return CTileTriggerSwitchLogic::SetDown() != false;
}

RVA(0x00112840, 0xc)
b32 CTileTimeTriggerSwitchLogic::SetDown() {
    return CTileTriggerSwitchLogic::SetDown() != false;
}

RVA(0x00112860, 0xc)
b32 CTileTimeTriggerSwitchLogic::SetUp() {
    return CTileTriggerSwitchLogic::SetUp() != false;
}

RVA(0x00112880, 0x12)
b32 CTileTriggerLogic::Start() {
    m_startClock = g_frameTime;
    return m_owner->StartTimedTrigger(this);
}

RVA(0x001128b0, 0x88)
b32 CTileSecretTriggerLogic::Toggle() {
    i32 oldTile = m_replacementTile;
    if (oldTile == 0) {
        g_pGruntzMgr->ReportError(IDX(IDS_CONTINUE_GAME), IDX(TRIGSITE_SECRET_NO_TILE));
        return false;
    }
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->GetValue(m_tileX, m_tileY);
    g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, oldTile);
    m_replacementTile = tile;
    return true;
}

RVA(0x00112970, 0xad)
i32 CTileTriggerLogic::Update(unsigned long unusedFrameDelta) {
    u32 elapsed = g_frameTime - m_startClock;
    if (elapsed > m_leadInSpan) {
        elapsed -= m_leadInSpan;
        if (elapsed > m_dutyOnSpan + m_dutyOffSpan) {
            if (m_typeId == TRIGID_CRUMBLE_TRIGGER) {
                Toggle();
                return TIMED_SEQUENCE_DONE;
            }
            if (m_typeId != TRIGID_TIME_TRIGGER) {
                if (m_dutyOn == true) {
                    Toggle();
                }
                return TIMED_SEQUENCE_IDLE;
            }
        }
        if (elapsed % (m_dutyOnSpan + m_dutyOffSpan) < m_dutyOnSpan) {
            if (m_dutyOn == false) {
                Toggle();
                m_dutyOn = true;
                if (m_typeId == TRIGID_CRUMBLE_TRIGGER) {
                    return TIMED_SEQUENCE_DONE;
                }
            }
        } else if (m_dutyOn == true) {
            Toggle();
            m_dutyOn = false;
            if (m_typeId != TRIGID_TIME_TRIGGER) {
                return TIMED_SEQUENCE_IDLE;
            }
        }
    }
    return TIMED_SEQUENCE_RUNNING;
}

RVA(0x00112a50, 0xdd)
b32 CCheckpointTriggerSwitchLogic::Init(
    CTriggerMgr* owner,
    i32 typeId,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    i32 linkedSwitchKeys[],
    b32 active,
    unsigned long damageParam,
    i32 requiredPickupType
) {
    if (CTileTriggerSwitchLogic::Init(
            owner,
            typeId,
            tileX,
            tileY,
            cellKey,
            linkedSwitchKeys,
            active,
            damageParam,
            requiredPickupType
        )
        == false) {
        return false;
    }
    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, tileX, tileY)
    if (requiredPickupType != IDX(PICKUP_NONE)) {
        CSprite* spr = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            px,
            py,
            0,
            "BehindCandy",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPACE_NO_HIT
        );
        if (spr == NULL) {
            return false;
        }
        spr->GetLogicRecord()->Dispatch(spr);
        spr->SetImageFrameByName("GAME_STATUSBAR_TABZ_STATZTAB_SMALLICONZ", requiredPickupType);
        if (spr->GetFrameImage() == NULL) {
            return false;
        }
    }
    return true;
}

RVA(0x00112b70, 0x5a)
b32 CCheckpointTriggerSwitchLogic::SetDown() {
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->GetValue(m_tile.x, m_tile.y) + 1;
    g_pGruntzMgr->ChangeTile(m_tile.x, m_tile.y, tile);
    m_active = true;
    return true;
}

RVA(0x00112bf0, 0x5e)
b32 CCheckpointTriggerSwitchLogic::SetUp() {
    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->GetValue(m_tile.x, m_tile.y) - 1;
    g_pGruntzMgr->ChangeTile(m_tile.x, m_tile.y, tile);
    m_active = false;
    return true;
}

RVA(0x00112c70, 0xc4)
b32 CCheckpointTriggerSwitchLogic::IsEverySwitchDown() {
    if (m_active == false) {
        return false;
    }

    b32 found = false;
    CTileTriggerLogic* trigger;
    POSITION pos = m_owner->GetIdleHeadPosition();
    while (pos != NULL && found == false) {
        trigger = m_owner->GetNextIdleLogic(pos);
        if (trigger != NULL && trigger->HasLinkKey(m_cellKey)) {
            found = true;
        }
    }
    if (found == false) {
        g_pGruntzMgr->ReportError(IDX(TRIGERR_LINK_BROKEN), IDX(TRIGSITE_CHECKPOINT_NO_TRIGGER));
        return false;
    }

    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        i32 key = trigger->GetLinkKeys()[i];
        if (key == 0) {
            return true;
        }
        CTileTriggerSwitchLogic* other =
            m_owner->GetTriggerSwitchFromID(key, TRIGID_CHECKPOINT_SWITCH);
        if (other == NULL) {
            g_pGruntzMgr->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_CHECKPOINT_KEY_MISS));
            return false;
        }
        if (other->m_active == false) {
            return false;
        }
    }
    // Retail bug: a trigger with a full list of switches gets here when all of them are down. This
    // should be true.
    return false;
}

RVA(0x00112d80, 0xa)
CBrickzLogic::CBrickzLogic() {
    m_initialized = false;
}

RVA(0x00112da0, 0x100)
b32 CBrickzLogic::SetTile(i32 brickTile) {
    m_brickTile = static_cast<BrickTileId>(brickTile);
    if (!IsRevealedToPlayer(g_curPlayer)) {
        switch (brickTile) {
            case BRICKTILE_BROWN_1:
            case BRICKTILE_RED_1:
            case BRICKTILE_BLUE_1:
            case BRICKTILE_GOLD_1:
            case BRICKTILE_BLACK_1:
                brickTile = BRICKTILE_BROWN_1;
                break;
            case BRICKTILE_BROWN_2:
            case BRICKTILE_RED_2_LOW:
            case BRICKTILE_RED_2_TOP:
            case BRICKTILE_BLUE_2_LOW:
            case BRICKTILE_BLUE_2_TOP:
            case BRICKTILE_GOLD_2_LOW:
            case BRICKTILE_GOLD_2_TOP:
            case BRICKTILE_BLACK_2_LOW:
            case BRICKTILE_BLACK_2_TOP:
                brickTile = BRICKTILE_BROWN_2;
                break;
            case BRICKTILE_BROWN_3:
            case BRICKTILE_RED_3_LOW:
            case BRICKTILE_RED_3_MID:
            case BRICKTILE_RED_3_TOP:
            case BRICKTILE_BLUE_3_LOW:
            case BRICKTILE_BLUE_3_MID:
            case BRICKTILE_BLUE_3_TOP:
            case BRICKTILE_GOLD_3_LOW:
            case BRICKTILE_GOLD_3_MID:
            case BRICKTILE_GOLD_3_TOP:
            case BRICKTILE_BLACK_3_LOW:
            case BRICKTILE_BLACK_3_MID:
            case BRICKTILE_BLACK_3_TOP:
                brickTile = BRICKTILE_BROWN_3;
                break;
        }
    }

    CPlane* plane = g_pGruntzMgr->World()->GetLevel()->m_mainPlane;
    if (plane->GetValue(m_tileX, m_tileY) == IDX(brickTile)) {
        return false;
    }
    g_pGruntzMgr->ChangeTile(m_tileX, m_tileY, IDX(brickTile));
    return true;
}

RVA(0x00112ee0, 0x42b)
b32 CBrickzLogic::Destroy(CGrunt* grunt) {
    BrickTileId newTile = m_brickTile;
    BrickTileId brokenBrick = BRICKTILE_NONE;
    switch (m_brickTile) {
        case BRICKTILE_RED_1:
            brokenBrick = BRICKTILE_RED_1;
            newTile = BRICKTILE_PAD;
            break;
        case BRICKTILE_BLUE_1:
            brokenBrick = BRICKTILE_BLUE_1;
            newTile = BRICKTILE_PAD;
            break;
        case BRICKTILE_GOLD_1:
            brokenBrick = BRICKTILE_GOLD_1;
            if (grunt != NULL) {
                break;
            }
            newTile = BRICKTILE_PAD;
            break;
        case BRICKTILE_BLACK_1:
            brokenBrick = BRICKTILE_BLACK_1;
            // fall through
        case BRICKTILE_BROWN_1:
            newTile = BRICKTILE_PAD;
            break;
        case BRICKTILE_RED_2_TOP:
            brokenBrick = BRICKTILE_RED_1;
            newTile = BRICKTILE_BROWN_1;
            break;
        case BRICKTILE_BLUE_2_TOP:
            brokenBrick = BRICKTILE_BLUE_1;
            newTile = BRICKTILE_BROWN_1;
            break;
        case BRICKTILE_GOLD_2_TOP:
            brokenBrick = BRICKTILE_GOLD_1;
            if (grunt != NULL) {
                break;
            }
            newTile = BRICKTILE_BROWN_1;
            break;
        case BRICKTILE_BLACK_2_TOP:
            brokenBrick = BRICKTILE_BLACK_1;
            // fall through
        case BRICKTILE_BROWN_2:
            newTile = BRICKTILE_BROWN_1;
            break;
        case BRICKTILE_RED_2_LOW:
            newTile = BRICKTILE_RED_1;
            break;
        case BRICKTILE_BLUE_2_LOW:
            newTile = BRICKTILE_BLUE_1;
            break;
        case BRICKTILE_GOLD_2_LOW:
            newTile = BRICKTILE_GOLD_1;
            break;
        case BRICKTILE_BLACK_2_LOW:
            newTile = BRICKTILE_BLACK_1;
            break;
        case BRICKTILE_RED_3_TOP:
            brokenBrick = BRICKTILE_RED_1;
            newTile = BRICKTILE_BROWN_2;
            break;
        case BRICKTILE_BLUE_3_TOP:
            brokenBrick = BRICKTILE_BLUE_1;
            newTile = BRICKTILE_BROWN_2;
            break;
        case BRICKTILE_GOLD_3_TOP:
            brokenBrick = BRICKTILE_GOLD_1;
            if (grunt != NULL) {
                break;
            }
            newTile = BRICKTILE_BROWN_2;
            break;
        case BRICKTILE_BLACK_3_TOP:
            brokenBrick = BRICKTILE_BLACK_1;
            // fall through
        case BRICKTILE_BROWN_3:
            newTile = BRICKTILE_BROWN_2;
            break;
        case BRICKTILE_RED_3_LOW:
            newTile = BRICKTILE_RED_2_LOW;
            break;
        case BRICKTILE_RED_3_MID:
            newTile = BRICKTILE_RED_2_TOP;
            break;
        case BRICKTILE_BLUE_3_LOW:
            newTile = BRICKTILE_BLUE_2_LOW;
            break;
        case BRICKTILE_BLUE_3_MID:
            newTile = BRICKTILE_BLUE_2_TOP;
            break;
        case BRICKTILE_GOLD_3_LOW:
            newTile = BRICKTILE_GOLD_2_LOW;
            break;
        case BRICKTILE_GOLD_3_MID:
            newTile = BRICKTILE_GOLD_2_TOP;
            break;
        case BRICKTILE_BLACK_3_LOW:
            newTile = BRICKTILE_BLACK_2_LOW;
            break;
        case BRICKTILE_BLACK_3_MID:
            newTile = BRICKTILE_BLACK_2_TOP;
            break;
    }

    if (brokenBrick != BRICKTILE_NONE && grunt != NULL) {
        if (brokenBrick == BRICKTILE_RED_1) {
            grunt->GiveItem(PICKUP_NONE, true, 0, false);
            grunt->SetBusy(false);
        } else if (brokenBrick == BRICKTILE_BLUE_1) {
            g_pGruntzMgr->GetGruntMgr()->AffectGruntzInRadius(
                (m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                1,
                GRUNT_AREA_EFFECT_TELEPORT,
                IDX(PLAYER_SLOT_NONE)
            );
        } else if (brokenBrick == BRICKTILE_GOLD_1) {
            g_pGruntzMgr->PlaySoundAtTile("GRUNTZ_NORMALGRUNT_IMPACTMM3", m_tileX, m_tileY);
            RevealToPlayer(grunt->GetPlayerIndex());
            SetTile(m_brickTile);
            return false;
        } else if (brokenBrick == BRICKTILE_BLACK_1) {
            g_pGruntzMgr->GetGruntMgr()->MakeExplosion(
                (m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                IDX(PLAYER_SLOT_NONE),
                2
            );
        }
    }

    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
    if (::PtInRect(g_pGruntzMgr->GetViewBounds(), px, py)) {
        CSprite* spr = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            px,
            py,
            SORTKEY_ACTOR_BEHIND,
            "Particlez",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (spr != NULL) {
            spr->SetAnimationByName("GAME_BRICKBREAK", false);

            switch (brokenBrick) {
                case BRICKTILE_RED_1:
                    spr->SetImageSetByName("GAME_REDBRICKBREAK");
                    break;
                case BRICKTILE_BLUE_1:
                    spr->SetImageSetByName("GAME_BLUEBRICKBREAK");
                    break;
                case BRICKTILE_GOLD_1:
                    spr->SetImageSetByName("GAME_GOLDBRICKBREAK");
                    break;
                case BRICKTILE_BLACK_1:
                    spr->SetImageSetByName("GAME_BLACKBRICKBREAK");
                    break;
                default:
                    spr->SetImageSetByName("GAME_BRICKBREAK");
                    if (spr->GetFrameImage() == NULL) {
                        spr->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    }
                    break;
            }
        }
    }

    if (newTile != m_brickTile) {
        SetTile(newTile);
    }
    return newTile == BRICKTILE_PAD;
}

RVA(0x00113420, 0x358)
b32 CBrickzLogic::AddBrick(i32 brick, i32 playerSlot) {
    if (brick == PICKUP_BROWNBRICK) {
        switch (m_brickTile) {
            case BRICKTILE_BROWN_1:
                m_brickTile = BRICKTILE_BROWN_2;
                break;
            case BRICKTILE_RED_1:
                m_brickTile = BRICKTILE_RED_2_LOW;
                break;
            case BRICKTILE_BLUE_1:
                m_brickTile = BRICKTILE_BLUE_2_LOW;
                break;
            case BRICKTILE_GOLD_1:
                m_brickTile = BRICKTILE_GOLD_2_LOW;
                break;
            case BRICKTILE_BLACK_1:
                m_brickTile = BRICKTILE_BLACK_2_LOW;
                break;
            case BRICKTILE_BROWN_2:
                m_brickTile = BRICKTILE_BROWN_3;
                break;
            case BRICKTILE_RED_2_LOW:
                m_brickTile = BRICKTILE_RED_3_LOW;
                break;
            case BRICKTILE_RED_2_TOP:
                m_brickTile = BRICKTILE_RED_3_MID;
                break;
            case BRICKTILE_BLUE_2_LOW:
                m_brickTile = BRICKTILE_BLUE_3_LOW;
                break;
            case BRICKTILE_BLUE_2_TOP:
                m_brickTile = BRICKTILE_BLUE_3_MID;
                break;
            case BRICKTILE_GOLD_2_LOW:
                m_brickTile = BRICKTILE_GOLD_3_LOW;
                break;
            case BRICKTILE_GOLD_2_TOP:
                m_brickTile = BRICKTILE_GOLD_3_MID;
                break;
            case BRICKTILE_BLACK_2_LOW:
                m_brickTile = BRICKTILE_BLACK_3_LOW;
                break;
            case BRICKTILE_BLACK_2_TOP:
                m_brickTile = BRICKTILE_BLACK_3_MID;
                break;
            default:
                return false;
        }
    } else if (brick == PICKUP_REDBRICK) {
        switch (m_brickTile) {
            case BRICKTILE_BROWN_1:
            case BRICKTILE_RED_1:
            case BRICKTILE_BLUE_1:
            case BRICKTILE_GOLD_1:
            case BRICKTILE_BLACK_1:
                m_brickTile = BRICKTILE_RED_2_TOP;
                break;
            case BRICKTILE_BROWN_2:
            case BRICKTILE_RED_2_LOW:
            case BRICKTILE_RED_2_TOP:
            case BRICKTILE_BLUE_2_LOW:
            case BRICKTILE_BLUE_2_TOP:
            case BRICKTILE_GOLD_2_LOW:
            case BRICKTILE_GOLD_2_TOP:
            case BRICKTILE_BLACK_2_LOW:
            case BRICKTILE_BLACK_2_TOP:
                m_brickTile = BRICKTILE_RED_3_TOP;
                break;
            default:
                return false;
        }
    } else if (brick == PICKUP_BLUEBRICK) {
        switch (m_brickTile) {
            case BRICKTILE_BROWN_1:
            case BRICKTILE_RED_1:
            case BRICKTILE_BLUE_1:
            case BRICKTILE_GOLD_1:
            case BRICKTILE_BLACK_1:
                m_brickTile = BRICKTILE_BLUE_2_TOP;
                break;
            case BRICKTILE_BROWN_2:
            case BRICKTILE_RED_2_LOW:
            case BRICKTILE_RED_2_TOP:
            case BRICKTILE_BLUE_2_LOW:
            case BRICKTILE_BLUE_2_TOP:
            case BRICKTILE_GOLD_2_LOW:
            case BRICKTILE_GOLD_2_TOP:
            case BRICKTILE_BLACK_2_LOW:
            case BRICKTILE_BLACK_2_TOP:
                m_brickTile = BRICKTILE_BLUE_3_TOP;
                break;
            default:
                return false;
        }
    } else if (brick == PICKUP_BLACKBRICK) {
        switch (m_brickTile) {
            case BRICKTILE_BROWN_1:
            case BRICKTILE_RED_1:
            case BRICKTILE_BLUE_1:
            case BRICKTILE_GOLD_1:
            case BRICKTILE_BLACK_1:
                m_brickTile = BRICKTILE_BLACK_2_TOP;
                break;
            case BRICKTILE_BROWN_2:
            case BRICKTILE_RED_2_LOW:
            case BRICKTILE_RED_2_TOP:
            case BRICKTILE_BLUE_2_LOW:
            case BRICKTILE_BLUE_2_TOP:
            case BRICKTILE_GOLD_2_LOW:
            case BRICKTILE_GOLD_2_TOP:
            case BRICKTILE_BLACK_2_LOW:
            case BRICKTILE_BLACK_2_TOP:
                m_brickTile = BRICKTILE_BLACK_3_TOP;
                break;
            default:
                return false;
        }
    } else if (brick == PICKUP_GOLDBRICK) {
        switch (m_brickTile) {
            case BRICKTILE_BROWN_1:
            case BRICKTILE_RED_1:
            case BRICKTILE_BLUE_1:
            case BRICKTILE_GOLD_1:
            case BRICKTILE_BLACK_1:
                m_brickTile = BRICKTILE_GOLD_2_TOP;
                break;
            case BRICKTILE_BROWN_2:
            case BRICKTILE_RED_2_LOW:
            case BRICKTILE_RED_2_TOP:
            case BRICKTILE_BLUE_2_LOW:
            case BRICKTILE_BLUE_2_TOP:
            case BRICKTILE_GOLD_2_LOW:
            case BRICKTILE_GOLD_2_TOP:
            case BRICKTILE_BLACK_2_LOW:
            case BRICKTILE_BLACK_2_TOP:
                m_brickTile = BRICKTILE_GOLD_3_TOP;
                break;
            default:
                return false;
        }
    }

    memset(m_revealedToPlayer, 0, sizeof(m_revealedToPlayer));
    if (playerSlot == PLAYER_SLOT_ALL) {
        for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
            m_revealedToPlayer[player] = true;
        }
    } else {
        m_revealedToPlayer[IDX(playerSlot)] = true;
    }
    SetTile(m_brickTile);
    return true;
}

RVA(0x00113860, 0x3b)
b32 CTileTriggerSwitchLogic::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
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
            break;
    }
    return true;
}

RVA(0x001138b0, 0xb4)
b32 CTileTriggerSwitchLogic::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    ar->Write(&m_tile.x, sizeof(m_tile.x));
    ar->Write(&m_tile.y, sizeof(m_tile.y));
    ar->Write(&m_cellKey, sizeof(m_cellKey));
    ar->Write(&m_active, sizeof(m_active));
    ar->Write(&m_damageParam, sizeof(m_damageParam));
    ar->Write(&m_unusedZero, sizeof(m_unusedZero));
    ar->Write(&m_initialized, sizeof(m_initialized));
    ar->Write(&m_requiredPickupType, sizeof(m_requiredPickupType));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        ar->Write(&m_linkedSwitchKeys[i], sizeof(m_linkedSwitchKeys[i]));
    }
    return true;
}

RVA(0x001139a0, 0xb4)
b32 CTileTriggerSwitchLogic::Load(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    s->Read(&m_tile.x, sizeof(m_tile.x));
    s->Read(&m_tile.y, sizeof(m_tile.y));
    s->Read(&m_cellKey, sizeof(m_cellKey));
    s->Read(&m_active, sizeof(m_active));
    s->Read(&m_damageParam, sizeof(m_damageParam));
    s->Read(&m_unusedZero, sizeof(m_unusedZero));
    s->Read(&m_initialized, sizeof(m_initialized));
    s->Read(&m_requiredPickupType, sizeof(m_requiredPickupType));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        s->Read(&m_linkedSwitchKeys[i], sizeof(m_linkedSwitchKeys[i]));
    }
    return true;
}

RVA(0x00113a90, 0x3b)
b32 CTileTriggerLogic::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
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
            break;
    }
    return true;
}

RVA(0x00113ae0, 0xe8)
b32 CTileTriggerLogic::Save(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    s->Write(&m_tileX, sizeof(m_tileX));
    s->Write(&m_tileY, sizeof(m_tileY));
    s->Write(&m_cellKey, sizeof(m_cellKey));
    s->Write(&m_unusedSaved1, sizeof(m_unusedSaved1));
    s->Write(&m_unusedSaved2, sizeof(m_unusedSaved2));
    s->Write(&m_initialized, sizeof(m_initialized));
    s->Write(&m_dutyOnSpan, sizeof(m_dutyOnSpan));
    s->Write(&m_leadInSpan, sizeof(m_leadInSpan));
    s->Write(&m_dutyOffSpan, sizeof(m_dutyOffSpan));
    s->Write(&m_replacementTile, sizeof(m_replacementTile));
    s->Write(&m_dutyOn, sizeof(m_dutyOn));
    s->Write(&m_startClock, sizeof(m_startClock));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        s->Write(&m_linkKeys[i], sizeof(m_linkKeys[i]));
    }
    return true;
}

RVA(0x00113c10, 0xe8)
b32 CTileTriggerLogic::Load(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    s->Read(&m_tileX, sizeof(m_tileX));
    s->Read(&m_tileY, sizeof(m_tileY));
    s->Read(&m_cellKey, sizeof(m_cellKey));
    s->Read(&m_unusedSaved1, sizeof(m_unusedSaved1));
    s->Read(&m_unusedSaved2, sizeof(m_unusedSaved2));
    s->Read(&m_initialized, sizeof(m_initialized));
    s->Read(&m_dutyOnSpan, sizeof(m_dutyOnSpan));
    s->Read(&m_leadInSpan, sizeof(m_leadInSpan));
    s->Read(&m_dutyOffSpan, sizeof(m_dutyOffSpan));
    s->Read(&m_replacementTile, sizeof(m_replacementTile));
    s->Read(&m_dutyOn, sizeof(m_dutyOn));
    s->Read(&m_startClock, sizeof(m_startClock));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        s->Read(&m_linkKeys[i], sizeof(m_linkKeys[i]));
    }
    return true;
}

RVA(0x00113d40, 0x6f)
b32 CGiantRockLogic::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    if (!CTileTriggerLogic::Archive(ar, mode, typeId, payload)) {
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
            break;
    }
    return true;
}

RVA(0x00113dd0, 0x7b)
b32 CGiantRockLogic::Save(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    s->Write(&m_pickupType, sizeof(m_pickupType));
    s->Write(&m_textId, sizeof(m_textId));

    for (i32 r = 0; r < 3; r++) {
        for (i32 c = 0; c < 3; c++) {
            s->Write(&m_replacementTiles[r * 3 + c], sizeof(m_replacementTiles[r * 3 + c]));
        }
    }
    return true;
}

RVA(0x00113e70, 0x7b)
b32 CGiantRockLogic::Load(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    s->Read(&m_pickupType, sizeof(m_pickupType));
    s->Read(&m_textId, sizeof(m_textId));

    for (i32 r = 0; r < 3; r++) {
        for (i32 c = 0; c < 3; c++) {
            s->Read(&m_replacementTiles[r * 3 + c], sizeof(m_replacementTiles[r * 3 + c]));
        }
    }
    return true;
}

RVA(0x00113f10, 0x3b)
b32 CBrickzLogic::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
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
            break;
    }
    return true;
}

RVA(0x00113f60, 0xa2)
b32 CBrickzLogic::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    ar->Write(&m_brickTile, sizeof(m_brickTile));
    ar->Write(&m_tileX, sizeof(m_tileX));
    ar->Write(&m_tileY, sizeof(m_tileY));
    ar->Write(&m_cellKey, sizeof(m_cellKey));
    ar->Write(&m_initialized, sizeof(m_initialized));
    ar->Write(&m_revealedToPlayer[0], sizeof(m_revealedToPlayer[0]));
    ar->Write(&m_revealedToPlayer[1], sizeof(m_revealedToPlayer[1]));
    ar->Write(&m_revealedToPlayer[2], sizeof(m_revealedToPlayer[2]));
    ar->Write(&m_revealedToPlayer[3], sizeof(m_revealedToPlayer[3]));
    return true;
}

RVA(0x00114040, 0xa2)
b32 CBrickzLogic::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    ar->Read(&m_brickTile, sizeof(m_brickTile));
    ar->Read(&m_tileX, sizeof(m_tileX));
    ar->Read(&m_tileY, sizeof(m_tileY));
    ar->Read(&m_cellKey, sizeof(m_cellKey));
    ar->Read(&m_initialized, sizeof(m_initialized));
    ar->Read(&m_revealedToPlayer[0], sizeof(m_revealedToPlayer[0]));
    ar->Read(&m_revealedToPlayer[1], sizeof(m_revealedToPlayer[1]));
    ar->Read(&m_revealedToPlayer[2], sizeof(m_revealedToPlayer[2]));
    ar->Read(&m_revealedToPlayer[3], sizeof(m_revealedToPlayer[3]));
    return true;
}
