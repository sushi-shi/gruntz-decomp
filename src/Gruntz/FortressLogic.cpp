#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/ExitTrigger.h>
#include <Gruntz/FontConfig.h>
#include <Gruntz/FortressFlag.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStats.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCreationPoint.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntStartingPoint.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LightFxMgr.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicFnTable.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/Play.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/SecretLevelTrigger.h>
#include <Gruntz/SecretTeleporterTrigger.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/State.h>
#include <Gruntz/Teleporter.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/Timer.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Gruntz/Warlord.h>
#include <Gruntz/WarlordOwner.h>
#include <Gruntz/Wormhole.h>
#include <Gruntz/WormholeActs.h>
#include <Gruntz/WwdGameReg.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdObjMgrInline.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>
#include <stdlib.h>

RVA_DYNINIT(0x0003cfe0, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x0003d000, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x0003d030, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x0003d050, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x0003d080, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x0003d0a0, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x0003d0d0, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x0003d0f0, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x0003d120, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x0003d140, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x0003d170, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x0003d190, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x0003d1c0, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x0003d1e0, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x0003d210, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x0003d230, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x0003d260, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x0003d280, 0x1a, s_gruntDirCenter)

RVA(0x0003d2b0, 0xf1)
i32 DispatchGruntStartingPointLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntStartingPoint)
}

RVA(0x0003d3f0, 0xf1)
i32 DispatchExitTriggerLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CExitTrigger)
}

RVA(0x0003d530, 0xf1)
i32 DispatchGruntCreationPointLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntCreationPoint)
}

RVA(0x0003d670, 0xf1)
i32 DispatchWormholeLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CWormhole)
}

RVA(0x0003d7b0, 0xf1)
i32 DispatchGruntPuddleLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntPuddle)
}

RVA(0x0003d8f0, 0xf1)
i32 DispatchTeleporterLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CTeleporter)
}

RVA(0x0003da30, 0xf1)
i32 DispatchSecretTeleporterTriggerLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CSecretTeleporterTrigger)
}

RVA(0x0003db70, 0xf4)
i32 DispatchWarlordLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CWarlord)
}

RVA(0x0003dcb0, 0xf1)
i32 DispatchFortressFlagLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CFortressFlag)
}

RVA(0x0003ddf0, 0xf1)
i32 DispatchSecretLevelTriggerLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CSecretLevelTrigger)
}

RVA(0x0003df30, 0x161)
CGruntStartingPoint::CGruntStartingPoint(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("GAME_EXIT");
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    Hide();
}

RVA_DYNINIT(0x0003e100, 0xa, CActRegPool<CGruntStartingPoint>::s_table)
RVA_DYNINIT(0x0003e120, 0x15, CActRegPool<CGruntStartingPoint>::s_table)
RVA_DYNINIT(0x0003e150, 0xe, CActRegPool<CGruntStartingPoint>::s_table)
RVA_DYNINIT(0x0003e170, 0x1f, CActRegPool<CGruntStartingPoint>::s_table)
template<> DATA(0x002446d8)
CActReg CActRegPool<CGruntStartingPoint>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003e1a0, 0x102)
void CGruntStartingPoint::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x0003e300, 0x18d)
void RegisterGruntStartingPointActions() {
    ACT_NAME_ID(id, "A")

    CActRegPool<CGruntStartingPoint>::s_table[id] =
        static_cast<CActHandler>(&CGruntStartingPoint::Idle);
}

RVA(0x0003e500, 0x3)
i32 CGruntStartingPoint::Idle() {
    return 0;
}

RVA(0x0003e520, 0x1fd)
CGruntCreationPoint::CGruntCreationPoint(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_CREATION);
    SwitchAnimationByName("GAME_CYCLE100", 0);

    i32 idx;
    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        if (g_gameReg->m_players[m_object->GetSmarts()].IsActive() != false) {
            idx = IDX(g_gameReg->m_players[m_object->GetSmarts()].GetColor());
        } else {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            // Retail leaves the inactive-player shade index unassigned.
        }
    } else {
        idx = m_object->GetSmarts();
    }
    CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(idx, 0);

    m_object->SetDrawFill(SHADE_PAL_16, sel);
    SNAP_OBJECT_TO_TILE_CENTER(m_object)
    SET_ANIMATION_ACT("A");
}

RVA(0x0003e7a0, 0xd7)
i32 CGruntCreationPoint::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode != SERIAL_SAVE && mode == SERIAL_POSTLOAD) {
        i32 idx;
        if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
            if (g_gameReg->GetPlayer(m_object->GetSmarts()).IsActive() != false) {
                idx = IDX(g_gameReg->GetPlayer(m_object->GetSmarts()).GetColor());
            } else {
                idx = IDX(FindAvailablePlayerColor());
            }
        } else {
            idx = m_object->GetSmarts();
        }
        CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(idx, 0);
        if (sel == NULL) {
            sel = g_gameReg->GruntPalettes()->GetShadeTable(1, 0);
        }
        CWwdSpriteObject* obj = m_object;
        obj->SetDrawFill(SHADE_PAL_16, sel);
    }
    return 1;
}

RVA_DYNINIT(0x0003e8c0, 0xa, CActRegPool<CGruntCreationPoint>::s_table)
RVA_DYNINIT(0x0003e8e0, 0x15, CActRegPool<CGruntCreationPoint>::s_table)
RVA_DYNINIT(0x0003e910, 0xe, CActRegPool<CGruntCreationPoint>::s_table)
RVA_DYNINIT(0x0003e930, 0x1f, CActRegPool<CGruntCreationPoint>::s_table)
template<> DATA(0x00244700)
CActReg CActRegPool<CGruntCreationPoint>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003e960, 0x102)
void CGruntCreationPoint::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x0003eac0, 0x18d)
void CGruntCreationPoint::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CGruntCreationPoint>::s_table[id] =
        static_cast<i32 (CUserLogic::*)()>(&CGruntCreationPoint::AdvanceAnim);
}

RVA(0x0003ecc0, 0x17)
i32 CGruntCreationPoint::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

// @early-stop
RVA(0x0003ecf0, 0x292)
CExitTrigger::CExitTrigger(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SET_ANIMATION_ACT("A");
    SNAP_OBJECT_TO_TILE_CENTER(m_object)
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_EXIT_TRIGGER);
    SET_OBJECT_AREA(1)
    SwitchAnimationByName("GAME_CYCLE100", 0);
    m_warlordLogic = NULL;
    GruntzPlayer* slot = &g_gameReg->m_players[m_object->GetSmarts()];
    if (slot->IsActive() == false) {
        m_resolved = false;
        return;
    }
    i32 focusX = m_object->m_screenX;
    i32 focusY = m_object->m_screenY;
    slot->m_focusX = focusX;
    slot->m_focusY = focusY;
    CGameObject* e = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        0,
        "Warlord",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (e != NULL) {
        e->SetSmarts(m_object->GetSmarts());
        e->GetLogicRecord()->Dispatch(e);

        m_warlordLogic = static_cast<CWarlord*>(e->GetLogicRecord()->UserLogic());
        if (m_object->GetSmarts() == g_curPlayer) {
            g_gameReg->GetTriggerMgr()->m_localWarlord = m_warlordLogic;
        }
        GruntzPlayer* slot2 = &g_gameReg->m_players[m_object->GetSmarts()];
        if (slot2 != NULL) {
            slot2->m_warlordObjectId = e->GetObjectId();
        }
    }
    m_resolved = true;
}

// @early-stop
RVA(0x0003f040, 0x147)
i32 CExitTrigger::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    CFileMemBase* arc = ar;
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM_OR_RETURN(ar, arc, mode, typeId, object)

    CGameWorld* holder = g_gameReg->World();
    switch (mode) {
        case SERIAL_LOAD: {
            CGameObject* found;
            i32 key;
            arc->Read(&m_resolved, sizeof(m_resolved));
            arc->Read(&key, sizeof(key));
            if (key != 0) {
                found = NULL;
                CGameObject* obj = NULL;
                if (holder->ChildGroup()->LookupRegisteredObject(key, found)) {
                    obj = found;
                }
                m_warlordLogic = static_cast<CWarlord*>(obj->GetLogicRecord()->UserLogic());
                if (m_warlordLogic == NULL) {
                    return 0;
                }
            } else {
                m_warlordLogic = NULL;
            }
            break;
        }
        case SERIAL_SAVE: {
            arc->Write(&m_resolved, sizeof(m_resolved));
            if (m_warlordLogic == NULL) {
                g_serialCounter++;
                i32 id = 0;
                arc->Write(&id, sizeof(id));
            } else {
                g_serialCounter++;
                i32 id = 0;
                if (m_warlordLogic->GetSpriteObject() != NULL) {
                    id = m_warlordLogic->GetSpriteObject()->GetObjectId();
                }
                arc->Write(&id, sizeof(id));
            }
            break;
        }
    }
    return 1;
}

RVA_DYNINIT(0x0003f1f0, 0xa, CActRegPool<CExitTrigger>::s_table)
RVA_DYNINIT(0x0003f210, 0x15, CActRegPool<CExitTrigger>::s_table)
RVA_DYNINIT(0x0003f240, 0xe, CActRegPool<CExitTrigger>::s_table)
RVA_DYNINIT(0x0003f260, 0x1f, CActRegPool<CExitTrigger>::s_table)
template<> DATA(0x002445c0)
CActReg CActRegPool<CExitTrigger>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003f290, 0x102)
void CExitTrigger::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x0003f3f0, 0x18d)
void CExitTrigger::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CExitTrigger>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CExitTrigger::AdvanceAnim);
}

RVA(0x0003f5f0, 0x526)
i32 CExitTrigger::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        CWwdSpriteObject* trig = m_object;
        CTriggerMgr::HitSpanArg span;
        span.m_span = &trig->m_area;
        g_gameReg->GetTriggerMgr()->CheckWarpStoneExit(trig->m_screenX, trig->m_screenY, span);
    } else if (m_resolved != false) {
        i32 hitPlayerIndex;
        i32 hitUnitIndex;
        CWwdSpriteObject* obj = m_object;
        if (g_gameReg->GetTriggerMgr()->FindGruntInArea(
                obj->m_screenX,
                obj->m_screenY,
                &obj->m_area,
                &hitPlayerIndex,
                &hitUnitIndex,
                NULL
            )
            != NULL) {
            i32 owningPlayer = m_object->GetSmarts();
            if (hitPlayerIndex == owningPlayer) {
                return 0;
            }
            m_resolved = false;
            GruntzPlayer* loser = &g_gameReg->GetPlayer(owningPlayer);
            GruntzPlayer* winner = &g_gameReg->GetPlayer(hitPlayerIndex);
            if (loser != NULL) {
                g_gameReg->ChatLog()->AddMessage(
                    static_cast<const char*>(
                        loser->GetName() + " was conquered by " + winner->GetName() + "!"
                    ),
                    GAME_TEXT_FLAGS_NONE,
                    0x11
                );
                loser->SetEliminated(true);
            }
            g_gameReg->GetGameStats()->RecordFlagCapture(hitPlayerIndex, owningPlayer);
            g_gameReg->GetTriggerMgr()->StartPlayerDefeatSequence(owningPlayer);
            g_gameReg->GetTriggerMgr()
                ->StartUnitDeath(hitPlayerIndex, hitUnitIndex, DEATH_EXIT, -1);
            if (m_warlordLogic != NULL) {
                m_warlordLogic->ResolveDeathAnimation();
                m_warlordLogic = NULL;
            }
            GruntzPlayer* claimed = &g_gameReg->GetPlayer(hitPlayerIndex);
            if (claimed != NULL) {
                CGameObject* warlordObj = LookupObjectById(
                    g_gameReg->World()->ChildGroup()->m_registeredGameObjectsById,
                    claimed->GetWarlordObjectId()
                );
                CWarlord* wl = static_cast<CWarlord*>(warlordObj->GetLogicRecord()->UserLogic());
                if (wl != NULL) {
                    wl->ResolveJoyAnimation();
                }
            }
            CDDrawChildGroup* grp = g_gameReg->World()->ChildGroup();
            POSITION pos = grp->GetHeadPosition();
            while (pos != NULL) {
                CGameObject* cur = grp->NextChild(pos);
                if (cur->GetLogicRecord()->GetDispatch() == DispatchGruntCreationPointLogic
                    && cur->GetSmarts() == owningPlayer) {
                    cur->SetSmarts(hitPlayerIndex);
                    CShadeTable* tbl = g_gameReg->GruntPalettes()->GetShadeTable(
                        IDX(g_gameReg->GetPlayer(hitPlayerIndex).GetColor()),
                        0
                    );
                    cur->SetDrawFill(SHADE_PAL_16, tbl);
                    if (hitPlayerIndex == g_curPlayer) {
                        Coord* mark = g_coordPool.Pop();
                        mark->m_x = (cur->m_screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
                        mark->m_y = (cur->m_screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
                        CPtrArray& marks =
                            static_cast<CPlay*>(g_gameReg->GetCurrentState())->m_startMarkers;
                        marks.Add(mark);
                    }
                }
                if (cur->GetLogicRecord()->GetDispatch() == DispatchFortressFlagLogic
                    && cur->GetSmarts() == owningPlayer) {
                    cur->SetSmarts(hitPlayerIndex);
                    CShadeTable* tbl = g_gameReg->GruntPalettes()->GetShadeTable(
                        IDX(g_gameReg->GetPlayer(hitPlayerIndex).GetColor()),
                        0
                    );
                    cur->SetDrawFill(SHADE_PAL_16, tbl);
                }
            }
            if (owningPlayer == g_curPlayer) {
                g_gameReg->GetTriggerMgr()->BeginLevelFinish(FINISH_REASON_BATTLEZ_DEFEAT);
            } else {
                GruntzPlayer* board = &g_gameReg->GetPlayer(owningPlayer);
                if (board != NULL && board->IsHumanControlled() == false) {
                    board->GetBattlezAiController()->Deactivate();
                }
            }
        } else {

            i32 lostPlayer = m_object->GetSmarts();
            if (lostPlayer == g_curPlayer) {
                return 0;
            }
            GruntzPlayer* slot = &g_gameReg->GetPlayer(lostPlayer);
            if (slot->HasJoinedRound() == false) {
                return 0;
            }
            if (slot->IsEliminated() != false) {
                return 0;
            }
            if (slot->HasDropped() == false) {
                return 0;
            }
            slot->SetEliminated(true);
            m_resolved = false;
            if (m_warlordLogic != NULL) {
                m_warlordLogic->ResolveDeathAnimation();
                m_warlordLogic = NULL;
            }
            CDDrawChildGroup* grp = g_gameReg->World()->ChildGroup();
            POSITION pos = grp->GetHeadPosition();
            while (pos != NULL) {
                CGameObject* cur = grp->NextChild(pos);
                LogicRecordDispatchFn dispatch = cur->GetLogicRecord()->GetDispatch();
                if (dispatch == DispatchGruntCreationPointLogic
                    || dispatch == DispatchFortressFlagLogic) {
                    if (cur->GetSmarts() == m_object->GetSmarts()) {
                        i32 x = cur->m_screenX;
                        i32 y = cur->m_screenY;
                        if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                            CWwdSpriteObject* fx = g_gameReg->World()->ChildGroup()->CreateSprite(
                                0,
                                x,
                                y,
                                SORTKEY_OVERLAY,
                                "Explosion",
                                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                            );
                            if (fx != NULL) {
                                fx->SetAnimationByName("GAME_EXPLOSION3", 0);
                                fx->SetSmarts(0);
                                fx->SetScore(0);
                            }
                        }
                        cur->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    }
                }
            }
            g_gameReg->GetTriggerMgr()->StartPlayerVictorySequence(m_object->GetSmarts());
        }
    }
    return 0;
}

DATA(0x0020c1c0)
char g_puddleSpriteKey[] = "GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2";

RVA(0x0003fc70, 0x1db)
CWormhole::CWormhole(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    SetImageSetByName("GAME_WORMHOLE");
    SwitchAnimationByName("GAME_WORMHOLE", 0);
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_TELEPORT);
    SET_ANIMATION_ACT("A");
    i32 kind = m_object->GetSmarts();
    CShadeTable* color;
    if (kind == -1) {
        CLightFxMgr* lightFxMgr = g_gameReg->GetLightFxMgr();
        color = lightFxMgr->GetShadeTable(g_buteMgr.GetInt("Wormhole", "EntranceColor", 3));
    } else {
        color = g_gameReg->GetLightFxMgr()->GetShadeTable(kind);
    }
    CWwdSpriteObject* s = m_object;
    s->SetDrawFill(SHADE_DST_BY_SRC_16, color);
}

RVA(0x0003fed0, 0xa9)
i32 CWormhole::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode == SERIAL_POSTLOAD) {

        i32 kind = m_object->GetSmarts();
        CShadeTable* color;
        if (kind == -1) {

            CLightFxMgr* lightFxMgr = g_gameReg->GetLightFxMgr();
            color = lightFxMgr->GetShadeTable(g_buteMgr.GetInt("Wormhole", "EntranceColor", 3));
        } else {
            color = g_gameReg->GetLightFxMgr()->GetShadeTable(kind);
        }

        CWwdSpriteObject* s = m_object;
        s->SetDrawFill(SHADE_DST_BY_SRC_16, color);
    }
    return 1;
}

RVA_DYNINIT(0x0003ffb0, 0xa, CActRegPool<CWormhole>::s_table)
RVA_DYNINIT(0x0003ffd0, 0x15, CActRegPool<CWormhole>::s_table)
RVA_DYNINIT(0x00040000, 0xe, CActRegPool<CWormhole>::s_table)
RVA_DYNINIT(0x00040020, 0x1f, CActRegPool<CWormhole>::s_table)
template<> DATA(0x00244660)
CActReg CActRegPool<CWormhole>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00040050, 0x102)
void CWormhole::FireActivation(i32 idx) {
    DispatchRegisteredAct(this, idx);
}

RVA(0x000401b0, 0x18d)
void RegisterWormholeLogic() {
    ACT_NAME_ID(idx, "A")
    CActHandler* dslot = &CActRegPool<CWormhole>::s_table[idx];
    *dslot = static_cast<CActHandler>(&CWormhole::SpawnPartners);
}

RVA(0x000403b0, 0xa5)
i32 CWormhole::SpawnPartners() {

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    CWwdSpriteObject* g = m_wwdObject;
    if (!g->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    g->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));

    i32 tx = m_object->m_speedX;
    i32 ty = m_object->m_speedY;
    if (tx == 0 || ty == 0) {
        return 0;
    }

    CObList* list = g_gameReg->World()->ChildGroup()->GetList();
    if (list == NULL) {
        return 0;
    }
    POSITION pos = list->GetHeadPosition();
    if (pos == NULL) {
        return 0;
    }
    do {
        CGameObject* obj = g_gameReg->World()->ChildGroup()->NextChild(pos);
        if (obj != NULL) {
            CLogicRecord* record = obj->GetLogicRecord();
            if (record->GetDispatch() == &DispatchTeleporterLogic && obj->m_screenX == tx
                && obj->m_screenY == ty && record->UserLogic() != NULL) {
                static_cast<CTeleporter*>(record->UserLogic())->ReapplyConfig();
            }
        }
    } while (pos != NULL);
    return 0;
}

RVA(0x00040490, 0x1ab)
CGruntPuddle::CGruntPuddle(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_PUDDLE);
    SetImageSetByName("GRUNTZ_GRUNTPUDDLE");
    SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE1", 0);
    SET_ANIMATION_ACT("A");
    Hide();
    SNAP_OBJECT_TO_TILE_CENTER(m_object)
    m_pending = true;
    m_placed = false;
}

RVA_DYNINIT(0x000406b0, 0xa, CActRegPool<CGruntPuddle>::s_table)
RVA_DYNINIT(0x000406d0, 0x15, CActRegPool<CGruntPuddle>::s_table)
RVA_DYNINIT(0x00040700, 0xe, CActRegPool<CGruntPuddle>::s_table)
RVA_DYNINIT(0x00040720, 0x1f, CActRegPool<CGruntPuddle>::s_table)
template<> DATA(0x002445e8)
CActReg CActRegPool<CGruntPuddle>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00040750, 0x102)
void CGruntPuddle::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000408b0, 0x2ac)
void RegisterLogic() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CGruntPuddle>::s_table[id] = static_cast<CActHandler>(&CGruntPuddle::Idle);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CGruntPuddle>::s_table[id2] = static_cast<CActHandler>(&CGruntPuddle::Remove);
}

RVA(0x00040c10, 0x3)
i32 CGruntPuddle::Idle() {
    return 0;
}

RVA(0x00040c30, 0xb3)
i32 CGruntPuddle::Place(i32 playerIndex, i32 colorIndex, b32 animatePlacement, i32 gaugePoints) {
    CWwdSpriteObject* o = m_object;
    m_tileX = o->m_screenX >> TILE_SHIFT_PX;
    m_tileY = o->m_screenY >> TILE_SHIFT_PX;
    m_gaugePoints = gaugePoints;
    m_playerIndex = playerIndex;
    m_colorIndex = colorIndex;
    CShadeTable* shade = g_gameReg->GruntPalettes()->GetShadeTable(colorIndex, 0);
    CWwdSpriteObject* sprite = m_object;
    sprite->SetDrawFill(SHADE_PAL_16, shade);
    m_wwdObject->Show();
    SET_ANIMATION_ACT("B");
    if (animatePlacement == false) {
        m_placed = true;
        m_pending = false;
        SwitchAnimationByName(g_puddleSpriteKey, 0);
    }
    return 1;
}

RVA(0x00040d20, 0xe3)
i32 CGruntPuddle::Remove() {
    if (m_placed != false) {
        CGruntzMgr* reg = g_gameReg;
        i32 ty = m_tileY;
        CMapMgr* grid = reg->GetTileGrid();
        i32 tx = m_tileX;
        i32 flags = grid->CellFlagsAt(tx, ty);
        if ((flags & BRICKZ_BLOCKED_MASK) != 0 || (flags & IDX(CELL_FLAG_SPECIAL)) != 0) {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            CTriggerMgr* manager = g_gameReg->GetTriggerMgr();
            POSITION pos = manager->GetPuddleHeadPosition();
            while (pos != NULL) {
                POSITION current = pos;
                if (manager->GetNextPuddle(pos) == this) {
                    manager->RemovePuddleAt(current);
                    return 0;
                }
            }
        }
    }
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    CWwdSpriteObject* o = m_wwdObject;
    if (o->GetAnimationCursor().IsComplete()) {
        if (m_placed == false) {
            SwitchAnimationByName(g_puddleSpriteKey, 0);
            m_placed = true;
            m_pending = false;
        } else {
            o->Hide();
        }
    }
    return 0;
}

RVA(0x00040e50, 0x170)
i32 CGruntPuddle::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_tileX, sizeof(m_tileX));
            ar->Write(&m_tileY, sizeof(m_tileY));
            ar->Write(&m_pending, sizeof(m_pending));
            ar->Write(&m_placed, sizeof(m_placed));
            ar->Write(&m_gaugePoints, sizeof(m_gaugePoints));
            ar->Write(&m_playerIndex, sizeof(m_playerIndex));
            ar->Write(&m_colorIndex, sizeof(m_colorIndex));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_tileX, sizeof(m_tileX));
            ar->Read(&m_tileY, sizeof(m_tileY));
            ar->Read(&m_pending, sizeof(m_pending));
            ar->Read(&m_placed, sizeof(m_placed));
            ar->Read(&m_gaugePoints, sizeof(m_gaugePoints));
            ar->Read(&m_playerIndex, sizeof(m_playerIndex));
            ar->Read(&m_colorIndex, sizeof(m_colorIndex));
            break;
        case SERIAL_POSTLOAD: {
            CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(m_colorIndex, 0);
            if (sel == NULL) {
                sel = g_gameReg->GruntPalettes()->GetShadeTable(1, 0);
            }
            CGameObject* obj = m_object;
            obj->SetDrawFill(SHADE_PAL_16, sel);
            break;
        }
    }
    return 1;
}

// @early-stop
RVA(0x00041020, 0x170)
CTeleporter::CTeleporter(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_TELEPORT);
    SNAP_OBJECT_TO_TILE_CENTER(m_object)
    LoadColors();
    ReapplyConfig();
}

RVA(0x000411f0, 0xa0)
void CTeleporter::LoadColors() {
    TeleporterKind kind = static_cast<TeleporterKind>(m_object->GetSmarts());

    if (kind == TELEPORTER_SECRET) {

        if (m_object->GetHealth() == 0) {
            m_object->SetHealth(g_buteMgr.GetInt("Wormhole", "SecretColor", 1));
        }
    } else if (kind == TELEPORTER_SINGLE_USE) {

        if (m_object->GetHealth() == 0) {
            m_object->SetHealth(g_buteMgr.GetInt("Wormhole", "SingleUseColor", 2));
        }
    } else {

        if (m_object->GetHealth() == 0) {
            m_object->SetHealth(g_buteMgr.GetInt("Wormhole", "NormalColor", 4));
        }
    }

    CWwdSpriteObject* s = m_object;
    CShadeTable* colorEntry = g_gameReg->GetLightFxMgr()->GetShadeTable(s->GetHealth());
    s->SetDrawFill(SHADE_DST_BY_SRC_16, colorEntry);
}

RVA(0x000412c0, 0x63)
i32 CTeleporter::ReapplyConfig() {
    SetImageSetByName("GAME_WORMHOLE");
    SwitchAnimationByName("GAME_TELEPORTEROPEN", 0);
    SET_ANIMATION_ACT("A");
    m_armed = true;
    m_tickHandled = false;
    m_wwdObject->Show();
    return 1;
}

RVA(0x00041350, 0xee)
i32 CTeleporter::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    m_armTiming.Serialize(ar, mode, typeId, object);
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_armed, sizeof(m_armed));
            ar->Write(&m_tickHandled, sizeof(m_tickHandled));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_armed, sizeof(m_armed));
            ar->Read(&m_tickHandled, sizeof(m_tickHandled));
            break;
        case SERIAL_POSTLOAD:
            LoadColors();
            break;
    }
    return 1;
}

RVA_DYNINIT(0x00041480, 0xa, CActRegPool<CTeleporter>::s_table)
RVA_DYNINIT(0x000414a0, 0x15, CActRegPool<CTeleporter>::s_table)
RVA_DYNINIT(0x000414d0, 0xe, CActRegPool<CTeleporter>::s_table)
RVA_DYNINIT(0x000414f0, 0x1f, CActRegPool<CTeleporter>::s_table)
template<> DATA(0x002446b0)
CActReg CActRegPool<CTeleporter>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00041520, 0x102)
void CTeleporter::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x00041680, 0x2ac)
void CTeleporter_RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CTeleporter>::s_table[id] = static_cast<CActHandler>(&CTeleporter::Begin);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CTeleporter>::s_table[id2] = static_cast<CActHandler>(&CTeleporter::Update);
}

RVA(0x000419e0, 0x81)
i32 CTeleporter::Begin() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(cur, g_engineFrameDelta)
    if (!cur->IsComplete()) {
        return 0;
    }

    m_armTiming.Start(m_object->GetLogicRecord()->GetSpeed());
    SwitchAnimationByName("GAME_TELEPORTER", 0);
    SET_ANIMATION_ACT("B");
    return 0;
}

RVA(0x00041aa0, 0x312)
i32 CTeleporter::Update() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    CWwdSpriteObject* a = m_wwdObject;
    if (a->GetAnimationCursor().IsComplete()) {
        if (static_cast<TeleporterKind>(m_object->GetSmarts()) == TELEPORTER_SINGLE_USE) {
            a->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        } else {
            a->Hide();
        }
        return 0;
    }

    CGruntzMgr* mgr;
    if (m_tickHandled == false) {
        CWwdSpriteObject* o = m_object;
        mgr = g_gameReg;
        i32 y = o->m_screenY;
        i32 x = o->m_screenX;
        if (::PtInRect(mgr->GetViewBounds(), x, y)) {
            (static_cast<CTriggerMgr*>(mgr->GetTriggerMgr()))->m_teleportWanted = true;
        }
    }
    mgr = g_gameReg;
    if (m_armed == false) {
        return 0;
    }

    CWwdSpriteObject* o = m_object;
    if (o->GetLogicRecord()->GetSpeed() != 0) {
        i64 delta = static_cast<i64>(g_frameTime) - m_armTiming.m_start;
        if (delta >= m_armTiming.m_interval) {
            SwitchAnimationByName("GAME_TELEPORTERCLOSE", 0);
            m_object->GetLogicRecord()->SetSpeed(0);
            m_tickHandled = true;
            return 0;
        }
    }

    i32 playerIndex;
    i32 unitIndex;
    CGrunt* found = mgr->GetTriggerMgr()
                        ->FindGruntAtPoint(o->m_screenX, o->m_screenY, &playerIndex, &unitIndex, 1);
    if (found == NULL) {
        return 0;
    }

    if (static_cast<TeleporterKind>(m_object->GetSmarts()) == TELEPORTER_SECRET) {
        found->TryTeleportToCell(m_object->m_speedX, m_object->m_speedY, true, true);
        g_gameReg->GetGameStats()->m_secretsFound++;
        SwitchAnimationByName("GAME_TELEPORTERCLOSE", 0);
        CWwdSpriteObject* s = m_object;
        CWwdSpriteObject* spawned = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            s->GetPowerup() * TILE_SIZE_PX + TILE_HALF_PX,
            s->GetDamage() * TILE_SIZE_PX + TILE_HALF_PX,
            0,
            "Teleporter",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (spawned != NULL) {
            spawned->SetSmarts(IDX(TELEPORTER_SINGLE_USE));
            spawned->SetHealth(m_object->GetHealth());
            spawned->SetSpeedX(m_object->GetScore());
            spawned->SetSpeedY(m_object->GetPoints());
            spawned->GetLogicRecord()->SetSpeed(0);
        }
    } else {
        CWwdSpriteObject* s = m_object;
        CWwdSpriteObject* spawned = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            s->m_speedX * TILE_SIZE_PX + TILE_HALF_PX,
            s->m_speedY * TILE_SIZE_PX + TILE_HALF_PX,
            0,
            "Wormhole",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        spawned->SetSpeedX(m_object->m_screenX);
        spawned->SetSpeedY(m_object->m_screenY);
        spawned->SetSmarts(m_object->GetHealth());
        found->TryTeleportToCell(m_object->m_speedX, m_object->m_speedY, false, false);
        SwitchAnimationByName("GAME_TELEPORTERCLOSE", 0);
    }

    m_armed = false;
    m_tickHandled = true;
    mgr = g_gameReg;
    if (found == mgr->GetTriggerMgr()->SoleSelectedGrunt() && playerIndex == g_curPlayer) {
        CGameObject* g = found->GetSpriteObject();
        (static_cast<CPlay*>(mgr->m_curState))->SetCameraPosition(g->m_screenX, g->m_screenY);
    }
    return 0;
}

// @early-stop
RVA(0x00041e90, 0x1ac)
CSecretTeleporterTrigger::CSecretTeleporterTrigger(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {

    if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    } else {
        SNAP_OBJECT_TO_TILE_CENTER(m_object)
        CWwdSpriteObject* o = m_object;
        o->SetSortKey(0);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        Hide();
        SET_ANIMATION_ACT("A");
        g_gameReg->GetGameStats()->AddAvailableSecret();
    }
}

RVA_DYNINIT(0x000420b0, 0xa, CActRegPool<CSecretTeleporterTrigger>::s_table)
RVA_DYNINIT(0x000420d0, 0x15, CActRegPool<CSecretTeleporterTrigger>::s_table)
RVA_DYNINIT(0x00042100, 0xe, CActRegPool<CSecretTeleporterTrigger>::s_table)
RVA_DYNINIT(0x00042120, 0x1f, CActRegPool<CSecretTeleporterTrigger>::s_table)
template<> DATA(0x00244688)
CActReg CActRegPool<CSecretTeleporterTrigger>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00042150, 0x102)
void CSecretTeleporterTrigger::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x000422b0, 0x18d)
void CSecretTeleporterTrigger::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CSecretTeleporterTrigger>::s_table[id] =
        static_cast<i32 (CUserLogic::*)()>(&CSecretTeleporterTrigger::SpawnTeleporter);
}

// @early-stop
RVA(0x000424b0, 0x1a0)
CSecretLevelTrigger::CSecretLevelTrigger(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ && g_gameReg->IsCustomLevel() == false) {
        SNAP_OBJECT_TO_TILE_CENTER(m_object)
        CWwdSpriteObject* o = m_object;
        o->SetSortKey(0);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        Hide();
        SET_ANIMATION_ACT("A");
    } else {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
}

RVA_DYNINIT(0x000426c0, 0xa, CActRegPool<CSecretLevelTrigger>::s_table)
RVA_DYNINIT(0x000426e0, 0x15, CActRegPool<CSecretLevelTrigger>::s_table)
RVA_DYNINIT(0x00042710, 0xe, CActRegPool<CSecretLevelTrigger>::s_table)
RVA_DYNINIT(0x00042730, 0x1f, CActRegPool<CSecretLevelTrigger>::s_table)
template<> DATA(0x00244598)
CActReg CActRegPool<CSecretLevelTrigger>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00042760, 0x102)
void CSecretLevelTrigger::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x000428c0, 0x18d)
void CSecretLevelTrigger::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CSecretLevelTrigger>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CSecretLevelTrigger::Tick);
}

RVA(0x00042ac0, 0x90)
i32 CSecretLevelTrigger::Tick() {
    i32 playerIndex, unitIndex;
    CWwdSpriteObject* spr = m_object;
    CGrunt* hit =
        g_gameReg->GetTriggerMgr()
            ->FindGruntAtPoint(spr->m_screenX, spr->m_screenY, &playerIndex, &unitIndex, 1);
    if (hit) {
        spr = m_object;
        b32 ok = true;
        i32 lvl = spr->GetPowerup();
        i32 lyr = spr->GetDamage();

        if (lvl != IDX(PICKUP_NONE) && IDX(hit->GetActivePickupType()) != lvl) {
            ok = false;
        }
        if (lyr != IDX(PICKUP_NONE) && IDX(hit->GetCarriedToyType()) != lyr) {
            ok = false;
        }
        if (ok) {
            g_gameReg->GetTriggerMgr()->StartUnitDeath(playerIndex, unitIndex, DEATH_DRAIN, -1);
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x00042b80, 0x153)
i32 CSecretTeleporterTrigger::SpawnTeleporter() {
    i32 playerIndex, unitIndex;
    CWwdSpriteObject* o = m_object;
    CGrunt* hit = g_gameReg->GetTriggerMgr()
                      ->FindGruntAtPoint(o->m_screenX, o->m_screenY, &playerIndex, &unitIndex, 1);
    if (hit) {
        o = m_object;
        CWwdSpriteObject* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
            0,
            (o->GetScore() << TILE_SHIFT_PX) + TILE_HALF_PX,
            (o->GetPoints() << TILE_SHIFT_PX) + TILE_HALF_PX,
            0,
            "Teleporter",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (spr) {
            spr->SetSmarts(2);
            spr->GetLogicRecord()->SetSpeed(m_object->GetLogicRecord()->GetSpeed());
            spr->SetSpeedX(m_object->m_speedX);
            spr->SetSpeedY(m_object->m_speedY);
            spr->SetPowerup(m_object->GetPowerup());
            spr->SetDamage(m_object->GetDamage());
            spr->SetScore(m_object->GetScore());
            spr->SetPoints(m_object->GetPoints());
            spr->SetHealth(0);
            CWwdSpriteObject* eo = hit->GetSpriteObject();
            CGruntzMgr* g = g_gameReg;
            i32 ey = eo->m_screenY;
            i32 ex = eo->m_screenX;
            CLevelPlane* rc = g->World()->GetLevel()->m_mainPlane;
            if (::PtInRect(rc->GetPlaneViewRect(), ex, ey)) {
                g->VoiceMgr()->PlayVoice(hit, 0x3fc, -1, 0, -1, -1);
            }
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

typedef enum WarlordBattleTag {
    WARLORD_TAG_KING = 0x442,
    WARLORD_TAG_NAPOLEAN = 0x443,
    WARLORD_TAG_PATTON = 0x444,
    WARLORD_TAG_VIKING = 0x445,
} WarlordBattleTag;

// @early-stop
RVA(0x00042d40, 0x750)
CWarlord::CWarlord(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SNAP_OBJECT_TO_TILE_CENTER(m_object)

    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_WARLORD);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    WarlordOwner owner = static_cast<WarlordOwner>(m_object->GetSmarts());
    i32 cfg = IDX(g_gameReg->GetPlayer(IDX(owner)).GetColor());
    if (cfg < 0 || cfg >= TINT_COUNT) {
        cfg = 0;
    }
    CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(cfg, 0);
    if (sel == NULL) {
        sel = g_gameReg->GruntPalettes()->GetShadeTable(1, 0);
    }
    CWwdSpriteObject* d = m_object;
    d->SetDrawFill(SHADE_PAL_16, sel);

    switch (owner) {
        case WARLORDZ_KING:
            m_warlordName = "WARLORDZ_KING";
            m_ownerTag = WARLORD_TAG_KING;
            break;
        case WARLORDZ_NAPOLEAN:
            m_warlordName = "WARLORDZ_NAPOLEAN";
            m_ownerTag = WARLORD_TAG_NAPOLEAN;
            break;
        case WARLORDZ_PATTON:
            m_warlordName = "WARLORDZ_PATTON";
            m_ownerTag = WARLORD_TAG_PATTON;
            break;
        case WARLORDZ_VIKING:
            m_warlordName = "WARLORDZ_VIKING";
            m_ownerTag = WARLORD_TAG_VIKING;
            break;
        default:

            (g_gameReg)->ReportError(IDX(IDS_DEFAULT_ERROR), 0x3e9);
            return;
    }

    g_gameReg->GetCurrentState()->SetAssetGroupLoaded(m_warlordName, 1, 0, NULL);

    m_idleAnims[0] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_IDLE1"
    );
    m_idleAnims[1] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_IDLE2"
    );
    m_idleAnims[2] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_IDLE3"
    );
    m_idleAnims[3] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_IDLE4"
    );
    m_battlecryAnims[0] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_BATTLECRY1"
    );
    m_battlecryAnims[1] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_BATTLECRY2"
    );
    m_battlecryAnims[2] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_BATTLECRY3"
    );
    m_animJoy = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_JOY"
    );
    m_animDeath = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_DEATH"
    );
    m_animMoving = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_MOVING"
    );
    m_animPanic = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        "GRUNTZ_" + m_warlordName + "_PANIC"
    );

    m_notifyTimer.Clear();
    m_deathStarted = false;
    ResolveMovingAnimation();
}

RVA(0x00043670, 0xc20)
i32 CWarlord::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* obj
) {

    char buf[SERIAL_NAME_LEN];
    char hdr[SERIAL_NAME_LEN];

    SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, obj)
    if (ar == NULL) {

        goto fail;
    }

    switch (mode) {
        case SERIAL_LOAD: {
            ar->Read(hdr, SERIAL_NAME_LEN);
            ar->Read(m_blob, sizeof(m_blob));
            m_gameObject = obj;
            m_wwdObject = static_cast<CWwdSpriteObject*>(obj);
            m_ownerLogicRecord = obj->GetLogicRecord();
            if (strlen(hdr) == 0) {
                m_previousAnimation = NULL;
            } else {
                CMapStringToPtr* map =
                    &m_ownerLogicRecord->GetWorld()->m_animRegistry->m_animations;
                CAnimationSequence* previousAnimation = MapFind<CAnimationSequence>(*map, hdr);
                m_previousAnimation = previousAnimation;
            }
            break;
        }
        case SERIAL_SAVE: {
            memset(buf, 0, sizeof(buf));
            if (m_previousAnimation != NULL) {
                strcpy(
                    buf,
                    static_cast<const char*>(
                        m_ownerLogicRecord->GetWorld()->m_animRegistry->FindAnimationKey(
                            m_previousAnimation
                        )
                    )
                );
            }
            ar->Write(buf, SERIAL_NAME_LEN);
            ar->Write(m_blob, sizeof(m_blob));
            break;
        }
    }

    switch (mode) {
        case SERIAL_SAVE: {
            CGameWorld* world = m_ownerLogicRecord->GetWorld();
            if (world == NULL) {
                goto fail;
            }
            g_serialCounter++;
            memset(buf, 0, sizeof(buf));
            strcpy(buf, static_cast<const char*>(m_warlordName));
            ar->Write(buf, SERIAL_NAME_LEN);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_idleAnims[0]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_idleAnims[1]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_idleAnims[2]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_idleAnims[3]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_battlecryAnims[0]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_battlecryAnims[1]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_battlecryAnims[2]);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_animJoy);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_animDeath);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_animMoving);
            SERIAL_WRITE_ANIMATION(ar, world, buf, m_animPanic);
            ar->Write(&m_deathStarted, sizeof(m_deathStarted));
            ar->Write(&m_ownerTag, sizeof(m_ownerTag));
            break;
        }
        case SERIAL_LOAD: {
            CGameWorld* world = m_ownerLogicRecord->GetWorld();
            if (world == NULL) {
                return 0;
            }
            g_serialCounter++;
            ar->Read(buf, SERIAL_NAME_LEN);
            m_warlordName = buf;

            SERIAL_READ_ANIMATION(ar, world, buf, m_idleAnims[0]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_idleAnims[1]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_idleAnims[2]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_idleAnims[3]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_battlecryAnims[0]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_battlecryAnims[1]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_battlecryAnims[2]);
            SERIAL_READ_ANIMATION(ar, world, buf, m_animJoy);
            SERIAL_READ_ANIMATION(ar, world, buf, m_animDeath);
            SERIAL_READ_ANIMATION(ar, world, buf, m_animMoving);
            SERIAL_READ_ANIMATION(ar, world, buf, m_animPanic);
            ar->Read(&m_deathStarted, sizeof(m_deathStarted));
            ar->Read(&m_ownerTag, sizeof(m_ownerTag));
            break;
        }
        case SERIAL_POSTLOAD: {

            CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(
                IDX(g_gameReg->GetPlayer(m_object->GetSmarts()).GetColor()),
                0
            );
            if (sel == NULL) {
                sel = g_gameReg->GruntPalettes()->GetShadeTable(1, 0);
            }

            CWwdSpriteObject* sprite = m_object;
            sprite->SetDrawFill(SHADE_PAL_16, sel);
            break;
        }
    }

    m_cooldownTimer.Serialize(ar, mode, typeId, obj);
    m_notifyTimer.Serialize(ar, mode, typeId, obj);
    return 1;
fail:
    return 0;
}

RVA_DYNINIT(0x000445a0, 0xa, CActRegPool<CWarlord>::s_table)
RVA_DYNINIT(0x000445c0, 0x15, CActRegPool<CWarlord>::s_table)
RVA_DYNINIT(0x000445f0, 0xe, CActRegPool<CWarlord>::s_table)
RVA_DYNINIT(0x00044610, 0x1f, CActRegPool<CWarlord>::s_table)
template<> DATA(0x00244610)
CActReg CActRegPool<CWarlord>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00044640, 0x102)
void CWarlord::FireActivation(i32 key) {
    DispatchRegisteredAct(this, key);
}

RVA(0x000447a0, 0x333)
void RegisterWarlordActions() {
    CActReg& registry = CActRegPool<CWarlord>::s_table;
    REGISTER_ACT(registry, "A", &CWarlord::FinishIdleAnimation);
    REGISTER_ACT(registry, "B", &CWarlord::UpdateMovingState);
    REGISTER_ACT(registry, "C", &CWarlord::BuildFortSplashParticles);
    REGISTER_ACT(registry, "D", &CWarlord::UpdatePanicState);
    REGISTER_ACT(registry, "E", &CWarlord::FinishJoyAnimation);
    REGISTER_ACT(registry, "F", &CWarlord::FinishBattlecryAnimation);
}

RVA(0x00044bb0, 0x38)
i32 CWarlord::FinishIdleAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        ResolveMovingAnimation();
    }
    return 0;
}

RVA(0x00044c00, 0xc6)
i32 CWarlord::UpdateMovingState() {
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) != 1) {
        return 0;
    }

    CGruntzMgr* reg = g_gameReg;
    if (reg->GetGameMode() != GAMEMODE_QUESTZ) {
        CWwdSpriteObject* o = m_object;
        i32 dist = reg->GetTriggerMgr()
                       ->NearestOtherPlayerUnitDistSq(o->GetSmarts(), o->m_screenX, o->m_screenY);
        if (dist < g_buteMgr.GetInt("Warlordz", "PanicRadius", 0x40)) {
            NotifyFortUnderAttack();
            return 0;
        }
    }

    if (m_cooldownTimer.Expired()) {
        if (GetRandom(9) < 5) {
            ResolveIdleAnimation();
            return 0;
        }
        ResolveBattlecryAnimation();
    }
    return 0;
}

RVA(0x00044d10, 0x106)
i32 CWarlord::UpdatePanicState() {
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) != 1) {
        return 0;
    }

    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        CWwdSpriteObject* o = m_object;
        i32 dist = g_gameReg->GetTriggerMgr()
                       ->NearestOtherPlayerUnitDistSq(o->GetSmarts(), o->m_screenX, o->m_screenY);
        if (dist >= g_buteMgr.GetInt("Warlordz", "PanicRadius", 0x40)) {
            ResolveJoyAnimation();
            return 0;
        }
    } else {

        if ((static_cast<CPlay*>(g_gameReg->GetCurrentState()))->m_levelTimer->m_remainingMs == 0) {
            ResolveMovingAnimation();
            return 0;
        }
        if (m_cooldownTimer.Expired()) {
            g_gameReg->VoiceMgr()->PlayVoice(m_object->GetObjectId(), 0x436, -1, -1, -1);
            m_cooldownTimer.m_interval = 0x7530;
            m_cooldownTimer.m_start = static_cast<u32>(g_frameTime);
        }
    }
    return 0;
}

RVA(0x00044e70, 0x87)
i32 CWarlord::FinishJoyAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        CTriggerMgr* h = g_gameReg->GetTriggerMgr();
        if (h->GetFinishState() != FINISH_STATE_ACTIVE && m_object->GetSmarts() == g_curPlayer) {
            h->SetLocalWarlord(NULL);
            g_gameReg->GetTriggerMgr()->StartFinishDelay(0x3e8);
        }
        ResolveMovingAnimation();
    }
    return 0;
}

RVA(0x00044f30, 0x38)
i32 CWarlord::FinishBattlecryAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        ResolveMovingAnimation();
    }
    return 0;
}

RVA(0x00044f80, 0x127)
i32 CWarlord::BuildFortSplashParticles() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        CWwdSpriteObject* o = m_object;
        i32 y = o->m_screenY;
        i32 x = o->m_screenX;
        if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
            CreateParticlez(
                g_gameReg->World()->ChildGroup(),
                x - 30,
                y + 10,
                "LEVEL_FORTSPLASH",
                "LEVEL_FORTSPLASH"
            );
        }

        CTriggerMgr* h = g_gameReg->GetTriggerMgr();
        if (h->GetFinishState() != FINISH_STATE_ACTIVE && m_object->GetSmarts() == g_curPlayer) {
            h->SetLocalWarlord(NULL);
            g_gameReg->GetTriggerMgr()->StartFinishDelay(0x3e8);
        }

        GruntzPlayer* slot = &g_gameReg->GetPlayer(m_object->GetSmarts());
        if (slot != NULL) {
            slot->SetWarlordObjectId(0);
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x00045100, 0x112)
i32 CWarlord::ResolveMovingAnimation() {
    if (m_deathStarted != false) {
        return 0;
    }

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_MOVING");

    SwitchAnimation(m_animMoving);

    SET_ANIMATION_ACT("B");

    m_cooldownTimer.m_interval = static_cast<u32>((rand() % 0x5dc1 + 0x1770) * 10);
    m_cooldownTimer.m_start = static_cast<u32>(g_frameTime);
    return 1;
}

RVA(0x00045270, 0x2a8)
i32 CWarlord::NotifyFortUnderAttack() {

    if (m_deathStarted == false) {
        if (!IsAnimationAct("D")) {
            if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                g_gameReg->VoiceMgr()->PlayVoice(m_object->GetObjectId(), 0x436, -1, -1, -1);
                m_cooldownTimer.m_interval = 0x7530;
                m_cooldownTimer.m_start = static_cast<u32>(g_frameTime);
            } else {
                if (m_notifyTimer.Expired()
                    && g_gameReg->GetTriggerMgr()->GetLocalWarlord() == this) {
                    g_gameReg->VoiceMgr()->PlayVoice(m_object->GetObjectId(), 0x440, -1, -1, -1);
                    RVA_DYNINIT(0x000455d0, 0xa, s_alert)
                    DATA(0x002446fc)
                    static CString s_alert("ALERT - Your Fort is under attack!");
                    g_gameReg->ChatLog()->AddMessage(
                        static_cast<LPCTSTR>(
                            g_buteMgr.GetString("Warlordz", "NotifyString", s_alert)
                        ),
                        GAME_TEXT_FLAGS_NONE,
                        0x11
                    );
                    m_notifyTimer.m_interval =
                        static_cast<u32>(g_buteMgr.GetInt("Warlordz", "NotifyTimer", 0x1770));
                    m_notifyTimer.m_start = static_cast<u32>(g_frameTime);
                }
                i64* cooldown = &m_cooldownTimer.m_start;
                cooldown[1] = static_cast<u32>((rand() % 0x5dc1 + 0x1770) * 10);
                cooldown[0] = static_cast<u32>(g_frameTime);
            }

            SwitchAnimation(m_animPanic);

            SetImageSetByName("GRUNTZ_" + m_warlordName + "_PANIC");

            SET_ANIMATION_ACT("D");
            return 1;
        }
    }
    return 0;
}

#define PLAY_WARLORD_VOICE(questzCue, otherCue)                                                    \
    {                                                                                              \
        CGruntzMgr* g = g_gameReg;                                                                 \
        if (g->GetGameMode() == GAMEMODE_QUESTZ) {                                                 \
            CWwdSpriteObject* h = m_object;                                                        \
            i32 cue = (questzCue);                                                                 \
            i32 x = h->m_screenX;                                                                  \
            i32 y = h->m_screenY;                                                                  \
            if (::PtInRect(g->GetViewBounds(), x, y)) {                                            \
                g->VoiceMgr()->PlayVoice(h->GetObjectId(), cue, -1, -1, -1);                       \
            }                                                                                      \
        } else {                                                                                   \
            g->VoiceMgr()->PlayVoice(m_object->GetObjectId(), (otherCue), -1, -1, -1);             \
        }                                                                                          \
    }

RVA(0x000455f0, 0x15b)
i32 CWarlord::ResolveDeathAnimation() {
    if (m_deathStarted != false) {
        return 0;
    }
    m_deathStarted = true;

    CGruntzMgr* g = g_gameReg;
    if (g->GetGameMode() == GAMEMODE_QUESTZ) {
        CWwdSpriteObject* h = m_object;
        i32 x = h->m_screenX;
        i32 y = h->m_screenY;
        if (::PtInRect(g->GetViewBounds(), x, y)) {
            g->VoiceMgr()->PlayVoice(h->GetObjectId(), m_ownerTag, -1, -1, -1);
        }
    } else {
        g->VoiceMgr()->PlayVoice(m_object->GetObjectId(), m_ownerTag, -1, -1, -1);
    }

    SwitchAnimation(m_animDeath);

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_DEATH");

    SET_ANIMATION_ACT("C");
    return 1;
}

RVA(0x000457b0, 0x14c)
i32 CWarlord::ResolveJoyAnimation() {
    if (m_deathStarted != false) {
        return 0;
    }

    PLAY_WARLORD_VOICE(0x435, 0x43f);

    CAnimationSequence* anim = m_animJoy;
    SwitchAnimation(anim);

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_JOY");

    SET_ANIMATION_ACT("E");
    return 1;
}

RVA(0x00045960, 0x181)
i32 CWarlord::ResolveIdleAnimation() {
    if (m_deathStarted != false) {
        return 0;
    }

    i32 idx = GetRandom(1, 3);

    PLAY_WARLORD_VOICE(idx + 0x431, idx + 0x43b);

    CAnimationSequence* anim = m_idleAnims[idx];
    SwitchAnimation(anim);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

    SetImageFrameByName("GRUNTZ_" + m_warlordName + "_IDLE", frame);

    SET_ANIMATION_ACT("A");
    return 1;
}

// @early-stop
RVA(0x00045b60, 0x161)
i32 CWarlord::ResolveBattlecryAnimation() {
    if (m_deathStarted != false) {
        return 0;
    }

    i32 idx = GetRandom(0, 2);

    PLAY_WARLORD_VOICE(idx + 0x42e, idx + 0x438);

    CAnimationSequence* anim = m_battlecryAnims[idx];
    SwitchAnimation(anim);

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_BATTLECRY");

    SET_ANIMATION_ACT("F");
    return 1;
}

// @early-stop
RVA(0x00045d30, 0x220)
CFortressFlag::CFortressFlag(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    CWwdSpriteObject* o = m_object;
    i32 v = o->m_frameImage->GetAnchorY() + o->m_screenY + 0x186a0;
    o->SetSortKey(v);
    switch (static_cast<WarlordOwner>(m_object->m_smarts)) {
        case WARLORDZ_KING:
            SetImageSetByName("GAME_FORTRESSFLAGZ_KING");
            break;
        case WARLORDZ_NAPOLEAN:
            SetImageSetByName("GAME_FORTRESSFLAGZ_NAPOLEAN");
            break;
        case WARLORDZ_PATTON:
            SetImageSetByName("GAME_FORTRESSFLAGZ_PATTON");
            break;
        case WARLORDZ_VIKING:
            SetImageSetByName("GAME_FORTRESSFLAGZ_VIKING");
            break;
        default:
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            return;
    }
    SET_ANIMATION_ACT("A");
    SwitchAnimationByName("GAME_CYCLE100", 0);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE);
    i32 idx = IDX(g_gameReg->GetPlayer(m_object->m_smarts).GetColor());
    CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(idx, 0);
    CWwdSpriteObject* spr = m_object;
    spr->SetDrawFill(SHADE_PAL_16, sel);
}

RVA_DYNINIT(0x00045fe0, 0xa, CActRegPool<CFortressFlag>::s_table)
RVA_DYNINIT(0x00046000, 0x15, CActRegPool<CFortressFlag>::s_table)
RVA_DYNINIT(0x00046030, 0xe, CActRegPool<CFortressFlag>::s_table)
RVA_DYNINIT(0x00046050, 0x1f, CActRegPool<CFortressFlag>::s_table)
template<> DATA(0x00244638)
CActReg CActRegPool<CFortressFlag>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00046080, 0x102)
void CFortressFlag::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x000461e0, 0x18d)
void CFortressFlag::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CFortressFlag>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CFortressFlag::AdvanceAnim);
}

RVA(0x000463e0, 0x17)
i32 CFortressFlag::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

RVA(0x00046410, 0x92)
i32 CFortressFlag::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode == SERIAL_POSTLOAD) {
        CWwdSpriteObject* spr = m_object;
        i32 idx = IDX(g_gameReg->GetPlayer(spr->GetSmarts()).GetColor());
        CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(idx, 0);
        spr = m_object;
        spr->SetDrawFill(SHADE_PAL_16, sel);
    }
    return 1;
}

template CActHandler& zDArray<CActHandler>::operator[](i32 id);
RVA_COMPGEN(0x000464e0, 0x74, ??A?$zDArray@P8CUserLogic@@AEHXZ@@QAEAAP8CUserLogic@@AEHXZH@Z)
