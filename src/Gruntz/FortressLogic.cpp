#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/FortressLogic.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActId.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EffectLogic.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LightMgr.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialImageRefMacros.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WarlordOwner.h>
#include <Gruntz/WwdGameReg.h>
#include <Logic/LogicEventDispatch.h>
#include <Logic/UserLogic.h>
#include <Utils/MapTyped.h>
#include <Wap/AniMgr.h>
#include <Wap/CImage.h>
#include <Wap/Dynamic.h>
#include <Wap/Wap.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Ani.h>
#include <Wwd/AniAdvance.h>
#include <Wwd/AniAdvanceCursor.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/DynamicMgrLookupInline.h>
#include <Wwd/LogicState.h>
#include <Wwd/RenderStateInline.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>
#include <stdlib.h>

RVA_DYNINIT(0x0003cfe0, 0x5, N)
RVA_DYNINIT(0x0003d000, 0x1a, N)
RVA_DYNINIT(0x0003d030, 0x5, NE)
RVA_DYNINIT(0x0003d050, 0x1a, NE)
RVA_DYNINIT(0x0003d080, 0x5, E)
RVA_DYNINIT(0x0003d0a0, 0x1f, E)
RVA_DYNINIT(0x0003d0d0, 0x5, SE)
RVA_DYNINIT(0x0003d0f0, 0x1a, SE)
RVA_DYNINIT(0x0003d120, 0x5, S)
RVA_DYNINIT(0x0003d140, 0x1f, S)
RVA_DYNINIT(0x0003d170, 0x5, SW)
RVA_DYNINIT(0x0003d190, 0x1f, SW)
RVA_DYNINIT(0x0003d1c0, 0x5, W)
RVA_DYNINIT(0x0003d1e0, 0x1f, W)
RVA_DYNINIT(0x0003d210, 0x5, NW)
RVA_DYNINIT(0x0003d230, 0x17, NW)
RVA_DYNINIT(0x0003d260, 0x5, None)
RVA_DYNINIT(0x0003d280, 0x1a, None)

inline void SetPlayerOf(CDynamic* object, i32 player) {
    if (object != NULL) {
        object->SetSmarts(player);
    }
}

RVA(0x0003d2b0, 0xf1)
i32 GruntStartingPoint(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CGruntStartingPoint)
}

RVA(0x0003d3f0, 0xf1)
i32 ExitTrigger(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CExitTrigger)
}

RVA(0x0003d530, 0xf1)
i32 GruntCreationPoint(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CGruntCreationPoint)
}

RVA(0x0003d670, 0xf1)
i32 Wormhole(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CWormhole)
}

RVA(0x0003d7b0, 0xf1)
i32 GruntPuddle(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CGruntPuddle)
}

RVA(0x0003d8f0, 0xf1)
i32 Teleporter(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CTeleporter)
}

RVA(0x0003da30, 0xf1)
i32 SecretTeleporterTrigger(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CSecretTeleporterTrigger)
}

RVA(0x0003db70, 0xf4)
i32 Warlord(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CWarlord)
}

RVA(0x0003dcb0, 0xf1)
i32 FortressFlag(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CFortressFlag)
}

RVA(0x0003ddf0, 0xf1)
i32 SecretLevelTrigger(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CSecretLevelTrigger)
}

RVA(0x0003df30, 0x161)
CGruntStartingPoint::CGruntStartingPoint(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetImageSetByName("GAME_EXIT");
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    Hide();
}

RVA_DYNINIT(0x0003e100, 0xa, CGruntStartingPoint::m_stateMap)
RVA_DYNINIT(0x0003e120, 0x15, CGruntStartingPoint::m_stateMap)
RVA_DYNINIT(0x0003e150, 0xe, CGruntStartingPoint::m_stateMap)
RVA_DYNINIT(0x0003e170, 0x1f, CGruntStartingPoint::m_stateMap)
DATA(0x002446d8)
CActReg CGruntStartingPoint::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003e1a0, 0x102)
void CGruntStartingPoint::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x0003e300, 0x18d)
void CGruntStartingPoint::BuildStateMap() {
    REGISTER_ACT(CGruntStartingPoint::m_stateMap, "A", &CGruntStartingPoint::Idle);
}

RVA(0x0003e500, 0x3)
i32 CGruntStartingPoint::Idle() {
    return 0;
}

RVA(0x0003e520, 0x1fd)
CGruntCreationPoint::CGruntCreationPoint(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    m_object->SetSortKey(SORTKEY_GRUNT_CREATION_POINT);
    SwitchAnimationByName("GAME_CYCLE100", 0);

    // Retail bug: for a player who does not take part nothing sets this, and it is used all the
    // same to pick the colours below. The object is marked for removal, so nobody sees them.
    i32 idx;
    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        if (g_pGruntzMgr->GetPlayer(m_object->GetSmarts()).IsActive() != false) {
            idx = IDX(g_pGruntzMgr->GetPlayerColor(m_object->GetSmarts()));
        } else {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    } else {
        idx = m_object->GetSmarts();
    }
    CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(idx, false);

    m_object->SetShadeOverride(SHADE_PAL_16, sel);
    CENTER_OBJECT_ON_TILE(m_object);
    SET_ANIMATION_ACT("A");
}

RVA(0x0003e7a0, 0xd7)
b32 CGruntCreationPoint::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode != SERIAL_SAVE && mode == SERIAL_POSTLOAD) {
        i32 idx;
        if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
            if (g_pGruntzMgr->GetPlayer(m_object->GetSmarts()).IsActive() != false) {
                idx = IDX(g_pGruntzMgr->GetPlayer(m_object->GetSmarts()).GetColor());
            } else {
                idx = CPlayerSlot::FindFreeColor();
            }
        } else {
            idx = m_object->GetSmarts();
        }
        CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(idx, false);
        if (sel == NULL) {
            sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
        }
        m_object->SetShadeOverride(SHADE_PAL_16, sel);
    }
    return true;
}

RVA_DYNINIT(0x0003e8c0, 0xa, CGruntCreationPoint::m_stateMap)
RVA_DYNINIT(0x0003e8e0, 0x15, CGruntCreationPoint::m_stateMap)
RVA_DYNINIT(0x0003e910, 0xe, CGruntCreationPoint::m_stateMap)
RVA_DYNINIT(0x0003e930, 0x1f, CGruntCreationPoint::m_stateMap)
DATA(0x00244700)
CActReg CGruntCreationPoint::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003e960, 0x102)
void CGruntCreationPoint::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x0003eac0, 0x18d)
void CGruntCreationPoint::BuildStateMap() {
    REGISTER_ACT(m_stateMap, "A", &CGruntCreationPoint::Idle);
}

RVA(0x0003ecc0, 0x17)
i32 CGruntCreationPoint::Idle() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

RVA(0x0003ecf0, 0x292)
CExitTrigger::CExitTrigger(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SET_ANIMATION_ACT("A");
    CENTER_OBJECT_ON_TILE(m_object);
    m_object->SetSortKey(SORTKEY_EXIT_TRIGGER);
    SET_HIT_RECT(1)
    SwitchAnimationByName("GAME_CYCLE100", 0);
    m_warlordLogic = NULL;
    CPlayerSlot* slot = &g_pGruntzMgr->m_players[m_object->m_smarts];
    if (slot->IsActive() == false) {
        m_active = false;
        return;
    }
    slot->SetFocus(ScreenPos(m_object).x, ScreenPos(m_object).y);
    CDynamic* e = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        ScreenPos(m_object).x,
        ScreenPos(m_object).y,
        0,
        "Warlord",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (e != NULL) {
        SetPlayerOf(e, m_object->m_smarts);
        e->GetLogicRecord()->Dispatch(e);

        m_warlordLogic = static_cast<CWarlord*>(e->GetLogicRecord()->UserLogic());
        if (m_object->m_smarts == g_curPlayer) {
            g_pGruntzMgr->GetGruntMgr()->SetLocalWarlord(m_warlordLogic);
        }
        CPlayerSlot* slot2 = &g_pGruntzMgr->m_players[m_object->m_smarts];
        if (slot2 != NULL) {
            slot2->SetWarlordObjectId(e->GetObjectId());
        }
    }
    m_active = true;
}

RVA(0x0003f040, 0x147)
b32 CExitTrigger::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    CArchiver* arc = ar;
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM_OR_RETURN(ar, arc, mode, typeId, object)

    CWap* holder = g_pGruntzMgr->World();
    switch (mode) {
        case SERIAL_LOAD: {
            i32 key;
            arc->Read(&m_active, sizeof(m_active));
            arc->Read(&key, sizeof(key));
            if (key != 0) {
                CDynamic* obj = holder->GetDynamicMgr()->GetObjectById(key);
                m_warlordLogic = static_cast<CWarlord*>(obj->GetLogicRecord()->UserLogic());
                if (m_warlordLogic == NULL) {
                    return false;
                }
            } else {
                m_warlordLogic = NULL;
            }
            break;
        }
        case SERIAL_SAVE: {
            arc->Write(&m_active, sizeof(m_active));
            if (m_warlordLogic == NULL) {
                g_syncCount++;
                i32 id = 0;
                arc->Write(&id, sizeof(id));
            } else {
                g_syncCount++;
                i32 id = 0;
                if (m_warlordLogic->GetSpriteObject() != NULL) {
                    id = m_warlordLogic->GetSpriteObject()->GetObjectId();
                }
                arc->Write(&id, sizeof(id));
            }
            break;
        }
    }
    return true;
}

RVA_DYNINIT(0x0003f1f0, 0xa, CExitTrigger::m_stateMap)
RVA_DYNINIT(0x0003f210, 0x15, CExitTrigger::m_stateMap)
RVA_DYNINIT(0x0003f240, 0xe, CExitTrigger::m_stateMap)
RVA_DYNINIT(0x0003f260, 0x1f, CExitTrigger::m_stateMap)
DATA(0x002445c0)
CActReg CExitTrigger::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003f290, 0x102)
void CExitTrigger::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x0003f3f0, 0x18d)
void CExitTrigger::BuildStateMap() {
    REGISTER_ACT(m_stateMap, "A", &CExitTrigger::Idle);
}

RVA(0x0003f5f0, 0x526)
i32 CExitTrigger::Idle() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        CSprite* trig = m_object;
        g_pGruntzMgr->GetGruntMgr()
            ->CheckExitLevel(trig->m_screenX, trig->m_screenY, &trig->m_hitRect);
    } else if (m_active != false) {
        i32 hitPlayerIndex;
        i32 hitUnitIndex;
        CSprite* obj = m_object;
        if (g_pGruntzMgr->GetGruntMgr()->FindGruntInArea(
                obj->m_screenX,
                obj->m_screenY,
                &obj->m_hitRect,
                &hitPlayerIndex,
                &hitUnitIndex,
                NULL
            )
            != NULL) {
            i32 owningPlayer = m_object->GetSmarts();
            // Retail bug: only the first grunt in the area is looked at, and the gruntz are
            // searched by player. A grunt of the owner at the entrance keeps out every player with
            // a higher number, but none with a lower one.
            if (hitPlayerIndex == owningPlayer) {
                return 0;
            }
            m_active = false;
            CPlayerSlot* loser = &g_pGruntzMgr->GetPlayer(owningPlayer);
            CPlayerSlot* winner = &g_pGruntzMgr->GetPlayer(hitPlayerIndex);
            if (loser != NULL) {
                g_pGruntzMgr->GetChatMgr()->AddString(
                    loser->GetName() + " was conquered by " + winner->GetName() + "!",
                    GAME_TEXT_FLAGS_NONE,
                    GAME_TEXT_NO_TINT
                );
                loser->SetEliminated(true);
            }
            g_pGruntzMgr->GetStatsMgr()->RecordFlagCapture(hitPlayerIndex, owningPlayer);
            g_pGruntzMgr->GetGruntMgr()->StartPlayerDefeatSequence(owningPlayer);
            g_pGruntzMgr->GetGruntMgr()
                ->RemoveGrunt(hitPlayerIndex, hitUnitIndex, DEATH_EXIT, IDX(PLAYER_SLOT_NONE));
            if (m_warlordLogic != NULL) {
                m_warlordLogic->SetDeath();
                m_warlordLogic = NULL;
            }
            CPlayerSlot* claimed = &g_pGruntzMgr->GetPlayer(hitPlayerIndex);
            if (claimed != NULL) {
                CDynamic* warlordObj = g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(
                    claimed->GetWarlordObjectId()
                );
                CWarlord* wl = static_cast<CWarlord*>(warlordObj->GetLogicRecord()->UserLogic());
                if (wl != NULL) {
                    wl->SetJoy();
                }
            }
            CDynamicMgr* grp = g_pGruntzMgr->World()->GetDynamicMgr();
            POSITION pos = grp->GetHeadPosition();
            while (pos != NULL) {
                CDynamic* cur = grp->GetNextObject(pos);
                if (cur->GetLogicRecord()->GetDispatch() == GruntCreationPoint
                    && cur->GetSmarts() == owningPlayer) {
                    cur->SetSmarts(hitPlayerIndex);
                    CShadeTable* tbl = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
                        IDX(g_pGruntzMgr->GetPlayer(hitPlayerIndex).GetColor()),
                        false
                    );
                    cur->SetShadeOverride(SHADE_PAL_16, tbl);
                    if (hitPlayerIndex == g_curPlayer) {
                        CPoint* mark = g_coordPool.Pop();
                        mark->x = (cur->m_screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
                        mark->y = (cur->m_screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
                        static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())
                            ->m_startMarkers.Add(mark);
                    }
                }
                if (cur->GetLogicRecord()->GetDispatch() == FortressFlag
                    && cur->GetSmarts() == owningPlayer) {
                    cur->SetSmarts(hitPlayerIndex);
                    CShadeTable* tbl = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
                        IDX(g_pGruntzMgr->GetPlayer(hitPlayerIndex).GetColor()),
                        false
                    );
                    cur->SetShadeOverride(SHADE_PAL_16, tbl);
                }
            }
            if (owningPlayer == g_curPlayer) {
                g_pGruntzMgr->GetGruntMgr()->BeginLevelFinish(FINISH_REASON_FORTRESS_OVERTAKEN);
            } else {
                CPlayerSlot* board = &g_pGruntzMgr->GetPlayer(owningPlayer);
                if (board != NULL && board->IsHumanControlled() == false) {
                    board->GetCompConAI()->Deactivate();
                }
            }
        } else {
            i32 lostPlayer = m_object->GetSmarts();
            if (lostPlayer == g_curPlayer) {
                return 0;
            }
            CPlayerSlot* slot = &g_pGruntzMgr->GetPlayer(lostPlayer);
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
            m_active = false;
            if (m_warlordLogic != NULL) {
                m_warlordLogic->SetDeath();
                m_warlordLogic = NULL;
            }
            CDynamicMgr* grp = g_pGruntzMgr->World()->GetDynamicMgr();
            POSITION pos = grp->GetHeadPosition();
            while (pos != NULL) {
                CDynamic* cur = grp->GetNextObject(pos);
                LogicDispatchFn dispatch = cur->GetLogicRecord()->GetDispatch();
                if (dispatch == GruntCreationPoint || dispatch == FortressFlag) {
                    if (cur->GetSmarts() == m_object->GetSmarts()) {
                        i32 x = cur->m_screenX;
                        i32 y = cur->m_screenY;
                        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), x, y)) {
                            CSprite* fx = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                                0,
                                x,
                                y,
                                SORTKEY_OVERLAY,
                                "Explosion",
                                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                            );
                            if (fx != NULL) {
                                fx->SetAnimationByName("GAME_EXPLOSION3", false);
                                fx->SetSmarts(0);
                                fx->SetScore(0);
                            }
                        }
                        cur->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                    }
                }
            }
            g_pGruntzMgr->GetGruntMgr()->ExitGruntz(m_object->GetSmarts());
        }
    }
    return 0;
}

RVA(0x0003fc70, 0x1db)
CWormhole::CWormhole(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    SetImageSetByName("GAME_WORMHOLE");
    SwitchAnimationByName("GAME_WORMHOLE", 0);
    m_object->SetSortKey(SORTKEY_TELEPORT);
    SET_ANIMATION_ACT("A");
    i32 kind = m_object->GetSmarts();
    CShadeTable* color;
    if (kind == WORMHOLE_ENTRANCE_COLOR) {
        CLightMgr* lightFxMgr = g_pGruntzMgr->GetLightMgr();
        color = lightFxMgr->GetShadeTable(g_ButeMgr.GetInt("Wormhole", "EntranceColor", 3));
    } else {
        color = g_pGruntzMgr->GetLightMgr()->GetShadeTable(kind);
    }
    m_object->SetShadeOverride(SHADE_DST_BY_SRC_16, color);
}

RVA(0x0003fed0, 0xa9)
b32 CWormhole::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode == SERIAL_POSTLOAD) {
        i32 kind = m_object->GetSmarts();
        CShadeTable* color;
        if (kind == WORMHOLE_ENTRANCE_COLOR) {
            CLightMgr* lightFxMgr = g_pGruntzMgr->GetLightMgr();
            color = lightFxMgr->GetShadeTable(g_ButeMgr.GetInt("Wormhole", "EntranceColor", 3));
        } else {
            color = g_pGruntzMgr->GetLightMgr()->GetShadeTable(kind);
        }
        m_object->SetShadeOverride(SHADE_DST_BY_SRC_16, color);
    }
    return true;
}

RVA_DYNINIT(0x0003ffb0, 0xa, CWormhole::m_stateMap)
RVA_DYNINIT(0x0003ffd0, 0x15, CWormhole::m_stateMap)
RVA_DYNINIT(0x00040000, 0xe, CWormhole::m_stateMap)
RVA_DYNINIT(0x00040020, 0x1f, CWormhole::m_stateMap)
DATA(0x00244660)
CActReg CWormhole::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00040050, 0x102)
void CWormhole::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x000401b0, 0x18d)
void CWormhole::BuildStateMap() {
    REGISTER_ACT(CWormhole::m_stateMap, "A", &CWormhole::Idle);
}

RVA(0x000403b0, 0xa5)
i32 CWormhole::Idle() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    CSprite* g = m_wwdObject;
    if (!g->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    g->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));

    i32 teleporterX = m_object->m_speedX;
    i32 teleporterY = m_object->m_speedY;
    if (teleporterX == 0 || teleporterY == 0) {
        return 0;
    }

    CObList* list = g_pGruntzMgr->World()->GetDynamicMgr()->GetList();
    if (list == NULL) {
        return 0;
    }
    POSITION pos = list->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = g_pGruntzMgr->World()->GetDynamicMgr()->GetNextObject(pos);
        if (obj != NULL) {
            CLogic* record = obj->GetLogicRecord();
            if (record->GetDispatch() == &Teleporter && obj->m_screenX == teleporterX
                && obj->m_screenY == teleporterY && record->UserLogic() != NULL) {
                static_cast<CTeleporter*>(record->UserLogic())->SetOpen();
            }
        }
    }
    return 0;
}

RVA(0x00040490, 0x1ab)
CGruntPuddle::CGruntPuddle(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    m_object->SetSortKey(SORTKEY_GRUNT_PUDDLE);
    SetImageSetByName("GRUNTZ_GRUNTPUDDLE");
    SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE1", 0);
    SET_ANIMATION_ACT("A");
    Hide();
    CENTER_OBJECT_ON_TILE(m_object);
    m_pending = true;
    m_placed = false;
}

RVA_DYNINIT(0x000406b0, 0xa, CGruntPuddle::m_stateMap)
RVA_DYNINIT(0x000406d0, 0x15, CGruntPuddle::m_stateMap)
RVA_DYNINIT(0x00040700, 0xe, CGruntPuddle::m_stateMap)
RVA_DYNINIT(0x00040720, 0x1f, CGruntPuddle::m_stateMap)
DATA(0x002445e8)
CActReg CGruntPuddle::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00040750, 0x102)
void CGruntPuddle::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x000408b0, 0x2ac)
void CGruntPuddle::BuildStateMap() {
    REGISTER_ACT(CGruntPuddle::m_stateMap, "A", &CGruntPuddle::Wait);
    REGISTER_ACT(CGruntPuddle::m_stateMap, "B", &CGruntPuddle::Idle);
}

RVA(0x00040c10, 0x3)
i32 CGruntPuddle::Wait() {
    return 0;
}

RVA(0x00040c30, 0xb3)
b32 CGruntPuddle::Init(i32 playerIndex, i32 colorIndex, b32 animatePlacement, i32 gaugePoints) {
    CSprite* o = m_object;
    m_tile.x = o->m_screenX >> TILE_SHIFT_PX;
    m_tile.y = o->m_screenY >> TILE_SHIFT_PX;
    m_gaugePoints = gaugePoints;
    m_playerIndex = playerIndex;
    m_colorIndex = colorIndex;
    CShadeTable* shade = g_pGruntzMgr->GruntPalettes()->GetShadeTable(colorIndex, false);
    m_object->SetShadeOverride(SHADE_PAL_16, shade);
    m_wwdObject->Show();
    SET_ANIMATION_ACT("B");
    if (animatePlacement == false) {
        m_placed = true;
        m_pending = false;
        SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2", 0);
    }
    return true;
}

RVA(0x00040d20, 0xe3)
i32 CGruntPuddle::Idle() {
    if (m_placed != false) {
        CGruntzMgr* reg = g_pGruntzMgr;
        i32 ty = m_tile.y;
        CMapMgr* grid = reg->GetMapMgr();
        i32 tx = m_tile.x;
        i32 flags = grid->CellFlagsAt(tx, ty);
        if ((flags & BLOCKED_MASK_TERRAIN) != 0 || (flags & IDX(CELL_FLAG_DEATH)) != 0) {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            CGruntMgr* manager = g_pGruntzMgr->GetGruntMgr();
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
    CSprite* o = m_wwdObject;
    if (o->GetAnimationCursor().IsComplete()) {
        if (m_placed == false) {
            SwitchAnimationByName("GRUNTZ_GRUNTPUDDLE_GRUNTPUDDLE2", 0);
            m_placed = true;
            m_pending = false;
        } else {
            o->Hide();
        }
    }
    return 0;
}

RVA(0x00040e50, 0x170)
b32 CGruntPuddle::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_tile.x, sizeof(m_tile.x));
            ar->Write(&m_tile.y, sizeof(m_tile.y));
            ar->Write(&m_pending, sizeof(m_pending));
            ar->Write(&m_placed, sizeof(m_placed));
            ar->Write(&m_gaugePoints, sizeof(m_gaugePoints));
            ar->Write(&m_playerIndex, sizeof(m_playerIndex));
            ar->Write(&m_colorIndex, sizeof(m_colorIndex));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_tile.x, sizeof(m_tile.x));
            ar->Read(&m_tile.y, sizeof(m_tile.y));
            ar->Read(&m_pending, sizeof(m_pending));
            ar->Read(&m_placed, sizeof(m_placed));
            ar->Read(&m_gaugePoints, sizeof(m_gaugePoints));
            ar->Read(&m_playerIndex, sizeof(m_playerIndex));
            ar->Read(&m_colorIndex, sizeof(m_colorIndex));
            break;
        case SERIAL_POSTLOAD: {
            CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(m_colorIndex, false);
            if (sel == NULL) {
                sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
            }
            m_object->SetShadeOverride(SHADE_PAL_16, sel);
            break;
        }
    }
    return true;
}

RVA(0x00041020, 0x170)
CTeleporter::CTeleporter(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    m_object->SetSortKey(SORTKEY_TELEPORT);
    CENTER_OBJECT_ON_TILE(m_object);
    SetColor();
    SetOpen();
}

RVA(0x000411f0, 0xa0)
void CTeleporter::SetColor() {
    TeleporterKind kind = static_cast<TeleporterKind>(m_object->GetSmarts());

    if (kind == TELEPORTER_SECRET) {

        if (m_object->GetHealth() == 0) {
            m_object->SetHealth(g_ButeMgr.GetInt("Wormhole", "SecretColor", 1));
        }
    } else if (kind == TELEPORTER_SINGLE_USE) {

        if (m_object->GetHealth() == 0) {
            m_object->SetHealth(g_ButeMgr.GetInt("Wormhole", "SingleUseColor", 2));
        }
    } else {

        if (m_object->GetHealth() == 0) {
            m_object->SetHealth(g_ButeMgr.GetInt("Wormhole", "NormalColor", 4));
        }
    }

    CShadeTable* color = g_pGruntzMgr->GetLightMgr()->GetShadeTable(m_object->GetHealth());
    m_object->SetShadeOverride(SHADE_DST_BY_SRC_16, color);
}

RVA(0x000412c0, 0x63)
b32 CTeleporter::SetOpen() {
    SetImageSetByName("GAME_WORMHOLE");
    SwitchAnimationByName("GAME_TELEPORTEROPEN", 0);
    SET_ANIMATION_ACT("A");
    m_armed = true;
    m_closing = false;
    m_wwdObject->Show();
    return true;
}

RVA(0x00041350, 0xee)
b32 CTeleporter::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    m_openTimer.Archive(ar, mode, typeId, object);
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_armed, sizeof(m_armed));
            ar->Write(&m_closing, sizeof(m_closing));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_armed, sizeof(m_armed));
            ar->Read(&m_closing, sizeof(m_closing));
            break;
        case SERIAL_POSTLOAD:
            SetColor();
            break;
    }
    return true;
}

RVA_DYNINIT(0x00041480, 0xa, CTeleporter::m_stateMap)
RVA_DYNINIT(0x000414a0, 0x15, CTeleporter::m_stateMap)
RVA_DYNINIT(0x000414d0, 0xe, CTeleporter::m_stateMap)
RVA_DYNINIT(0x000414f0, 0x1f, CTeleporter::m_stateMap)
DATA(0x002446b0)
CActReg CTeleporter::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00041520, 0x102)
void CTeleporter::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x00041680, 0x2ac)
void CTeleporter::BuildStateMap() {
    REGISTER_ACT(CTeleporter::m_stateMap, "A", &CTeleporter::Open);
    REGISTER_ACT(CTeleporter::m_stateMap, "B", &CTeleporter::Idle);
}

RVA(0x000419e0, 0x81)
i32 CTeleporter::Open() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(cur, g_engineFrameDelta)
    if (!cur->IsComplete()) {
        return 0;
    }

    m_openTimer.Start(m_object->GetLogicRecord()->GetSpeed());
    SwitchAnimationByName("GAME_TELEPORTER", 0);
    SET_ANIMATION_ACT("B");
    return 0;
}

RVA(0x00041aa0, 0x312)
i32 CTeleporter::Idle() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    CSprite* a = m_wwdObject;
    if (a->GetAnimationCursor().IsComplete()) {
        if (static_cast<TeleporterKind>(m_object->GetSmarts()) == TELEPORTER_SINGLE_USE) {
            a->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        } else {
            a->Hide();
        }
        return 0;
    }

    if (m_closing == false) {
        CSprite* o = m_object;
        i32 y = o->m_screenY;
        i32 x = o->m_screenX;
        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), x, y)) {
            g_pGruntzMgr->GetGruntMgr()->SetTeleportWanted(true);
        }
    }
    if (m_armed == false) {
        return 0;
    }

    CSprite* o = m_object;
    if (o->GetLogicRecord()->GetSpeed() != 0) {
        if (m_openTimer.Expired()) {
            SwitchAnimationByName("GAME_TELEPORTERCLOSE", 0);
            m_object->GetLogicRecord()->SetSpeed(0);
            m_closing = true;
            return 0;
        }
    }

    i32 playerIndex;
    i32 unitIndex;
    CGrunt* grunt =
        g_pGruntzMgr->GetGruntMgr()
            ->FindGruntAtPoint(o->m_screenX, o->m_screenY, &playerIndex, &unitIndex, true);
    if (grunt == NULL) {
        return 0;
    }

    if (static_cast<TeleporterKind>(m_object->GetSmarts()) == TELEPORTER_SECRET) {
        grunt->Teleport(m_object->m_speedX, m_object->m_speedY, true, true);
        g_pGruntzMgr->GetStatsMgr()->RecordSecretFound();
        SwitchAnimationByName("GAME_TELEPORTERCLOSE", 0);
        CSprite* s = m_object;
        CSprite* spawned = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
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
        CSprite* s = m_object;
        CSprite* spawned = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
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
        grunt->Teleport(m_object->m_speedX, m_object->m_speedY, false, false);
        SwitchAnimationByName("GAME_TELEPORTERCLOSE", 0);
    }

    m_armed = false;
    m_closing = true;
    if (grunt == g_pGruntzMgr->GetGruntMgr()->SoleSelectedGrunt() && playerIndex == g_curPlayer) {
        CDynamic* g = grunt->GetSpriteObject();
        static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())
            ->SetViewCenter(g->m_screenX, g->m_screenY);
    }
    return 0;
}

RVA(0x00041e90, 0x1ac)
CSecretTeleporterTrigger::CSecretTeleporterTrigger(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {

    if (g_pGruntzMgr->IsEasyMode()) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    } else {
        CENTER_OBJECT_ON_TILE(m_object);
        m_object->SetSortKey(0);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        Hide();
        SET_ANIMATION_ACT("A");
        g_pGruntzMgr->GetStatsMgr()->AddAvailableSecret();
    }
}

RVA_DYNINIT(0x000420b0, 0xa, CSecretTeleporterTrigger::m_stateMap)
RVA_DYNINIT(0x000420d0, 0x15, CSecretTeleporterTrigger::m_stateMap)
RVA_DYNINIT(0x00042100, 0xe, CSecretTeleporterTrigger::m_stateMap)
RVA_DYNINIT(0x00042120, 0x1f, CSecretTeleporterTrigger::m_stateMap)
DATA(0x00244688)
CActReg CSecretTeleporterTrigger::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00042150, 0x102)
void CSecretTeleporterTrigger::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x000422b0, 0x18d)
void CSecretTeleporterTrigger::BuildStateMap() {
    REGISTER_ACT(m_stateMap, "A", &CSecretTeleporterTrigger::Idle);
}

RVA(0x000424b0, 0x1a0)
CSecretLevelTrigger::CSecretLevelTrigger(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ && g_pGruntzMgr->IsCustomLevel() == false) {
        CENTER_OBJECT_ON_TILE(m_object);
        m_object->SetSortKey(0);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
        Hide();
        SET_ANIMATION_ACT("A");
    } else {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
}

RVA_DYNINIT(0x000426c0, 0xa, CSecretLevelTrigger::m_stateMap)
RVA_DYNINIT(0x000426e0, 0x15, CSecretLevelTrigger::m_stateMap)
RVA_DYNINIT(0x00042710, 0xe, CSecretLevelTrigger::m_stateMap)
RVA_DYNINIT(0x00042730, 0x1f, CSecretLevelTrigger::m_stateMap)
DATA(0x00244598)
CActReg CSecretLevelTrigger::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00042760, 0x102)
void CSecretLevelTrigger::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x000428c0, 0x18d)
void CSecretLevelTrigger::BuildStateMap() {
    REGISTER_ACT(m_stateMap, "A", &CSecretLevelTrigger::Idle);
}

RVA(0x00042ac0, 0x90)
i32 CSecretLevelTrigger::Idle() {
    i32 playerIndex, unitIndex;
    CSprite* spr = m_object;
    CGrunt* hit =
        g_pGruntzMgr->GetGruntMgr()
            ->FindGruntAtPoint(spr->m_screenX, spr->m_screenY, &playerIndex, &unitIndex, true);
    if (hit != NULL) {
        spr = m_object;
        b32 equipped = true;
        i32 requiredTool = spr->GetPowerup();
        i32 requiredToy = spr->GetDamage();

        if (requiredTool != IDX(PICKUP_NONE) && IDX(hit->GetActivePickupType()) != requiredTool) {
            equipped = false;
        }
        if (requiredToy != IDX(PICKUP_NONE) && IDX(hit->GetCarriedToyType()) != requiredToy) {
            equipped = false;
        }
        if (equipped != false) {
            g_pGruntzMgr->GetGruntMgr()
                ->RemoveGrunt(playerIndex, unitIndex, DEATH_DRAIN, IDX(PLAYER_SLOT_NONE));
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x00042b80, 0x153)
i32 CSecretTeleporterTrigger::Idle() {
    i32 playerIndex, unitIndex;
    CSprite* o = m_object;
    CGrunt* hit =
        g_pGruntzMgr->GetGruntMgr()
            ->FindGruntAtPoint(o->m_screenX, o->m_screenY, &playerIndex, &unitIndex, true);
    if (hit != NULL) {
        o = m_object;
        CSprite* spr = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
            0,
            (o->GetScore() << TILE_SHIFT_PX) + TILE_HALF_PX,
            (o->GetPoints() << TILE_SHIFT_PX) + TILE_HALF_PX,
            0,
            "Teleporter",
            WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
        );
        if (spr != NULL) {
            spr->SetSmarts(IDX(TELEPORTER_SECRET));
            spr->GetLogicRecord()->SetSpeed(m_object->GetLogicRecord()->GetSpeed());
            spr->SetSpeedX(m_object->m_speedX);
            spr->SetSpeedY(m_object->m_speedY);
            spr->SetPowerup(m_object->GetPowerup());
            spr->SetDamage(m_object->GetDamage());
            spr->SetScore(m_object->GetScore());
            spr->SetPoints(m_object->GetPoints());
            spr->SetHealth(0);
            CSprite* eo = hit->GetSpriteObject();
            CGruntzMgr* g = g_pGruntzMgr;
            i32 ey = eo->m_screenY;
            i32 ex = eo->m_screenX;
            CPlane* rc = g->World()->GetLevel()->m_mainPlane;
            if (::PtInRect(rc->GetPlaneViewRect(), ex, ey)) {
                g->GetVoiceMgr()->PlayVoice(
                    hit,
                    VOICE_SECRETSPOT,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x00042d40, 0x750)
CWarlord::CWarlord(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    CENTER_OBJECT_ON_TILE(m_object);

    m_object->SetSortKey(SORTKEY_WARLORD);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);

    i32 owner = m_object->GetSmarts();
    i32 warlord = owner + 1;
    i32 cfg = IDX(g_pGruntzMgr->GetPlayer(owner).GetColor());
    if (cfg < 0 || cfg >= TINT_COUNT) {
        cfg = 0;
    }
    CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(cfg, false);
    if (sel == NULL) {
        sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
    }
    m_object->SetShadeOverride(SHADE_PAL_16, sel);

    switch (warlord) {
        case IDX(WARLORDZ_KING) + 1:
            m_warlordName = "WARLORDZ_KING";
            m_deathVoice = VOICE_DEATHZKING;
            break;
        case IDX(WARLORDZ_NAPOLEAN) + 1:
            m_warlordName = "WARLORDZ_NAPOLEAN";
            m_deathVoice = VOICE_DEATHNAPOLEAN;
            break;
        case IDX(WARLORDZ_PATTON) + 1:
            m_warlordName = "WARLORDZ_PATTON";
            m_deathVoice = VOICE_DEATHZPATTON;
            break;
        case IDX(WARLORDZ_VIKING) + 1:
            m_warlordName = "WARLORDZ_VIKING";
            m_deathVoice = VOICE_DEATHZVIKING;
            break;
        default:
            g_pGruntzMgr->ReportError(IDX(IDS_CONTINUE_GAME), 1001);
            return;
    }

    static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())
        ->LoadGrunt(m_warlordName, true, false, NULL);

    m_idleAnims[0] = FindAnimation("GRUNTZ_" + m_warlordName + "_IDLE1");
    m_idleAnims[1] = FindAnimation("GRUNTZ_" + m_warlordName + "_IDLE2");
    m_idleAnims[2] = FindAnimation("GRUNTZ_" + m_warlordName + "_IDLE3");
    m_idleAnims[3] = FindAnimation("GRUNTZ_" + m_warlordName + "_IDLE4");
    m_battlecryAnims[0] = FindAnimation("GRUNTZ_" + m_warlordName + "_BATTLECRY1");
    m_battlecryAnims[1] = FindAnimation("GRUNTZ_" + m_warlordName + "_BATTLECRY2");
    m_battlecryAnims[2] = FindAnimation("GRUNTZ_" + m_warlordName + "_BATTLECRY3");
    m_animJoy = FindAnimation("GRUNTZ_" + m_warlordName + "_JOY");
    m_animDeath = FindAnimation("GRUNTZ_" + m_warlordName + "_DEATH");
    m_animMoving = FindAnimation("GRUNTZ_" + m_warlordName + "_MOVING");
    m_animPanic = FindAnimation("GRUNTZ_" + m_warlordName + "_PANIC");

    m_notifyTimer.Clear();
    m_deathStarted = false;
    SetMoving();
}

RVA(0x00043670, 0xc20)
b32 CWarlord::Archive(CArchiver* ar, i32 mode, u32 typeId, long obj) {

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
            // proven: the payload of Archive is a long; the engine passes the object in it.
            CDynamic* dynamic = reinterpret_cast<CDynamic*>(obj);
            m_gameObject = dynamic;
            m_wwdObject = static_cast<CSprite*>(dynamic);
            m_ownerLogicRecord = dynamic->GetLogicRecord();
            if (strlen(hdr) == 0) {
                m_previousAnimation = NULL;
            } else {
                CMapStringToPtr* map = &m_ownerLogicRecord->GetWorld()->m_aniMgr->m_animations;
                CAni* previousAnimation = MapFind<CAni>(*map, hdr);
                m_previousAnimation = previousAnimation;
            }
            break;
        }
        case SERIAL_SAVE: {
            memset(buf, 0, sizeof(buf));
            if (m_previousAnimation != NULL) {
                strcpy(
                    buf,
                    static_cast<const char*>(m_ownerLogicRecord->GetWorld()
                                                 ->m_aniMgr->FindAnimationKey(m_previousAnimation))
                );
            }
            ar->Write(buf, SERIAL_NAME_LEN);
            ar->Write(m_blob, sizeof(m_blob));
            break;
        }
    }

    switch (mode) {
        case SERIAL_SAVE: {
            CWap* world = m_ownerLogicRecord->GetWorld();
            if (world == NULL) {
                goto fail;
            }
            g_syncCount++;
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
            ar->Write(&m_deathVoice, sizeof(m_deathVoice));
            break;
        }
        case SERIAL_LOAD: {
            CWap* world = m_ownerLogicRecord->GetWorld();
            if (world == NULL) {
                return false;
            }
            g_syncCount++;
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
            ar->Read(&m_deathVoice, sizeof(m_deathVoice));
            break;
        }
        case SERIAL_POSTLOAD: {

            CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
                IDX(g_pGruntzMgr->GetPlayer(m_object->GetSmarts()).GetColor()),
                false
            );
            if (sel == NULL) {
                sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
            }
            m_object->SetShadeOverride(SHADE_PAL_16, sel);
            break;
        }
    }

    m_cooldownTimer.Archive(ar, mode, typeId, obj);
    m_notifyTimer.Archive(ar, mode, typeId, obj);
    return true;
fail:
    return false;
}

RVA_DYNINIT(0x000445a0, 0xa, CWarlord::m_stateMap)
RVA_DYNINIT(0x000445c0, 0x15, CWarlord::m_stateMap)
RVA_DYNINIT(0x000445f0, 0xe, CWarlord::m_stateMap)
RVA_DYNINIT(0x00044610, 0x1f, CWarlord::m_stateMap)
DATA(0x00244610)
CActReg CWarlord::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00044640, 0x102)
void CWarlord::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x000447a0, 0x333)
void CWarlord::BuildStateMap() {
    REGISTER_ACT(CWarlord::m_stateMap, "A", &CWarlord::Idle);
    REGISTER_ACT(CWarlord::m_stateMap, "B", &CWarlord::Moving);
    REGISTER_ACT(CWarlord::m_stateMap, "C", &CWarlord::Death);
    REGISTER_ACT(CWarlord::m_stateMap, "D", &CWarlord::Panic);
    REGISTER_ACT(CWarlord::m_stateMap, "E", &CWarlord::Joy);
    REGISTER_ACT(CWarlord::m_stateMap, "F", &CWarlord::BattleCry);
}

RVA(0x00044bb0, 0x38)
i32 CWarlord::Idle() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        SetMoving();
    }
    return 0;
}

RVA(0x00044c00, 0xc6)
i32 CWarlord::Moving() {
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) != 1) {
        return 0;
    }

    CGruntzMgr* reg = g_pGruntzMgr;
    if (reg->GetGameMode() != GAMEMODE_QUESTZ) {
        CSprite* o = m_object;
        i32 dist = reg->GetGruntMgr()
                       ->NearestOtherPlayerUnitDistSq(o->GetSmarts(), o->m_screenX, o->m_screenY);
        if (dist < g_ButeMgr.GetInt("Warlordz", "PanicRadius", 64)) {
            SetPanic();
            return 0;
        }
    }

    if (m_cooldownTimer.Expired()) {
        if (GetRandom(9) < 5) {
            SetIdle();
            return 0;
        }
        SetBattleCry();
    }
    return 0;
}

RVA(0x00044d10, 0x106)
i32 CWarlord::Panic() {
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) != 1) {
        return 0;
    }

    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        CSprite* o = m_object;
        i32 dist = g_pGruntzMgr->GetGruntMgr()
                       ->NearestOtherPlayerUnitDistSq(o->GetSmarts(), o->m_screenX, o->m_screenY);
        if (dist >= g_ButeMgr.GetInt("Warlordz", "PanicRadius", 64)) {
            SetJoy();
            return 0;
        }
    } else {

        if (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())->GetLevelTimer()->GetRemainingMs()
            == 0) {
            SetMoving();
            return 0;
        }
        if (m_cooldownTimer.Expired()) {
            g_pGruntzMgr->GetVoiceMgr()->PlayWarlordVoice(
                m_object->GetObjectId(),
                VOICE_WARLORDZSINGLEPLAYER_PANIC,
                VOICE_ANY_VARIANT,
                VOICE_DEFAULT_PRIORITY,
                VOICE_DEFAULT_PERCENT
            );
            m_cooldownTimer.Start(30000);
        }
    }
    return 0;
}

RVA(0x00044e70, 0x87)
i32 CWarlord::Joy() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        CGruntMgr* h = g_pGruntzMgr->GetGruntMgr();
        if (h->GetFinishState() != FINISH_STATE_ACTIVE && m_object->GetSmarts() == g_curPlayer) {
            h->SetLocalWarlord(NULL);
            g_pGruntzMgr->GetGruntMgr()->StartFinishDelay(1000);
        }
        SetMoving();
    }
    return 0;
}

RVA(0x00044f30, 0x38)
i32 CWarlord::BattleCry() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        SetMoving();
    }
    return 0;
}

RVA(0x00044f80, 0x127)
i32 CWarlord::Death() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        CSprite* o = m_object;
        i32 y = o->m_screenY;
        i32 x = o->m_screenX;
        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), x, y)) {
            CreateParticlez(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                x - 30,
                y + 10,
                "LEVEL_FORTSPLASH",
                "LEVEL_FORTSPLASH"
            );
        }

        CGruntMgr* h = g_pGruntzMgr->GetGruntMgr();
        if (h->GetFinishState() != FINISH_STATE_ACTIVE && m_object->GetSmarts() == g_curPlayer) {
            h->SetLocalWarlord(NULL);
            g_pGruntzMgr->GetGruntMgr()->StartFinishDelay(1000);
        }

        CPlayerSlot* slot = &g_pGruntzMgr->GetPlayer(m_object->GetSmarts());
        if (slot != NULL) {
            slot->SetWarlordObjectId(0);
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x00045100, 0x112)
b32 CWarlord::SetMoving() {
    if (m_deathStarted != false) {
        return false;
    }

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_MOVING");

    SetAni(m_animMoving, false);

    SET_ANIMATION_ACT("B");

    m_cooldownTimer.Start(GetRandom(6000, 30000) * 10);
    return true;
}

RVA(0x00045270, 0x2a8)
b32 CWarlord::SetPanic() {

    if (m_deathStarted == false) {
        if (!IsAnimationAct("D")) {
            if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                g_pGruntzMgr->GetVoiceMgr()->PlayWarlordVoice(
                    m_object->GetObjectId(),
                    VOICE_WARLORDZSINGLEPLAYER_PANIC,
                    VOICE_ANY_VARIANT,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
                m_cooldownTimer.Start(30000);
            } else {
                if (m_notifyTimer.Expired()
                    && g_pGruntzMgr->GetGruntMgr()->GetLocalWarlord() == this) {
                    g_pGruntzMgr->GetVoiceMgr()->PlayWarlordVoice(
                        m_object->GetObjectId(),
                        VOICE_WARLORDZMULTIPLAYER_PANIC,
                        VOICE_ANY_VARIANT,
                        VOICE_DEFAULT_PRIORITY,
                        VOICE_DEFAULT_PERCENT
                    );
                    RVA_DYNINIT(0x000455d0, 0xa, s_alert)
                    DATA(0x002446fc)
                    static CString s_alert("ALERT - Your Fort is under attack!");
                    g_pGruntzMgr->GetChatMgr()->AddString(
                        static_cast<LPCTSTR>(
                            g_ButeMgr.GetString("Warlordz", "NotifyString", s_alert)
                        ),
                        GAME_TEXT_FLAGS_NONE,
                        GAME_TEXT_NO_TINT
                    );
                    m_notifyTimer.Start(g_ButeMgr.GetInt("Warlordz", "NotifyTimer", 6000));
                }
                m_cooldownTimer.Start(GetRandom(6000, 30000) * 10);
            }

            SetAni(m_animPanic, false);

            SetImageSetByName("GRUNTZ_" + m_warlordName + "_PANIC");

            SET_ANIMATION_ACT("D");
            return true;
        }
    }
    return false;
}

#define PLAY_WARLORD_VOICE(questzCue, otherCue)                                                    \
    {                                                                                              \
        CGruntzMgr* g = g_pGruntzMgr;                                                              \
        if (g->GetGameMode() == GAMEMODE_QUESTZ) {                                                 \
            CSprite* h = m_object;                                                                 \
            i32 cue = (questzCue);                                                                 \
            i32 x = h->m_screenX;                                                                  \
            i32 y = h->m_screenY;                                                                  \
            if (::PtInRect(g->GetViewBounds(), x, y)) {                                            \
                g->GetVoiceMgr()->PlayWarlordVoice(                                                \
                    h->GetObjectId(),                                                              \
                    cue,                                                                           \
                    VOICE_ANY_VARIANT,                                                             \
                    VOICE_DEFAULT_PRIORITY,                                                        \
                    VOICE_DEFAULT_PERCENT                                                          \
                );                                                                                 \
            }                                                                                      \
        } else {                                                                                   \
            g->GetVoiceMgr()->PlayWarlordVoice(                                                    \
                m_object->GetObjectId(),                                                           \
                (otherCue),                                                                        \
                VOICE_ANY_VARIANT,                                                                 \
                VOICE_DEFAULT_PRIORITY,                                                            \
                VOICE_DEFAULT_PERCENT                                                              \
            );                                                                                     \
        }                                                                                          \
    }

RVA(0x000455f0, 0x15b)
b32 CWarlord::SetDeath() {
    if (m_deathStarted != false) {
        return false;
    }
    m_deathStarted = true;

    CGruntzMgr* g = g_pGruntzMgr;
    if (g->GetGameMode() == GAMEMODE_QUESTZ) {
        CSprite* h = m_object;
        i32 x = h->m_screenX;
        i32 y = h->m_screenY;
        if (::PtInRect(g->GetViewBounds(), x, y)) {
            g->GetVoiceMgr()->PlayWarlordVoice(
                h->GetObjectId(),
                m_deathVoice,
                VOICE_ANY_VARIANT,
                VOICE_DEFAULT_PRIORITY,
                VOICE_DEFAULT_PERCENT
            );
        }
    } else {
        g->GetVoiceMgr()->PlayWarlordVoice(
            m_object->GetObjectId(),
            m_deathVoice,
            VOICE_ANY_VARIANT,
            VOICE_DEFAULT_PRIORITY,
            VOICE_DEFAULT_PERCENT
        );
    }

    SetAni(m_animDeath, false);

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_DEATH");

    SET_ANIMATION_ACT("C");
    return true;
}

RVA(0x000457b0, 0x14c)
b32 CWarlord::SetJoy() {
    if (m_deathStarted != false) {
        return false;
    }

    PLAY_WARLORD_VOICE(VOICE_WARLORDZSINGLEPLAYER_JOY, VOICE_WARLORDZMULTIPLAYER_JOY);

    SetAni(m_animJoy, false);

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_JOY");

    SET_ANIMATION_ACT("E");
    return true;
}

RVA(0x00045960, 0x181)
b32 CWarlord::SetIdle() {
    if (m_deathStarted != false) {
        return false;
    }

    i32 idx = GetRandom(1, 3);

    PLAY_WARLORD_VOICE(
        idx + VOICE_WARLORDZSINGLEPLAYER_IDLE2 - 1,
        idx + VOICE_WARLORDZMULTIPLAYER_IDLE2 - 1
    );

    SetAni(m_idleAnims[idx], false);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

    SetImageFrameByName("GRUNTZ_" + m_warlordName + "_IDLE", frame);

    SET_ANIMATION_ACT("A");
    return true;
}

RVA(0x00045b60, 0x161)
b32 CWarlord::SetBattleCry() {
    if (m_deathStarted != false) {
        return false;
    }

    i32 idx = GetRandom(0, 2);

    PLAY_WARLORD_VOICE(
        idx + VOICE_WARLORDZSINGLEPLAYER_BATTLECRY1,
        idx + VOICE_WARLORDZMULTIPLAYER_BATTLECRY1
    );

    SetAni(m_battlecryAnims[idx], false);

    SetImageSetByName("GRUNTZ_" + m_warlordName + "_BATTLECRY");

    SET_ANIMATION_ACT("F");
    return true;
}

RVA(0x00045d30, 0x220)
CFortressFlag::CFortressFlag(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    m_object->SetSortKey(
        ScreenPos(m_object).y + m_object->GetFrameImage()->GetAnchorY() + SORTKEY_SCREEN_Y_BASE
    );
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
    i32 idx = IDX(g_pGruntzMgr->m_players[GetOwnObject()->m_smarts].m_color);
    CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(idx, false);
    m_object->SetShadeOverride(SHADE_PAL_16, sel);
}

RVA_DYNINIT(0x00045fe0, 0xa, CFortressFlag::m_stateMap)
RVA_DYNINIT(0x00046000, 0x15, CFortressFlag::m_stateMap)
RVA_DYNINIT(0x00046030, 0xe, CFortressFlag::m_stateMap)
RVA_DYNINIT(0x00046050, 0x1f, CFortressFlag::m_stateMap)
DATA(0x00244638)
CActReg CFortressFlag::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00046080, 0x102)
void CFortressFlag::ProcessState(u32 id) {
    if (m_stateMap[id] != NULL) {
        (this->*m_stateMap[id])();
    }
}

RVA(0x000461e0, 0x18d)
void CFortressFlag::BuildStateMap() {
    REGISTER_ACT(m_stateMap, "A", &CFortressFlag::Idle);
}

RVA(0x000463e0, 0x17)
i32 CFortressFlag::Idle() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

RVA(0x00046410, 0x92)
b32 CFortressFlag::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    if (mode == SERIAL_POSTLOAD) {
        i32 idx = IDX(g_pGruntzMgr->GetPlayer(m_object->GetSmarts()).GetColor());
        CShadeTable* sel = g_pGruntzMgr->GruntPalettes()->GetShadeTable(idx, false);
        m_object->SetShadeOverride(SHADE_PAL_16, sel);
    }
    return true;
}

template CActHandler& zDArray<CActHandler>::operator[](i32 id);
RVA_COMPGEN(0x000464e0, 0x74, ??A?$zDArray@P8CUserLogic@@AEHXZ@@QAEAAP8CUserLogic@@AEHXZH@Z)
