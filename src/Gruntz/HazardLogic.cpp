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
#include <Gruntz/LightFxMgr.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MovingDeathTileId.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/PathHazard.h>
#include <Gruntz/PathHazardActReg.h>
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
#include <Gruntz/SpotLightActReg.h>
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
    CWwdSpriteObject* snapped = m_object;
    snapped->SetSortKey(SORTKEY_ROLLING_BALL_BASE + snapY);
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

    i32 time = m_object->GetLogicRecord()->GetSpeed();
    if (time == 0) {
        time = g_buteMgr.GetDword("Hazardz", "RollingBallTimePerTile", 1000);
    }
    CGruntzMgr* reg = g_gameReg;
    if (false != reg->GetEasyMode() && reg->GetGameMode() == GAMEMODE_QUESTZ
        && m_object->GetSmarts() != 1) {
        time += 1000;
    }
    m_explodeTiming.Start(m_object->GetPoints());
    m_target.Set(snapX, snapY);
    m_explodeLatch = false;
    m_fallLatch = 0;
    m_moveSpeed = 32.0 / static_cast<double>(static_cast<u32>(time));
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

    CWwdSpriteObject* logic = m_object;
    if (logic->GetPoints() > 0) {
        if (m_explodeTiming.Expired()) {
            anim->SetImageSetByName("LEVEL_ROLLINGBALL_EXPLOSION");
            SwitchAnimationByName("LEVEL_ROLLINGBALLEXPLOSION", 0);
            CMapMgr* map = g_gameReg->GetTileGrid();
            CWwdSpriteObject* lg = m_object;
            i32 cy = lg->m_screenY >> TILE_SHIFT_PX;
            i32 cx = lg->m_screenX >> TILE_SHIFT_PX;
            if (static_cast<u32>(cx) < map->m_width && static_cast<u32>(cy) < map->m_height) {
                map->CellFlagsAtUnchecked(cx, cy) &= 0xefffffff;
            }
            m_explodeLatch = true;
        }
    }

    if (m_fallLatch == 0) {
        CWwdSpriteObject* lg = m_object;
        i32 sy = lg->m_screenY;
        i32 sx = lg->m_screenX;
        if (::PtInRect(g_gameReg->GetViewBounds(), sx, sy)) {
            g_gameReg->GetTriggerMgr()->m_rollingballWanted = true;
        }
        CWwdSpriteObject* lg2 = m_object;
        i32 playerIndex;
        i32 unitIndex;
        if (g_gameReg->GetTriggerMgr()->FindGruntInArea(
                lg2->m_screenX,
                lg2->m_screenY,
                &lg2->m_area,
                &playerIndex,
                &unitIndex,
                NULL
            )) {
            g_gameReg->GetTriggerMgr()->StartUnitDeath(playerIndex, unitIndex, DEATH_SQUASH, -1);
        }
    }

    CWwdSpriteObject* cur = m_object;
    if (cur->m_screenX == m_target.m_x && cur->m_screenY == m_target.m_y) {

        g_gameReg->GetTriggerMgr()->WireTileSwitchLogic(NULL, m_target.m_x, m_target.m_y);
        g_gameReg->GetTriggerMgr()->ApplySwitch(NULL, m_target.m_x, m_target.m_y);

        i32 tx = m_target.m_x >> TILE_SHIFT_PX;
        i32 ty = m_target.m_y >> TILE_SHIFT_PX;
        CMapMgr* map = g_gameReg->GetTileGrid();
        if (static_cast<u32>(tx) < map->m_width && static_cast<u32>(ty) < map->m_height) {
            map->CellFlagsAtUnchecked(tx, ty) &= 0xefffffff;
        }
        CMapMgr* map2 = g_gameReg->GetTileGrid();
        i32 terrain = map2->CellFlagsAt(tx, ty);

        if ((terrain & BRICKZ_BLOCKED_MASK) != 0 || (terrain & IDX(CELL_FLAG_SPECIAL)) != 0) {
            CString fall;
            CString explosion;

            CGameLevel* lvl = g_gameReg->World()->GetLevel();
            i32 tileY = m_target.m_y >> TILE_SHIFT_PX;
            i32 tileX = m_target.m_x >> TILE_SHIFT_PX;
            if (tileX < 0) {
                tileX = 0;
            } else {
                i32 w = lvl->m_mainPlane->GetTileColumns();
                if (tileX >= w) {
                    tileX = w - 1;
                }
            }
            if (tileY < 0) {
                tileY = 0;
            } else {
                i32 h = lvl->m_mainPlane->GetTileRows();
                if (tileY >= h) {
                    tileY = h - 1;
                }
            }
            CLevelPlane* pl = lvl->m_mainPlane;
            i32 raw = pl->m_tileHandles[pl->m_tileRowOffsets[tileY] + tileX];
            TileCollisionKind collision = lvl->CollisionAtHandle(raw, 0, 0);

            switch (collision) {
                case TILEKIND_DEATH:
                case TILEKIND_DEATHBRIDGE_UP:
                case TILEKIND_TOGGLEDEATHBRIDGE_UP: {

                    switch (g_gameReg->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            fall = "LEVEL_ROLLINGBALL_FALL";
                            explosion = "LEVEL_ROLLINGBALLFALL";
                            break;
                        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
                            fall = "LEVEL_ROLLINGBALL_EXPLOSION";
                            explosion = "LEVEL_ROLLINGBALLEXPLOSION";
                            collision = TILEKIND_SOLID;
                            break;
                        default: {
                            fall = "LEVEL_ROLLINGBALL_SINK";
                            explosion = "LEVEL_ROLLINGBALLSINKDEATH";
                            CWwdSpriteObject* o = m_object;
                            i32 py = o->m_screenY;
                            i32 px = o->m_screenX;
                            if (::PtInRect(g_gameReg->GetViewBounds(), px, py)) {
                                CreateParticlez(
                                    g_gameReg->World()->ChildGroup(),
                                    px,
                                    py,
                                    "LEVEL_DEATHSPLASH",
                                    "LEVEL_DEATHSPLASH"
                                );
                            }
                            break;
                        }
                    }
                    SetImageSetByName(fall);
                    SwitchAnimationByName(explosion, 0);
                    if (collision != TILEKIND_DEATH) {
                        m_explodeLatch = true;
                        return 0;
                    }
                    DWORD perTile = g_buteMgr.GetDword("Hazardz", "RollingBallTimePerTile", 0x3e8);
                    m_moveSpeed = 16.0 / static_cast<double>(perTile);

                    CMapMgr* board = g_gameReg->GetTileGrid();
                    CWwdSpriteObject* o2 = m_object;
                    i32 by = o2->m_screenY >> TILE_SHIFT_PX;
                    i32 bx = o2->m_screenX >> TILE_SHIFT_PX;
                    i32 sink;
                    if (static_cast<u32>(bx) < board->m_width
                        && static_cast<u32>(by) < board->m_height) {
                        sink = board->m_rowInts[by][bx * 7 + 3];
                    } else {
                        sink = 0;
                    }
                    switch (static_cast<MovingDeathTileSetAId>(sink)) {
                        case MOVING_DEATH_A_SE_1:
                            m_target.m_x += 0x10;
                            m_target.m_y += 0x10;
                            break;
                        case MOVING_DEATH_A_S_1:
                        case MOVING_DEATH_A_S_2:
                            m_target.m_y += 0x10;
                            break;
                        case MOVING_DEATH_A_SW_1:
                            m_target.m_x -= 0x10;
                            m_target.m_y += 0x10;
                            break;
                        case MOVING_DEATH_A_SE_2:
                            m_target.m_x += 0x10;
                            m_target.m_y += 0x10;
                            break;
                        case MOVING_DEATH_A_SW_3:
                            m_target.m_x -= 0x10;
                            m_target.m_y += 0x10;
                            break;
                        case MOVING_DEATH_A_E_1:
                            m_target.m_x += 0x10;
                            break;
                        case MOVING_DEATH_A_W_1:
                            m_target.m_x -= 0x10;
                            break;
                        case MOVING_DEATH_A_E_2:
                            m_target.m_x += 0x10;
                            break;
                        case MOVING_DEATH_A_W_2:
                            m_target.m_x -= 0x10;
                            break;
                        case MOVING_DEATH_A_NE_1:
                        case MOVING_DEATH_A_NE_3:
                            m_target.m_x += 0x10;
                            m_target.m_y -= 0x10;
                            break;
                        case MOVING_DEATH_A_NW_2:
                            m_target.m_x -= 0x10;
                            m_target.m_y -= 0x10;
                            break;
                        case MOVING_DEATH_A_N_1:
                        case MOVING_DEATH_A_N_2:
                            m_target.m_y -= 0x10;
                            break;
                        case MOVING_DEATH_A_NW_3:
                            m_target.m_x -= 0x10;
                            m_target.m_y -= 0x10;
                            break;
                        default:
                            m_explodeLatch = true;
                            return 0;
                    }
                    break;
                }

                case TILEKIND_REVEALED_POWERUP: {
                    switch (static_cast<LevelArea>(g_gameReg->GetCurrentState()->GetLevelArea())) {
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
                    CWwdSpriteObject* o = m_object;
                    i32 py = o->m_screenY;
                    i32 px = o->m_screenX;
                    if (::PtInRect(g_gameReg->GetViewBounds(), px, py)) {
                        CreateParticlez(
                            g_gameReg->World()->ChildGroup(),
                            px,
                            py,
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

        CWwdSpriteObject* dirObj = m_object;
        i32 oldDir = dirObj->m_direction;
        if ((terrain & 0x80) != 0) {
            CGameLevel* lvl2 = g_gameReg->World()->GetLevel();
            i32 tileY2 = ty;
            i32 tileX2 = tx;
            if (tileX2 < 0) {
                tileX2 = 0;
            } else {
                i32 w = lvl2->m_mainPlane->GetTileColumns();
                if (tileX2 >= w) {
                    tileX2 = w - 1;
                }
            }
            if (tileY2 < 0) {
                tileY2 = 0;
            } else {
                i32 h = lvl2->m_mainPlane->GetTileRows();
                if (tileY2 >= h) {
                    tileY2 = h - 1;
                }
            }
            CLevelPlane* pl2 = lvl2->m_mainPlane;
            i32 raw2 = pl2->m_tileHandles[pl2->m_tileRowOffsets[tileY2] + tileX2];
            switch (lvl2->CollisionAtHandle(raw2, 0, 0)) {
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

        CWwdSpriteObject* dirObj2 = m_object;
        m_subX = 0.0;
        m_subY = 0.0;
        switch (static_cast<CardinalDir>(dirObj2->m_direction)) {
            case CARDINAL_NORTH:
                m_subY = -m_moveDelta;
                m_stepDirX = 0;
                m_stepDirY = -1;
                m_target.Set(m_target.m_x, m_target.m_y - 0x20);
                if (oldDir != dirObj2->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_NORTH");
                }
                break;
            case CARDINAL_EAST:
                m_subX = m_moveDelta;
                m_stepDirX = 1;
                m_stepDirY = 0;
                m_target.Set(m_target.m_x + 0x20, m_target.m_y);
                if (oldDir != dirObj2->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_EAST");
                }
                break;
            case CARDINAL_WEST:
                m_subX = -m_moveDelta;
                m_stepDirX = -1;
                m_stepDirY = 0;
                m_target.Set(m_target.m_x - 0x20, m_target.m_y);
                if (oldDir != dirObj2->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_WEST");
                }
                break;
            default:
                m_subY = m_moveDelta;
                m_stepDirX = 0;
                m_stepDirY = 1;
                m_target.Set(m_target.m_x, m_target.m_y + 0x20);
                if (oldDir != dirObj2->m_direction) {
                    SetImageSetByName("LEVEL_ROLLINGBALL_SOUTH");
                }
                break;
        }

        CWwdSpriteObject* out = m_object;
        m_subX = static_cast<double>(out->m_screenX) + m_subX;
        m_moveDelta = 0.0;
        m_subY = static_cast<double>(out->m_screenY) + m_subY;
        CMapMgr* board2 = g_gameReg->GetTileGrid();
        i32 mtx = m_target.m_x >> TILE_SHIFT_PX;
        i32 mty = m_target.m_y >> TILE_SHIFT_PX;
        if (static_cast<u32>(mtx) < board2->m_width && static_cast<u32>(mty) < board2->m_height) {
            board2->CellFlagsAtUnchecked(mtx, mty) |= 0x10000000;
        }
    }

    double dt = static_cast<double>(g_frameDelta) * m_moveSpeed;
    i32 nx;
    if (m_stepDirX > 0) {
        double v = dt + m_subX;
        m_subX = v;
        nx = static_cast<i32>(floor(v));
        m_moveDelta = fabs(static_cast<double>(nx) - static_cast<double>(m_target.m_x));
        if (nx > m_target.m_x) {
            nx = m_target.m_x;
        }
    } else if (m_stepDirX < 0) {
        double v = m_subX - dt;
        m_subX = v;
        nx = static_cast<i32>(ceil(v));
        m_moveDelta = fabs(static_cast<double>(nx) - static_cast<double>(m_target.m_x));
        if (nx < m_target.m_x) {
            nx = m_target.m_x;
        }
    } else {
        nx = static_cast<i32>(floor(m_subX));
    }

    i32 ny;
    if (m_stepDirY > 0) {
        double v = dt + m_subY;
        m_subY = v;
        ny = static_cast<i32>(floor(v));
        m_moveDelta = fabs(static_cast<double>(ny) - static_cast<double>(m_target.m_y));
        if (ny > m_target.m_y) {
            ny = m_target.m_y;
        }
    } else if (m_stepDirY < 0) {
        double v = m_subY - dt;
        m_subY = v;
        ny = static_cast<i32>(ceil(v));
        m_moveDelta = fabs(static_cast<double>(ny) - static_cast<double>(m_target.m_y));
        if (ny < m_target.m_y) {
            ny = m_target.m_y;
        }
    } else {
        ny = static_cast<i32>(floor(m_subY));
    }

    CWwdSpriteObject* fin = m_object;
    fin->m_screenX = nx;
    CWwdSpriteObject* fin2 = m_object;
    fin2->m_screenY = ny;
    CWwdSpriteObject* fin3 = m_object;
    i32 next = fin3->m_screenY + 0x186a0;
    fin3->SetSortKey(next);
    return 0;
}

RVA(0x000b0fe0, 0x1ab)
i32 CRollingBall::SerializeDispatch(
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
    return 1;
}

RVA(0x000b1200, 0x2cb)
CSpotLight::CSpotLight(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));

    DECLARE_SNAPPED_SCREEN_PIXEL_PAIR(m_object, ax, centerY)
    m_orbitCenter.m_x = static_cast<double>(ax);
    double cy = static_cast<double>(centerY);
    m_orbitCenter.m_y = cy;
    i32 nx;
    if (m_object->GetSmarts() == 0) {
        nx = ax - TILE_SIZE_PX;
    } else {
        nx = ax - m_object->GetSmarts() * TILE_SIZE_PX;
    }
    SET_SCREEN_POS(m_object, nx, centerY);
    double px = static_cast<double>(nx);
    m_position.m_x = px;
    m_position.m_y = cy;
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_ACTOR);
    m_orbitOffset.m_x = m_orbitCenter.m_x - px;
    m_orbitOffset.m_y = m_orbitCenter.m_y - cy;

    if (m_object->GetDamage() == 0) {
        m_orbitAngularVelocity =
            3.1415927 / static_cast<double>(g_buteMgr.GetDword("Hazardz", "SpotLightTime", 0xbb8));
    } else {
        m_orbitAngularVelocity =
            3.1415927 / static_cast<double>(static_cast<u32>(m_object->GetDamage()));
    }
    if (m_object->m_direction == 1) {
        m_orbitAngularVelocity = m_orbitAngularVelocity * -1.0;
    }
    if (m_object->GetPoints() == 1) {
        m_orbitAngle = 3.1415927;
    } else {
        m_orbitAngle = 0;
    }
    CShadeTable* looked = g_gameReg->GetLightFxMgr()->GetShadeTable(m_object->GetPowerup());
    CWwdSpriteObject* d = m_object;
    d->SetDrawFill(SHADE_DST_BY_SRC_16, looked);
    m_orbitCenterObject = NULL;
    CLEAR_OBJECT_AREA
    m_targetPlayerIndex = -1;
    m_targetUnitIndex = -1;
    m_storyMode = false;
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        m_storyMode = true;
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
        CGrunt* tgt = g_gameReg->GetTriggerMgr()->FindGruntInArea(
            m_object->m_screenX,
            m_object->m_screenY,
            &m_object->m_area,
            &m_targetPlayerIndex,
            &m_targetUnitIndex,
            NULL
        );
        if (tgt != NULL && tgt->GetPowerupType() != GRUNT_INVULNERABLE
            && !(m_storyMode != false && m_targetPlayerIndex != 0)) {
            SET_ANIMATION_ACT("B");
            SET_SCREEN_POS(
                m_object,
                tgt->GetSpriteObject()->m_screenX,
                tgt->GetSpriteObject()->m_screenY
            );
            if (m_object->GetScore() == 1) {
                g_gameReg->GetTriggerMgr()
                    ->StartUnitDeath(m_targetPlayerIndex, m_targetUnitIndex, DEATH_MELT, -1);
                i32 laser = GetRandomNumber() % 2 + 1;
                CString name;
                name.Format("LEVEL_UFOHAZARDLASER%d", laser);
                PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), name);
                return 0;
            } else {
                tgt->SnapToLastTile(1);
                g_gameReg->GetTriggerMgr()
                    ->StartUnitDeath(m_targetPlayerIndex, m_targetUnitIndex, DEATH_KAROKE, -1);
                return 0;
            }
        }
    }

    double s = sin(m_orbitAngle);
    double c = cos(m_orbitAngle);
    double ox = m_orbitOffset.m_x;
    double oy = -m_orbitOffset.m_y;
    double dAngle = static_cast<double>(g_frameDelta) * m_orbitAngularVelocity;
    CWwdSpriteObject* mv = m_orbitCenterObject;
    double rotatedX = ox * c + oy * s;
    double rotatedY = ox * s - oy * c;
    m_position.Init(rotatedX, rotatedY);
    if (mv != NULL) {
        VEC2_SET(
            m_orbitCenter,
            static_cast<double>(mv->m_screenX),
            static_cast<double>(mv->m_screenY)
        );
    }
    m_position.m_x = m_orbitCenter.m_x + rotatedX;
    m_position.m_y = m_orbitCenter.m_y + rotatedY;
    m_orbitAngle = dAngle + m_orbitAngle;
    SET_SCREEN_POS(m_object, static_cast<i32>(m_position.m_x), static_cast<i32>(m_position.m_y));
    return 0;
}

RVA(0x000b1ee0, 0x11d)
int CSpotLight::Update() {
    if (m_object->m_score == 1) {
        double c = cos(m_orbitAngle);
        double s = sin(m_orbitAngle);
        double ox = m_orbitOffset.m_x;
        double oy = -m_orbitOffset.m_y;

        double dAngle = static_cast<double>(g_frameDelta) * m_orbitAngularVelocity;
        CWwdSpriteObject* focus = m_orbitCenterObject;
        VEC2_SET(m_position, oy * s - ox * c, ox * s + oy * c);
        if (focus) {
            VEC2_SET(
                m_orbitCenter,
                static_cast<double>(focus->m_screenX),
                static_cast<double>(focus->m_screenY)
            );
        }
        m_position.Init(m_orbitCenter.m_x + m_position.m_x, m_orbitCenter.m_y + m_position.m_y);
        m_orbitAngle = dAngle + m_orbitAngle;
    }
    if (g_gameReg->m_triggerMgr->UnitAt(m_targetPlayerIndex, m_targetUnitIndex) == NULL) {
        SET_ANIMATION_ACT("A");
    }
    return 0;
}

// @early-stop
RVA(0x000b2050, 0x295)
i32 CSpotLight::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM_OR_RETURN(
        ar,
        static_cast<CFileMemBase*>(ar),
        mode,
        typeId,
        object
    )
    CGruntzMgr* reg = g_gameReg;
    CGameWorld* world = reg->World();
    CFileMemBase* s = static_cast<CFileMemBase*>(ar);
    switch (mode) {
        case SERIAL_SAVE:
            s->Write(&m_orbitAngularVelocity, sizeof(m_orbitAngularVelocity));
            s->Write(&m_position.m_x, sizeof(m_position.m_x));
            s->Write(&m_position.m_y, sizeof(m_position.m_y));
            s->Write(&m_orbitCenter.m_x, sizeof(m_orbitCenter.m_x));
            s->Write(&m_orbitCenter.m_y, sizeof(m_orbitCenter.m_y));
            s->Write(&m_orbitOffset.m_x, sizeof(m_orbitOffset.m_x));
            s->Write(&m_orbitOffset.m_y, sizeof(m_orbitOffset.m_y));
            s->Write(&m_orbitAngle, sizeof(m_orbitAngle));
            g_serialCounter++;
            {
                i32 id = 0;
                if (m_orbitCenterObject != NULL) {
                    id = m_orbitCenterObject->GetObjectId();
                }
                s->Write(&id, sizeof(id));
            }
            s->Write(&m_targetPlayerIndex, sizeof(m_targetPlayerIndex));
            s->Write(&m_targetUnitIndex, sizeof(m_targetUnitIndex));
            s->Write(&m_storyMode, sizeof(m_storyMode));
            break;
        case SERIAL_LOAD:
            s->Read(&m_orbitAngularVelocity, sizeof(m_orbitAngularVelocity));
            s->Read(&m_position.m_x, sizeof(m_position.m_x));
            s->Read(&m_position.m_y, sizeof(m_position.m_y));
            s->Read(&m_orbitCenter.m_x, sizeof(m_orbitCenter.m_x));
            s->Read(&m_orbitCenter.m_y, sizeof(m_orbitCenter.m_y));
            s->Read(&m_orbitOffset.m_x, sizeof(m_orbitOffset.m_x));
            s->Read(&m_orbitOffset.m_y, sizeof(m_orbitOffset.m_y));
            s->Read(&m_orbitAngle, sizeof(m_orbitAngle));
            g_serialCounter++;
            {
                i32 id;
                s->Read(&id, sizeof(id));
                m_orbitCenterObject =
                    LookupSpriteObjectById(world->ChildGroup()->m_registeredGameObjectsById, id);
                if (m_orbitCenterObject == NULL && id != 0) {
                    return 0;
                }
            }
            s->Read(&m_targetPlayerIndex, sizeof(m_targetPlayerIndex));
            s->Read(&m_targetUnitIndex, sizeof(m_targetUnitIndex));
            s->Read(&m_storyMode, sizeof(m_storyMode));
            break;
        case SERIAL_POSTLOAD: {
            CWwdSpriteObject* o = m_object;
            CShadeTable* fill = reg->GetLightFxMgr()->GetShadeTable(o->GetPowerup());
            o->m_hasShadeOverride = true;
            o->m_shadeTable = fill;
            o->m_shadeMode = SHADE_DST_BY_SRC_16;
            break;
        }
    }
    return 1;
}

DATA(0x0021aea8)
i32 g_typeCounter = ACT_ID_FIRST;

// @early-stop
RVA(0x000b23a0, 0x3f8)
CKitchenSlime::CKitchenSlime(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(m_object, snapX, snapY, m_posX, m_posY)
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_KITCHEN_SLIME);
    m_tilePosition.m_y = snapY;
    m_tilePosition.m_x = snapX;

    m_object->SetSpeedX((m_object->m_speedX << TILE_SHIFT_PX) + TILE_HALF_PX);
    m_object->SetSpeedY((m_object->m_speedY << TILE_SHIFT_PX) + TILE_HALF_PX);
    if (m_object->m_screenX == m_object->m_speedX && m_object->m_screenY == m_object->m_speedY) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return;
    }
    m_object->m_extent.left = min(m_object->m_screenX, m_object->m_speedX);

    i32 exRight = m_object->m_speedX;
    exRight = max(m_object->m_screenX, exRight);
    m_object->m_extent.right = exRight;
    i32 exTop = m_object->m_speedY;
    exTop = min(m_object->m_screenY, exTop);
    m_object->m_extent.top = exTop;
    i32 exBottom = m_object->m_speedY;
    exBottom = max(m_object->m_screenY, exBottom);
    m_object->m_extent.bottom = exBottom;

    CImageSet* frameSet = Anim()->GetImageSet();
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
    if (LoadSprites() == 0) {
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
void CKitchenSlime::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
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

    CGruntzMgr* reg = g_gameReg;
    if (reg->GetEasyMode() == false || reg->GetGameMode() != GAMEMODE_QUESTZ) {
        CGameObject* lvl = Level();
        i32 playerIndex, unitIndex;
        CGrunt* ent = static_cast<CGrunt*>(reg->GetTriggerMgr()->FindGruntInArea(
            lvl->m_screenX,
            lvl->m_screenY,
            &lvl->m_area,
            &playerIndex,
            &unitIndex,
            static_cast<RECT*>(0)
        ));
        if (ent && ent->GetPowerupType() != GRUNT_INVULNERABLE) {
            (static_cast<CTriggerMgr*>(g_gameReg->GetTriggerMgr()))
                ->StartUnitDeath(playerIndex, unitIndex, DEATH_MELT, -1);
        }
    }

    CGameObject* lvl = Level();
    if (lvl->m_screenX == m_tilePosition.m_x && lvl->m_screenY == m_tilePosition.m_y
        && LoadSprites() == 0) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return 0;
    }

    double step = static_cast<double>(g_frameDelta) * m_speed;

    i32 newX;
    if (m_dirX > 0.0) {
        newX = static_cast<i32>(floor(m_posX += step));
        i32 tx = m_tilePosition.m_x;
        m_stepMag = fabs(m_posX - static_cast<double>(tx));

        CLAMP_UPPER_INPLACE(newX, tx);
    } else if (m_dirX < 0.0) {
        newX = static_cast<i32>(ceil(m_posX -= step));
        i32 tx = m_tilePosition.m_x;
        m_stepMag = fabs(m_posX - static_cast<double>(tx));
        if (newX < tx) {
            newX = tx;
        }
    } else {
        newX = static_cast<i32>(floor(m_posX));
    }

    i32 newY;
    if (m_dirY > 0.0) {
        newY = static_cast<i32>(floor(m_posY += step));
        i32 ty = m_tilePosition.m_y;
        m_stepMag = fabs(m_posY - static_cast<double>(ty));
        CLAMP_UPPER_INPLACE(newY, ty);
    } else if (m_dirY < 0.0) {
        newY = static_cast<i32>(ceil(m_posY -= step));
        i32 ty = m_tilePosition.m_y;
        m_stepMag = fabs(m_posY - static_cast<double>(ty));
        if (newY < ty) {
            newY = ty;
        }
    } else {
        newY = static_cast<i32>(floor(m_posY));
    }

    SET_SCREEN_POS(Level(), newX, newY);
    return 0;
}

RVA(0x000b2ff0, 0x11b)
i32 CKitchenSlime::SerializeDispatch(
    CFileMemBase* stream,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    CFileMemBase* s = stream;

    if (mode != SERIAL_SAVE) {
        if (mode == SERIAL_LOAD) {
            s->Read(&m_speed, sizeof(m_speed));
            s->Read(&m_posX, sizeof(m_posX));
            s->Read(&m_posY, sizeof(m_posY));
            s->Read(&m_dirX, sizeof(m_dirX));
            s->Read(&m_dirY, sizeof(m_dirY));
            s->Read(&m_tilePosition, sizeof(m_tilePosition));
            s->Read(&m_stepMag, sizeof(m_stepMag));
        }
    } else {
        s->Write(&m_speed, sizeof(m_speed));
        s->Write(&m_posX, sizeof(m_posX));
        s->Write(&m_posY, sizeof(m_posY));
        s->Write(&m_dirX, sizeof(m_dirX));
        s->Write(&m_dirY, sizeof(m_dirY));
        s->Write(&m_tilePosition, sizeof(m_tilePosition));
        s->Write(&m_stepMag, sizeof(m_stepMag));
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(stream, mode, typeId, object)
}

// @early-stop
RVA(0x000b3160, 0x35c)
i32 CKitchenSlime::LoadSprites() {
    i32 savedDir = Level()->GetSmarts();

    Coord tile;
    b32 found = false;
    i32 i = 0;
    while (found == false) {
        CGameObject* lvl = Level();
        i32 sw = lvl->GetSmarts();
        switch (static_cast<CardinalDir>(sw)) {
            case CARDINAL_NORTH: {
                Coord step;
                step.Set(m_tilePosition.m_x, m_tilePosition.m_y - 0x20);
                tile = step;
                break;
            }
            case CARDINAL_EAST: {
                Coord step;
                step.Set(m_tilePosition.m_x + 0x20, m_tilePosition.m_y);
                tile = step;
                break;
            }
            case CARDINAL_SOUTH: {
                Coord step;
                step.Set(m_tilePosition.m_x, m_tilePosition.m_y + 0x20);
                tile = step;
                break;
            }
            case CARDINAL_WEST: {
                Coord step;
                step.Set(m_tilePosition.m_x - 0x20, m_tilePosition.m_y);
                tile = step;
                break;
            }
        }

        i32 gx = tile.m_x >> TILE_SHIFT_PX;
        i32 gy = tile.m_y >> TILE_SHIFT_PX;
        CMapMgr* map = g_gameReg->GetTileGrid();
        i32 tileFlags = map->CellFlagsAt(gx, gy);

        if (tile.m_y >= lvl->m_extent.top && tile.m_x <= lvl->m_extent.right
            && tile.m_y <= lvl->m_extent.bottom && tile.m_x >= lvl->m_extent.left
            && !(tileFlags & BRICKZ_BLOCKED_MASK) && !(tileFlags & IDX(CELL_FLAG_SPECIAL))) {
            found = true;
        } else {
            if (++i > 4) {
                return 0;
            }

            if (lvl->m_direction == 1) {
                lvl->SetSmarts(sw - 1);
                if (Level()->GetSmarts() <= 0) {
                    Level()->SetSmarts(4);
                }
            } else {
                lvl->SetSmarts(lvl->GetSmarts() + 1);
                if (Level()->GetSmarts() > 4) {
                    Level()->SetSmarts(1);
                }
            }
        }
    }

    m_posX = 0;
    m_posY = 0;
    b32 changed = (Level()->GetSmarts() != savedDir);
    switch (static_cast<CardinalDir>(Level()->GetSmarts())) {
        case CARDINAL_NORTH:
            m_dirX = 0.0;
            m_dirY = -1.0;
            m_posY = -m_stepMag;
            if (changed) {
                Anim()->SetImageSetByName("LEVEL_KITCHENSLIME_NORTH");
            }
            break;
        case CARDINAL_EAST:
            m_dirX = 1.0;
            m_dirY = 0.0;
            m_posX = m_stepMag;
            if (changed) {
                Anim()->SetImageSetByName("LEVEL_KITCHENSLIME_EAST");
            }
            break;
        case CARDINAL_SOUTH:
            m_dirX = 0.0;
            m_dirY = 1.0;
            m_posY = m_stepMag;
            if (changed) {
                Anim()->SetImageSetByName("LEVEL_KITCHENSLIME_SOUTH");
            }
            break;
        case CARDINAL_WEST:
            m_dirX = -1.0;
            m_dirY = 0.0;
            m_posX = -m_stepMag;
            if (changed) {
                Anim()->SetImageSetByName("LEVEL_KITCHENSLIME_WEST");
            }
            break;
    }

    m_posX = static_cast<double>(Level()->m_screenX) + m_posX;
    m_posY = static_cast<double>(Level()->m_screenY) + m_posY;

    u32 time;
    if (Level()->GetLogicRecord()->GetSpeed() != 0) {
        time = Level()->GetLogicRecord()->GetSpeed();
    } else {
        time = g_buteMgr.GetDword("Hazardz", "KitchenSlimeTimePerTile", 1000);
    }

    m_tilePosition = tile;
    m_speed = 32.0 / static_cast<double>(time);

    if (changed != false) {
        Anim()->SetImageFrame(1);
    }
    m_stepMag = 0.0;
    return 1;
}

// @early-stop
RVA(0x000b35a0, 0x401)
CPathHazard::CPathHazard(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {

    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(m_object, snapX, snapY, m_posX, m_posY)
    CWwdSpriteObject* h = m_object;
    h->SetSortKey(SORTKEY_ACTOR);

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
    while (i < 13) {
        if (found != false) {
            break;
        }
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

    if (StartWaypointMovement() == 0) {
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

RVA(0x000b4020, 0x26c)
i32 CPathHazard::UpdateMovement() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    CWwdSpriteObject* obj = m_object;

    RECT rect;
    rect.left = obj->m_screenX - obj->GetFrameImage()->GetAnchorX() + 7;
    rect.right = obj->GetFrameImage()->GetAnchorX() + obj->m_screenX - 7;
    rect.top = obj->m_screenY - obj->GetFrameImage()->GetAnchorY() + 7;
    rect.bottom = obj->GetFrameImage()->GetAnchorY() + obj->m_screenY - 7;

    CGruntzMgr* reg = g_gameReg;
    if (reg->GetEasyMode() == false || reg->GetGameMode() != GAMEMODE_QUESTZ) {
        i32 playerIndex, unitIndex;
        CGrunt* ent = reg->GetTriggerMgr()->FindGruntInArea(
            obj->m_screenX,
            obj->m_screenY,
            &obj->m_area,
            &playerIndex,
            &unitIndex,
            &rect
        );
        if (ent != NULL && ent->GetPowerupType() != GRUNT_INVULNERABLE) {

            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ || playerIndex == 0) {
                if (this->OnGruntContact(playerIndex, unitIndex) == 0) {
                    return 0;
                }
            }
        }
    }

    CWwdSpriteObject* sprite = m_object;
    if (sprite->m_screenX == m_targetX) {
        i32 wy = m_targetY;
        if (sprite->m_screenY == wy) {

            m_posX = static_cast<double>(m_targetX);
            m_posY = static_cast<double>(wy);
            this->AdvanceWaypoint();
            i32 pauseMs = m_object->GetDamage();
            if (pauseMs > 0) {
                m_waypointPauseTimer.Start(pauseMs);
                SET_ANIMATION_ACT("B");
                return 0;
            }
            this->StartWaypointMovement();
            return 0;
        }
    }

    double step = static_cast<double>(g_frameDelta) * m_speed;
    m_posX = m_posX + step * m_unitX;
    m_posY = m_posY + static_cast<double>(g_frameDelta) * m_unitY * m_speed;
    i32 newX = static_cast<i32>((m_roundBiasX + m_posX));
    i32 newY = static_cast<i32>((m_roundBiasY + m_posY));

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
    if (m_flashActive != false) {
        i32 idx = 5;
        if (!m_flashTimer.Expired()) {
            if (static_cast<u32>(g_period200CountdownMs) >= 0x64) {
                idx = 0;
            }
        } else {
            m_flashActive = false;
        }
        CShadeTable* frame = g_gameReg->GetLightFxMgr()->GetShadeTable(idx);
        CWwdSpriteObject* spr = m_object;
        spr->SetDrawFillReversed(SHADE_DST_BY_SRC_16, frame);
    }
    CPathHazard::UpdateMovement();
    return 0;
}

RVA(0x000b43f0, 0x1c7)
i32 CPathHazard::UpdateWaypointPause() {
    if (m_flashActive != false) {
        i32 sel = 5;
        i64 elapsed = static_cast<i64>(g_frameTime) - m_flashTimer.GetStartTime();

        if (elapsed < m_flashTimer.GetInterval()) {
            if (static_cast<u32>(g_period200CountdownMs) >= 0x64) {
                sel = 0;
            }
        } else {
            m_flashActive = false;
        }
        CShadeTable* frame = g_gameReg->GetLightFxMgr()->GetShadeTable(sel);
        CWwdSpriteObject* o = m_object;
        o->SetDrawFill(SHADE_DST_BY_SRC_16, frame);
    }

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    CWwdSpriteObject* obj = m_object;
    RECT rect;
    rect.left = obj->m_screenX - obj->GetFrameImage()->GetAnchorX() + 7;
    rect.right = obj->GetFrameImage()->GetAnchorX() + obj->m_screenX - 7;
    rect.top = obj->m_screenY - obj->GetFrameImage()->GetAnchorY() + 7;
    rect.bottom = obj->GetFrameImage()->GetAnchorY() + obj->m_screenY - 7;

    CGruntzMgr* reg = g_gameReg;
    if (reg->GetEasyMode() != false && reg->GetGameMode() == GAMEMODE_QUESTZ) {

    } else {
        i32 playerIndex, unitIndex;
        CGrunt* ent = reg->GetTriggerMgr()->FindGruntInArea(
            obj->m_screenX,
            obj->m_screenY,
            &obj->m_area,
            &playerIndex,
            &unitIndex,
            &rect
        );
        if (ent != NULL && ent->GetPowerupType() != GRUNT_INVULNERABLE) {

            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ || playerIndex == 0) {
                if (this->OnGruntContact(playerIndex, unitIndex) == 0) {
                    return 0;
                }
            }
        }
    }

    CGruntzMgr* tableReg = g_gameReg;
    i64 pauseElapsed = static_cast<i64>(g_frameTime) - m_waypointPauseTimer.GetStartTime();
    if (pauseElapsed >= m_waypointPauseTimer.GetInterval()) {
        CShadeTable* frame = tableReg->GetLightFxMgr()->GetShadeTable(5);
        CWwdSpriteObject* o = m_object;
        o->SetDrawFill(SHADE_DST_BY_SRC_16, frame);
        this->StartWaypointMovement();
        SET_ANIMATION_ACT("A");
        m_flashActive = false;
    }
    return 0;
}

RVA(0x000b4640, 0x104)
i32 CRainCloud::OnGruntContact(i32 playerIndex, i32 unitIndex) {
    m_flashActive = true;
    m_flashTimer.m_interval =
        static_cast<i64>(g_buteMgr.GetDword("Hazardz", "RainCloudFlashTime", 0x7d0));
    m_flashTimer.m_start = static_cast<i64>(g_frameTime);
    g_gameReg->GetTriggerMgr()->StartUnitDeath(playerIndex, unitIndex, DEATH_ELECTROCUTE, -1);

    CWwdSpriteObject* obj = m_object;
    CGruntzMgr* reg = g_gameReg;
    if (::PtInRect(reg->GetViewBounds(), obj->m_screenX, obj->m_screenY)) {
        PlayRegistryCueIfElapsed(reg->World()->SoundRegistry(), "LEVEL_CLOUDHAZARDKILL");
    }
    return 1;
}

RVA(0x000b47a0, 0x27)
i32 CPathHazard::AdvanceWaypoint() {
    i32 next = m_waypointIndex + 1;
    m_waypointIndex = next;
    if (next >= m_waypointCount) {
        m_waypointIndex = 0;
    }
    return 1;
}

RVA(0x000b47e0, 0x170)
i32 CPathHazard::StartWaypointMovement() {
    CWwdSpriteObject* obj = m_object;
    i32 idx = m_waypointIndex;
    i32 wx = m_waypoints[idx].m_x;
    m_targetX = wx;
    i32 wy = m_waypoints[idx].m_y;
    m_targetY = wy;

    double dx = static_cast<double>(m_targetX) - static_cast<double>(obj->m_screenX);
    double dy = static_cast<double>(m_targetY) - static_cast<double>(obj->m_screenY);
    double len = sqrt(dx * dx + dy * dy);
    double ux = dx / len;
    double uy = dy / len;

    m_speed = 1.0 / (static_cast<double>(obj->GetLogicRecord()->GetSpeed()) * 0.03125);
    m_posX = static_cast<double>(obj->m_screenX);
    m_posY = static_cast<double>(obj->m_screenY);
    m_unitX = ux;
    m_unitY = uy;

    ROUND_BIAS_FOR_SIGN(m_roundBiasX, ux);

    ROUND_BIAS_FOR_SIGN(m_roundBiasY, uy);
    return 1;
}

RVA(0x000b49b0, 0xa8)
CRainCloud::CRainCloud(CGameObject* obj) : CPathHazard(obj) {
    CWwdSpriteObject* o = m_object;
    CShadeTable* n = g_gameReg->GetLightFxMgr()->GetShadeTable(5);
    o->SetDrawFill(SHADE_DST_BY_SRC_16, n);
    SwitchAnimationByName("LEVEL_RAINCLOUD", 0);
    SET_OBJECT_AREA(1)
}

RVA(0x000b4a90, 0x145)
CUFO::CUFO(CGameObject* obj) : CPathHazard(obj) {
    i32 sx = m_object->m_screenX;
    i32 sy = m_object->m_screenY;
    SwitchAnimationByName("LEVEL_UFO", 0);
    for (i32 i = 0; i < 2; ++i) {
        CWwdSpriteObject* sl =
            g_gameReg->World()
                ->ChildGroup()
                ->CreateSprite(0, sx, sy, 0, "SpotLight", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
        if (sl != NULL) {
            sl->SetImageSetByName("LEVEL_SPOTLIGHT");
            CLogicRecord* sub = sl->GetLogicRecord();
            sl->SetScore(1);
            sl->m_direction = 0;
            sl->SetSmarts(2);
            sl->SetPowerup(0);
            sl->SetPoints(i);
            sl->SetDamage(m_object->GetFaceDirection());
            sub->Dispatch(sl);

            (static_cast<CSpotLight*>(sl->GetLogicRecord()->UserLogic()))->m_orbitCenterObject =
                m_object;
        }
    }
    CWwdSpriteObject* o = m_object;
    SET_DRAW_FILL_FRACTION(o, SHADE_ALPHA_16, 0x80);
    CLEAR_OBJECT_AREA
}

RVA(0x000b4c40, 0x4b)
i32 CUFO::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (!CPathHazard::SerializeDispatch(ar, mode, typeId, object)) {
        return 0;
    }
    if (mode == SERIAL_POSTLOAD) {
        CWwdSpriteObject* o = m_object;
        o->m_hasShadeOverride = true;
        o->m_shadeMode = static_cast<ShadeMode>(mode);
        o->m_fillFraction = 0x80;
    }
    return 1;
}

RVA(0x000b4cb0, 0x56)
i32 CRainCloud::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (!CPathHazard::SerializeDispatch(ar, mode, typeId, object)) {
        return 0;
    }
    if (mode == SERIAL_POSTLOAD) {
        CShadeTable* x = g_gameReg->GetLightFxMgr()->GetShadeTable(5);
        CWwdSpriteObject* o = m_object;
        o->SetDrawFill(SHADE_DST_BY_SRC_16, x);
    }
    return 1;
}

RVA(0x000b4d30, 0x287)
i32 CPathHazard::SerializeDispatch(
    CFileMemBase* stream,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    CFileMemBase* s = stream;
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM_OR_RETURN(
        stream,
        static_cast<CFileMemBase*>(stream),
        mode,
        typeId,
        object
    )
    m_waypointPauseTimer.Serialize(s, mode, typeId, object);
    m_flashTimer.Serialize(s, mode, typeId, object);
    if (mode != SERIAL_SAVE) {
        if (mode == SERIAL_LOAD) {
            s->Read(&m_speed, sizeof(m_speed));
            s->Read(&m_posX, sizeof(m_posX));
            s->Read(&m_posY, sizeof(m_posY));
            s->Read(&m_unitX, sizeof(m_unitX));
            s->Read(&m_unitY, sizeof(m_unitY));
            s->Read(&m_roundBiasX, sizeof(m_roundBiasX));
            s->Read(&m_roundBiasY, sizeof(m_roundBiasY));
            CPathWaypoint* p = m_waypoints;
            i32 n = 13;
            do {
                s->Read(p, sizeof(*p));
                p += 1;
            } while (--n != 0);
            s->Read(&m_waypointIndex, sizeof(m_waypointIndex));
            s->Read(&m_targetX, sizeof(m_targetX));
            s->Read(&m_targetY, sizeof(m_targetY));
            s->Read(&m_waypointCount, sizeof(m_waypointCount));
            s->Read(&m_flashActive, sizeof(m_flashActive));
        }
    } else {
        s->Write(&m_speed, sizeof(m_speed));
        s->Write(&m_posX, sizeof(m_posX));
        s->Write(&m_posY, sizeof(m_posY));
        s->Write(&m_unitX, sizeof(m_unitX));
        s->Write(&m_unitY, sizeof(m_unitY));
        s->Write(&m_roundBiasX, sizeof(m_roundBiasX));
        s->Write(&m_roundBiasY, sizeof(m_roundBiasY));
        CPathWaypoint* p = m_waypoints;
        i32 n = 13;
        do {
            s->Write(p, sizeof(*p));
            p += 1;
        } while (--n != 0);
        s->Write(&m_waypointIndex, sizeof(m_waypointIndex));
        s->Write(&m_targetX, sizeof(m_targetX));
        s->Write(&m_targetY, sizeof(m_targetY));
        s->Write(&m_waypointCount, sizeof(m_waypointCount));
        s->Write(&m_flashActive, sizeof(m_flashActive));
    }
    return 1;
}

RVA(0x000b5070, 0x5)
i32 CPathHazard::HandleMovementAct() {
    return UpdateMovement();
}

RVA(0x000b5080, 0x5)
i32 CPathHazard::HandlePauseAct() {
    return UpdateWaypointPause();
}
