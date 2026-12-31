#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/DroppedObject.h>

#include <DDrawMgr/DDrawChildGroup.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActName.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CardinalDir.h>
#include <Gruntz/DroppedObjectShadow.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LightFxMgr.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/ObjectDropper.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/State.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <string.h>

RVA(0x000c5630, 0xf4)
i32 DispatchObjectDropperLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CObjectDropper)
}

RVA(0x000c5770, 0xf1)
i32 DispatchDroppedObjectLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CDroppedObject)
}

RVA(0x000c58b0, 0xf1)
i32 DispatchDroppedObjectShadowLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CDroppedObjectShadow)
}

// @early-stop
RVA(0x000c59f0, 0x3e3)
CObjectDropper::CObjectDropper(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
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

    u32 timePerTile = g_buteMgr.GetDword("Hazardz", "ObjectDropperTimePerTile", 1000);
    m_scrollMode = OBJECT_DROP_ALL_PLAYERS;
    m_lastDropPlayerIndex = -1;
    m_lastDropUnitIndex = -1;
    m_speed = static_cast<double>(TILE_SIZE_PX) / timePerTile;
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        m_scrollMode = OBJECT_DROP_PLAYER_ZERO_ONLY;
    }
    m_object->SetDrawFill(
        SHADE_DST_BY_SRC_16,
        g_gameReg->GetLightFxMgr()->GetShadeTable(LMCT_BLACK)
    );
    m_dropTiming.Clear();
    SET_OBJECT_AREA(1)
}

RVA_DYNINIT(0x000c5ee0, 0xa, CActRegPool<CObjectDropper>::s_table)
RVA_DYNINIT(0x000c5f00, 0x15, CActRegPool<CObjectDropper>::s_table)
RVA_DYNINIT(0x000c5f30, 0xe, CActRegPool<CObjectDropper>::s_table)
RVA_DYNINIT(0x000c5f50, 0x1f, CActRegPool<CObjectDropper>::s_table)
template<> DATA(0x0024be90)
CActReg CActRegPool<CObjectDropper>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000c5f80, 0x102)
void CObjectDropper::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000c60e0, 0x18d)
void CObjectDropper::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CObjectDropper>::s_table[id] = static_cast<CActHandler>(&CObjectDropper::Update);
}

RVA(0x000c62e0, 0x2dd)
i32 CObjectDropper::Update() {
    if (m_dropTiming.Expired()
        && (g_gameReg->GetEasyMode() == false || g_gameReg->GetGameMode() != GAMEMODE_QUESTZ)) {
        CWwdSpriteObject* object = m_object;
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
        CGrunt* grunt = g_gameReg->GetTriggerMgr()->FindGruntInArea(
            object->m_screenX,
            object->m_screenY,
            &object->m_area,
            &playerIndex,
            &unitIndex,
            &box
        );
        if (grunt != NULL
            && (m_lastDropPlayerIndex != playerIndex || m_lastDropUnitIndex != unitIndex)
            && (m_scrollMode == OBJECT_DROP_ALL_PLAYERS || playerIndex == 0)) {
            CGameObject* target = grunt->GetSpriteObject();
            i32 x = target->m_screenX;
            i32 y = target->m_screenY;
            i32 cellFlags =
                g_gameReg->GetTileGrid()->CellFlagsAt(x >> TILE_SHIFT_PX, y >> TILE_SHIFT_PX);
            if ((cellFlags & IDX(CELL_FLAG_SPECIAL)) == 0) {
                g_gameReg->World()->ChildGroup()->CreateSprite(
                    0,
                    x,
                    y,
                    0,
                    "DroppedObjectShadow",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                m_lastDropPlayerIndex = playerIndex;
                m_lastDropUnitIndex = unitIndex;
                m_dropTiming.Start(g_buteMgr.GetDword("Hazardz", "ObjectDropperDelay", 1000));
            }
        }
    }

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    double drift = g_frameDelta * m_speed;
    if (m_travelDx > 0) {
        m_posX += drift;
        if (m_posX >= g_gameReg->World()->GetLevel()->m_mainPlane->GetPlanePixelWidth()) {
            m_posX = 0.0;
            m_lastDropPlayerIndex = -1;
            m_lastDropUnitIndex = -1;
        }
    } else if (m_travelDx < 0) {
        m_posX -= drift;
        if (m_posX < 0.0) {
            m_posX = g_gameReg->World()->GetLevel()->m_mainPlane->GetPlanePixelWidth() - 1;
            m_lastDropPlayerIndex = -1;
            m_lastDropUnitIndex = -1;
        }
    }
    if (m_travelDy > 0) {
        m_posY += drift;
        if (m_posY > g_gameReg->World()->GetLevel()->m_mainPlane->GetPlanePixelHeight()) {
            m_posY = 0.0;
            m_lastDropPlayerIndex = -1;
            m_lastDropUnitIndex = -1;
        }
    } else if (m_travelDy < 0) {
        m_posY -= drift;
        if (m_posY < 0.0) {
            m_posY = g_gameReg->World()->GetLevel()->m_mainPlane->GetPlanePixelHeight() - 1;
            m_lastDropPlayerIndex = -1;
            m_lastDropUnitIndex = -1;
        }
    }

    SET_SCREEN_POS(m_object, static_cast<i32>(m_posX), static_cast<i32>(m_posY));
    return 0;
}

RVA(0x000c6680, 0x1b4)
b32 CObjectDropper::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)

    m_dropTiming.Serialize(ar, mode, typeId, object);

    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_speed, sizeof(m_speed));
            ar->Write(&m_posX, sizeof(m_posX));
            ar->Write(&m_posY, sizeof(m_posY));
            ar->Write(&m_travelDx, sizeof(m_travelDx));
            ar->Write(&m_travelDy, sizeof(m_travelDy));
            ar->Write(&m_lastDropPlayerIndex, sizeof(m_lastDropPlayerIndex));
            ar->Write(&m_lastDropUnitIndex, sizeof(m_lastDropUnitIndex));
            ar->Write(&m_scrollMode, sizeof(m_scrollMode));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_speed, sizeof(m_speed));
            ar->Read(&m_posX, sizeof(m_posX));
            ar->Read(&m_posY, sizeof(m_posY));
            ar->Read(&m_travelDx, sizeof(m_travelDx));
            ar->Read(&m_travelDy, sizeof(m_travelDy));
            ar->Read(&m_lastDropPlayerIndex, sizeof(m_lastDropPlayerIndex));
            ar->Read(&m_lastDropUnitIndex, sizeof(m_lastDropUnitIndex));
            ar->Read(&m_scrollMode, sizeof(m_scrollMode));
            break;
        case SERIAL_POSTLOAD:
            m_object->SetDrawFill(
                SHADE_DST_BY_SRC_16,
                g_gameReg->GetLightFxMgr()->GetShadeTable(LMCT_BLACK)
            );
            break;
    }
    return true;
}

// @early-stop
RVA(0x000c68b0, 0x1f5)
CDroppedObject::CDroppedObject(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetImageSetByName("LEVEL_OBJECTDROPPER_OBJECT");
    SwitchAnimationByName("LEVEL_DROPPEDOBJECT", false);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    i32 landY = (m_object->m_screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 landX = (m_object->m_screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_landY = landY;
    SET_SCREEN_POS(
        m_object,
        landX,
        landY - g_buteMgr.GetInt("Hazardz", "DroppedObjectYOffset", 320)
    );
    m_fallY = m_object->m_screenY;
    m_object->SetSortKey(SORTKEY_ACTOR_FRONT);
    u32 timePerTile = g_buteMgr.GetDword("Hazardz", "DroppedObjectTimePerTile", 1000);
    m_fallSpeed = static_cast<double>(TILE_SIZE_PX) / timePerTile;
}

RVA_DYNINIT(0x000c6b30, 0xa, CActRegPool<CDroppedObject>::s_table)
RVA_DYNINIT(0x000c6b50, 0x15, CActRegPool<CDroppedObject>::s_table)
RVA_DYNINIT(0x000c6b80, 0xe, CActRegPool<CDroppedObject>::s_table)
RVA_DYNINIT(0x000c6ba0, 0x1f, CActRegPool<CDroppedObject>::s_table)
template<> DATA(0x0024bed8)
CActReg CActRegPool<CDroppedObject>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000c6bd0, 0x102)
void CDroppedObject::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000c6d30, 0x2ac)
void CDroppedObject::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CDroppedObject>::s_table[id] = static_cast<CActHandler>(&CDroppedObject::Dropping);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CDroppedObject>::s_table[id2] =
        static_cast<CActHandler>(&CDroppedObject::AdvanceImpactAnimation);
}

RVA(0x000c7090, 0x230)
i32 CDroppedObject::Dropping() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    m_fallY += g_frameDelta * m_fallSpeed;
    i32 screenY = static_cast<i32>(m_fallY + 0.5);
    if (screenY > m_landY) {
        i32 x = m_object->m_screenX;
        i32 cellFlags =
            g_gameReg->GetTileGrid()->CellFlagsAt(x >> TILE_SHIFT_PX, m_landY >> TILE_SHIFT_PX);
        if ((cellFlags & IDX(CELL_FLAG_WATER | CELL_FLAG_SINK_HAZARD)) == 0) {
            if ((cellFlags & IDX(CELL_FLAG_SPECIAL)) != 0) {
                if (cellFlags == IDX(CELL_FLAG_REVEALED_POWERUP)) {
                    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                } else {
                    switch (g_gameReg->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                            // fall through
                        default:
                            if (::PtInRect(g_gameReg->GetViewBounds(), x, m_landY)) {
                                CreateParticlez(
                                    g_gameReg->World()->ChildGroup(),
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
            if (::PtInRect(g_gameReg->GetViewBounds(), x, m_landY)) {
                CreateParticlez(
                    g_gameReg->World()->ChildGroup(),
                    x,
                    m_landY,
                    "GAME_WATER",
                    "GAME_WATER"
                );
            }
        }
        SwitchAnimationByName("LEVEL_DROPPEDOBJECTHIT", false);
        SET_ANIMATION_ACT("B");
        g_gameReg->GetTriggerMgr()
            ->ApplyGruntAreaEffect(m_object->m_screenX, m_landY, 1, GRUNT_AREA_EFFECT_SQUASH, -1);
        return 0;
    }
    m_object->m_screenY = screenY;
    return 0;
}

RVA(0x000c7350, 0x39)
i32 CDroppedObject::AdvanceAnimation() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000c73a0, 0xb5)
b32 CDroppedObject::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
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
CDroppedObjectShadow::CDroppedObjectShadow(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetImageSetByName("LEVEL_OBJECTDROPPER_SHADOW");
    SwitchAnimationByName("LEVEL_DROPPEDOBJECTSHADOW", false);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    m_object->SetDrawFill(
        SHADE_DST_BY_SRC_16,
        g_gameReg->GetLightFxMgr()->GetShadeTable(LMCT_BLACK)
    );
    m_object->SetSortKey(SORTKEY_ACTOR_BEHIND);
}

RVA_DYNINIT(0x000c76b0, 0xa, CActRegPool<CDroppedObjectShadow>::s_table)
RVA_DYNINIT(0x000c76d0, 0x15, CActRegPool<CDroppedObjectShadow>::s_table)
RVA_DYNINIT(0x000c7700, 0xe, CActRegPool<CDroppedObjectShadow>::s_table)
RVA_DYNINIT(0x000c7720, 0x1f, CActRegPool<CDroppedObjectShadow>::s_table)
template<> DATA(0x0024bf00)
CActReg CActRegPool<CDroppedObjectShadow>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000c7750, 0x102)
void CDroppedObjectShadow::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000c78b0, 0x18d)
void CDroppedObjectShadow::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CDroppedObjectShadow>::s_table[id] =
        static_cast<CActHandler>(&CDroppedObjectShadow::Advance);
}

RVA(0x000c7ab0, 0x67)
i32 CDroppedObjectShadow::Advance() {
    i32 event = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (event == ANIM_EVENT_EFFECT_FRAME) {
        g_gameReg->World()->ChildGroup()->CreateSprite(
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
b32 CDroppedObjectShadow::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode == SERIAL_POSTLOAD) {
        m_object->SetDrawFill(
            SHADE_DST_BY_SRC_16,
            g_gameReg->GetLightFxMgr()->GetShadeTable(LMCT_BLACK)
        );
    }
    return true;
}

RVA(0x000c7be0, 0x5)
i32 CDroppedObject::AdvanceImpactAnimation() {
    return AdvanceAnimation();
}
