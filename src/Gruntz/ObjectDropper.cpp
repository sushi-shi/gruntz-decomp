#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ObjectDropper.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActId.h>
#include <Gruntz/ActName.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CardinalDir.h>
#include <Gruntz/EffectLogic.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LightMgr.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/State.h>
#include <Gruntz/TileSnapMacros.h>
#include <Logic/UserLogic.h>
#include <RectMacros.h>
#include <Wap/CImage.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/AniAdvanceCursor.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/RenderStateInline.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <string.h>

RVA(0x000c5630, 0xf4)
i32 ObjectDropper(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CObjectDropper)
}

RVA(0x000c5770, 0xf1)
i32 DroppedObject(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CDroppedObject)
}

RVA(0x000c58b0, 0xf1)
i32 DroppedObjectShadow(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CDroppedObjectShadow)
}

RVA(0x000c59f0, 0x3e3)
CObjectDropper::CObjectDropper(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SwitchAnimationByName("LEVEL_OBJECTDROPPER", false);
    SET_ANIMATION_ACT("A");
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    SNAP_OBJECT_TO_TILE_CENTER_DOUBLE_POS(m_object, snapX, snapY, m_posX, m_posY)
    m_object->SetSortKey(SORTKEY_ACTOR_FRONT);

    CImageSet* imageSet = m_wwdObject->GetImageSet();
    if (imageSet != NULL) {
        CString name;
        name = imageSet->GetName();
        if (name.Compare("LEVEL_OBJECTDROPPER_NORTH") == 0) {
            m_object->m_direction = IDX(CARDINAL_NORTH);
            m_travelDx = 0;
            m_travelDy = -1;
        } else if (name.Compare("LEVEL_OBJECTDROPPER_EAST") == 0) {
            m_object->m_direction = IDX(CARDINAL_EAST);
            m_travelDx = 1;
            m_travelDy = 0;
        } else if (name.Compare("LEVEL_OBJECTDROPPER_SOUTH") == 0) {
            m_object->m_direction = IDX(CARDINAL_SOUTH);
            m_travelDx = 0;
            m_travelDy = 1;
        } else if (name.Compare("LEVEL_OBJECTDROPPER_WEST") == 0) {
            m_object->m_direction = IDX(CARDINAL_WEST);
            m_travelDx = -1;
            m_travelDy = 0;
        }
    }

    u32 timePerTile = g_ButeMgr.GetDword("Hazardz", "ObjectDropperTimePerTile", 1000);
    m_speed = static_cast<double>(TILE_SIZE_PX) / timePerTile;
    m_dropScope = OBJECT_DROP_ALL_PLAYERS;
    m_lastDropPlayerIndex = IDX(PLAYER_SLOT_NONE);
    m_lastDropUnitIndex = TM_UNIT_NONE;
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        m_dropScope = OBJECT_DROP_PLAYER_ZERO_ONLY;
    }
    m_object->SetShadeOverride(
        SHADE_DST_BY_SRC_16,
        g_pGruntzMgr->GetLightMgr()->GetShadeTable(LMCT_BLACK)
    );
    m_dropTiming.Clear();
    SET_HIT_RECT(1)
}

RVA_DYNINIT(0x000c5ee0, 0xa, CObjectDropper::m_stateMap)
RVA_DYNINIT(0x000c5f00, 0x15, CObjectDropper::m_stateMap)
RVA_DYNINIT(0x000c5f30, 0xe, CObjectDropper::m_stateMap)
RVA_DYNINIT(0x000c5f50, 0x1f, CObjectDropper::m_stateMap)
DATA(0x0024be90)
CActReg CObjectDropper::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000c5f80, 0x102)
void CObjectDropper::ProcessState(u32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000c60e0, 0x18d)
void CObjectDropper::BuildStateMap() {
    ACT_NAME_ID(id, "A")
    CObjectDropper::m_stateMap[id] = static_cast<CActHandler>(&CObjectDropper::Idle);
}

RVA(0x000c62e0, 0x2dd)
i32 CObjectDropper::Idle() {
    if (m_dropTiming.Expired() && !g_pGruntzMgr->IsEasyMode()) {
        CSprite* object = m_object;
        RECT box;
        SET_RECT_XY_EXTENTS(
            box,
            object->m_screenX - object->GetFrameImage()->GetAnchorX() + GRUNT_BODY_HALF_PX,
            object->m_screenX + object->GetFrameImage()->GetAnchorX() - GRUNT_BODY_HALF_PX,
            object->m_screenY - object->GetFrameImage()->GetAnchorY() + GRUNT_BODY_HALF_PX,
            object->m_screenY + object->GetFrameImage()->GetAnchorY() - GRUNT_BODY_HALF_PX
        );
        i32 playerIndex;
        i32 unitIndex;
        CGrunt* grunt = g_pGruntzMgr->GetGruntMgr()->FindGruntInArea(
            object->m_screenX,
            object->m_screenY,
            &object->m_hitRect,
            &playerIndex,
            &unitIndex,
            &box
        );
        if (grunt != NULL
            && (m_lastDropPlayerIndex != playerIndex || m_lastDropUnitIndex != unitIndex)
            && (m_dropScope == OBJECT_DROP_ALL_PLAYERS || playerIndex == 0)) {
            CDynamic* target = grunt->GetSpriteObject();
            i32 x = target->m_screenX;
            i32 y = target->m_screenY;
            i32 cellFlags =
                g_pGruntzMgr->GetMapMgr()->CellFlagsAt(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX);
            if ((cellFlags & IDX(CELL_FLAG_DEATH)) == 0) {
                g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                    0,
                    x,
                    y,
                    0,
                    "DroppedObjectShadow",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                m_lastDropPlayerIndex = playerIndex;
                m_lastDropUnitIndex = unitIndex;
                m_dropTiming.Start(g_ButeMgr.GetDword("Hazardz", "ObjectDropperDelay", 1000));
            }
        }
    }

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    double drift = g_frameDelta * m_speed;
    if (m_travelDx > 0) {
        m_posX += drift;
        if (m_posX >= g_pGruntzMgr->World()->GetLevel()->m_mainPlane->GetPlanePixelWidth()) {
            m_posX = 0.0;
            m_lastDropPlayerIndex = IDX(PLAYER_SLOT_NONE);
            m_lastDropUnitIndex = TM_UNIT_NONE;
        }
    } else if (m_travelDx < 0) {
        m_posX -= drift;
        if (m_posX < 0.0) {
            m_posX = g_pGruntzMgr->World()->GetLevel()->m_mainPlane->GetPlanePixelWidth() - 1;
            m_lastDropPlayerIndex = IDX(PLAYER_SLOT_NONE);
            m_lastDropUnitIndex = TM_UNIT_NONE;
        }
    }
    if (m_travelDy > 0) {
        m_posY += drift;
        if (m_posY > g_pGruntzMgr->World()->GetLevel()->m_mainPlane->GetPlanePixelHeight()) {
            m_posY = 0.0;
            m_lastDropPlayerIndex = IDX(PLAYER_SLOT_NONE);
            m_lastDropUnitIndex = TM_UNIT_NONE;
        }
    } else if (m_travelDy < 0) {
        m_posY -= drift;
        if (m_posY < 0.0) {
            m_posY = g_pGruntzMgr->World()->GetLevel()->m_mainPlane->GetPlanePixelHeight() - 1;
            m_lastDropPlayerIndex = IDX(PLAYER_SLOT_NONE);
            m_lastDropUnitIndex = TM_UNIT_NONE;
        }
    }

    m_object->SetScreenX(static_cast<i32>(m_posX));
    m_object->SetScreenY(static_cast<i32>(m_posY));
    return 0;
}

RVA(0x000c6680, 0x1b4)
b32 CObjectDropper::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)

    m_dropTiming.Archive(ar, mode, typeId, object);

    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_speed, sizeof(m_speed));
            ar->Write(&m_posX, sizeof(m_posX));
            ar->Write(&m_posY, sizeof(m_posY));
            ar->Write(&m_travelDx, sizeof(m_travelDx));
            ar->Write(&m_travelDy, sizeof(m_travelDy));
            ar->Write(&m_lastDropPlayerIndex, sizeof(m_lastDropPlayerIndex));
            ar->Write(&m_lastDropUnitIndex, sizeof(m_lastDropUnitIndex));
            ar->Write(&m_dropScope, sizeof(m_dropScope));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_speed, sizeof(m_speed));
            ar->Read(&m_posX, sizeof(m_posX));
            ar->Read(&m_posY, sizeof(m_posY));
            ar->Read(&m_travelDx, sizeof(m_travelDx));
            ar->Read(&m_travelDy, sizeof(m_travelDy));
            ar->Read(&m_lastDropPlayerIndex, sizeof(m_lastDropPlayerIndex));
            ar->Read(&m_lastDropUnitIndex, sizeof(m_lastDropUnitIndex));
            ar->Read(&m_dropScope, sizeof(m_dropScope));
            break;
        case SERIAL_POSTLOAD:
            m_object->SetShadeOverride(
                SHADE_DST_BY_SRC_16,
                g_pGruntzMgr->GetLightMgr()->GetShadeTable(LMCT_BLACK)
            );
            break;
    }
    return true;
}

RVA(0x000c68b0, 0x1f5)
CDroppedObject::CDroppedObject(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetImageSetByName("LEVEL_OBJECTDROPPER_OBJECT");
    SwitchAnimationByName("LEVEL_DROPPEDOBJECT", false);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    i32 landX = (ScreenPos(m_object).x & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 landY = (ScreenPos(m_object).y & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_landY = landY;
    m_object->SetScreenX(landX);
    m_object->SetScreenY(landY - g_ButeMgr.GetInt("Hazardz", "DroppedObjectYOffset", 320));
    m_fallY = m_object->GetScreenY();
    GetOwnObject()->SetSortKey(SORTKEY_ACTOR_FRONT);
    u32 timePerTile = g_ButeMgr.GetDword("Hazardz", "DroppedObjectTimePerTile", 1000);
    m_fallSpeed = static_cast<double>(TILE_SIZE_PX) / timePerTile;
}

RVA_DYNINIT(0x000c6b30, 0xa, CDroppedObject::m_stateMap)
RVA_DYNINIT(0x000c6b50, 0x15, CDroppedObject::m_stateMap)
RVA_DYNINIT(0x000c6b80, 0xe, CDroppedObject::m_stateMap)
RVA_DYNINIT(0x000c6ba0, 0x1f, CDroppedObject::m_stateMap)
DATA(0x0024bed8)
CActReg CDroppedObject::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000c6bd0, 0x102)
void CDroppedObject::ProcessState(u32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000c6d30, 0x2ac)
void CDroppedObject::BuildStateMap() {
    ACT_NAME_ID(id, "A")
    CDroppedObject::m_stateMap[id] = static_cast<CActHandler>(&CDroppedObject::Dropping);

    ACT_NAME_ID(id2, "B")
    CDroppedObject::m_stateMap[id2] = static_cast<CActHandler>(&CDroppedObject::Hit);
}

RVA(0x000c7090, 0x230)
i32 CDroppedObject::Dropping() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    m_fallY += g_frameDelta * m_fallSpeed;
    i32 screenY = static_cast<i32>(m_fallY + 0.5);
    if (screenY > m_landY) {
        i32 x = m_object->m_screenX;
        i32 cellFlags =
            g_pGruntzMgr->GetMapMgr()->CellFlagsAt(x >> TILE_SHIFT_PX, m_landY >> TILE_SHIFT_PX);
        if ((cellFlags & IDX(CELL_FLAG_WATER | CELL_FLAG_WATER_EDGE)) == 0) {
            if ((cellFlags & IDX(CELL_FLAG_DEATH)) != 0) {
                // Retail bug: this is never true, since the death flag is set here, too.
                // CProjectile asks for the one flag with &. An object that lands in a hole makes a
                // splash and does not vanish in it.
                if (cellFlags == IDX(CELL_FLAG_HOLE)) {
                    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                } else {
                    switch (g_pGruntzMgr->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            // Retail bug: there is no break behind this. An object that falls into
                            // the depth of these areas also makes the splash of the others; that
                            // of CProjectile does not.
                            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                            // fall through
                        default:
                            if (::PtInRect(g_pGruntzMgr->GetViewBounds(), x, m_landY)) {
                                CreateParticlez(
                                    g_pGruntzMgr->World()->GetDynamicMgr(),
                                    x,
                                    m_landY,
                                    "LEVEL_DEATHSPLASH",
                                    "LEVEL_DEATHSPLASH"
                                );
                            }
                            break;
                        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
                            break;
                    }
                }
            }
        } else {
            if (::PtInRect(g_pGruntzMgr->GetViewBounds(), x, m_landY)) {
                CreateParticlez(
                    g_pGruntzMgr->World()->GetDynamicMgr(),
                    x,
                    m_landY,
                    "GAME_WATER",
                    "GAME_WATER"
                );
            }
        }
        SwitchAnimationByName("LEVEL_DROPPEDOBJECTHIT", false);
        SET_ANIMATION_ACT("B");
        g_pGruntzMgr->GetGruntMgr()->AffectGruntzInRadius(
            m_object->m_screenX,
            m_landY,
            1,
            GRUNT_AREA_EFFECT_SQUASH,
            IDX(PLAYER_SLOT_NONE)
        );
        return 0;
    }
    m_object->m_screenY = screenY;
    return 0;
}

RVA(0x000c7350, 0x39)
i32 CDroppedObject::Hit() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000c73a0, 0xb5)
b32 CDroppedObject::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_fallSpeed, sizeof(m_fallSpeed));
            ar->Write(&m_fallY, sizeof(m_fallY));
            ar->Write(&m_landY, sizeof(m_landY));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_fallSpeed, sizeof(m_fallSpeed));
            ar->Read(&m_fallY, sizeof(m_fallY));
            ar->Read(&m_landY, sizeof(m_landY));
            break;
    }
    return true;
}

RVA(0x000c7490, 0x1a6)
CDroppedObjectShadow::CDroppedObjectShadow(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetImageSetByName("LEVEL_OBJECTDROPPER_SHADOW");
    SwitchAnimationByName("LEVEL_DROPPEDOBJECTSHADOW", false);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    m_object->SetShadeOverride(
        SHADE_DST_BY_SRC_16,
        g_pGruntzMgr->GetLightMgr()->GetShadeTable(LMCT_BLACK)
    );
    m_object->SetSortKey(SORTKEY_ACTOR_BEHIND);
}

RVA_DYNINIT(0x000c76b0, 0xa, CDroppedObjectShadow::m_stateMap)
RVA_DYNINIT(0x000c76d0, 0x15, CDroppedObjectShadow::m_stateMap)
RVA_DYNINIT(0x000c7700, 0xe, CDroppedObjectShadow::m_stateMap)
RVA_DYNINIT(0x000c7720, 0x1f, CDroppedObjectShadow::m_stateMap)
DATA(0x0024bf00)
CActReg CDroppedObjectShadow::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000c7750, 0x102)
void CDroppedObjectShadow::ProcessState(u32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000c78b0, 0x18d)
void CDroppedObjectShadow::BuildStateMap() {
    ACT_NAME_ID(id, "A")
    CDroppedObjectShadow::m_stateMap[id] = static_cast<CActHandler>(&CDroppedObjectShadow::Idle);
}

RVA(0x000c7ab0, 0x67)
i32 CDroppedObjectShadow::Idle() {
    i32 event = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (event == ANIM_EVENT_EFFECT_FRAME) {
        g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            m_object->m_screenX,
            m_object->m_screenY,
            0,
            "DroppedObject",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
    }
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000c7b40, 0x76)
b32 CDroppedObjectShadow::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode == SERIAL_POSTLOAD) {
        m_object->SetShadeOverride(
            SHADE_DST_BY_SRC_16,
            g_pGruntzMgr->GetLightMgr()->GetShadeTable(LMCT_BLACK)
        );
    }
    return true;
}

RVA_COMPGEN(0x000c7be0, 0x5, ??_9@$BBM@AE)
