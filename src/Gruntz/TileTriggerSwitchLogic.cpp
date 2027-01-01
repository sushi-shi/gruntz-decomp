#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/TileTriggerSwitchLogic.h>

#include <DDrawMgr/DDrawChildGroup.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BridgeTileId.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerTransition.h>
#include <Gruntz/ToggleTileId.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/UserLogic.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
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
b32 CTileTriggerSwitchLogic::Setup(
    CTileTriggerContainer* owner,
    TrigLogicId typeId,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    b32 active,
    i32 damageParam,
    i32 requiredPickupType
) {
    if (m_initialized) {
        return false;
    }
    m_typeId = typeId;
    m_tileX = tileX;
    m_tileY = tileY;
    m_cellKey = cellKey;
    m_owner = owner;
    m_damageParam = damageParam;
    m_requiredPickupType = requiredPickupType;
    m_reserved1c = 0;
    m_active = active;
    m_initialized = true;
    return true;
}

RVA(0x00110570, 0xfb)
b32 CTileTriggerSwitchLogic::SwitchDown() {
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX] + 1;
    SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, tile);

    CGruntzMgr* reg = g_gameReg;
    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
    if (::PtInRect(reg->GetViewBounds(), px, py)) {
        PlayRegistryCueIfElapsed(reg->World()->SoundRegistry(), "GAME_SWITCHDOWN");
    }
    m_active = true;
    return true;
}

RVA(0x001106b0, 0xf4)
b32 CTileTriggerSwitchLogic::SwitchUp() {
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX] - 1;
    SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, tile);

    CGruntzMgr* reg = g_gameReg;
    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
    if (::PtInRect(reg->GetViewBounds(), px, py)) {
        PlayRegistryCueIfElapsed(reg->World()->SoundRegistry(), "GAME_SWITCHUP");
    }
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
void CTileTriggerLogic::PlayMovementSound(TileCollisionKind type) {
    switch (type) {
        case TILEKIND_ARROW_UP_B:
        case TILEKIND_ARROW_DOWN_B:
        case TILEKIND_ARROW_LEFT_B:
        case TILEKIND_ARROW_RIGHT_B:
            return;
        case TILEKIND_CHECKPOINTPYRAMID_DOWN:
        case TILEKIND_CHECKPOINTPYRAMID_UP:
        case TILEKIND_WHITEPYRAMID_DOWN:
        case TILEKIND_WHITEPYRAMID_UP:
        case TILEKIND_ORANGEPYRAMID_DOWN:
        case TILEKIND_ORANGEPYRAMID_UP:
        case TILEKIND_BLACKPYRAMID_DOWN:
        case TILEKIND_BLACKPYRAMID_UP:
        case TILEKIND_GREENPYRAMID_DOWN:
        case TILEKIND_GREENPYRAMID_UP:
        case TILEKIND_REDPYRAMID_DOWN:
        case TILEKIND_REDPYRAMID_UP:
        case TILEKIND_PURPLEPYRAMID_DOWN:
        case TILEKIND_PURPLEPYRAMID_UP: {
            DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(y, x, m_tileY, m_tileX)
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                SoundCueRegistry* registry = g_gameReg->World()->SoundRegistry();
                if (!registry->IsSilent()) {
                    SoundCue* cue = static_cast<SoundCue*>(registry->Lookup("GAME_PYRAMIDMOVE"));
                    if (cue != NULL) {
                        cue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
                    }
                }
            }
            return;
        }
        case TILEKIND_WATERBRIDGE_DOWN:
        case TILEKIND_WATERBRIDGE_UP: {
            DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(y, x, m_tileY, m_tileX)
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                SoundCueRegistry* registry = g_gameReg->World()->SoundRegistry();
                if (!registry->IsSilent()) {
                    SoundCue* cue =
                        static_cast<SoundCue*>(registry->Lookup("LEVEL_WATERBRIDGEMOVE"));
                    if (cue != NULL) {
                        cue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
                    }
                }
            }
            return;
        }
        case TILEKIND_TOGGLEWATERBRIDGE_DOWN:
        case TILEKIND_TOGGLEWATERBRIDGE_UP: {
            DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(y, x, m_tileY, m_tileX)
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                g_gameReg->World()->SoundRegistry()->PlayCueIfElapsed("LEVEL_WATERBRIDGEMOVE");
            }
            return;
        }
        case TILEKIND_DEATHBRIDGE_DOWN:
        case TILEKIND_DEATHBRIDGE_UP: {
            DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(y, x, m_tileY, m_tileX)
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                g_gameReg->World()->SoundRegistry()->PlayCueIfElapsed("LEVEL_DEATHBRIDGEMOVE");
            }
            return;
        }
        case TILEKIND_TOGGLEDEATHBRIDGE_DOWN:
        case TILEKIND_TOGGLEDEATHBRIDGE_UP: {
            DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(y, x, m_tileY, m_tileX)
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                g_gameReg->World()->SoundRegistry()->PlayCueIfElapsed("LEVEL_DEATHBRIDGEMOVE");
            }
            return;
        }
        case TILEKIND_CRUMBLEWATERBRIDGE:
        case TILEKIND_CRUMBLEDEATHBRIDGE: {
            DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(y, x, m_tileY, m_tileX)
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                g_gameReg->World()->SoundRegistry()->PlayCueIfElapsed("LEVEL_CRUMBLE");
            }
            return;
        }
    }
}

RVA(0x00110c10, 0xeee)
b32 CTileTriggerLogic::Tick() {
    CGameWorld* world = g_gameReg->World();
    CTileTriggerTransition* trans = NULL;

    TileCollisionKind kind = LookupTileOriginCollisionDirect(world->GetLevel(), m_tileX, m_tileY);

    {
        CPoint pt(
            (m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
            (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX
        );
        if (PtInRect(g_gameReg->GetViewBounds(), pt) && kind != TILEKIND_REDPYRAMID_UP
            && kind != TILEKIND_REDPYRAMID_DOWN) {
            CGameObject* object = world->ChildGroup()->CreateSprite(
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
        case TILEKIND_ARROW_UP_B: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(ARROWTILE_TOGGLE_DOWN));
            break;
        }
        case TILEKIND_ARROW_DOWN_B: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(ARROWTILE_TOGGLE_UP));
            break;
        }
        case TILEKIND_ARROW_LEFT_B: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(ARROWTILE_TOGGLE_RIGHT));
            break;
        }
        case TILEKIND_ARROW_RIGHT_B: {
            if (trans != NULL) {
                trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                trans = NULL;
            }
            SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(ARROWTILE_TOGGLE_LEFT));
            break;
        }

        case TILEKIND_REDPYRAMID_DOWN:
        case TILEKIND_REDPYRAMID_UP: {
            for (i32 gx = 0; gx < world->GetLevel()->m_mainPlane->GetTileColumns(); gx++) {
                for (i32 gy = 0; gy < world->GetLevel()->m_mainPlane->GetTileRows(); gy++) {
                    b32 toggled = false;
                    if (LookupTileOriginCollisionDirect(world->GetLevel(), gx, gy)
                        == TILEKIND_REDPYRAMID_UP) {
                        SetMainPlaneTile(g_gameReg, gx, gy, IDX(PYRAMIDTILE_RED_UP));
                        anim = "GAME_PYRAMIDUP";
                        toggled = true;
                    } else if (LookupTileOriginCollisionDirect(world->GetLevel(), gx, gy)
                               == TILEKIND_REDPYRAMID_DOWN) {
                        SetMainPlaneTile(g_gameReg, gx, gy, IDX(PYRAMIDTILE_RED_DOWN));
                        anim = "GAME_PYRAMIDDOWN";
                        toggled = true;
                    }
                    if (toggled != false) {
                        CPoint pt(
                            (gx << TILE_SHIFT_PX) + TILE_HALF_PX,
                            (gy << TILE_SHIFT_PX) + TILE_HALF_PX
                        );
                        if (PtInRect(g_gameReg->GetViewBounds(), pt)) {
                            CGameObject* object = world->ChildGroup()->CreateSprite(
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
            PlayMovementSound(kind);
            return false;
        }

        default:
            return false;

        case TILEKIND_GREENPYRAMID_DOWN:
        case TILEKIND_GREENPYRAMID_UP: {
            imageSet = "GAME_GREENPYRAMIDZ";
            if (kind == TILEKIND_GREENPYRAMID_UP) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (LookupTileOriginCollisionDirect(world->GetLevel(), m_tileX, m_tileY)
                == TILEKIND_GREENPYRAMID_UP) {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(PYRAMIDTILE_GREEN_UP));
            } else {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(PYRAMIDTILE_GREEN_DOWN));
            }
            break;
        }
        case TILEKIND_PURPLEPYRAMID_DOWN:
        case TILEKIND_PURPLEPYRAMID_UP: {
            imageSet = "GAME_PURPLEPYRAMIDZ";
            if (kind == TILEKIND_PURPLEPYRAMID_UP) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (LookupTileOriginCollisionDirect(world->GetLevel(), m_tileX, m_tileY)
                == TILEKIND_PURPLEPYRAMID_UP) {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(PYRAMIDTILE_PURPLE_UP));
            } else {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(PYRAMIDTILE_PURPLE_DOWN));
            }
            break;
        }
        case TILEKIND_ORANGEPYRAMID_DOWN:
        case TILEKIND_ORANGEPYRAMID_UP: {
            imageSet = "GAME_ORANGEPYRAMIDZ";
            if (kind == TILEKIND_ORANGEPYRAMID_UP) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            if (LookupTileOriginCollisionDirect(world->GetLevel(), m_tileX, m_tileY)
                == TILEKIND_ORANGEPYRAMID_UP) {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(PYRAMIDTILE_ORANGE_UP));
            } else {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(PYRAMIDTILE_ORANGE_DOWN));
            }
            break;
        }
        case TILEKIND_BLACKPYRAMID_DOWN:
        case TILEKIND_BLACKPYRAMID_UP: {
            imageSet = "GAME_BLACKPYRAMIDZ";
            if (kind == TILEKIND_BLACKPYRAMID_UP) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            TileCollisionKind now =
                LookupTileOriginCollisionDirect(world->GetLevel(), m_tileX, m_tileY);
            i32 ty = m_tileY;
            i32 tx = m_tileX;
            CGruntzMgr* reg = g_gameReg;
            if (now == TILEKIND_BLACKPYRAMID_UP) {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(PYRAMIDTILE_BLACK_UP));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(PYRAMIDTILE_BLACK_UP));
            } else {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(PYRAMIDTILE_BLACK_DOWN));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(PYRAMIDTILE_BLACK_DOWN));
            }
            break;
        }
        case TILEKIND_WHITEPYRAMID_DOWN:
        case TILEKIND_WHITEPYRAMID_UP: {
            imageSet = "GAME_WHITEPYRAMIDZ";
            if (kind == TILEKIND_WHITEPYRAMID_UP) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            TileCollisionKind now = LookupTileOriginCollision(world->GetLevel(), m_tileX, m_tileY);
            i32 ty = m_tileY;
            i32 tx = m_tileX;
            CGruntzMgr* reg = g_gameReg;
            if (now == TILEKIND_WHITEPYRAMID_UP) {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(PYRAMIDTILE_WHITE_UP));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(PYRAMIDTILE_WHITE_UP));
            } else {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(PYRAMIDTILE_WHITE_DOWN));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(PYRAMIDTILE_WHITE_DOWN));
            }
            break;
        }
        case TILEKIND_CHECKPOINTPYRAMID_DOWN:
        case TILEKIND_CHECKPOINTPYRAMID_UP: {
            imageSet = "GAME_CHECKPOINTPYRAMIDZ";
            if (kind == TILEKIND_CHECKPOINTPYRAMID_UP) {
                anim = "GAME_PYRAMIDUP";
            } else {
                anim = "GAME_PYRAMIDDOWN";
            }
            TileCollisionKind now = LookupTileOriginCollision(world->GetLevel(), m_tileX, m_tileY);
            i32 ty = m_tileY;
            i32 tx = m_tileX;
            CGruntzMgr* reg = g_gameReg;
            if (now == TILEKIND_CHECKPOINTPYRAMID_UP) {
                reg->m_world->GetLevel()
                    ->m_mainPlane->SetCell(tx, ty, IDX(PYRAMIDTILE_CHECKPOINT_UP));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(PYRAMIDTILE_CHECKPOINT_UP));
            } else {
                reg->m_world->GetLevel()
                    ->m_mainPlane->SetCell(tx, ty, IDX(PYRAMIDTILE_CHECKPOINT_DOWN));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(PYRAMIDTILE_CHECKPOINT_DOWN));
            }
            break;
        }
        case TILEKIND_WATERBRIDGE_DOWN:
        case TILEKIND_WATERBRIDGE_UP: {
            imageSet = "LEVEL_WATERBRIDGE";
            if (kind == TILEKIND_WATERBRIDGE_UP) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            TileCollisionKind now = LookupTileOriginCollision(world->GetLevel(), m_tileX, m_tileY);
            i32 ty = m_tileY;
            i32 tx = m_tileX;
            CGruntzMgr* reg = g_gameReg;
            if (now == TILEKIND_WATERBRIDGE_UP) {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(BRIDGETILE_WATER_UP));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(BRIDGETILE_WATER_UP));
            } else {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(BRIDGETILE_WATER_DOWN));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(BRIDGETILE_WATER_DOWN));
            }
            break;
        }
        case TILEKIND_DEATHBRIDGE_DOWN:
        case TILEKIND_DEATHBRIDGE_UP: {
            imageSet = "LEVEL_DEATHBRIDGE";
            if (kind == TILEKIND_DEATHBRIDGE_UP) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            TileCollisionKind now = LookupTileOriginCollision(world->GetLevel(), m_tileX, m_tileY);
            i32 ty = m_tileY;
            i32 tx = m_tileX;
            CGruntzMgr* reg = g_gameReg;
            if (now == TILEKIND_DEATHBRIDGE_UP) {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(BRIDGETILE_DEATH_UP));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(BRIDGETILE_DEATH_UP));
            } else {
                reg->m_world->GetLevel()->m_mainPlane->SetCell(tx, ty, IDX(BRIDGETILE_DEATH_DOWN));
                reg->GetTileGrid()->ComputeCellFlags(tx, ty, IDX(BRIDGETILE_DEATH_DOWN));
            }
            break;
        }

        case TILEKIND_TOGGLEWATERBRIDGE_DOWN:
        case TILEKIND_TOGGLEWATERBRIDGE_UP: {
            imageSet = "LEVEL_TOGGLEWATERBRIDGE";
            if (kind == TILEKIND_TOGGLEWATERBRIDGE_UP) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_TOGGLEWATERBRIDGE_UP) {
                g_gameReg->SetTileHandle(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_WATER_UP));
            } else {
                g_gameReg->SetTileHandle(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_WATER_DOWN));
            }
            break;
        }
        case TILEKIND_TOGGLEDEATHBRIDGE_DOWN:
        case TILEKIND_TOGGLEDEATHBRIDGE_UP: {
            imageSet = "LEVEL_TOGGLEDEATHBRIDGE";
            if (kind == TILEKIND_TOGGLEDEATHBRIDGE_UP) {
                anim = "LEVEL_BRIDGEUP";
            } else {
                anim = "LEVEL_BRIDGEDOWN";
            }
            if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_TOGGLEDEATHBRIDGE_UP) {
                g_gameReg->SetTileHandle(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_DEATH_UP));
            } else {
                g_gameReg->SetTileHandle(m_tileX, m_tileY, IDX(BRIDGETILE_TOGGLE_DEATH_DOWN));
            }
            break;
        }

        case TILEKIND_CRUMBLEWATERBRIDGE: {
            imageSet = "LEVEL_CRUMBLEWATERBRIDGE";
            anim = "LEVEL_CRUMBLEBRIDGE";
            g_gameReg->SetTileHandle(m_tileX, m_tileY, m_tileToken);
            break;
        }
        case TILEKIND_CRUMBLEDEATHBRIDGE: {
            imageSet = "LEVEL_CRUMBLEDEATHBRIDGE";
            anim = "LEVEL_CRUMBLEBRIDGE";
            g_gameReg->SetTileHandle(m_tileX, m_tileY, m_tileToken);
            break;
        }
    }

    if (trans != NULL) {
        if (!trans->Init(imageSet, anim)) {
            trans->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }
    PlayMovementSound(kind);
    return true;
}

RVA(0x00111ec0, 0x37)
void CGruntzMgr::SetTileHandle(i32 x, i32 y, i32 tileHandle) {
    SetMainPlaneTile(this, x, y, tileHandle);
}

RVA(0x00111f10, 0x12)
CTileMultiTriggerSwitchLogic::CTileMultiTriggerSwitchLogic() {}

RVA(0x00111f40, 0xc4)
b32 CTileTriggerSwitchLogic::AreMultiSwitchLinksActive() {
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
        g_gameReg->ReportError(IDX(TRIGERR_LINK_BROKEN), IDX(TRIGSITE_MULTI_NO_TRIGGER));
        return false;
    }

    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        i32 key = trigger->GetLinkKeys()[i];
        if (key == 0) {
            return true;
        }
        CTileTriggerSwitchLogic* other = m_owner->FindSwitchLogic(key, TRIGID_MULTI_SWITCH_3);
        if (other == NULL) {
            g_gameReg->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_MULTI_KEY_MISS));
            return false;
        }
        if (other->m_active == false) {
            return false;
        }
    }
    return false;
}

RVA(0x00112050, 0x12)
CTileExclusiveTriggerSwitchLogic::CTileExclusiveTriggerSwitchLogic() {}

RVA(0x00112080, 0x138)
b32 CTileExclusiveTriggerSwitchLogic::SwitchDown() {
    b32 done = false;
    i32 toggledCount = 0;
    CTileTriggerSwitchLogic::SwitchDown();
    i32 i = 0;
    while (done == false && i < TILE_TRIGGER_SWITCH_MAX) {
        CTileTriggerSwitchLogic* other =
            m_owner->FindSwitchLogic(m_linkedSwitchKeys[i], TRIGID_EXCLUSIVE_SWITCH_4);
        if (other == NULL) {
            g_gameReg->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_EXCLUSIVE_KEY_MISS));
            return false;
        }
        if (other->GetCellKey() != m_cellKey && other->m_active != false) {
            other->SwitchUp();
            b32 found = false;
            POSITION pos = m_owner->GetIdleHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* trigger = m_owner->GetNextIdleLogic(pos);
                if (trigger != NULL && trigger->HasLinkKey(other->GetCellKey())) {
                    trigger->Tick();
                    toggledCount++;
                    found = true;
                }
            }
            if (found == false) {
                g_gameReg->ReportError(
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
b32 CGiantRockLogic::BreakRock() {
    CGameWorld* world = g_gameReg->World();

    b32 visible = false;
    CPoint pt((m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX, (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX);
    if (PtInRect(g_gameReg->GetViewBounds(), pt)) {
        visible = true;
    }

    for (i32 row = 0; row <= 2; row++) {
        for (i32 col = 0; col <= 2; col++) {
            i32 tile = m_replacementTiles[row * 3 + col];
            SetMainPlaneTile(g_gameReg, col + m_tileX - 1, row + m_tileY - 1, tile);
            i32 x = ((col + m_tileX) << TILE_SHIFT_PX) - TILE_HALF_PX;
            i32 y = ((row + m_tileY) << TILE_SHIFT_PX) - TILE_HALF_PX;
            if (visible) {
                CreateParticlez(world->ChildGroup(), x, y, "LEVEL_ROCKBREAK", "LEVEL_ROCKBREAK");
            }
        }
    }

    DECLARE_TILE_CENTER_PIXEL_PAIR(x, y, m_tileX, m_tileY)
    g_gameReg->GetTriggerMgr()
        ->SpawnPickup(m_pickupType, x, y, static_cast<i32>(m_dutyOffSpan), 1, 0);

    if (m_textId != 0) {
        CGameObject* text = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            x,
            y,
            SORTKEY_INGAME_INFO,
            "InGameText",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (text == NULL) {
            return false;
        }
        text->SetSmarts(m_textId);
    }

    DECLARE_TILE_CENTER_PIXEL_PAIR_Y_FIRST(cueY, cueX, m_tileY, m_tileX)
    if (::PtInRect(g_gameReg->GetViewBounds(), cueX, cueY)) {
        PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), "LEVEL_ROCKBREAK");
    }
    return false;
}

RVA(0x00112590, 0x166)
b32 CCoveredPowerupLogic::UncoverPickup(TileCollisionKind tileKind) {
    if (m_tileToken != 0) {
        SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, m_tileToken);
    } else {
        switch (tileKind) {
            case TILEKIND_COVERED_POWERUP: {
                CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
                i32 tile = plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX] + 1;
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, tile);
                break;
            }
            case TILEKIND_GAUNTLET_ROCK_B: {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(ROCKTILE_B_BROKEN));
                break;
            }
            case TILEKIND_GAUNTLET_ROCK_A: {
                SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(ROCKTILE_A_BROKEN));
                break;
            }
            default:
                break;
        }
    }
    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
    g_gameReg->GetTriggerMgr()
        ->SpawnPickup(GetPickupType(), px, py, GetPickupFaceDirection(), 1, 0);
    if (GetTextId() != 0) {
        CGameObject* rec = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            px,
            py,
            SORTKEY_INGAME_INFO,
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
b32 CTileSecretTriggerSwitchLogic::SwitchDown() {
    return CTileTriggerSwitchLogic::SwitchDown() != false;
}

RVA(0x00112840, 0xc)
b32 CTileTimeTriggerSwitchLogic::SwitchDown() {
    return CTileTriggerSwitchLogic::SwitchDown() != false;
}

RVA(0x00112860, 0xc)
b32 CTileTimeTriggerSwitchLogic::SwitchUp() {
    return CTileTriggerSwitchLogic::SwitchUp() != false;
}

RVA(0x00112880, 0x12)
b32 CTileTriggerLogic::StartTimedSequence() {
    m_startClock = g_frameTime;
    return m_owner->ActivateTimedLogic(this);
}

RVA(0x001128b0, 0x88)
b32 CTileSecretTriggerLogic::Tick() {
    i32 oldTile = m_tileToken;
    if (oldTile == 0) {
        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), IDX(TRIGSITE_SECRET_NO_TILE));
        return false;
    }
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX];
    SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, oldTile);
    m_tileToken = tile;
    return true;
}

RVA(0x00112970, 0xad)
i32 CTileTriggerLogic::UpdateTimedSequence(i32 unusedFrameDelta) {
    u32 elapsed = g_frameTime - m_startClock;
    if (elapsed > m_leadInSpan) {
        elapsed -= m_leadInSpan;
        if (elapsed > m_dutyOnSpan + m_dutyOffSpan) {
            if (m_typeTag == TRIGID_TILE_TRIGGER_24) {
                Tick();
                return TIMED_SEQUENCE_DONE;
            }
            if (m_typeTag != TRIGID_TIME_TRIGGER_23) {
                if (m_dutyOn == true) {
                    Tick();
                }
                return TIMED_SEQUENCE_IDLE;
            }
        }
        if (elapsed % (m_dutyOnSpan + m_dutyOffSpan) < m_dutyOnSpan) {
            if (m_dutyOn == false) {
                Tick();
                m_dutyOn = true;
                if (m_typeTag == TRIGID_TILE_TRIGGER_24) {
                    return TIMED_SEQUENCE_DONE;
                }
            }
        } else if (m_dutyOn == true) {
            Tick();
            m_dutyOn = false;
            if (m_typeTag != TRIGID_TIME_TRIGGER_23) {
                return TIMED_SEQUENCE_IDLE;
            }
        }
    }
    return TIMED_SEQUENCE_RUNNING;
}

RVA(0x00112a50, 0xdd)
b32 CCheckpointTriggerSwitchLogic::BuildSmall(
    CTileTriggerContainer* owner,
    TrigLogicId typeId,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    const RECT* rect,
    b32 active,
    i32 damageParam,
    i32 requiredPickupType
) {
    if (CTileTriggerSwitchLogic::BuildSmall(
            owner,
            typeId,
            tileX,
            tileY,
            cellKey,
            rect,
            active,
            damageParam,
            requiredPickupType
        )
        == false) {
        return false;
    }
    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, tileX, tileY)
    if (requiredPickupType != IDX(PICKUP_NONE)) {
        CWwdSpriteObject* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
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
b32 CCheckpointTriggerSwitchLogic::SwitchDown() {
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX] + 1;
    SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, tile);
    m_active = true;
    return true;
}

RVA(0x00112bf0, 0x5e)
b32 CCheckpointTriggerSwitchLogic::SwitchUp() {
    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    i32 tile = plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX] - 1;
    SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, tile);
    m_active = false;
    return true;
}

RVA(0x00112c70, 0xc4)
b32 CTileTriggerSwitchLogic::AreCheckpointSwitchLinksActive() {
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
        g_gameReg->ReportError(IDX(TRIGERR_LINK_BROKEN), IDX(TRIGSITE_CHECKPOINT_NO_TRIGGER));
        return false;
    }

    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        i32 key = trigger->GetLinkKeys()[i];
        if (key == 0) {
            return true;
        }
        CTileTriggerSwitchLogic* other = m_owner->FindSwitchLogic(key, TRIGID_CHECKPOINT_SWITCH_8);
        if (other == NULL) {
            g_gameReg->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_CHECKPOINT_KEY_MISS));
            return false;
        }
        if (other->m_active == false) {
            return false;
        }
    }
    return false;
}

RVA(0x00112d80, 0xa)
CBrickStack::CBrickStack() {
    m_initialized = false;
}

RVA(0x00112da0, 0x100)
b32 CBrickStack::SetBrickTile(BrickTileId brickTile) {
    m_brickTile = brickTile;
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

    CLevelPlane* plane = g_gameReg->World()->GetLevel()->m_mainPlane;
    if (plane->m_tileHandles[plane->m_tileRowOffsets[m_tileY] + m_tileX] == IDX(brickTile)) {
        return false;
    }
    SetMainPlaneTile(g_gameReg, m_tileX, m_tileY, IDX(brickTile));
    return true;
}

RVA(0x00112ee0, 0x42b)
b32 CBrickStack::BreakTopBrick(CGrunt* grunt) {
    BrickTileId newTile = m_brickTile;
    BrickTileId brokenBrick = static_cast<BrickTileId>(0);
    switch (m_brickTile) {
        case BRICKTILE_RED_1:
            brokenBrick = BRICKTILE_RED_1;
            newTile = BRICKTILE_CLEARED;
            break;
        case BRICKTILE_BLUE_1:
            brokenBrick = BRICKTILE_BLUE_1;
            newTile = BRICKTILE_CLEARED;
            break;
        case BRICKTILE_GOLD_1:
            brokenBrick = BRICKTILE_GOLD_1;
            if (grunt != NULL) {
                break;
            }
            newTile = BRICKTILE_CLEARED;
            break;
        case BRICKTILE_BLACK_1:
            brokenBrick = BRICKTILE_BLACK_1;
            // fall through
        case BRICKTILE_BROWN_1:
            newTile = BRICKTILE_CLEARED;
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

    if (IDX(brokenBrick) != 0 && grunt != NULL) {
        if (brokenBrick == BRICKTILE_RED_1) {
            grunt->ApplyPickup(PICKUP_NONE, 1, 0, 0);
            grunt->SetBusy(false);
        } else if (brokenBrick == BRICKTILE_BLUE_1) {
            g_gameReg->GetTriggerMgr()->ApplyGruntAreaEffect(
                (m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                1,
                GRUNT_AREA_EFFECT_TELEPORT,
                -1
            );
        } else if (brokenBrick == BRICKTILE_GOLD_1) {
            CGruntzMgr* reg = g_gameReg;
            DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
            if (::PtInRect(reg->GetViewBounds(), px, py)
                && reg->World()->SoundRegistry()->IsSilent() == false) {
                SoundCue* cue = static_cast<SoundCue*>(
                    reg->World()->SoundRegistry()->Lookup("GRUNTZ_NORMALGRUNT_IMPACTMM3")
                );
                if (cue != NULL) {
                    cue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
                }
            }
            i32 slot = grunt->GetPlayerIndex();
            if (slot == IDX(PLAYER_SLOT_ALL)) {
                for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
                    m_revealedToPlayer[player] = true;
                }
            } else {
                m_revealedToPlayer[slot] = true;
            }
            SetBrickTile(m_brickTile);
            return false;
        } else if (brokenBrick == BRICKTILE_BLACK_1) {
            g_gameReg->GetTriggerMgr()->SpawnExplosion(
                (m_tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (m_tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                -1,
                2
            );
        }
    }

    DECLARE_TILE_CENTER_PIXEL_PAIR(px, py, m_tileX, m_tileY)
    if (::PtInRect(g_gameReg->GetViewBounds(), px, py)) {
        CWwdSpriteObject* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            px,
            py,
            SORTKEY_ACTOR_BEHIND,
            "Particlez",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (spr != NULL) {
            spr->SetAnimationByName("GAME_BRICKBREAK", 0);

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
        SetBrickTile(newTile);
    }
    return newTile == BRICKTILE_CLEARED;
}

RVA(0x00113420, 0x358)
b32 CBrickStack::AddTopBrick(PickupType brick, PlayerSlot playerSlot) {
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
    SetBrickTile(m_brickTile);
    return true;
}

RVA(0x00113860, 0x3b)
b32 CTileTriggerSwitchLogic::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!SaveState(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!LoadState(ar)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x001138b0, 0xb4)
b32 CTileTriggerSwitchLogic::SaveState(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    ar->Write(&m_tileX, sizeof(m_tileX));
    ar->Write(&m_tileY, sizeof(m_tileY));
    ar->Write(&m_cellKey, sizeof(m_cellKey));
    ar->Write(&m_active, sizeof(m_active));
    ar->Write(&m_damageParam, sizeof(m_damageParam));
    ar->Write(&m_reserved1c, sizeof(m_reserved1c));
    ar->Write(&m_initialized, sizeof(m_initialized));
    ar->Write(&m_requiredPickupType, sizeof(m_requiredPickupType));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        ar->Write(&m_linkedSwitchKeys[i], sizeof(m_linkedSwitchKeys[i]));
    }
    return true;
}

RVA(0x001139a0, 0xb4)
b32 CTileTriggerSwitchLogic::LoadState(CFileMemBase* s) {
    if (s == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    s->Read(&m_tileX, sizeof(m_tileX));
    s->Read(&m_tileY, sizeof(m_tileY));
    s->Read(&m_cellKey, sizeof(m_cellKey));
    s->Read(&m_active, sizeof(m_active));
    s->Read(&m_damageParam, sizeof(m_damageParam));
    s->Read(&m_reserved1c, sizeof(m_reserved1c));
    s->Read(&m_initialized, sizeof(m_initialized));
    s->Read(&m_requiredPickupType, sizeof(m_requiredPickupType));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        s->Read(&m_linkedSwitchKeys[i], sizeof(m_linkedSwitchKeys[i]));
    }
    return true;
}

RVA(0x00113a90, 0x3b)
b32 CTileTriggerLogic::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!Serialize(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Deserialize(ar)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x00113ae0, 0xe8)
b32 CTileTriggerLogic::Serialize(CFileMemBase* s) {
    if (s == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    s->Write(&m_tileX, sizeof(m_tileX));
    s->Write(&m_tileY, sizeof(m_tileY));
    s->Write(&m_cellKey, sizeof(m_cellKey));
    s->Write(&m_reserved14, sizeof(m_reserved14));
    s->Write(&m_reserved18, sizeof(m_reserved18));
    s->Write(&m_initialized, sizeof(m_initialized));
    s->Write(&m_dutyOnSpan, sizeof(m_dutyOnSpan));
    s->Write(&m_leadInSpan, sizeof(m_leadInSpan));
    s->Write(&m_dutyOffSpan, sizeof(m_dutyOffSpan));
    s->Write(&m_tileToken, sizeof(m_tileToken));
    s->Write(&m_dutyOn, sizeof(m_dutyOn));
    s->Write(&m_startClock, sizeof(m_startClock));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        s->Write(&m_linkKeys[i], sizeof(m_linkKeys[i]));
    }
    return true;
}

RVA(0x00113c10, 0xe8)
b32 CTileTriggerLogic::Deserialize(CFileMemBase* s) {
    if (s == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    s->Read(&m_tileX, sizeof(m_tileX));
    s->Read(&m_tileY, sizeof(m_tileY));
    s->Read(&m_cellKey, sizeof(m_cellKey));
    s->Read(&m_reserved14, sizeof(m_reserved14));
    s->Read(&m_reserved18, sizeof(m_reserved18));
    s->Read(&m_initialized, sizeof(m_initialized));
    s->Read(&m_dutyOnSpan, sizeof(m_dutyOnSpan));
    s->Read(&m_leadInSpan, sizeof(m_leadInSpan));
    s->Read(&m_dutyOffSpan, sizeof(m_dutyOffSpan));
    s->Read(&m_tileToken, sizeof(m_tileToken));
    s->Read(&m_dutyOn, sizeof(m_dutyOn));
    s->Read(&m_startClock, sizeof(m_startClock));
    for (i32 i = 0; i < TILE_TRIGGER_SWITCH_MAX; i++) {
        s->Read(&m_linkKeys[i], sizeof(m_linkKeys[i]));
    }
    return true;
}

RVA(0x00113d40, 0x6f)
b32 CGiantRockLogic::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    if (!CTileTriggerLogic::SerializeDispatch(ar, mode, typeId, payload)) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!SaveRockFields(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!LoadRockFields(ar)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x00113dd0, 0x7b)
b32 CGiantRockLogic::SaveRockFields(CFileMemBase* s) {
    if (s == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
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
b32 CGiantRockLogic::LoadRockFields(CFileMemBase* s) {
    if (s == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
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
b32 CBrickStack::Serialize(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!SerializeFields(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!DeserializeFields(ar)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x00113f60, 0xa2)
b32 CBrickStack::SerializeFields(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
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
b32 CBrickStack::DeserializeFields(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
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

RVA(0x00114120, 0x70)
i32 SoundCueRegistry::PlayCueIfElapsed(const char* key) {
    return PlayRegistryCueIfElapsed(this, key);
}
