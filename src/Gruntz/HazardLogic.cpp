#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CardinalDir.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/KitchenSlime.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightFxMgr.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MovingDeathTileId.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/PathHazard.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/RainCloud.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/RollingBall.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpotLight.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/Ufo.h>
#include <Gruntz/UserLogic.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wap32/WapObj.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <stddef.h>
#include <string.h>

inline b32 IsObjectAt(const CGameObject* object, const Coord& position) {
    return object->m_screenX == position.m_x && object->m_screenY == position.m_y;
}

RVA(0x000af0a0, 0xf4)
i32 DispatchRollingBallLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CRollingBall)
}

RVA(0x000af1e0, 0xf4)
i32 DispatchSpotLightLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CSpotLight)
}

RVA(0x000af320, 0xf4)
i32 DispatchKitchenSlimeLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CKitchenSlime)
}

RVA(0x000af460, 0xf4)
i32 DispatchPathHazardLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CPathHazard)
}

RVA(0x000af5a0, 0xf4)
i32 DispatchRainCloudLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CRainCloud)
}

RVA(0x000af6e0, 0xf4)
i32 DispatchUFOLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CUFO)
}

RVA(0x000af820, 0x40d)
CRollingBall::CRollingBall(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SwitchAnimationByName("GAME_CYCLE100", 0);
    SET_ANIMATION_ACT("A");
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(m_object, snapX, snapY, m_subX, m_subY)
    m_object->SetSortKey(SORTKEY_ROLLING_BALL_BASE + snapY);
    CImageSet* frameSet = m_wwdObject->GetImageSet();
    if (frameSet != NULL) {
        CString name;
        name = frameSet->GetName();
        if (name.Compare("LEVEL_ROLLINGBALL_NORTH") == 0) {
            m_object->m_direction = IDX(CARDINAL_NORTH);
            m_stepDirX = 0;
            m_stepDirY = -1;
        } else if (name.Compare("LEVEL_ROLLINGBALL_EAST") == 0) {
            m_object->m_direction = IDX(CARDINAL_EAST);
            m_stepDirX = 1;
            m_stepDirY = 0;
        } else if (name.Compare("LEVEL_ROLLINGBALL_SOUTH") == 0) {
            m_object->m_direction = IDX(CARDINAL_SOUTH);
            m_stepDirX = 0;
            m_stepDirY = 1;
        } else if (name.Compare("LEVEL_ROLLINGBALL_WEST") == 0) {
            m_object->m_direction = IDX(CARDINAL_WEST);
            m_stepDirX = -1;
            m_stepDirY = 0;
        }
    }

    i32 timePerTile = m_object->GetLogicRecord()->GetSpeed();
    if (timePerTile == 0) {
        timePerTile = g_buteMgr.GetDword("Hazardz", "RollingBallTimePerTile", 1000);
    }
    if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ
        && m_object->GetSmarts() != 1) {
        timePerTile += 1000;
    }
    m_explodeTiming.Start(m_object->GetPoints());
    m_target.Set(snapX, snapY);
    m_explodeLatch = false;
    m_fallLatch = false;
    m_moveSpeed = 32.0 / static_cast<double>(static_cast<u32>(timePerTile));
    CLEAR_OBJECT_AREA
    m_moveDelta = 0.0;
}

RVA_DYNINIT(0x000afd40, 0xa, CActRegPool<CRollingBall>::s_table)
RVA_DYNINIT(0x000afd60, 0x15, CActRegPool<CRollingBall>::s_table)
RVA_DYNINIT(0x000afd90, 0xe, CActRegPool<CRollingBall>::s_table)
RVA_DYNINIT(0x000afdb0, 0x1f, CActRegPool<CRollingBall>::s_table)
template<> DATA(0x002461b0)
CActReg CActRegPool<CRollingBall>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000afde0, 0x102)
void CRollingBall::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000aff40, 0x18d)
void CRollingBall::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CRollingBall>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CRollingBall::Update);
}

RVA(0x000b0140, 0xba8)
i32 CRollingBall::Update() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    CWwdSpriteObject* anim = m_wwdObject;
    if (anim->GetAnimationCursor().IsComplete()) {
        anim->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return 0;
    }
    if (m_explodeLatch != false) {
        return 0;
    }

    if (m_object->GetPoints() > 0) {
        if (m_explodeTiming.Expired()) {
            anim->SetImageSetByName("LEVEL_ROLLINGBALL_EXPLOSION");
            SwitchAnimationByName("LEVEL_ROLLINGBALLEXPLOSION", 0);
            CMapMgr* map = g_gameReg->GetTileGrid();
            i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
            i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
            if (static_cast<u32>(tileX) < map->m_width && static_cast<u32>(tileY) < map->m_height) {
                map->CellFlagsAtUnchecked(tileX, tileY) &= 0xefffffff;
            }
            m_explodeLatch = true;
        }
    }

    if (m_fallLatch == false) {
        i32 screenY = m_object->m_screenY;
        i32 screenX = m_object->m_screenX;
        if (::PtInRect(g_gameReg->GetViewBounds(), screenX, screenY)) {
            g_gameReg->GetTriggerMgr()->m_rollingballWanted = true;
        }
        i32 playerIndex;
        i32 unitIndex;
        if (g_gameReg->GetTriggerMgr()->FindGruntInArea(
                m_object->m_screenX,
                m_object->m_screenY,
                &m_object->m_area,
                &playerIndex,
                &unitIndex,
                NULL
            )) {
            g_gameReg->GetTriggerMgr()->StartUnitDeath(playerIndex, unitIndex, DEATH_SQUASH, -1);
        }
    }

    if (IsObjectAt(m_object, m_target)) {
        g_gameReg->GetTriggerMgr()->WireTileSwitchLogic(NULL, m_target.m_x, m_target.m_y);
        g_gameReg->GetTriggerMgr()->ApplySwitch(NULL, m_target.m_x, m_target.m_y);

        i32 tileX = m_target.m_x >> TILE_SHIFT_PX;
        i32 tileY = m_target.m_y >> TILE_SHIFT_PX;
        CMapMgr* map = g_gameReg->GetTileGrid();
        if (static_cast<u32>(tileX) < map->m_width && static_cast<u32>(tileY) < map->m_height) {
            map->CellFlagsAtUnchecked(tileX, tileY) &= 0xefffffff;
        }
        i32 cellFlags = g_gameReg->GetTileGrid()->CellFlagsAt(tileX, tileY);

        if ((cellFlags & BRICKZ_BLOCKED_MASK) != 0 || (cellFlags & IDX(CELL_FLAG_SPECIAL)) != 0) {
            CString imageSet;
            CString animation;

            CGameLevel* level = g_gameReg->World()->GetLevel();
            i32 targetTileY = m_target.m_y >> TILE_SHIFT_PX;
            i32 targetTileX = m_target.m_x >> TILE_SHIFT_PX;
            CLAMP_TILE_TO_PLANE(targetTileX, targetTileY, level->m_mainPlane);
            CLevelPlane* plane = level->m_mainPlane;
            i32 tileHandle =
                plane->m_tileHandles[plane->m_tileRowOffsets[targetTileY] + targetTileX];
            TileCollisionKind collision = level->CollisionAtHandle(tileHandle, 0, 0);

            switch (collision) {
                case TILEKIND_DEATH:
                case TILEKIND_DEATHBRIDGE_UP:
                case TILEKIND_TOGGLEDEATHBRIDGE_UP: {

                    switch (g_gameReg->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            imageSet = "LEVEL_ROLLINGBALL_FALL";
                            animation = "LEVEL_ROLLINGBALLFALL";
                            break;
                        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
                            imageSet = "LEVEL_ROLLINGBALL_EXPLOSION";
                            animation = "LEVEL_ROLLINGBALLEXPLOSION";
                            collision = TILEKIND_SOLID;
                            break;
                        default: {
                            imageSet = "LEVEL_ROLLINGBALL_SINK";
                            animation = "LEVEL_ROLLINGBALLSINKDEATH";
                            i32 screenY = m_object->m_screenY;
                            i32 screenX = m_object->m_screenX;
                            if (::PtInRect(g_gameReg->GetViewBounds(), screenX, screenY)) {
                                CreateParticlez(
                                    g_gameReg->World()->ChildGroup(),
                                    screenX,
                                    screenY,
                                    "LEVEL_DEATHSPLASH",
                                    "LEVEL_DEATHSPLASH"
                                );
                            }
                            break;
                        }
                    }
                    SetImageSetByName(imageSet);
                    SwitchAnimationByName(animation, 0);
                    if (collision != TILEKIND_DEATH) {
                        m_explodeLatch = true;
                        return 0;
                    }
                    DWORD timePerTile =
                        g_buteMgr.GetDword("Hazardz", "RollingBallTimePerTile", 1000);
                    m_moveSpeed = 16.0 / static_cast<double>(timePerTile);

                    CMapMgr* grid = g_gameReg->GetTileGrid();
                    i32 ballTileY = m_object->m_screenY >> TILE_SHIFT_PX;
                    i32 ballTileX = m_object->m_screenX >> TILE_SHIFT_PX;
                    i32 tileId;
                    if (static_cast<u32>(ballTileX) < grid->m_width
                        && static_cast<u32>(ballTileY) < grid->m_height) {
                        tileId = grid->m_rows[ballTileY][ballTileX].m_tileId;
                    } else {
                        tileId = 0;
                    }
                    switch (static_cast<MovingDeathTileSetAId>(tileId)) {
                        case MOVING_DEATH_A_S_1:
                        case MOVING_DEATH_A_S_2:
                            m_target.m_y += TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_SW_1:
                        case MOVING_DEATH_A_SW_3:
                            m_target.m_x -= TILE_HALF_PX;
                            m_target.m_y += TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_W_1:
                        case MOVING_DEATH_A_W_2:
                            m_target.m_x -= TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_NW_2:
                        case MOVING_DEATH_A_NW_3:
                            m_target.m_x -= TILE_HALF_PX;
                            m_target.m_y -= TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_N_1:
                        case MOVING_DEATH_A_N_2:
                            m_target.m_y -= TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_NE_1:
                        case MOVING_DEATH_A_NE_3:
                            m_target.m_x += TILE_HALF_PX;
                            m_target.m_y -= TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_E_1:
                        case MOVING_DEATH_A_E_2:
                            m_target.m_x += TILE_HALF_PX;
                            break;
                        case MOVING_DEATH_A_SE_1:
                        case MOVING_DEATH_A_SE_2:
                            m_target.m_x += TILE_HALF_PX;
                            m_target.m_y += TILE_HALF_PX;
                            break;
                        default:
                            m_explodeLatch = true;
                            return 0;
                    }
                    break;
                }

                case TILEKIND_REVEALED_POWERUP: {
                    switch (g_gameReg->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            SetImageSetByName("LEVEL_ROLLINGBALL_FALL");
                            SwitchAnimationByName("LEVEL_ROLLINGBALLFALL", 0);
                            break;
                        default:
                            SetImageSetByName("LEVEL_ROLLINGBALL_SINK");
                            SwitchAnimationByName("LEVEL_ROLLINGBALLSINKHOLE", 0);
                            break;
                    }
                    m_explodeLatch = true;
                    return 0;
                }

                case TILEKIND_WATER:
                case TILEKIND_SINK_HAZARD:
                case TILEKIND_WATERBRIDGE_UP:
                case TILEKIND_TOGGLEWATERBRIDGE_UP: {
                    SetImageSetByName("LEVEL_ROLLINGBALL_SINK");
                    SwitchAnimationByName("LEVEL_ROLLINGBALLSINKWATER", 0);
                    i32 screenY = m_object->m_screenY;
                    i32 screenX = m_object->m_screenX;
                    if (::PtInRect(g_gameReg->GetViewBounds(), screenX, screenY)) {
                        CreateParticlez(
                            g_gameReg->World()->ChildGroup(),
                            screenX,
                            screenY,
                            "GAME_WATER",
                            "GAME_WATER"
                        );
                    }
                    m_explodeLatch = true;
                    return 0;
                }

                default: {
                    SetImageSetByName("LEVEL_ROLLINGBALL_EXPLOSION");
                    SwitchAnimationByName("LEVEL_ROLLINGBALLEXPLOSION", 0);
                    m_explodeLatch = true;
                    return 0;
                }
            }
        }

        i32 oldDirection = m_object->m_direction;
        if ((cellFlags & IDX(CELL_FLAG_ARROW)) != 0) {
            switch (LookupTileOriginCollisionDirect(g_gameReg->World()->GetLevel(), tileX, tileY)) {
                case TILEKIND_ARROW_UP_A:
                case TILEKIND_ARROW_UP_B:
                    m_object->m_direction = IDX(CARDINAL_NORTH);
                    break;
                case TILEKIND_ARROW_RIGHT_A:
                case TILEKIND_ARROW_RIGHT_B:
                    m_object->m_direction = IDX(CARDINAL_EAST);
                    break;
                case TILEKIND_ARROW_DOWN_A:
                case TILEKIND_ARROW_DOWN_B:
                    m_object->m_direction = IDX(CARDINAL_SOUTH);
                    break;
                case TILEKIND_ARROW_LEFT_A:
                case TILEKIND_ARROW_LEFT_B:
                    m_object->m_direction = IDX(CARDINAL_WEST);
                    break;
            }
        }

        CWwdSpriteObject* object = m_object;
        m_subX = 0.0;
        m_subY = 0.0;
        switch (static_cast<CardinalDir>(object->m_direction)) {
            case CARDINAL_NORTH: {
                m_subY = -m_moveDelta;
                m_stepDirX = 0;
                m_stepDirY = -1;
                Coord step;
                step.Set(m_target.m_x, m_target.m_y - TILE_SIZE_PX);
                m_target = step;
                if (oldDirection != object->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_NORTH");
                }
                break;
            }
            case CARDINAL_EAST: {
                m_subX = m_moveDelta;
                m_stepDirX = 1;
                m_stepDirY = 0;
                Coord step;
                step.Set(m_target.m_x + TILE_SIZE_PX, m_target.m_y);
                m_target = step;
                if (oldDirection != object->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_EAST");
                }
                break;
            }
            case CARDINAL_WEST: {
                m_subX = -m_moveDelta;
                m_stepDirX = -1;
                m_stepDirY = 0;
                Coord step;
                step.Set(m_target.m_x - TILE_SIZE_PX, m_target.m_y);
                m_target = step;
                if (oldDirection != object->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_WEST");
                }
                break;
            }
            default: {
                m_subY = m_moveDelta;
                m_stepDirX = 0;
                m_stepDirY = 1;
                Coord step;
                step.Set(m_target.m_x, m_target.m_y + TILE_SIZE_PX);
                m_target = step;
                if (oldDirection != object->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_SOUTH");
                }
                break;
            }
        }

        m_subX += m_object->m_screenX;
        m_subY += m_object->m_screenY;
        m_moveDelta = 0.0;
        CMapMgr* grid = g_gameReg->GetTileGrid();
        i32 targetTileX = m_target.m_x >> TILE_SHIFT_PX;
        i32 targetTileY = m_target.m_y >> TILE_SHIFT_PX;
        if (static_cast<u32>(targetTileX) < grid->m_width
            && static_cast<u32>(targetTileY) < grid->m_height) {
            grid->CellFlagsAtUnchecked(targetTileX, targetTileY) |= 0x10000000;
        }
    }

    double step = static_cast<double>(g_frameDelta) * m_moveSpeed;
    i32 newX;
    if (m_stepDirX > 0) {
        double v = step + m_subX;
        m_subX = v;
        newX = static_cast<i32>(floor(v));
        m_moveDelta = fabs(static_cast<double>(newX) - static_cast<double>(m_target.m_x));
        if (newX > m_target.m_x) {
            newX = m_target.m_x;
        }
    } else if (m_stepDirX < 0) {
        double v = m_subX - step;
        m_subX = v;
        newX = static_cast<i32>(ceil(v));
        m_moveDelta = fabs(static_cast<double>(newX) - static_cast<double>(m_target.m_x));
        if (newX < m_target.m_x) {
            newX = m_target.m_x;
        }
    } else {
        newX = static_cast<i32>(floor(m_subX));
    }

    i32 newY;
    if (m_stepDirY > 0) {
        double v = step + m_subY;
        m_subY = v;
        newY = static_cast<i32>(floor(v));
        m_moveDelta = fabs(static_cast<double>(newY) - static_cast<double>(m_target.m_y));
        if (newY > m_target.m_y) {
            newY = m_target.m_y;
        }
    } else if (m_stepDirY < 0) {
        double v = m_subY - step;
        m_subY = v;
        newY = static_cast<i32>(ceil(v));
        m_moveDelta = fabs(static_cast<double>(newY) - static_cast<double>(m_target.m_y));
        if (newY < m_target.m_y) {
            newY = m_target.m_y;
        }
    } else {
        newY = static_cast<i32>(floor(m_subY));
    }

    SET_SCREEN_POS(m_object, newX, newY);
    m_object->SetSortKey(SORTKEY_ROLLING_BALL_BASE + m_object->m_screenY);
    return 0;
}

RVA(0x000b0fe0, 0x1ab)
b32 CRollingBall::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)

    m_explodeTiming.Serialize(ar, mode, typeId, object);

    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_moveSpeed, sizeof(m_moveSpeed));
            ar->Write(&m_subX, sizeof(m_subX));
            ar->Write(&m_subY, sizeof(m_subY));
            ar->Write(&m_stepDirX, sizeof(m_stepDirX));
            ar->Write(&m_stepDirY, sizeof(m_stepDirY));
            ar->Write(&m_target, sizeof(m_target));
            ar->Write(&m_explodeLatch, sizeof(m_explodeLatch));
            ar->Write(&m_fallLatch, sizeof(m_fallLatch));
            ar->Write(&m_moveDelta, sizeof(m_moveDelta));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_moveSpeed, sizeof(m_moveSpeed));
            ar->Read(&m_subX, sizeof(m_subX));
            ar->Read(&m_subY, sizeof(m_subY));
            ar->Read(&m_stepDirX, sizeof(m_stepDirX));
            ar->Read(&m_stepDirY, sizeof(m_stepDirY));
            ar->Read(&m_target, sizeof(m_target));
            ar->Read(&m_explodeLatch, sizeof(m_explodeLatch));
            ar->Read(&m_fallLatch, sizeof(m_fallLatch));
            ar->Read(&m_moveDelta, sizeof(m_moveDelta));
            break;
    }
    return true;
}

RVA(0x000b1200, 0x2cb)
CSpotLight::CSpotLight(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));

    DECLARE_SNAPPED_SCREEN_PIXEL_PAIR(m_object, pixelX, pixelY)
    m_orbitCenter.m_x = pixelX;
    double y = pixelY;
    m_orbitCenter.m_y = y;
    if (m_object->GetSmarts() == 0) {
        pixelX -= TILE_SIZE_PX;
    } else {
        pixelX -= m_object->GetSmarts() << TILE_SHIFT_PX;
    }
    SET_SCREEN_POS(m_object, pixelX, pixelY);
    double x = pixelX;
    m_position.m_x = x;
    m_position.m_y = y;
    m_object->SetSortKey(SORTKEY_ACTOR);
    m_orbitOffset.m_x = m_orbitCenter.m_x - x;
    m_orbitOffset.m_y = m_orbitCenter.m_y - y;

    if (m_object->GetDamage() == 0) {
        m_orbitAngularVelocity =
            3.1415927 / static_cast<double>(g_buteMgr.GetDword("Hazardz", "SpotLightTime", 3000));
    } else {
        m_orbitAngularVelocity =
            3.1415927 / static_cast<double>(static_cast<u32>(m_object->GetDamage()));
    }
    if (m_object->m_direction == SPOTLIGHT_CLOCKWISE) {
        m_orbitAngularVelocity *= -1.0;
    }
    if (m_object->GetPoints() == 1) {
        m_orbitAngle = 3.1415927;
    } else {
        m_orbitAngle = 0;
    }
    CShadeTable* fill = g_gameReg->GetLightFxMgr()->GetShadeTable(m_object->GetPowerup());
    m_object->SetDrawFill(SHADE_DST_BY_SRC_16, fill);
    m_orbitCenterObject = NULL;
    CLEAR_OBJECT_AREA
    m_targetPlayerIndex = -1;
    m_targetUnitIndex = -1;
    m_isQuestz = false;
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        m_isQuestz = true;
    }
}

RVA_DYNINIT(0x000b1590, 0xa, CActRegPool<CSpotLight>::s_table)
RVA_DYNINIT(0x000b15b0, 0x15, CActRegPool<CSpotLight>::s_table)
RVA_DYNINIT(0x000b15e0, 0xe, CActRegPool<CSpotLight>::s_table)
RVA_DYNINIT(0x000b1600, 0x1f, CActRegPool<CSpotLight>::s_table)
template<> DATA(0x00246188)
CActReg CActRegPool<CSpotLight>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000b1630, 0x102)
void CSpotLight::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000b1790, 0x2ac)
void RegisterSpotLightActions() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CSpotLight>::s_table[id] = static_cast<CActHandler>(&CSpotLight::Tick);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CSpotLight>::s_table[id2] = static_cast<CActHandler>(&CSpotLight::Update);
}

RVA(0x000b1af0, 0x318)
i32 CSpotLight::Tick() {
    if (g_gameReg->GetEasyMode() == false || g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        CGrunt* grunt = g_gameReg->GetTriggerMgr()->FindGruntInArea(
            m_object->m_screenX,
            m_object->m_screenY,
            &m_object->m_area,
            &m_targetPlayerIndex,
            &m_targetUnitIndex,
            NULL
        );
        if (grunt != NULL && grunt->GetPowerupType() != GRUNT_INVULNERABLE
            && (m_isQuestz == false || m_targetPlayerIndex == 0)) {
            SET_ANIMATION_ACT("B");
            SET_SCREEN_POS(
                m_object,
                grunt->GetSpriteObject()->m_screenX,
                grunt->GetSpriteObject()->m_screenY
            );
            if (m_object->GetScore() == SPOTLIGHT_OF_UFO) {
                g_gameReg->GetTriggerMgr()
                    ->StartUnitDeath(m_targetPlayerIndex, m_targetUnitIndex, DEATH_MELT, -1);
                i32 laser = WapRand(2);
                CString name;
                name.Format("LEVEL_UFOHAZARDLASER%d", laser);
                PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), name);
                return 0;
            } else {
                grunt->SnapToLastTile(1);
                g_gameReg->GetTriggerMgr()
                    ->StartUnitDeath(m_targetPlayerIndex, m_targetUnitIndex, DEATH_KAROKE, -1);
                return 0;
            }
        }
    }

    double angleStep = g_frameDelta * m_orbitAngularVelocity;
    double s = sin(m_orbitAngle);
    double c = cos(m_orbitAngle);
    double offsetX = m_orbitOffset.m_x;
    double offsetY = -m_orbitOffset.m_y;
    double x = offsetY * s - offsetX * c;
    double y = offsetX * s + offsetY * c;
    m_position.m_x = x;
    m_position.m_y = y;
    if (m_orbitCenterObject != NULL) {
        m_orbitCenter.m_x = m_orbitCenterObject->m_screenX;
        m_orbitCenter.m_y = m_orbitCenterObject->m_screenY;
    }
    m_position.m_x += m_orbitCenter.m_x;
    m_position.m_y += m_orbitCenter.m_y;
    m_orbitAngle += angleStep;

    i32 screenX = static_cast<i32>(m_position.m_x);
    m_object->m_screenX = screenX;
    i32 screenY = static_cast<i32>(m_position.m_y);
    m_object->m_screenY = screenY;
    return 0;
}

RVA(0x000b1ee0, 0x11d)
i32 CSpotLight::Update() {
    if (m_object->GetScore() == SPOTLIGHT_OF_UFO) {
        double c = cos(m_orbitAngle);
        double s = sin(m_orbitAngle);
        double offsetX = m_orbitOffset.m_x;
        double offsetY = -m_orbitOffset.m_y;
        double angleStep = g_frameDelta * m_orbitAngularVelocity;
        double y = offsetX * s + offsetY * c;
        double x = offsetY * s - offsetX * c;
        m_position.m_x = x;
        m_position.m_y = y;
        if (m_orbitCenterObject != NULL) {
            m_orbitCenter.m_x = m_orbitCenterObject->m_screenX;
            m_orbitCenter.m_y = m_orbitCenterObject->m_screenY;
        }
        m_position.m_x = m_orbitCenter.m_x + x;
        m_position.m_y = m_orbitCenter.m_y + y;
        m_orbitAngle += angleStep;
    }
    if (g_gameReg->GetTriggerMgr()->UnitAt(m_targetPlayerIndex, m_targetUnitIndex) == NULL) {
        SET_ANIMATION_ACT("A");
    }
    return 0;
}

// @early-stop
RVA(0x000b2050, 0x295)
b32 CSpotLight::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    CGruntzMgr* reg = g_gameReg;
    CGameWorld* world = reg->World();
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_orbitAngularVelocity, sizeof(m_orbitAngularVelocity));
            ar->Write(&m_position.m_x, sizeof(m_position.m_x));
            ar->Write(&m_position.m_y, sizeof(m_position.m_y));
            ar->Write(&m_orbitCenter.m_x, sizeof(m_orbitCenter.m_x));
            ar->Write(&m_orbitCenter.m_y, sizeof(m_orbitCenter.m_y));
            ar->Write(&m_orbitOffset.m_x, sizeof(m_orbitOffset.m_x));
            ar->Write(&m_orbitOffset.m_y, sizeof(m_orbitOffset.m_y));
            ar->Write(&m_orbitAngle, sizeof(m_orbitAngle));
            g_serialCounter++;
            {
                i32 id = 0;
                if (m_orbitCenterObject != NULL) {
                    id = m_orbitCenterObject->GetObjectId();
                }
                ar->Write(&id, sizeof(id));
            }
            ar->Write(&m_targetPlayerIndex, sizeof(m_targetPlayerIndex));
            ar->Write(&m_targetUnitIndex, sizeof(m_targetUnitIndex));
            ar->Write(&m_isQuestz, sizeof(m_isQuestz));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_orbitAngularVelocity, sizeof(m_orbitAngularVelocity));
            ar->Read(&m_position.m_x, sizeof(m_position.m_x));
            ar->Read(&m_position.m_y, sizeof(m_position.m_y));
            ar->Read(&m_orbitCenter.m_x, sizeof(m_orbitCenter.m_x));
            ar->Read(&m_orbitCenter.m_y, sizeof(m_orbitCenter.m_y));
            ar->Read(&m_orbitOffset.m_x, sizeof(m_orbitOffset.m_x));
            ar->Read(&m_orbitOffset.m_y, sizeof(m_orbitOffset.m_y));
            ar->Read(&m_orbitAngle, sizeof(m_orbitAngle));
            g_serialCounter++;
            {
                i32 id;
                ar->Read(&id, sizeof(id));
                m_orbitCenterObject =
                    LookupSpriteObjectById(world->ChildGroup()->m_registeredGameObjectsById, id);
                if (m_orbitCenterObject == NULL && id != 0) {
                    return false;
                }
            }
            ar->Read(&m_targetPlayerIndex, sizeof(m_targetPlayerIndex));
            ar->Read(&m_targetUnitIndex, sizeof(m_targetUnitIndex));
            ar->Read(&m_isQuestz, sizeof(m_isQuestz));
            break;
        case SERIAL_POSTLOAD: {
            CWwdSpriteObject* o = m_object;
            CShadeTable* fill = reg->GetLightFxMgr()->GetShadeTable(o->GetPowerup());
            o->SetDrawFillReversed(SHADE_DST_BY_SRC_16, fill);
            break;
        }
    }
    return true;
}

DATA(0x0021aea8)
i32 g_typeCounter = ACT_ID_FIRST;

// @early-stop
RVA(0x000b23a0, 0x3f8)
CKitchenSlime::CKitchenSlime(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(m_object, snapX, snapY, m_posX, m_posY)
    m_object->SetSortKey(SORTKEY_KITCHEN_SLIME);
    m_tilePosition.m_y = snapY;
    m_tilePosition.m_x = snapX;

    m_object->SetSpeedX((m_object->m_speedX << TILE_SHIFT_PX) + TILE_HALF_PX);
    m_object->SetSpeedY((m_object->m_speedY << TILE_SHIFT_PX) + TILE_HALF_PX);
    if (m_object->m_screenX == m_object->m_speedX && m_object->m_screenY == m_object->m_speedY) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return;
    }
    m_object->m_extent.left = min(m_object->m_screenX, m_object->m_speedX);

    i32 right = m_object->m_speedX;
    right = max(m_object->m_screenX, right);
    m_object->m_extent.right = right;
    i32 top = m_object->m_speedY;
    top = min(m_object->m_screenY, top);
    m_object->m_extent.top = top;
    i32 bottom = m_object->m_speedY;
    bottom = max(m_object->m_screenY, bottom);
    m_object->m_extent.bottom = bottom;

    CImageSet* frameSet = m_wwdObject->GetImageSet();
    if (frameSet != NULL) {
        CString name;
        name = frameSet->GetName();
        if (name.Compare("LEVEL_KITCHENSLIME_NORTH") == 0) {
            m_object->SetSmarts(IDX(CARDINAL_NORTH));
        } else if (name.Compare("LEVEL_KITCHENSLIME_EAST") == 0) {
            m_object->SetSmarts(IDX(CARDINAL_EAST));
        } else if (name.Compare("LEVEL_KITCHENSLIME_SOUTH") == 0) {
            m_object->SetSmarts(IDX(CARDINAL_SOUTH));
        } else if (name.Compare("LEVEL_KITCHENSLIME_WEST") == 0) {
            m_object->SetSmarts(IDX(CARDINAL_WEST));
        }
    }

    m_stepMag = 0.0;
    if (StartNextTile() == false) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    SET_ANIMATION_ACT("A");
    SwitchAnimationByName("GAME_CYCLE100", 0);
    CLEAR_OBJECT_AREA
}

RVA_DYNINIT(0x000b28a0, 0xa, CActRegPool<CKitchenSlime>::s_table)
RVA_DYNINIT(0x000b28c0, 0x15, CActRegPool<CKitchenSlime>::s_table)
RVA_DYNINIT(0x000b28f0, 0xe, CActRegPool<CKitchenSlime>::s_table)
RVA_DYNINIT(0x000b2910, 0x1f, CActRegPool<CKitchenSlime>::s_table)
template<> DATA(0x00246228)
CActReg CActRegPool<CKitchenSlime>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000b2940, 0x102)
void CKitchenSlime::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000b2aa0, 0x18d)
void CKitchenSlime::RegisterType() {
    ACT_NAME_ID(id, "A")

    CActRegPool<CKitchenSlime>::s_table[id] = static_cast<CActHandler>(&CKitchenSlime::Tick);
}

// @early-stop
RVA(0x000b2ca0, 0x29c)
i32 CKitchenSlime::Tick() {
    m_wwdObject->GetAnimationCursor().Advance(static_cast<i32>(g_engineFrameDelta));

    if (g_gameReg->GetEasyMode() == false || g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        i32 playerIndex;
        i32 unitIndex;
        CGrunt* grunt = g_gameReg->GetTriggerMgr()->FindGruntInArea(
            m_object->m_screenX,
            m_object->m_screenY,
            &m_object->m_area,
            &playerIndex,
            &unitIndex,
            NULL
        );
        if (grunt != NULL && grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
            g_gameReg->GetTriggerMgr()->StartUnitDeath(playerIndex, unitIndex, DEATH_MELT, -1);
        }
    }

    if (IsObjectAt(m_object, m_tilePosition) && StartNextTile() == false) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return 0;
    }

    double step = static_cast<double>(g_frameDelta) * m_speed;

    i32 newX;
    if (m_dirX > 0.0) {
        newX = static_cast<i32>(floor(m_posX += step));
        m_stepMag = fabs(m_posX - m_tilePosition.m_x);
        CLAMP_UPPER_INPLACE(newX, m_tilePosition.m_x);
    } else if (m_dirX < 0.0) {
        newX = static_cast<i32>(ceil(m_posX -= step));
        m_stepMag = fabs(m_posX - m_tilePosition.m_x);
        if (newX < m_tilePosition.m_x) {
            newX = m_tilePosition.m_x;
        }
    } else {
        newX = static_cast<i32>(floor(m_posX));
    }

    i32 newY;
    if (m_dirY > 0.0) {
        newY = static_cast<i32>(floor(m_posY += step));
        m_stepMag = fabs(m_posY - m_tilePosition.m_y);
        CLAMP_UPPER_INPLACE(newY, m_tilePosition.m_y);
    } else if (m_dirY < 0.0) {
        newY = static_cast<i32>(ceil(m_posY -= step));
        m_stepMag = fabs(m_posY - m_tilePosition.m_y);
        if (newY < m_tilePosition.m_y) {
            newY = m_tilePosition.m_y;
        }
    } else {
        newY = static_cast<i32>(floor(m_posY));
    }

    SET_SCREEN_POS(m_object, newX, newY);
    return 0;
}

RVA(0x000b2ff0, 0x11b)
b32 CKitchenSlime::SerializeDispatch(
    CFileMemBase* stream,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    switch (mode) {
        case SERIAL_SAVE:
            stream->Write(&m_speed, sizeof(m_speed));
            stream->Write(&m_posX, sizeof(m_posX));
            stream->Write(&m_posY, sizeof(m_posY));
            stream->Write(&m_dirX, sizeof(m_dirX));
            stream->Write(&m_dirY, sizeof(m_dirY));
            stream->Write(&m_tilePosition, sizeof(m_tilePosition));
            stream->Write(&m_stepMag, sizeof(m_stepMag));
            break;
        case SERIAL_LOAD:
            stream->Read(&m_speed, sizeof(m_speed));
            stream->Read(&m_posX, sizeof(m_posX));
            stream->Read(&m_posY, sizeof(m_posY));
            stream->Read(&m_dirX, sizeof(m_dirX));
            stream->Read(&m_dirY, sizeof(m_dirY));
            stream->Read(&m_tilePosition, sizeof(m_tilePosition));
            stream->Read(&m_stepMag, sizeof(m_stepMag));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(stream, mode, typeId, object)
}

// @early-stop
RVA(0x000b3160, 0x35c)
b32 CKitchenSlime::StartNextTile() {
    i32 oldDirection = m_object->GetSmarts();

    Coord tile;
    b32 found = false;
    i32 turns = 0;
    while (found == false) {
        switch (static_cast<CardinalDir>(m_object->GetSmarts())) {
            case CARDINAL_NORTH: {
                Coord step;
                step.Set(m_tilePosition.m_x, m_tilePosition.m_y - TILE_SIZE_PX);
                tile = step;
                break;
            }
            case CARDINAL_EAST: {
                Coord step;
                step.Set(m_tilePosition.m_x + TILE_SIZE_PX, m_tilePosition.m_y);
                tile = step;
                break;
            }
            case CARDINAL_SOUTH: {
                Coord step;
                step.Set(m_tilePosition.m_x, m_tilePosition.m_y + TILE_SIZE_PX);
                tile = step;
                break;
            }
            case CARDINAL_WEST: {
                Coord step;
                step.Set(m_tilePosition.m_x - TILE_SIZE_PX, m_tilePosition.m_y);
                tile = step;
                break;
            }
        }

        i32 tileX = tile.m_x >> TILE_SHIFT_PX;
        i32 tileY = tile.m_y >> TILE_SHIFT_PX;
        i32 cellFlags = g_gameReg->GetTileGrid()->CellFlagsAt(tileX, tileY);

        if (tile.m_y >= m_object->m_extent.top && tile.m_x <= m_object->m_extent.right
            && tile.m_y <= m_object->m_extent.bottom && tile.m_x >= m_object->m_extent.left
            && !(cellFlags & BRICKZ_BLOCKED_MASK) && !(cellFlags & IDX(CELL_FLAG_SPECIAL))) {
            found = true;
        } else {
            if (++turns > IDX(CARDINAL_COUNT)) {
                return false;
            }

            if (m_object->m_direction == KITCHENSLIME_COUNTERCLOCKWISE) {
                m_object->SetSmarts(m_object->GetSmarts() - 1);
                if (m_object->GetSmarts() <= 0) {
                    m_object->SetSmarts(IDX(CARDINAL_LAST));
                }
            } else {
                m_object->SetSmarts(m_object->GetSmarts() + 1);
                if (m_object->GetSmarts() > IDX(CARDINAL_LAST)) {
                    m_object->SetSmarts(IDX(CARDINAL_FIRST));
                }
            }
        }
    }

    m_posX = 0.0;
    m_posY = 0.0;
    b32 changed = m_object->GetSmarts() != oldDirection;
    switch (static_cast<CardinalDir>(m_object->GetSmarts())) {
        case CARDINAL_NORTH:
            m_dirX = 0.0;
            m_dirY = -1.0;
            m_posY = -m_stepMag;
            if (changed != false) {
                m_wwdObject->SetImageSetByName("LEVEL_KITCHENSLIME_NORTH");
            }
            break;
        case CARDINAL_EAST:
            m_dirX = 1.0;
            m_dirY = 0.0;
            m_posX = m_stepMag;
            if (changed != false) {
                m_wwdObject->SetImageSetByName("LEVEL_KITCHENSLIME_EAST");
            }
            break;
        case CARDINAL_SOUTH:
            m_dirX = 0.0;
            m_dirY = 1.0;
            m_posY = m_stepMag;
            if (changed != false) {
                m_wwdObject->SetImageSetByName("LEVEL_KITCHENSLIME_SOUTH");
            }
            break;
        case CARDINAL_WEST:
            m_dirX = -1.0;
            m_dirY = 0.0;
            m_posX = -m_stepMag;
            if (changed != false) {
                m_wwdObject->SetImageSetByName("LEVEL_KITCHENSLIME_WEST");
            }
            break;
    }

    m_posX += m_object->m_screenX;
    m_posY += m_object->m_screenY;

    u32 timePerTile = m_object->GetLogicRecord()->GetSpeed();
    if (timePerTile == 0) {
        timePerTile = g_buteMgr.GetDword("Hazardz", "KitchenSlimeTimePerTile", 1000);
    }

    m_tilePosition = tile;
    m_speed = 32.0 / static_cast<double>(timePerTile);

    if (changed != false) {
        m_wwdObject->SetImageFrame(1);
    }
    m_stepMag = 0.0;
    return true;
}

// @early-stop
RVA(0x000b35a0, 0x401)
CPathHazard::CPathHazard(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {

    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(m_object, snapX, snapY, m_posX, m_posY)
    m_object->SetSortKey(SORTKEY_ACTOR);

    m_waypoints[0].m_x = m_object->m_screenX;
    m_waypoints[0].m_y = m_object->m_screenY;
    m_waypoints[1].m_x = (m_object->m_extent.left << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[1].m_y = (m_object->m_extent.top << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[2].m_x = (m_object->m_extent.right << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[2].m_y = (m_object->m_extent.bottom << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[3].m_x = (m_object->m_area.left << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[3].m_y = (m_object->m_area.top << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[4].m_x = (m_object->m_area.right << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[4].m_y = (m_object->m_area.bottom << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[5].m_x = (m_object->m_switchRect.left << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[5].m_y = (m_object->m_switchRect.top << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[6].m_x = (m_object->m_switchRect.right << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[6].m_y = (m_object->m_switchRect.bottom << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[7].m_x = (m_object->m_clip.left << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[7].m_y = (m_object->m_clip.top << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[8].m_x = (m_object->m_clip.right << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[8].m_y = (m_object->m_clip.bottom << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[9].m_x =
        (m_object->GetLogicRecord()->GetUserRect1().left << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[9].m_y =
        (m_object->GetLogicRecord()->GetUserRect1().top << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[10].m_x =
        (m_object->GetLogicRecord()->GetUserRect1().right << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[10].m_y =
        (m_object->GetLogicRecord()->GetUserRect1().bottom << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[11].m_x =
        (m_object->GetLogicRecord()->GetUserRect2().left << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[11].m_y =
        (m_object->GetLogicRecord()->GetUserRect2().top << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[12].m_x =
        (m_object->GetLogicRecord()->GetUserRect2().right << TILE_SHIFT_PX) + TILE_HALF_PX;
    m_waypoints[12].m_y =
        (m_object->GetLogicRecord()->GetUserRect2().bottom << TILE_SHIFT_PX) + TILE_HALF_PX;

    i32 i = 1;
    b32 found = false;
    while (i < PATHHAZARD_WAYPOINT_COUNT && found == false) {
        if (m_waypoints[i].m_x == TILE_HALF_PX && m_waypoints[i].m_y == TILE_HALF_PX) {
            found = true;
        } else {
            i++;
        }
    }
    m_waypointCount = i;
    m_waypointIndex = 0;

    CLogicRecord* record = m_object->GetLogicRecord();
    if (record->GetSpeed() == 0) {
        record->SetSpeed(g_buteMgr.GetDword("Hazardz", "PathHazardTimePerTile", 1000));
    }

    if (StartWaypointMovement() == false) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    } else {
        SET_ANIMATION_ACT("A");
        SwitchAnimationByName("GAME_CYCLE100", 0);
    }
}

RVA_DYNINIT(0x000b3ac0, 0xa, CActRegPool<CPathHazard>::s_table)
RVA_DYNINIT(0x000b3ae0, 0x15, CActRegPool<CPathHazard>::s_table)
RVA_DYNINIT(0x000b3b10, 0xe, CActRegPool<CPathHazard>::s_table)
RVA_DYNINIT(0x000b3b30, 0x1f, CActRegPool<CPathHazard>::s_table)
template<> DATA(0x00246250)
CActReg CActRegPool<CPathHazard>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000b3b60, 0x102)
void CPathHazard::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000b3cc0, 0x2ac)
void RegisterPathHazardActions() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CPathHazard>::s_table[id] =
        static_cast<CActHandler>(&CPathHazard::HandleMovementAct);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CPathHazard>::s_table[id2] = static_cast<CActHandler>(&CPathHazard::HandlePauseAct);
}

inline b32 CPathHazard::CheckGruntContact() {
    CWwdSpriteObject* object = m_object;
    RECT rect;
    rect.left = object->m_screenX - object->GetFrameImage()->GetAnchorX() + HAZARD_CONTACT_INSET_PX;
    rect.right =
        object->GetFrameImage()->GetAnchorX() + object->m_screenX - HAZARD_CONTACT_INSET_PX;
    rect.top = object->m_screenY - object->GetFrameImage()->GetAnchorY() + HAZARD_CONTACT_INSET_PX;
    rect.bottom =
        object->GetFrameImage()->GetAnchorY() + object->m_screenY - HAZARD_CONTACT_INSET_PX;

    CGruntzMgr* reg = g_gameReg;
    if (reg->GetEasyMode() == false || reg->GetGameMode() != GAMEMODE_QUESTZ) {
        i32 playerIndex;
        i32 unitIndex;
        CGrunt* grunt = reg->GetTriggerMgr()->FindGruntInArea(
            object->m_screenX,
            object->m_screenY,
            &object->m_area,
            &playerIndex,
            &unitIndex,
            &rect
        );
        if (grunt != NULL && grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ || playerIndex == 0) {
                if (OnGruntContact(playerIndex, unitIndex) == false) {
                    return false;
                }
            }
        }
    }
    return true;
}

inline void CPathHazard::UpdateFlash() {
    if (m_flashActive != false) {
        i32 shade = RAINCLOUD_SHADE_NORMAL;
        if (!m_flashTimer.Expired()) {
            if (static_cast<u32>(g_period200CountdownMs) >= FRAME_CLOCK_PERIOD_200_MS / 2) {
                shade = RAINCLOUD_SHADE_FLASH;
            }
        } else {
            m_flashActive = false;
        }
        CShadeTable* fill = g_gameReg->GetLightFxMgr()->GetShadeTable(shade);
        m_object->SetDrawFill(SHADE_DST_BY_SRC_16, fill);
    }
}

RVA(0x000b4020, 0x26c)
i32 CPathHazard::UpdateMovement() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    if (CheckGruntContact() == false) {
        return 0;
    }

    if (m_object->m_screenX == m_targetX && m_object->m_screenY == m_targetY) {
        m_posX = m_targetX;
        m_posY = m_targetY;
        AdvanceWaypoint();
        i32 pauseMs = m_object->GetDamage();
        if (pauseMs > 0) {
            m_waypointPauseTimer.Start(pauseMs);
            SET_ANIMATION_ACT("B");
            return 0;
        }
        StartWaypointMovement();
        return 0;
    }

    m_posX += g_frameDelta * m_unitX * m_speed;
    m_posY += g_frameDelta * m_unitY * m_speed;
    i32 newX = static_cast<i32>(m_posX + m_roundBiasX);
    i32 newY = static_cast<i32>(m_posY + m_roundBiasY);

    if (m_unitX > 0.0) {
        CLAMP_UPPER_INPLACE(newX, m_targetX);
    } else if (m_unitX < 0.0) {
        if (newX < m_targetX) {
            newX = m_targetX;
        }
    }

    if (m_unitY > 0.0) {
        CLAMP_UPPER_INPLACE(newY, m_targetY);
    } else if (m_unitY < 0.0) {
        if (newY < m_targetY) {
            newY = m_targetY;
        }
    }

    SET_SCREEN_POS(m_object, newX, newY);
    return 0;
}

RVA(0x000b4330, 0x8)
i32 CUFO::UpdateMovement() {
    CPathHazard::UpdateMovement();
    return 0;
}

RVA(0x000b4350, 0x7e)
i32 CRainCloud::UpdateMovement() {
    UpdateFlash();
    CPathHazard::UpdateMovement();
    return 0;
}

RVA(0x000b43f0, 0x1c7)
i32 CPathHazard::UpdateWaypointPause() {
    UpdateFlash();

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    if (CheckGruntContact() == false) {
        return 0;
    }

    if (m_waypointPauseTimer.Expired()) {
        CShadeTable* fill = g_gameReg->GetLightFxMgr()->GetShadeTable(RAINCLOUD_SHADE_NORMAL);
        m_object->SetDrawFill(SHADE_DST_BY_SRC_16, fill);
        StartWaypointMovement();
        SET_ANIMATION_ACT("A");
        m_flashActive = false;
    }
    return 0;
}

RVA(0x000b4640, 0x104)
b32 CRainCloud::OnGruntContact(i32 playerIndex, i32 unitIndex) {
    m_flashActive = true;
    m_flashTimer.Start(g_buteMgr.GetDword("Hazardz", "RainCloudFlashTime", 2000));
    g_gameReg->GetTriggerMgr()->StartUnitDeath(playerIndex, unitIndex, DEATH_ELECTROCUTE, -1);

    if (::PtInRect(g_gameReg->GetViewBounds(), m_object->m_screenX, m_object->m_screenY)) {
        PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), "LEVEL_CLOUDHAZARDKILL");
    }
    return true;
}

RVA(0x000b47a0, 0x27)
b32 CPathHazard::AdvanceWaypoint() {
    m_waypointIndex++;
    if (m_waypointIndex >= m_waypointCount) {
        m_waypointIndex = 0;
    }
    return true;
}

RVA(0x000b47e0, 0x170)
b32 CPathHazard::StartWaypointMovement() {
    m_targetX = m_waypoints[m_waypointIndex].m_x;
    m_targetY = m_waypoints[m_waypointIndex].m_y;

    double dx = static_cast<double>(m_targetX) - static_cast<double>(m_object->m_screenX);
    double dy = static_cast<double>(m_targetY) - static_cast<double>(m_object->m_screenY);
    double length = sqrt(dx * dx + dy * dy);
    double ux = dx / length;
    double uy = dy / length;

    m_speed = 1.0 / (m_object->GetLogicRecord()->GetSpeed() / 32.0);
    m_posX = m_object->m_screenX;
    m_posY = m_object->m_screenY;
    m_unitX = ux;
    m_unitY = uy;

    ROUND_BIAS_FOR_SIGN(m_roundBiasX, ux);
    ROUND_BIAS_FOR_SIGN(m_roundBiasY, uy);
    return true;
}

RVA(0x000b49b0, 0xa8)
CRainCloud::CRainCloud(CGameObject* obj) : CPathHazard(obj) {
    CShadeTable* fill = g_gameReg->GetLightFxMgr()->GetShadeTable(RAINCLOUD_SHADE_NORMAL);
    m_object->SetDrawFill(SHADE_DST_BY_SRC_16, fill);
    SwitchAnimationByName("LEVEL_RAINCLOUD", 0);
    SET_OBJECT_AREA(1)
}

RVA(0x000b4a90, 0x145)
CUFO::CUFO(CGameObject* obj) : CPathHazard(obj) {
    i32 screenX = m_object->m_screenX;
    i32 screenY = m_object->m_screenY;
    SwitchAnimationByName("LEVEL_UFO", 0);
    for (i32 i = 0; i < UFO_SPOTLIGHT_COUNT; ++i) {
        CWwdSpriteObject* light = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            screenX,
            screenY,
            0,
            "SpotLight",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (light != NULL) {
            light->SetImageSetByName("LEVEL_SPOTLIGHT");
            CLogicRecord* record = light->GetLogicRecord();
            light->SetScore(SPOTLIGHT_OF_UFO);
            light->m_direction = SPOTLIGHT_COUNTERCLOCKWISE;
            light->SetSmarts(2);
            light->SetPowerup(0);
            light->SetPoints(i);
            light->SetDamage(m_object->GetFaceDirection());
            record->Dispatch(light);

            static_cast<CSpotLight*>(light->GetLogicRecord()->UserLogic())->m_orbitCenterObject =
                m_object;
        }
    }
    CWwdSpriteObject* o = m_object;
    SET_DRAW_FILL_FRACTION(o, SHADE_ALPHA_16, UFO_ALPHA);
    CLEAR_OBJECT_AREA
}

RVA(0x000b4c40, 0x4b)
b32 CUFO::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (!CPathHazard::SerializeDispatch(ar, mode, typeId, object)) {
        return false;
    }
    if (mode == SERIAL_POSTLOAD) {
        CWwdSpriteObject* o = m_object;
        SET_DRAW_FILL_FRACTION(o, SHADE_ALPHA_16, UFO_ALPHA);
    }
    return true;
}

RVA(0x000b4cb0, 0x56)
b32 CRainCloud::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (!CPathHazard::SerializeDispatch(ar, mode, typeId, object)) {
        return false;
    }
    if (mode == SERIAL_POSTLOAD) {
        CShadeTable* fill = g_gameReg->GetLightFxMgr()->GetShadeTable(RAINCLOUD_SHADE_NORMAL);
        m_object->SetDrawFill(SHADE_DST_BY_SRC_16, fill);
    }
    return true;
}

RVA(0x000b4d30, 0x287)
b32 CPathHazard::SerializeDispatch(
    CFileMemBase* stream,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(stream, mode, typeId, object)
    m_waypointPauseTimer.Serialize(stream, mode, typeId, object);
    m_flashTimer.Serialize(stream, mode, typeId, object);
    switch (mode) {
        case SERIAL_SAVE: {
            stream->Write(&m_speed, sizeof(m_speed));
            stream->Write(&m_posX, sizeof(m_posX));
            stream->Write(&m_posY, sizeof(m_posY));
            stream->Write(&m_unitX, sizeof(m_unitX));
            stream->Write(&m_unitY, sizeof(m_unitY));
            stream->Write(&m_roundBiasX, sizeof(m_roundBiasX));
            stream->Write(&m_roundBiasY, sizeof(m_roundBiasY));
            for (i32 i = 0; i < PATHHAZARD_WAYPOINT_COUNT; i++) {
                stream->Write(&m_waypoints[i], sizeof(m_waypoints[i]));
            }
            stream->Write(&m_waypointIndex, sizeof(m_waypointIndex));
            stream->Write(&m_targetX, sizeof(m_targetX));
            stream->Write(&m_targetY, sizeof(m_targetY));
            stream->Write(&m_waypointCount, sizeof(m_waypointCount));
            stream->Write(&m_flashActive, sizeof(m_flashActive));
            break;
        }
        case SERIAL_LOAD: {
            stream->Read(&m_speed, sizeof(m_speed));
            stream->Read(&m_posX, sizeof(m_posX));
            stream->Read(&m_posY, sizeof(m_posY));
            stream->Read(&m_unitX, sizeof(m_unitX));
            stream->Read(&m_unitY, sizeof(m_unitY));
            stream->Read(&m_roundBiasX, sizeof(m_roundBiasX));
            stream->Read(&m_roundBiasY, sizeof(m_roundBiasY));
            for (i32 i = 0; i < PATHHAZARD_WAYPOINT_COUNT; i++) {
                stream->Read(&m_waypoints[i], sizeof(m_waypoints[i]));
            }
            stream->Read(&m_waypointIndex, sizeof(m_waypointIndex));
            stream->Read(&m_targetX, sizeof(m_targetX));
            stream->Read(&m_targetY, sizeof(m_targetY));
            stream->Read(&m_waypointCount, sizeof(m_waypointCount));
            stream->Read(&m_flashActive, sizeof(m_flashActive));
            break;
        }
    }
    return true;
}

RVA(0x000b5070, 0x5)
i32 CPathHazard::HandleMovementAct() {
    return UpdateMovement();
}

RVA(0x000b5080, 0x5)
i32 CPathHazard::HandlePauseAct() {
    return UpdateWaypointPause();
}
