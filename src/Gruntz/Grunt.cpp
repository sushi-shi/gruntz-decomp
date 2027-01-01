#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Grunt.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/ArrivalFlagsPreset.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateRecord.h>
#include <Gruntz/GameStateRecordLoad.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntConfigMacros.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirectionInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntEntranceArrival.h>
#include <Gruntz/GruntEntranceMove.h>
#include <Gruntz/GruntHealthSprite.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPowerupSprite.h>
#include <Gruntz/GruntRouteInline.h>
#include <Gruntz/GruntSelectedSprite.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToySprite.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/LogicTypeTableInline.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapTraversalInline.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/MovingLogicSerial.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/RockNeighborMask.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecordMacros.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SortKeyMacros.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileGrid.h>
#include <Gruntz/Timer.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <MakeRect.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wap32/Wap32.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/MoveMode.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdObjectType.h>
#include <Wwd/WwdSpriteAnimationInline.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA_DYNINIT(0x00047740, 0x5, N)
RVA_DYNINIT(0x00047760, 0x1a, N)
RVA_DYNINIT(0x00047790, 0x5, NE)
RVA_DYNINIT(0x000477b0, 0x1a, NE)
RVA_DYNINIT(0x000477e0, 0x5, E)
RVA_DYNINIT(0x00047800, 0x1f, E)
RVA_DYNINIT(0x00047830, 0x5, SE)
RVA_DYNINIT(0x00047850, 0x1a, SE)
RVA_DYNINIT(0x00047880, 0x5, S)
RVA_DYNINIT(0x000478a0, 0x1f, S)
RVA_DYNINIT(0x000478d0, 0x5, SW)
RVA_DYNINIT(0x000478f0, 0x1f, SW)
RVA_DYNINIT(0x00047920, 0x5, W)
RVA_DYNINIT(0x00047940, 0x1f, W)
RVA_DYNINIT(0x00047970, 0x5, NW)
RVA_DYNINIT(0x00047990, 0x17, NW)
RVA_DYNINIT(0x000479c0, 0x5, None)
RVA_DYNINIT(0x000479e0, 0x1a, None)

RVA(0x00047a10, 0x770)
CGrunt::CGrunt(CDynamic* owner) : CMovingLogic(owner, CMovingLogic::GRUNT_SCALE), CWapX(owner) {
    m_facing = S;
    m_startingItemId = m_object->m_powerup;
    m_recordedFrameTick = g_frameTicks;
    m_object->SetMoveMode(MOVE_GROUNDED);
    m_reserved430 = 0;
    m_reserved42c = 0;

    m_poseWalk = NULL;
    memset(m_poseAttack, 0, sizeof(m_poseAttack));
    m_poseAttackIdle = NULL;
    memset(m_poseStruck, 0, sizeof(m_poseStruck));
    memset(m_poseIdle, 0, sizeof(m_poseIdle));
    memset(m_poseItem, 0, sizeof(m_poseItem));
    m_poseDeath = NULL;
    memset(m_poseToy, 0, sizeof(m_poseToy));
    m_pickupAnimation = NULL;
    m_selected = false;
    m_wwdObject->m_objectType = WWD_OBJECT_TYPE_USER_1;
    m_wwdObject->m_hitTypeFlags = WWD_OBJECT_TYPE_GENERIC | WWD_OBJECT_TYPE_SHOT
                                  | WWD_OBJECT_TYPE_ESHOT | WWD_OBJECT_TYPE_SPECIAL
                                  | static_cast<WwdObjectType>(0x300);
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_COLLIDE);
    m_wwdObject->m_collMask |= WWD_OBJECT_TYPE_GENERIC | WWD_OBJECT_TYPE_PLAYER
                               | WWD_OBJECT_TYPE_ENEMY | WWD_OBJECT_TYPE_POWERUP
                               | WWD_OBJECT_TYPE_SHOT | WWD_OBJECT_TYPE_PSHOT
                               | WWD_OBJECT_TYPE_USER_1;
    m_wwdObject->m_attackTypeMask = WWD_OBJECT_TYPE_GENERIC;
    m_playerIndex = -1;
    m_unitIndex = -1;
    m_attackTarget.m_playerIndex = -1;
    m_attackTarget.m_unitIndex = -1;
    m_warpstoneAnchorIndex = 0;
    m_activePickupType = PICKUP_NONE;
    m_carriedToyType = PICKUP_NONE;
    m_brickPickupType = PICKUP_NONE;
    m_powerupType = GRUNT_NORMAL;
    m_savedToolType = PICKUP_NONE;
    m_animSetName = "NORMALGRUNT";
    m_entranceCommitted = true;
    m_healthSprite = NULL;
    m_staminaSprite = NULL;
    m_toyTimeSprite = NULL;
    m_wingzTimeSprite = NULL;
    m_selectedSprite = NULL;
    m_toySprite = NULL;
    m_powerupSprite = NULL;
    m_reserved210 = 0;
    m_attackWindupActive = false;
    m_attackQueued = false;
    m_actionTargetsGrunt = false;
    m_toobWaterMode = false;
    m_wingzEnabled = false;
    m_vehicleLoopSound = NULL;
    m_powerupLoopSound = NULL;
    m_reachRect = CRect(-1, -1, 1, 1);
    m_reachExclusionRect = CRect(0, 0, 0, 0);
    m_toyUseRect = CRect(0, 0, 0, 0);
    m_toyUseExclusionRect = CRect(0, 0, 0, 0);

    m_toyTiming.Clear();
    m_idleDelayTiming.Clear();
    m_idleWindowTiming.Clear();
    m_entranceTiming.Clear();
    m_flashTiming.Clear();
    m_attackTiming.Clear();
    m_combatTiming.Clear();
    m_hudRetireTiming.Clear();
    m_wingzTiming.Clear();
    m_powerupTiming.Clear();
    m_shimmerTiming.Clear();
    m_walkVoiceTiming.Clear();
    m_arrivalRerollTiming.Clear();
    UNSET_COORD(m_unusedBattleCell);
    m_guardCommandPending = false;
    m_aiState = AISTATE_SEEK;
    m_battlezTask = BZTASK_UNASSIGNED;
    m_object->SetSortKey(m_object->m_screenY + SORTKEY_ROLLING_BALL_BASE);
    m_blockedVoicePending = true;
}

RVA(0x00048360, 0x7e)
void CGrunt::Term() {
    this->RecycleCoords();

    while (HeadOrder() != NULL) {
        DeleteHeadOrder();
    }
}

RVA(0x00048400, 0x47)
void CGrunt::ReadConfigFromButeMgr() {
    m_reserved18c = 0;
    m_reserved418 = 0;

    m_timePerTile =
        g_buteMgr.GetDword(static_cast<const char*>(m_animSetName), "TimePerTile", 1000);

    if (m_powerupType == GRUNT_SUPERSPEED) {
        m_timePerTile >>= 1;
    }
}

RVA(0x00048470, 0x131b)
void CGrunt::SetImages(b32 toyMode, b32 mobileToy) {
    if (toyMode == false) {
        m_directionData[0].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_WALK";
        m_directionData[1].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH_WALK";
        m_directionData[2].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_WALK";
        m_directionData[3].WalkName() = "GRUNTZ_" + m_animSetName + "_WEST_WALK";
        m_directionData[4].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH_WALK";
        m_directionData[5].WalkName() = "GRUNTZ_" + m_animSetName + "_EAST_WALK";
        m_directionData[6].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_WALK";
        m_directionData[7].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTH_WALK";
        m_directionData[8].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_WALK";
        m_directionData[0].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_STRUCK";
        m_directionData[1].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTH_STRUCK";
        m_directionData[2].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_STRUCK";
        m_directionData[3].StruckName() = "GRUNTZ_" + m_animSetName + "_WEST_STRUCK";
        m_directionData[4].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTH_STRUCK";
        m_directionData[5].StruckName() = "GRUNTZ_" + m_animSetName + "_EAST_STRUCK";
        m_directionData[6].StruckName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_STRUCK";
        m_directionData[7].StruckName() = "GRUNTZ_" + m_animSetName + "_SOUTH_STRUCK";
        m_directionData[8].StruckName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_STRUCK";
        m_directionData[0].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_ATTACK";
        m_directionData[1].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTH_ATTACK";
        m_directionData[2].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_ATTACK";
        m_directionData[3].AttackName() = "GRUNTZ_" + m_animSetName + "_WEST_ATTACK";
        m_directionData[4].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTH_ATTACK";
        m_directionData[5].AttackName() = "GRUNTZ_" + m_animSetName + "_EAST_ATTACK";
        m_directionData[6].AttackName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_ATTACK";
        m_directionData[7].AttackName() = "GRUNTZ_" + m_animSetName + "_SOUTH_ATTACK";
        m_directionData[8].AttackName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_ATTACK";
        m_directionData[0].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_IDLE";
        m_directionData[1].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTH_IDLE";
        m_directionData[2].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_IDLE";
        m_directionData[3].IdleName() = "GRUNTZ_" + m_animSetName + "_WEST_IDLE";
        m_directionData[4].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTH_IDLE";
        m_directionData[5].IdleName() = "GRUNTZ_" + m_animSetName + "_EAST_IDLE";
        m_directionData[6].IdleName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_IDLE";
        m_directionData[7].IdleName() = "GRUNTZ_" + m_animSetName + "_SOUTH_IDLE";
        m_directionData[8].IdleName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_IDLE";
        m_directionData[0].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_ITEM";
        m_directionData[1].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTH_ITEM";
        m_directionData[2].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_ITEM";
        m_directionData[3].ItemName() = "GRUNTZ_" + m_animSetName + "_WEST_ITEM";
        m_directionData[4].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTH_ITEM";
        m_directionData[5].ItemName() = "GRUNTZ_" + m_animSetName + "_EAST_ITEM";
        m_directionData[6].ItemName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_ITEM";
        m_directionData[7].ItemName() = "GRUNTZ_" + m_animSetName + "_SOUTH_ITEM";
        m_directionData[8].ItemName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_ITEM";
        m_deathFrameSetName = "GRUNTZ_" + m_animSetName + "_DEATH";
    } else if (mobileToy != false) {
        m_directionData[0].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST";
        m_directionData[1].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH";
        m_directionData[2].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST";
        m_directionData[3].WalkName() = "GRUNTZ_" + m_animSetName + "_WEST";
        m_directionData[4].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH";
        m_directionData[5].WalkName() = "GRUNTZ_" + m_animSetName + "_EAST";
        m_directionData[6].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST";
        m_directionData[7].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTH";
        m_directionData[8].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST";
        m_frameSetName = "GRUNTZ_" + m_animSetName + "_BREAK";
    } else {
        m_frameSetName = "GRUNTZ_" + m_animSetName;
    }
    ApplyGruntPalette(this, IDX(m_colorIndex), toyMode);
}

RVA(0x00049c60, 0x8d1)
void CGrunt::SetAnis(b32 toyMode, b32 mobileToy) {
    if (toyMode == false) {
        LOAD_POSE(m_poseWalk, "_WALK");
        LOAD_POSE(AT(m_poseAttack, GRUNT_ATTACK1), "_ATTACK1");
        LOAD_POSE(AT(m_poseAttack, GRUNT_ATTACK2), "_ATTACK2");
        LOAD_POSE(m_poseAttackIdle, "_ATTACK-IDLE");
        LOAD_POSE(AT(m_poseStruck, GRUNT_STRUCK1), "_STRUCK1");
        LOAD_POSE(AT(m_poseStruck, GRUNT_STRUCK2), "_STRUCK2");
        LOAD_POSE(AT(m_poseIdle, GRUNT_IDLE1), "_IDLE1");
        LOAD_POSE(AT(m_poseIdle, GRUNT_IDLE2), "_IDLE2");
        LOAD_POSE(AT(m_poseIdle, GRUNT_IDLE3), "_IDLE3");
        LOAD_POSE(AT(m_poseIdle, GRUNT_IDLE4), "_IDLE4");
        LOAD_POSE(AT(m_poseIdle, GRUNT_IDLE5), "_IDLE5");
        LOAD_POSE(AT(m_poseItem, GRUNT_ITEM1), "_ITEM");
        LOAD_POSE(AT(m_poseItem, GRUNT_ITEM2), "_ITEM2");
        LOAD_POSE(m_poseDeath, "_DEATH");
        return;
    }

    if (mobileToy != false) {
        LOAD_POSE(m_poseWalk, "_WALK");
    } else {
        LOAD_POSE(AT(m_poseToy, GRUNT_TOY1), "_TOY1");

        i32 toy1FrameCount = AT(m_poseToy, GRUNT_TOY1)->m_records.GetSize();
        LOAD_POSE(AT(m_poseToy, GRUNT_TOY2), "_TOY2");
        i32 toy2FrameCount = AT(m_poseToy, GRUNT_TOY2)->m_records.GetSize();

        if (toy1FrameCount < toy2FrameCount) {
            double toy1Percent =
                100.0 / (static_cast<double>(toy2FrameCount) / toy1FrameCount + 1.0);
            m_toyVariantThreshold = 100 - static_cast<i32>(toy1Percent + 0.5);
        } else {
            double toy2Percent =
                100.0 / (static_cast<double>(toy1FrameCount) / toy2FrameCount + 1.0);
            m_toyVariantThreshold = static_cast<i32>(toy2Percent + 0.5);
        }
    }

    LOAD_POSE(AT(m_poseToy, GRUNT_TOY_BREAK), "_TOY-BREAK");
}

#undef LOAD_POSE

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0004a780, 0x1ec)
GruntDirectionCell* CGrunt::GetDirectionTo(CGrunt* other, bool preferDiagonal) {
    if (other == NULL) {
        return &None;
    }
    double otherX = other->m_motion.m_position.m_x;
    double otherY = other->m_motion.m_position.m_y;
    double x = m_motion.m_position.m_x;
    double y = m_motion.m_position.m_y;
    i32 dx = static_cast<i32>(otherX - x);
    i32 dy = static_cast<i32>(y - otherY);
    if (dx == 0) {
        if (dy > 0) {
            return &N;
        }
        if (dy < 0) {
            return &S;
        }
        return &None;
    }

    if (preferDiagonal) {
        preferDiagonal =
            static_cast<i32>(m_motion.m_position.m_x) == m_previousScreenPosition.m_x
            && static_cast<i32>(m_motion.m_position.m_y) == m_previousScreenPosition.m_y;
    }

    double slope = static_cast<double>(dy) / static_cast<double>(dx);
    if (dy >= 0 && dx > 0) {
        if (preferDiagonal) {
            return &NE;
        }
        if (slope <= 0.5) {
            return &E;
        }
        if (slope <= 2.0) {
            return &NE;
        }
        return &N;
    }
    if (dy >= 0 && dx < 0) {
        if (preferDiagonal) {
            return &NW;
        }
        if (slope <= -2.0) {
            return &N;
        }
        if (slope <= -0.5) {
            return &NW;
        }
        return &W;
    }
    if (dy <= 0 && dx > 0) {
        if (preferDiagonal) {
            return &SE;
        }
        if (slope <= -2.0) {
            return &S;
        }
        if (slope <= -0.5) {
            return &SE;
        }
        return &E;
    }

    if (preferDiagonal) {
        return &SW;
    }
    if (slope <= 0.5) {
        return &W;
    }
    if (slope <= 2.0) {
        return &SW;
    }
    return &S;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0004a9f0, 0x1aa)
b32 CGrunt::IntersectsTileObjectAxes() {
    CGrunt* tgt = m_triggerMgr->FindAtPixel(m_object->m_screenX, m_object->m_screenY);
    if (tgt == NULL) {
        return false;
    }
    RECT r;
    CopyRect(&r, &tgt->m_wwdObject->m_area);
    CDynamic* th = tgt->GetSpriteObject();
    OffsetRect(&r, th->m_screenX, th->m_screenY);

    POINT a, b;

    SET_POINT_COMPONENTS(b, m_object->m_screenX, m_object->m_screenY - 1000);
    SET_POINT_COMPONENTS(a, m_object->m_screenX, m_object->m_screenY + 1000);
    if (RectSegProbe(&r, &b, &a)) {
        return true;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 1000, m_object->m_screenY);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 1000, m_object->m_screenY);
    if (RectSegProbe(&r, &b, &a)) {
        return true;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 1000, m_object->m_screenY - 1000);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 1000, m_object->m_screenY + 1000);
    if (RectSegProbe(&r, &b, &a)) {
        return true;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 1000, m_object->m_screenY + 1000);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 1000, m_object->m_screenY - 1000);
    return RectSegProbe(&r, &b, &a) != 0;
}

RVA(0x0004ac10, 0x402)
void CGrunt::SetFacing(i32 unused, GruntDirectionCell facing) {
    if (SameGruntDirection(&m_facing, &facing)) {
        return;
    }
    if (GetAnimationActName() == "F") {
        return;
    }

    if (GetAnimationActName() != "D") {
        if (!(GetAnimationActName() == "A" || GetAnimationActName() == "K")) {
            if (GetAnimationActName() == "E") {
                SwitchAnimation(m_poseAttackIdle);
                CAni* animation = m_wwdObject->m_animationCursor.m_animation;
                i32 frame = static_cast<CAniFrameRecord*>(animation->GetAt(0))->m_frameParameter;
                SetImageFrameByName(FacingData()->AttackName().GetBuffer(0), frame);
            } else if (GetAnimationActName() == "I" || GetAnimationActName() == "M") {
                m_facing = facing;
                SwitchAnimation(AT(m_poseIdle, GRUNT_IDLE2));
                ResetIdleAnimation(true, false, false);
                return;
            } else {
                SwitchAnimation(m_poseWalk);
                SetImageSetByName(DirectionData(facing)->WalkName().GetBuffer(0));
            }
        } else {
            SwitchAnimationAndMaybeAdvance(AT(m_poseIdle, GRUNT_IDLE1), 0);
            CAni* animation = m_wwdObject->m_animationCursor.m_animation;
            i32 frame = static_cast<CAniFrameRecord*>(animation->GetAt(0))->m_frameParameter;
            SetImageFrameByName(DirectionData(facing)->IdleName().GetBuffer(0), frame);
        }
    } else {
        SwitchAnimation(m_poseWalk);
        SetImageSetByName(DirectionData(facing)->WalkName().GetBuffer(0));
    }
    m_facing = facing;
}

RVA(0x0004b130, 0xc8)
b32 CGrunt::Select() {
    if (m_selected != false) {
        return true;
    }

    if (m_guarding != false && g_gameReg->GetGameMode() == GAMEMODE_MULTIPLAYER) {
        m_triggerMgr->EnqueueGuardEnd(m_playerIndex, m_unitIndex);
    } else if (m_guarding != false) {
        END_GUARD(this);
    }
    ShowSelectedSprite();
    ShowHealthSprite();
    ShowToySprite();
    ShowStaminaSprite();
    ShowToyTimeSprite();
    ShowWingzTimeSprite();
    m_selected = true;
    return true;
}

RVA(0x0004b240, 0xaa)
void CGrunt::Deselect() {
    if (m_selectedSprite) {
        m_selectedSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_selectedSprite = NULL;
    }
    if (m_healthSprite) {
        m_healthSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_healthSprite = NULL;
    }
    if (m_toySprite) {
        m_toySprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toySprite = NULL;
    }
    if (m_entranceCommitted == false) {
        if (m_staminaSprite) {
            m_staminaSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_staminaSprite = NULL;
        }
        if (m_toyTimeSprite) {
            m_toyTimeSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_toyTimeSprite = NULL;
        }
        if (m_wingzTimeSprite) {
            m_wingzTimeSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_wingzTimeSprite = NULL;
        }
    }
    m_selected = false;
}

RVA(0x0004b320, 0x34)
b32 CGrunt::MoveToTile(
    i32 col,
    i32 row,
    i32 arrivalAction,
    i32 blockedMask,
    b32 clearEndpointFlags,
    i32 extraPassableMask
) {
    Coord center;
    Coord* point =
        center.Set((col << TILE_SHIFT_PX) + TILE_HALF_PX, (row << TILE_SHIFT_PX) + TILE_HALF_PX);
    return MoveTo(
        point->m_x,
        point->m_y,
        arrivalAction,
        blockedMask,
        clearEndpointFlags,
        extraPassableMask
    );
}

RVA(0x0004b370, 0xb30)
b32 CGrunt::MoveTo(
    i32 pxX,
    i32 pxY,
    i32 arrivalAction,
    i32 blockedMask,
    b32 clearEndpointFlags,
    i32 extraPassableMask
) {
    m_pendingTrigger = false;
    if (GetAnimationActName() != "D" || pxX != m_entrancePx.m_x || pxY != m_entrancePx.m_y) {
        RecycleCoords();

        Coord start = ScreenTile(LastTilePx());
        Coord goal;
        goal.Set(pxX, pxY);
        ScreenTile(&goal);
        if (blockedMask == -1) {
            blockedMask = m_arrivalFlags;
        }
        m_arrivalTargetPx.Set(pxX, pxY);
        i32 passableMask = extraPassableMask | m_passableMask;
        b32 startWalking;
        i32 stepCount;
        if (g_gameReg->GetMapMgr()->FindPathWithEndpointOverrides(
                start.m_x,
                start.m_y,
                goal.m_x,
                goal.m_y,
                GetCoordList(),
                clearEndpointFlags,
                blockedMask,
                passableMask
            )
            != 0) {
            if (!CoordsEmpty()) {
                RecycleHeadCoord();
            }
        walk:
            startWalking = true;
            stepCount = CoordCount();
            if (stepCount != 0) {
                Coord* step = GetHeadCoord();
                i32 stepFlags = g_gameReg->GetMapMgr()->CellFlagsAt(step->m_x, step->m_y);
                i32 startFlags = g_gameReg->GetMapMgr()->CellFlagsAt(start.m_x, start.m_y);
                if (!(startFlags & IDX(CELL_FLAG_ARROW))
                    && ((stepFlags & BRICKZ_CELL_OCCUPIED)
                        || !CanEnterCell(stepFlags, blockedMask, passableMask))) {
                    if (stepCount == 1 && m_arrivalPending == false) {
                        SetEntrancePos(true, true);
                        if (IsGruntAtSavedScreenPos(this)) {
                            FaceTowardTile(goal.m_x, goal.m_y);
                        }
                        return false;
                    }
                    if (m_aiType == AI_BATTLEZ_PATH) {
                        startWalking = false;
                    } else {
                        CPtrList detour(10);
                        if (g_gameReg->GetMapMgr()->FindPathWithEndpointOverrides(
                                start.m_x,
                                start.m_y,
                                goal.m_x,
                                goal.m_y,
                                &detour,
                                clearEndpointFlags,
                                blockedMask | BRICKZ_CELL_OCCUPIED,
                                passableMask
                            ) != 0
                            && !detour.IsEmpty()) {
                            if (detour.GetCount() <= stepCount + 3) {
                                g_coordPool.Push(detour.RemoveHead());
                                RecycleCoords();
                                AppendCoords(detour);
                            } else {
                                RecycleCoordList(detour);
                            }
                            detour.RemoveAll();
                        }
                    }
                }
            }
            m_entrancePx.Set(pxX, pxY);
            if (startWalking != false) {
                SetMoving();
            }
        } else {
            b32 rerouted = false;
            CMapMgr* map = g_gameReg->GetMapMgr();
            if (map->CellTypeAt(goal.m_x, goal.m_y) == TILEKIND_GIANT_ROCK) {
                RockNeighborMask rocks =
                    (map->CellTypeAt(goal.m_x, goal.m_y + 1) == TILEKIND_GIANT_ROCK) ? ROCKADJ_BELOW
                                                                                     : ROCKADJ_NONE;
                rocks |= (map->CellTypeAt(goal.m_x, goal.m_y - 1) == TILEKIND_GIANT_ROCK)
                             ? ROCKADJ_ABOVE
                             : ROCKADJ_NONE;
                rocks |= (map->CellTypeAt(goal.m_x + 1, goal.m_y) == TILEKIND_GIANT_ROCK)
                             ? ROCKADJ_RIGHT
                             : ROCKADJ_NONE;
                rocks |= (map->CellTypeAt(goal.m_x - 1, goal.m_y) == TILEKIND_GIANT_ROCK)
                             ? ROCKADJ_LEFT
                             : ROCKADJ_NONE;
                switch (rocks) {
                    case ROCKADJ_RIGHT | ROCKADJ_BELOW:
                        goal.m_x++;
                        goal.m_y++;
                        break;
                    case ROCKADJ_RIGHT | ROCKADJ_ABOVE:
                        goal.m_x++;
                        goal.m_y--;
                        break;
                    case ROCKADJ_RIGHT | ROCKADJ_ABOVE | ROCKADJ_BELOW:
                        goal.m_x++;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_BELOW:
                        goal.m_x--;
                        goal.m_y++;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_ABOVE:
                        goal.m_x--;
                        goal.m_y--;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_ABOVE | ROCKADJ_BELOW:
                        goal.m_x--;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_RIGHT | ROCKADJ_BELOW:
                        goal.m_y++;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_RIGHT | ROCKADJ_ABOVE:
                        goal.m_y--;
                        break;
                    default:
                        break;
                }

                i32 savedFlags[3][3];
                i32 x, y;
                for (y = goal.m_y - 1; y < goal.m_y + 2; y++) {
                    for (x = goal.m_x - 1; x < goal.m_x + 2; x++) {
                        savedFlags[x - goal.m_x + 1][y - goal.m_y + 1] =
                            map->CellFlagsAtUnchecked(x, y);
                        map->CellFlagsAtUnchecked(x, y) = 0;
                    }
                }
                if (g_gameReg->GetMapMgr()->FindPathWithEndpointOverrides(
                        start.m_x,
                        start.m_y,
                        goal.m_x,
                        goal.m_y,
                        GetCoordList(),
                        clearEndpointFlags,
                        blockedMask,
                        passableMask
                    ) != 0
                    && !CoordsEmpty()) {
                    RecycleHeadCoord();
                    if (!CoordsEmpty()) {
                        g_coordPool.Push(RemoveTailCoord());
                        if (!CoordsEmpty()) {
                            rerouted = true;
                            Coord* tail = GetTailCoord();
                            pxX = tail->m_x * TILE_SIZE_PX + TILE_HALF_PX;
                            pxY = tail->m_y * TILE_SIZE_PX + TILE_HALF_PX;
                        }
                    }
                }
                for (y = goal.m_y - 1; y < goal.m_y + 2; y++) {
                    for (x = goal.m_x - 1; x < goal.m_x + 2; x++) {
                        map->CellFlagsAtUnchecked(x, y) =
                            savedFlags[x - goal.m_x + 1][y - goal.m_y + 1];
                    }
                }
                if (rerouted != false && CoordCount() == 1
                    && arrivalAction == ARRIVAL_ACTION_USE_TOOL
                    && m_activePickupType == PICKUP_GAUNTLETZ) {
                    m_triggerMgr->UseTool(m_playerIndex, m_unitIndex, pxX, pxY);
                    SetEntrancePos(true, true);
                    return true;
                }
                m_arrivalTargetPx.Set(pxX, pxY);
            }

            if (rerouted != false) {
                goto walk;
            }
            if (m_aiType != AI_NONE) {
                SetEntrancePos(true, true);
                return false;
            }
            if (start != goal) {
                b32 blocked = false;
                i32 walkX = goal.m_x;
                i32 walkY = goal.m_y;
                i32 tileX, tileY, slope, position;
                map = g_gameReg->GetMapMgr();
                if (abs(goal.m_x - start.m_x) > abs(goal.m_y - start.m_y)) {
                    slope = ((goal.m_y - start.m_y) << 16) / abs(goal.m_x - start.m_x);
                    position = start.m_y << 16;
                    tileX = start.m_x;
                    if (goal.m_x - start.m_x > 0) {
                        while (blocked == false) {
                            tileY = position >> 16;
                            i32 cellFlags = map->CellFlagsAt(tileX, tileY);
                            if ((cellFlags & blockedMask) != 0
                                && (cellFlags & m_passableMask) == 0) {
                                blocked = true;
                            } else {
                                walkX = tileX;
                                walkY = tileY;
                            }
                            position += slope;
                            tileX++;
                        }
                    } else {
                        while (blocked == false) {
                            tileY = position >> 16;
                            i32 cellFlags = map->CellFlagsAt(tileX, tileY);
                            if ((cellFlags & blockedMask) != 0
                                && (cellFlags & m_passableMask) == 0) {
                                blocked = true;
                            } else {
                                walkX = tileX;
                                walkY = tileY;
                            }
                            position += slope;
                            tileX--;
                        }
                    }
                } else {
                    slope = ((goal.m_x - start.m_x) << 16) / abs(goal.m_y - start.m_y);
                    position = start.m_x << 16;
                    tileY = start.m_y;
                    if (goal.m_y - start.m_y > 0) {
                        while (blocked == false) {
                            tileX = position >> 16;
                            i32 cellFlags = map->CellFlagsAt(tileX, tileY);
                            if ((cellFlags & blockedMask) != 0
                                && (cellFlags & m_passableMask) == 0) {
                                blocked = true;
                            } else {
                                walkX = tileX;
                                walkY = tileY;
                            }
                            position += slope;
                            tileY++;
                        }
                    } else {
                        while (blocked == false) {
                            tileX = position >> 16;
                            i32 cellFlags = map->CellFlagsAt(tileX, tileY);
                            if ((cellFlags & blockedMask) != 0
                                && (cellFlags & m_passableMask) == 0) {
                                blocked = true;
                            } else {
                                walkX = tileX;
                                walkY = tileY;
                            }
                            position += slope;
                            tileY--;
                        }
                    }
                }
                if (walkX != start.m_x || walkY != start.m_y) {
                    pxX = walkX * TILE_SIZE_PX + TILE_HALF_PX;
                    pxY = walkY * TILE_SIZE_PX + TILE_HALF_PX;
                    clearEndpointFlags = true;
                    if (g_gameReg->GetMapMgr()->FindPathWithEndpointOverrides(
                            start.m_x,
                            start.m_y,
                            walkX,
                            walkY,
                            GetCoordList(),
                            clearEndpointFlags,
                            blockedMask,
                            passableMask
                        )
                        != 0) {
                        if (!CoordsEmpty()) {
                            RecycleHeadCoord();
                        }
                        goto walk;
                    }
                    SetEntrancePos(true, true);
                    if (IsGruntAtSavedScreenPos(this)) {
                        FaceTowardTile(walkX, walkY);
                    }
                    if (m_arrivalPending == false) {
                        return false;
                    }
                    m_arrivalAction = arrivalAction;
                    return arrivalAction != ARRIVAL_ACTION_NONE;
                }
            }
            SetEntrancePos(true, true);
            if (m_arrivalPending == false) {
                return false;
            }
            m_arrivalAction = arrivalAction;
            return arrivalAction != ARRIVAL_ACTION_NONE;
        }
    }
    m_arrivalAction = arrivalAction;
    return true;
}

RVA(0x0004c170, 0xbe7)
b32 CGrunt::StepGruntMovement() {
    Coord destination = EntrancePx();
    if (m_lastTilePx.m_x == destination.m_x && m_lastTilePx.m_y == destination.m_y) {
        return true;
    }
    if (m_aiType == AI_BATTLEZ_PATH) {
        CCompConAI* ai = g_gameReg->GetPlayer(m_playerIndex).GetBattlezAiController();
        if (ai != NULL && ai->ValidateUnitPath(this) == false) {
            SetEntrancePos(true, true);
            return false;
        }
    }
    if (CoordsEmpty()) {
        SetEntrancePos(true, true);
        return false;
    }

    Coord step;
    if (m_aiType != AI_BATTLEZ_PATH) {
        Coord* head = RemoveHeadCoord();
        step = *head;
        g_coordPool.Push(head);
    } else {
        step = *GetHeadCoord();
    }

    Coord current = ScreenTile(this);
    GruntDirectionCell direction;
    direction = MovementDirection(current, step);
    Coord target;
    target.Set(
        (step.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
        (step.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
    );
    CGruntzMapMgr* map = g_gameReg->GetMapMgr();
    i32 tileX = target.m_x >> TILE_SHIFT_PX;
    i32 tileY = target.m_y >> TILE_SHIFT_PX;
    i32 flags = map->CellFlagsAt(tileX, tileY);

    b32 testCell = true;
    if (m_aiType == AI_OBJECTGUARD) {
        if (((m_defenderPx.m_x ^ target.m_x) & ~TILE_MASK_PX) == 0
            && ((m_defenderPx.m_y ^ target.m_y) & ~TILE_MASK_PX) == 0) {
            testCell = false;
        }
    }
    if (testCell == false || (flags & BRICKZ_CELL_OCCUPIED)
        || !CanEnterCell(flags, m_arrivalFlags, m_passableMask)) {
        if (m_busy == false
            && !(
                map->CellFlagsAt(
                    m_lastTilePx.m_x >> TILE_SHIFT_PX,
                    m_lastTilePx.m_y >> TILE_SHIFT_PX
                )
                & IDX(CELL_FLAG_ARROW)
            )) {
            if (m_aiType == AI_BATTLEZ_PATH || CoordsEmpty()
                || !CanEnterCell(flags, m_arrivalFlags, m_passableMask)) {
                SetFacing(1000, direction);
                SetEntrancePos(true, true);
                return false;
            }
            if (flags & BRICKZ_CELL_OCCUPIED) {
                Coord* blocked = g_coordPool.Pop();
                blocked->Set(tileX, tileY);
                AddHeadCoord(blocked);
                if (PathScan() == false) {
                    SetFacing(1000, direction);
                    SetEntrancePos(true, false);
                    return false;
                }
                if (CoordsEmpty()) {
                    SetFacing(1000, direction);
                    SetEntrancePos(true, true);
                    return false;
                }
                Coord* head = GetHeadCoord();
                i32 headX = head->m_x;
                i32 headY = head->m_y;
                target.Set(
                    (headX << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (headY << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                current = ScreenTile(this);
                direction = MovementDirection(current, *head);
                if (g_gameReg->GetMapMgr()->CellFlagsAtUnchecked(headX, headY)
                    & BRICKZ_CELL_OCCUPIED) {
                    SetFacing(1000, direction);
                    SetEntrancePos(true, false);
                    return false;
                }
                g_coordPool.Push(RemoveHeadCoord());
            }
        } else if ((flags & BRICKZ_CELL_OCCUPIED) && !(flags & IDX(CELL_FLAG_ARROW))) {
            i32 occupant = map->OccupantAt(tileX, tileY);
            m_triggerMgr->RemoveGrunt(
                GruntIdentity::UnpackPlayerIndex(occupant),
                GruntIdentity::UnpackUnitIndex(occupant),
                DEATH_SQUASH,
                m_playerIndex
            );
        }
    }

    if (m_aiType == AI_BATTLEZ_PATH && !CoordsEmpty()) {
        g_coordPool.Push(RemoveHeadCoord());
    }
    if (flags & IDX(CELL_FLAG_ARROW)) {
        m_busy = true;
    } else if (GetAnimationActName() != "L") {
        m_busy = false;
    }

    b32 usingToob = false;
    b32 usingWingz = false;
    b32 usingSpring = false;
    if (m_activePickupType == PICKUP_TOOB) {
        usingToob = true;
    } else if (m_activePickupType == PICKUP_WINGZ) {
        usingWingz = true;
    } else if (m_activePickupType == PICKUP_SPRING) {
        usingSpring = true;
    }
    if (usingSpring != false
        && ((flags & IDX(CELL_FLAG_SPIKES | CELL_FLAG_WATER_CROSSING))
            || (flags & IDX(CELL_FLAG_SPECIAL)))) {
        if (target.m_x == m_entrancePx.m_x && target.m_y == m_entrancePx.m_y) {
            if (flags & BRICKZ_BLOCKED_MASK) {
                SetFacing(1000, direction);
                SetEntrancePos(true, true);
                return false;
            }
        } else {
            Coord beyond;
            beyond.Set(target.m_x * 2 - m_lastTilePx.m_x, target.m_y * 2 - m_lastTilePx.m_y);
            i32 beyondX = beyond.m_x >> TILE_SHIFT_PX;
            i32 beyondY = beyond.m_y >> TILE_SHIFT_PX;
            if (g_gameReg->GetMapMgr()->CellFlagsAt(beyondX, beyondY)
                & (BRICKZ_CELL_OCCUPIED | BRICKZ_BLOCKED_MASK)) {
                SetFacing(1000, direction);
                SetEntrancePos(true, true);
                return false;
            }
            if (!CoordsEmpty() && m_aiType != AI_BATTLEZ_PATH) {
                Coord* head = RemoveHeadCoord();
                if (head->m_x == beyondX && head->m_y == beyondY) {
                    g_coordPool.Push(head);
                } else {
                    AddHeadCoord(head);
                }
            }
            PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_ITEM);
            target = beyond;
        }
        if (g_gameReg->GetMapMgr()->CanStepBetween(
                m_lastTilePx.m_x >> TILE_SHIFT_PX,
                m_lastTilePx.m_y >> TILE_SHIFT_PX,
                target.m_x >> TILE_SHIFT_PX,
                target.m_y >> TILE_SHIFT_PX,
                m_arrivalFlags,
                m_passableMask
            )
            == false) {
            SetFacing(1000, direction);
            SetEntrancePos(true, true);
            return false;
        }
    }

    m_reserved210 = 0;
    m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
    m_coordRetryCount = 0;
    SetFacing(1000, direction);
    m_commitPx = m_lastTilePx;
    g_gameReg->GetMapMgr()->ReleaseCellOccupancy(
        m_lastTilePx.m_x >> TILE_SHIFT_PX,
        m_lastTilePx.m_y >> TILE_SHIFT_PX
    );
    tileX = target.m_x >> TILE_SHIFT_PX;
    tileY = target.m_y >> TILE_SHIFT_PX;
    g_gameReg->GetMapMgr()->AcquireCellOccupancy(tileX, tileY, m_playerIndex, m_unitIndex);
    m_lastTilePx = target;
    CalcSpeed(1.0);
    m_arrivalPending = true;
    if (usingToob) {
        if (flags & IDX(CELL_FLAG_WATER)) {
            if (m_toobWaterMode == false) {
                SetUsingItem(tileX, tileY);
            }
        } else if (m_toobWaterMode != false) {
            SetUsingItem(tileX, tileY);
        }
        return true;
    }
    if (usingWingz) {
        if ((flags
             & IDX(CELL_FLAG_SPECIAL | CELL_FLAG_WATER | CELL_FLAG_SPIKES | CELL_FLAG_SINK_HAZARD))
            && m_wingzEnabled == false) {
            SetWingz(true);
        }
        return true;
    }
    if (usingSpring) {
        SwitchAnimation(m_poseWalk);
    }
    return true;
}

RVA(0x0004d060, 0x98)
void CGrunt::SetEntrancePos(b32 clearArrivalState, b32 recycleRoute) {
    m_reserved210 = 0;
    m_entrancePx = m_lastTilePx;
    if (clearArrivalState) {
        m_arrivalAction = ARRIVAL_ACTION_NONE;
        m_actionTargetsGrunt = false;
    }
    if (recycleRoute && m_aiType != AI_BATTLEZ_PATH && !CoordsEmpty()) {
        this->RecycleCoords();
    }
}

RVA(0x0004d130, 0xb5)
b32 CGrunt::ShowHealthSprite() {
    if (m_healthSprite || m_health <= 0) {
        return false;
    }

    m_healthSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 25,
        SORTKEY_GRUNT_HUD,
        "GruntHealthSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_healthSprite->GetLogicRecord()->Dispatch(m_healthSprite);

    CLogic* record = m_healthSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity, m_health)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_healthSprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d220, 0x9c)
b32 CGrunt::ShowToySprite() {
    if (m_toySprite) {
        return false;
    }

    m_toySprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 25,
        SORTKEY_GRUNT_HUD,
        "GruntToySprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_toySprite->GetLogicRecord()->Dispatch(m_toySprite);

    CLogic* record = m_toySprite->GetLogicRecord();
    CGruntToySprite* logic = static_cast<CGruntToySprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toySprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d2f0, 0xb4)
b32 CGrunt::ShowStaminaSprite() {
    if (m_staminaSprite || m_stamina == STAMINA_FULL) {
        return false;
    }

    m_staminaSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 32,
        SORTKEY_GRUNT_HUD,
        "GruntStaminaSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_staminaSprite->GetLogicRecord()->Dispatch(m_staminaSprite);

    CLogic* record = m_staminaSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity, m_stamina)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_staminaSprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d3e0, 0xf5)
b32 CGrunt::ShowToyTimeSprite() {
    if (m_toyTimeSprite || m_toyTime == 0) {
        return false;
    }

    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)

    m_toyTimeSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 32,
        SORTKEY_GRUNT_HUD,
        "GruntToyTimeSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_toyTimeSprite->GetLogicRecord()->Dispatch(m_toyTimeSprite);

    CLogic* record = m_toyTimeSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity, m_toyTime)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toyTimeSprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d520, 0xe3)
b32 CGrunt::ShowWingzTimeSprite() {
    if (m_wingzTimeSprite || m_wingzEnabled == false || m_wingzTime == 0) {
        return false;
    }

    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)

    m_wingzTimeSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 38,
        SORTKEY_GRUNT_HUD,
        "GruntWingzTimeSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_wingzTimeSprite->GetLogicRecord()->Dispatch(m_wingzTimeSprite);

    CLogic* record = m_wingzTimeSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity, m_wingzTime)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_wingzTimeSprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d650, 0xa1)
b32 CGrunt::CreatePowerupSprite(i32 powerupId) {
    if (m_powerupSprite) {
        return false;
    }

    m_powerupSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_GRUNT_POWERUP,
        "GruntPowerupSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_powerupSprite->GetLogicRecord()->Dispatch(m_powerupSprite);

    CLogic* record = m_powerupSprite->GetLogicRecord();
    CGruntPowerupSprite* logic = static_cast<CGruntPowerupSprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity, powerupId)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_powerupSprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d730, 0x96)
b32 CGrunt::ShowSelectedSprite() {
    if (m_selectedSprite) {
        return false;
    }

    m_selectedSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_GRUNT_SELECTED,
        "GruntSelectedSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_selectedSprite->GetLogicRecord()->Dispatch(m_selectedSprite);

    CLogic* record = m_selectedSprite->GetLogicRecord();
    CGruntSelectedSprite* logic = static_cast<CGruntSelectedSprite*>(record->UserLogic());
    CPoint identity(m_playerIndex, m_unitIndex);
    if (!logic->Init(identity)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_selectedSprite = NULL;
        return false;
    }
    return true;
}

RVA(0x0004d800, 0x440)
b32 CGrunt::Init(
    class CGruntMgr* board,
    i32 playerIndex,
    i32 unitIndex,
    i32 colorIndex,
    i32 typeKind,
    i32 carriedToyType,
    i32 aiType,
    i32 defenderRadiusMinusOne,
    i32 defenderQueuePosition,
    i32 defenderPickupType,
    RECT* span,
    i32 entranceMode
) {
    if (aiType != AI_NONE) {
        if (aiType != AI_BATTLEZ_PATH) {
            m_arrivalFlags = ARRIVAL_FLAGS_ENEMY;
        } else {
            m_arrivalFlags = ARRIVAL_FLAGS_BATTLEZ;
        }
    } else {
        m_arrivalFlags = ARRIVAL_FLAGS_PLAYER;
        if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
            m_arrivalFlags = ARRIVAL_FLAGS_PLAYER_SINGLE;
        }
    }
    m_arrivalTargetPx.Set(-1, -1);
    m_defenderPx.Set(-1, -1);
    m_powerupDuration = 0;
    m_blockedVoicePending = true;
    m_selectionClickCount = 0;
    m_toyTileIndex = 0;
    m_pendingPickupType = PICKUP_INVALID;
    m_coordRetryCount = 0;
    m_scrollSpell = 0;
    m_wandSpellOverride = 0;
    m_activeSpell = 0;
    m_helpMessageId = 0;
    m_aiType = static_cast<EnemyAiType>(aiType);
    m_brickPickupType = PICKUP_BROWNBRICK;
    m_playerIndex = playerIndex;
    m_defenderQueuePosition = defenderQueuePosition;
    m_unitIndex = unitIndex;
    m_arrivalCell.Set(-1, -1);
    m_defenderPickupType = static_cast<PickupType>(defenderPickupType);
    m_defenderRadius = defenderRadiusMinusOne + 1;
    m_arrivalRerollTiming.Clear();
    m_holdTiming.Clear();
    m_colorIndex = static_cast<PickupType>(colorIndex);
    m_triggerMgr = board;
    m_daFlag = true;
    m_arrivalAction = ARRIVAL_ACTION_NONE;
    m_toolConfigured = true;
    m_guarding = false;
    m_neighborScanEnabled = true;
    m_tileMoveCommitted = false;
    m_entranceArmed = false;
    m_spawnProtectionActive = false;
    m_deathType = DEATH_NONE;
    m_pendingTrigger = false;
    m_cellRemovalNotified = false;
    m_killerPlayerIndex = -1;
    m_passableMask = 0;
    m_savedColorIndex = -1;
    m_lowStaminaCued = false;
    m_battlezTargetPlayerIndex = -1;
    SetCarriedToy(static_cast<PickupType>(carriedToyType));
    GiveItem(typeKind, true, IDX(SPELL_RANDOM), false);
    if (span != NULL) {
        SET_RECT_XY_EXTENTS(
            m_object->m_extent,
            (m_lastTilePx.m_x >> TILE_SHIFT_PX) - span->left,
            span->right + (m_lastTilePx.m_x >> TILE_SHIFT_PX),
            (m_lastTilePx.m_y >> TILE_SHIFT_PX) - span->top,
            span->bottom + (m_lastTilePx.m_y >> TILE_SHIFT_PX)
        );
    }
    RECT reach;
    CopyRect(&reach, &m_object->m_extent);
    if (reach.right - reach.left == 0 && reach.top - reach.bottom == 0) {
        m_hasExtent = false;
    } else {
        m_hasExtent = true;
    }
    if (m_colorIndex < PICKUP_NONE || m_colorIndex >= PICKUP_MOVEICON_END) {
        m_colorIndex = PICKUP_NONE;
    }
    CShadeTable* shade = g_gameReg->GruntPalettes()->GetShadeTable(IDX(m_colorIndex), 0);
    if (shade == NULL) {
        shade = g_gameReg->GruntPalettes()->GetShadeTable(1, 0);
    }
    m_object->SetDrawFill(SHADE_PAL_16, shade);
    if (entranceMode != GRUNT_ENTRANCE_NONE) {
        SetEnter(entranceMode);
        return true;
    }

    g_gameReg->GetMapMgr()->AcquireCellOccupancy(
        m_lastTilePx.m_x >> TILE_SHIFT_PX,
        m_lastTilePx.m_y >> TILE_SHIFT_PX,
        m_playerIndex,
        m_unitIndex
    );
    m_busy = false;
    ReadConfigFromButeMgr();
    SetImages(false, false);
    SetAnis(false, false);
    ResetIdleAnimation(true, false, false);
    switch (aiType) {
        case AI_POSTGUARD:
            m_defenderPx = m_lastTilePx;
            break;
        case AI_OBJECTGUARD:
            if (defenderQueuePosition == 0 && defenderPickupType == 0) {
                m_defenderPx = m_lastTilePx;
                m_aiType = AI_POSTGUARD;
            } else {
                Coord defender;
                defender.Set(
                    (defenderQueuePosition << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (defenderPickupType << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                m_defenderPx = defender;
                Coord approach;
                approach.Set(defender.m_x, defender.m_y - TILE_SIZE_PX);
                MoveTo(approach.m_x, approach.m_y, ARRIVAL_ACTION_NONE, -1, 1, 0);
            }
            break;
        case AI_DEFENDER:
        case AI_BOMBER:
            m_defenderPx = m_lastTilePx;
            break;
    }
    return true;
}

RVA(0x0004dd50, 0x2400)
b32 CGrunt::GiveItem(i32 pickupType, b32 fresh, i32 scrollSpell, b32 defer) {
    if (pickupType == PICKUP_INVALID || m_powerupType == GRUNT_CONVERSION
        || m_powerupType == GRUNT_DEATHTOUCH) {
        return false;
    }
    if (fresh == false
        && (m_busy != false || (GetAnimationActName() != "A" && GetAnimationActName() != "D"))) {
        return false;
    }
    if (m_activePickupType == pickupType) {
        if (pickupType == PICKUP_WINGZ) {
            m_wingzTime = 100;
            SetWingz(m_wingzEnabled);
        }
        return true;
    }
    if (defer == false && FinishActiveAction()) {
        if (m_powerupType == GRUNT_CONVERSION || m_powerupType == GRUNT_DEATHTOUCH) {
            return false;
        }
        if (m_activePickupType == pickupType) {
            if (pickupType == PICKUP_WINGZ) {
                m_wingzTime = 100;
                SetWingz(m_wingzEnabled);
            }
            return true;
        }
    }
    if (m_toobWaterMode != false) {
        return false;
    }
    if (pickupType != PICKUP_WINGZ) {
        ClearWingz();
    }
    fresh = false;
    defer = false;
    if (m_activePickupType < PICKUP_EQUIPPABLE_END) {
        m_savedToolType = m_activePickupType;
    }
    switch (pickupType) {
        case PICKUP_NONE: {
            m_animSetName = "NORMALGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BOMB: {
            m_animSetName = "BOMBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BOOMERANG: {
            m_animSetName = "BOOMERANGGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BRICK: {
            m_animSetName = "BRICKGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_CLUB: {
            m_animSetName = "CLUBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GAUNTLETZ: {
            m_animSetName = "GAUNTLETZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GLOVEZ: {
            m_animSetName = "GLOVEZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GOOBER: {
            m_animSetName = "GOOBERGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            if (m_aiType == AI_BATTLEZ_PATH) {
                if (m_battlezTask != BZTASK_ADVANCE) {
                    this->RecycleCoords();
                    while (HeadOrder() != NULL) {
                        DeleteHeadOrder();
                    }
                    GruntOrder* order = new GruntOrder;
                    order->m_type = 9;
                    m_orders.AddHead(order);
                }
            }
            break;
        }
        case PICKUP_GRAVITYBOOTZ: {
            m_animSetName = "GRAVITYBOOTZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = IDX(CELL_FLAG_SPIKES);
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GUNHAT: {
            m_animSetName = "GUNHATGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_NERFGUN: {
            m_animSetName = "NERFGUNGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_ROCK: {
            m_animSetName = "ROCKGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SHIELD: {
            m_animSetName = "SHIELDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SHOVEL: {
            m_animSetName = "SHOVELGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SPRING: {
            m_animSetName = "SPRINGGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = IDX(CELL_FLAG_WATER_CROSSING);
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SPY: {
            m_animSetName = "SPYGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SWORD: {
            m_animSetName = "SWORDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_TIMEBOMB: {
            m_animSetName = "TIMEBOMBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_TOOB: {
            m_animSetName = "TOOBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            m_toobWaterMode = false;
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = IDX(CELL_FLAG_WATER);
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WAND: {
            m_animSetName = "WANDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WARPSTONE: {
            m_animSetName = "WARPSTONEGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            m_passableMask = 0;
            m_toolConfigured = false;
            break;
        }
        case PICKUP_WELDER: {
            m_animSetName = "WELDERGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WINGZ: {
            m_animSetName = "WINGZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            m_passableMask =
                IDX(CELL_FLAG_SPECIAL | CELL_FLAG_WATER | CELL_FLAG_SPIKES | CELL_FLAG_SINK_HAZARD);
            m_wingzEnabled = false;
            m_wingzTime = 100;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BABYWALKER: {
            ResetToyMovement();
            m_animSetName = "BABYWALKERGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            defer = true;
            break;
        }
        case PICKUP_BEACHBALL: {
            ResetToyMovement();
            m_animSetName = "BEACHBALLGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            break;
        }
        case PICKUP_BIGWHEEL: {
            ResetToyMovement();
            m_animSetName = "BIGWHEELGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            defer = true;
            break;
        }
        case PICKUP_GOKART: {
            ResetToyMovement();
            m_animSetName = "GOKARTGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            defer = true;
            break;
        }
        case PICKUP_JACKINTHEBOX: {
            ResetToyMovement();
            m_animSetName = "JACKINTHEBOXGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            break;
        }
        case PICKUP_JUMPROPE: {
            ResetToyMovement();
            m_animSetName = "JUMPROPEGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            break;
        }
        case PICKUP_POGOSTICK: {
            ResetToyMovement();
            m_animSetName = "POGOSTICKGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            defer = true;
            break;
        }
        case PICKUP_SCROLL: {
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_activeSpell = scrollSpell;
            m_animSetName = "SCROLLGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            break;
        }
        case PICKUP_SQUEAKTOY: {
            ResetToyMovement();
            m_animSetName = "SQUEAKTOYGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            break;
        }
        case PICKUP_YOYO: {
            ResetToyMovement();
            m_animSetName = "YOYOGRUNT";
            if (GetAnimationActName() == "D") {
                ConsiderArrival(false);
            }
            fresh = true;
            break;
        }
        case PICKUP_HEALTH1: {
            i32 h = g_buteMgr.GetInt("Powerupz", "Health1", 25) + m_health;
            m_health = min(h, HEALTH_FULL);
            return true;
        }
        case PICKUP_HEALTH2: {
            i32 h = g_buteMgr.GetInt("Powerupz", "Health2", 25) + m_health;
            m_health = min(h, HEALTH_FULL);
            return true;
        }
        case PICKUP_HEALTH3: {
            i32 h = g_buteMgr.GetInt("Powerupz", "Health3", 25) + m_health;
            m_health = min(h, HEALTH_FULL);
            return true;
        }
        case PICKUP_CONVERSION: {
            m_savedToolType = m_activePickupType;
            pickupType = PICKUP_NONE;
            m_reachRect = CRect(-1, -1, 1, 1);
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            m_animSetName = "HAREKRISHNAGRUNT";
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_powerupType = GRUNT_CONVERSION;
            m_powerupTiming.Start(g_buteMgr.GetDword("Powerupz", "ConversionTime", 500));
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_CONVERSIONLOOP");
            break;
        }
        case PICKUP_DEATHTOUCH: {
            m_savedToolType = m_activePickupType;
            pickupType = PICKUP_NONE;
            m_reachRect = CRect(-1, -1, 1, 1);
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            m_animSetName = "REAPERGRUNT";
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_powerupType = GRUNT_DEATHTOUCH;
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "DeathTouchTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.m_interval = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_DEATHTOUCHLOOP");
            break;
        }
        case PICKUP_GHOST: {
            m_powerupType = GRUNT_GHOST;
            i32 t = g_buteMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 224);
            CSprite* object = m_object;
            SET_DRAW_FILL_FRACTION(object, SHADE_PAL_ALPHA_16, t);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "GhostTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.m_interval = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_GHOSTLOOP");
            return true;
        }
        case PICKUP_INVULNERABILITY: {
            m_powerupType = GRUNT_INVULNERABLE;
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "InvulnerabilityTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.m_interval = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_INVULNERABILITYLOOP");
            return true;
        }
        case PICKUP_REACTIVEARMOR: {
            m_powerupType = GRUNT_REACTIVEARMOR;
            CreatePowerupSprite(3);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "ReactiveArmorTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.m_interval = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_REACTIVEARMORLOOP");
            return true;
        }
        case PICKUP_ROIDZ: {
            m_powerupType = GRUNT_ROIDZ;
            CreatePowerupSprite(1);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "RoidzTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.m_interval = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_ROIDZLOOP");
            return true;
        }
        case PICKUP_SUPERSPEED: {
            m_powerupType = GRUNT_SUPERSPEED;
            CreatePowerupSprite(2);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "SuperSpeedTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.m_interval = 0;
            ReadConfigFromButeMgr();
            SetImages(false, false);
            SetAnis(false, false);
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_SUPERSPEEDLOOP");
            return true;
        }
        case PICKUP_MEGAPHONE: {
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            CGruntzStatusBar* sb = play->m_statusBar;
            if (sb->m_layoutLocked == false) {
                if (sb->GetDockState() == STATUSBAR_HIDDEN) {
                    sb->Restore();
                }
                if (sb->GetActiveTab() != TAB_RESOURCE) {
                    sb->SetMenuItemState(SBICMD_TAB_RESOURCE, MENUITEM_SELECTED);
                }
                sb->Redraw();
            }
            play->m_statusBar->StartGruntMachine();
            return true;
        }
        case PICKUP_RANDOMCOLORZ: {
            m_triggerMgr->DoRandomColors(m_playerIndex, true);
            return true;
        }
        case PICKUP_SCREENSHAKE: {
            if (m_playerIndex != g_curPlayer) {
                static_cast<CPlay*>(g_gameReg->GetCurrentState())->DoScreenShake(true);
            }
            return true;
        }
        case PICKUP_BLACKSCREEN: {
            if (m_playerIndex != g_curPlayer) {
                static_cast<CPlay*>(g_gameReg->GetCurrentState())->DoBlackScreen(true);
            }
            return true;
        }
        case PICKUP_MINICAM: {
            if (m_playerIndex != g_curPlayer) {
                static_cast<CPlay*>(g_gameReg->GetCurrentState())->SetTinyViewportCurse(true);
            }
            return true;
        }
        case PICKUP_W:
        case PICKUP_A:
        case PICKUP_R:
        case PICKUP_P: {
            g_gameReg->m_gameStats->m_warpLetterFound = true;
            return true;
        }
        case PICKUP_HELPBOX: {
            (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->ShowHelpMessage(m_helpMessageId);
            return true;
        }
        case PICKUP_COIN: {
            g_gameReg->m_gameStats->m_coinsCollected++;
            return true;
        }
        case PICKUP_STOPWATCH: {
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            if (play->m_levelTimer != NULL) {
                i32 mins = g_buteMgr.GetInt("Powerupz", "StopwatchMinutes", 1);
                i32 secs = g_buteMgr.GetInt("Powerupz", "StopwatchSeconds", 0);
                if (g_gameReg->GetEasyMode() != false
                    && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                    secs += secs;
                    mins += mins;
                    if (secs > 59) {
                        mins++;
                        secs -= 60;
                    }
                }
                play->m_levelTimer->AddTime(mins, secs);
            }
            return true;
        }
        default: {
            m_reachRect = CRect(-1, -1, 1, 1);
            m_reachExclusionRect = CRect(0, 0, 0, 0);
            m_animSetName = "NORMALGRUNT";
            break;
        }
    }

    {
        CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        if (pickupType == PICKUP_TOOB) {
            play->LoadGrunt(PICKUP_TOOB, true, true, NULL);
        } else {
            play->SetAssetGroupLoaded(m_animSetName, true, true, NULL);
        }
    }
    m_activePickupType = static_cast<PickupType>(pickupType);
    ReadConfigFromButeMgr();
    SetImages(fresh, defer);
    SetAnis(fresh, defer);
    if (fresh == false) {
        if (GetAnimationActName() == "H") {
            DECLARE_FIRST_ANIMATION_FRAME(handle, el, first)
            SetImageFrameByName(FacingData()->StruckName().GetBuffer(0), handle);
        } else {
            if (m_inCombat != false && m_attackQueued == false) {
                RESET_GRUNT_COMBAT_STATE(this)
            }
            if (GetAnimationActName() == "D") {
                SetImageSetByName(FacingData()->WalkName().GetBuffer(0));
                SwitchAnimation(m_poseWalk);
            } else {
                ResetIdleAnimation(true, false, false);
                if (m_arrivalPending == false) {
                    m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
                }
            }
        }
        TileCollisionKind tk = g_gameReg->GetMapMgr()->CellTypeAt(
            m_lastTilePx.m_x >> TILE_SHIFT_PX,
            m_lastTilePx.m_y >> TILE_SHIFT_PX
        );
        if (tk == TILEKIND_CHECKPOINT || tk == TILEKIND_CHECKPOINT_UP) {
            if (IsGruntAtSavedScreenPos(this)) {
                Coord tile = LastTilePx();
                m_triggerMgr->ApplySwitch(this, tile.m_x, tile.m_y);
                m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
            }
        }
    } else {
        UpdateArrival(defer, true);
    }
    if (m_selected != false) {
        if (m_playerIndex == g_curPlayer) {
            m_triggerMgr->CancelTargeting();
        }
    }
    if (pickupType == PICKUP_WARPSTONE) {
        m_triggerMgr->CollectLevelWarpStone(m_object->m_screenX, m_object->m_screenY);
    }
    return true;
}

RVA(0x00050a50, 0x1c5)
b32 CGrunt::SetToobWaterMode(b32 isWater) {
    m_reachRect = CRect(-1, -1, 1, 1);
    m_reachExclusionRect = CRect(0, 0, 0, 0);
    m_toobWaterMode = isWater;

    if (isWater != false) {
        m_animSetName = "TOOBWATERGRUNT";
    } else {
        m_animSetName = "TOOBGRUNT";
    }
    g_gameReg->GetCurrentState()->SetAssetGroupLoaded(m_animSetName, true, true, NULL);
    ReadConfigFromButeMgr();
    SetImages(false, false);
    SetAnis(false, false);

    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }

    if (GetAnimationActName() == "D") {
        GruntDirectionCell cell = m_facing;
        i32 col = cell.m_column + cell.m_row * 2;
        i32 base = cell.m_row + col;
        char* buf = m_directionData[base].WalkName().GetBuffer(0);
        SetImageSetByName(buf);
        SwitchAnimation(m_poseWalk);
        return true;
    }
    ResetIdleAnimation(true, false, false);
    return true;
}

RVA(0x00050ca0, 0x2b)
b32 CGrunt::ApplyPickupAndClearPending(PickupType pickupType) {

    i32 applied = GiveItem(pickupType, false, IDX(SPELL_RANDOM), false);
    m_pendingPickupType = PICKUP_INVALID;
    m_helpMessageId = 0;
    return applied;
}

// @early-stop
RVA(0x00050ce0, 0x3c4)
b32 CGrunt::SetCarriedToy(PickupType toyType) {
    m_carriedToyType = toyType;
    m_pendingPickupType = PICKUP_INVALID;

    CString name;

    switch (toyType) {
        case PICKUP_BABYWALKER:
            INIT_TOY_USE_RECTS();
            name = "BABYWALKERGRUNT";
            break;
        case PICKUP_BEACHBALL:
            INIT_TOY_USE_RECTS();
            name = "BEACHBALLGRUNT";
            break;
        case PICKUP_BIGWHEEL:
            INIT_TOY_USE_RECTS();
            name = "BIGWHEELGRUNT";
            break;
        case PICKUP_GOKART:
            INIT_TOY_USE_RECTS();
            name = "GOKARTGRUNT";
            break;
        case PICKUP_JACKINTHEBOX:
            INIT_TOY_USE_RECTS();
            name = "JACKINTHEBOXGRUNT";
            break;
        case PICKUP_JUMPROPE:
            INIT_TOY_USE_RECTS();
            name = "JUMPROPEGRUNT";
            break;
        case PICKUP_POGOSTICK:
            INIT_TOY_USE_RECTS();
            name = "POGOSTICKGRUNT";
            break;
        case PICKUP_SCROLL:
            INIT_TOY_USE_RECTS();
            name = "SCROLLGRUNT";
            break;
        case PICKUP_SQUEAKTOY:
            INIT_TOY_USE_RECTS();
            name = "SQUEAKTOYGRUNT";
            break;
        case PICKUP_YOYO:
            INIT_TOY_USE_RECTS();
            name = "YOYOGRUNT";
            break;
        default:
            break;
    }
#undef INIT_TOY_USE_RECTS

    g_gameReg->GetCurrentState()->SetAssetGroupLoaded(name, true, true, NULL);

    TileCollisionKind tileKind = g_gameReg->GetMapMgr()->CellTypeAt(
        m_lastTilePx.m_x >> TILE_SHIFT_PX,
        m_lastTilePx.m_y >> TILE_SHIFT_PX
    );
    if (tileKind == TILEKIND_CHECKPOINT || tileKind == TILEKIND_CHECKPOINT_UP) {
        if (IsGruntAtSavedScreenPos(this)) {
            Coord tile = LastTilePx();
            m_triggerMgr->ApplySwitch(this, tile.m_x, tile.m_y);
            m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        }
    }
    return true;
}
RVA(0x000511b0, 0x246)
void CGrunt::FaceTowardPixel(i32 x, i32 y) {
    CSprite* h = m_object;
    i32 dy = y - h->m_screenY;
    i32 dx = x - h->m_screenX;
    i32 cx = h->m_screenX;

    if (dx == 0) {
        if (y > h->m_screenY) {
            SetFacing(1000, S);
        } else if (y < h->m_screenY) {
            SetFacing(1000, N);
        }
        return;
    }

    float ratio = static_cast<float>(dy) / dx;
    if (ratio > 2.0f || ratio < -2.0f) {
        if (y > h->m_screenY) {
            SetFacing(1000, S);
        } else {
            SetFacing(1000, N);
        }
        return;
    }
    if (ratio <= 0.5 && ratio >= -0.5) {
        if (x > cx) {
            SetFacing(1000, E);
        } else {
            SetFacing(1000, W);
        }
        return;
    }
    if (ratio > 0.5) {
        if (x > cx) {
            SetFacing(1000, SE);
        } else {
            SetFacing(1000, NW);
        }
        return;
    }
    if (ratio < -0.5) {
        if (x > cx) {
            SetFacing(1000, NE);
        } else {
            SetFacing(1000, SW);
        }
    }
}

RVA(0x000514a0, 0x26)
b32 CGrunt::CanShowStamina() {
    if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL && m_busy == false) {
        return true;
    }
    return false;
}

RVA(0x000514e0, 0x1e)
void CGrunt::FaceTowardTile(i32 tileX, i32 tileY) {
    FaceTowardPixel(tileX * TILE_SIZE_PX + TILE_HALF_PX, tileY * TILE_SIZE_PX + TILE_HALF_PX);
}

RVA(0x00051510, 0x20f)
b32 CGrunt::IsDropReady(b32 clearArrivalState) {
    {
        CGruntzMapMgr* board = g_gameReg->GetMapMgr();
        i32 x = m_commitPx.m_x >> TILE_SHIFT_PX;
        i32 y = m_commitPx.m_y >> TILE_SHIFT_PX;
        i32 owner = board->OccupantAt(x, y);
        if (owner != -1) {
            return false;
        }
    }

    CSprite* object = m_object;
    i32 lastX = m_lastTilePx.m_x;
    if (object->m_screenX == lastX) {
        i32 lastY = m_lastTilePx.m_y;
        if (object->m_screenY == lastY) {
            return false;
        }
    }

    if (!CoordsEmpty()) {
        Coord tile;
        tile.Set(m_lastTilePx.m_x >> TILE_SHIFT_PX, m_lastTilePx.m_y >> TILE_SHIFT_PX);
        AddHeadCoord(g_coordPool.PopCopy(tile));
    }

    SET_SCREEN_POS(m_object, m_commitPx.m_x, m_commitPx.m_y);
    object = m_object;
    object->SetSortKey(object->m_screenY + SORTKEY_ROLLING_BALL_BASE);

    i32 oldY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 oldX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 newX = m_commitPx.m_x >> TILE_SHIFT_PX;
    i32 newY = m_commitPx.m_y >> TILE_SHIFT_PX;
    g_gameReg->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
    g_gameReg->GetMapMgr()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);

    m_lastTilePx = m_commitPx;
    m_commitPx = m_entrancePx;
    m_tileMoveCommitted = true;

    SetEntrancePos(clearArrivalState, 1);
    if (m_arrivalPending != false) {
        m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        m_arrivalPending = false;
    }
    return true;
}

RVA(0x000517b0, 0x7d)
void CGrunt::SnapToLastTile(b32 clearArrivalState) {
    SET_SCREEN_POS(m_object, m_lastTilePx.m_x, m_lastTilePx.m_y);
    CSprite* h = m_object;
    h->SetSortKey(h->m_screenY + SORTKEY_ROLLING_BALL_BASE);
    SetEntrancePos(clearArrivalState, 1);
    if (m_arrivalPending != false) {

        m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        m_arrivalPending = false;
    }
}

RVA(0x00051850, 0x165)
b32 CGrunt::IsWithinReach(i32 x, i32 y) {
    i32 originTileX = LastTilePx().m_x >> TILE_SHIFT_PX;
    i32 originTileY = LastTilePx().m_y >> TILE_SHIFT_PX;
    x >>= TILE_SHIFT_PX;
    y >>= TILE_SHIFT_PX;

    RECT reachBounds = m_reachRect;
    RECT exclusionBounds = m_reachExclusionRect;
    OFFSET_RECT_COMPONENTS(reachBounds, originTileX, originTileY);
    reachBounds.right++;
    reachBounds.bottom++;
    OFFSET_RECT_COMPONENTS(exclusionBounds, originTileX, originTileY);

    if (IsRectEmpty(&reachBounds) || IsRectEmpty(&exclusionBounds)) {
        if (IsRectEmpty(&exclusionBounds)) {

            if (::PtInRect(&reachBounds, x, y)) {
                return true;
            }
            return false;
        }
        return false;
    }

    if (::PtInRect(&reachBounds, x, y)) {

        if (!::PtInRect(&exclusionBounds, x, y)) {
            return true;
        }
    }
    return false;
}

RVA(0x00051a20, 0x17d)
b32 CGrunt::IsInToyUseRange(i32 x, i32 y) {
    i32 originTileX = LastTilePx().m_x >> TILE_SHIFT_PX;
    i32 originTileY = LastTilePx().m_y >> TILE_SHIFT_PX;
    x >>= TILE_SHIFT_PX;
    y >>= TILE_SHIFT_PX;

    RECT useBounds = m_toyUseRect;
    RECT exclusionBounds = m_toyUseExclusionRect;
    OFFSET_RECT_COMPONENTS(useBounds, originTileX, originTileY);
    useBounds.right++;
    useBounds.bottom++;
    OFFSET_RECT_COMPONENTS(exclusionBounds, originTileX, originTileY);

    if (m_carriedToyType == PICKUP_NONE) {
        return false;
    }

    if (IsRectEmpty(&useBounds) || IsRectEmpty(&exclusionBounds)) {
        if (IsRectEmpty(&exclusionBounds)) {
            if (::PtInRect(&useBounds, x, y)) {
                return true;
            }
            return false;
        }
        return false;
    }
    if (::PtInRect(&useBounds, x, y)) {

        if (!::PtInRect(&exclusionBounds, x, y)) {
            return true;
        }
    }
    return false;
}

RVA(0x00051c00, 0xd20)
b32 CGrunt::StepCompassMove() {
    Coord tile = LastTilePx();
    CGruntzMapMgr* map = g_gameReg->GetMapMgr();
    i32 lastTileX = tile.m_x >> TILE_SHIFT_PX;
    i32 lastTileY = tile.m_y >> TILE_SHIFT_PX;
    b32 found = false;
    Coord next;
    GruntDirectionCell facing;

    if (map->CellFlagsAt(lastTileX, lastTileY) & IDX(CELL_FLAG_ARROW)) {

        switch (map->CellTypeAt(lastTileX, lastTileY)) {
            case TILEKIND_ARROW_UP_A:
            case TILEKIND_ARROW_UP_B:
                tile.m_y -= TILE_SIZE_PX;
                next = tile;
                facing = N;
                break;
            case TILEKIND_ARROW_RIGHT_A:
            case TILEKIND_ARROW_RIGHT_B:
                tile.m_x += TILE_SIZE_PX;
                next = tile;
                facing = E;
                break;
            case TILEKIND_ARROW_DOWN_A:
            case TILEKIND_ARROW_DOWN_B:
                tile.m_y += TILE_SIZE_PX;
                next = tile;
                facing = S;
                break;
            case TILEKIND_ARROW_LEFT_A:
            case TILEKIND_ARROW_LEFT_B:
                tile.m_x -= TILE_SIZE_PX;
                next = tile;
                facing = W;
                break;
            case TILEKIND_ARROW_CURRENT:
                switch (m_facing.m_direction) {
                    case DIR_NORTH:
                        tile.m_y -= TILE_SIZE_PX;
                        next = tile;
                        facing = N;
                        break;
                    case DIR_EAST:
                        tile.m_x += TILE_SIZE_PX;
                        next = tile;
                        facing = E;
                        break;
                    case DIR_SOUTH:
                        tile.m_y += TILE_SIZE_PX;
                        next = tile;
                        facing = S;
                        break;
                    case DIR_WEST:
                        tile.m_x -= TILE_SIZE_PX;
                        next = tile;
                        facing = W;
                        break;
                    case DIR_NORTHEAST:
                        tile.m_x += TILE_SIZE_PX;
                        tile.m_y -= TILE_SIZE_PX;
                        next = tile;
                        facing = NE;
                        break;
                    case DIR_SOUTHEAST:
                        tile.m_x += TILE_SIZE_PX;
                        tile.m_y += TILE_SIZE_PX;
                        next = tile;
                        facing = SE;
                        break;
                    case DIR_SOUTHWEST:
                        tile.m_x -= TILE_SIZE_PX;
                        tile.m_y += TILE_SIZE_PX;
                        next = tile;
                        facing = SW;
                        break;
                    case DIR_NORTHWEST:
                        tile.m_x -= TILE_SIZE_PX;
                        tile.m_y -= TILE_SIZE_PX;
                        next = tile;
                        facing = NW;
                        break;
                    default:
                        next = tile;
                        break;
                }
                break;
            default:
                next = tile;
                break;
        }
        i32 nextTileX = next.m_x >> TILE_SHIFT_PX;
        i32 nextTileY = next.m_y >> TILE_SHIFT_PX;
        i32 flags = map->CellFlagsAt(nextTileX, nextTileY);
        if ((flags & BRICKZ_CELL_OCCUPIED) && !(flags & IDX(CELL_FLAG_ARROW))) {

            i32 occupant = map->OccupantAt(nextTileX, nextTileY);
            m_triggerMgr->RemoveGrunt(
                GruntIdentity::UnpackPlayerIndex(occupant),
                GruntIdentity::UnpackUnitIndex(occupant),
                DEATH_SQUASH,
                m_playerIndex
            );
        }
    } else {
        if (m_toyTileIndex > 0) {
            CString toyName;
            switch (m_activePickupType) {
                case PICKUP_BABYWALKER:
                    toyName = "BABYWALKERGRUNT";
                    break;
                case PICKUP_BIGWHEEL:
                    toyName = "BIGWHEELGRUNT";
                    break;
                case PICKUP_GOKART:
                    toyName = "GOKARTGRUNT";
                    break;
                case PICKUP_POGOSTICK:
                    toyName = "POGOSTICKGRUNT";
                    break;
                default:
                    break;
            }
            u32 toyTiles = g_buteMgr.GetDword(static_cast<LPCTSTR>(toyName), "ToyTiles", 1);
            if (m_toyTileIndex < toyTiles) {
                switch (m_facing.m_direction) {
                    case DIR_NORTH:
                        next.Set(tile.m_x, tile.m_y - TILE_SIZE_PX);
                        facing = N;
                        break;
                    case DIR_NORTHEAST:
                        next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y - TILE_SIZE_PX);
                        facing = NE;
                        break;
                    case DIR_EAST:
                        next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y);
                        facing = E;
                        break;
                    case DIR_SOUTHEAST:
                        next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y + TILE_SIZE_PX);
                        facing = SE;
                        break;
                    case DIR_SOUTH:
                        next.Set(tile.m_x, tile.m_y + TILE_SIZE_PX);
                        facing = S;
                        break;
                    case DIR_SOUTHWEST:
                        next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y + TILE_SIZE_PX);
                        facing = SW;
                        break;
                    case DIR_WEST:
                        next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y);
                        facing = W;
                        break;
                    case DIR_NORTHWEST:
                        next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y - TILE_SIZE_PX);
                        facing = NW;
                        break;
                    default:
                        next = tile;
                        break;
                }
                Coord targetCell = ScreenTile(next);
                CMapMgr* mapMgr = g_gameReg->GetMapMgr();
                i32 blockedMask = m_arrivalFlags | BRICKZ_CELL_OCCUPIED;
                if (mapMgr->CanStepBetween(
                        lastTileX,
                        lastTileY,
                        targetCell.m_x,
                        targetCell.m_y,
                        blockedMask,
                        m_passableMask | PASSABLE_FLAGS_INVOLUNTARY
                    )
                    != false) {
                    found = true;
                } else {
                    m_toyTileIndex = 0;
                }
            } else {
                next = tile;
                m_toyTileIndex = 0;
            }
        } else {
            next = tile;
        }
        if (found == false) {
            CByteArray directions;
            directions.Add(IDX(DIR_NORTH));
            directions.Add(IDX(DIR_NORTHEAST));
            directions.Add(IDX(DIR_EAST));
            directions.Add(IDX(DIR_SOUTHEAST));
            directions.Add(IDX(DIR_SOUTH));
            directions.Add(IDX(DIR_SOUTHWEST));
            directions.Add(IDX(DIR_WEST));
            directions.Add(IDX(DIR_NORTHWEST));
            while (found == false && directions.GetSize() > 0) {
                i32 index = GetRandom(0, directions.GetUpperBound());
                i32 direction = directions.GetAt(index);
                switch (static_cast<GruntDirection>(direction)) {
                    case DIR_NORTH:
                        next.Set(tile.m_x, tile.m_y - TILE_SIZE_PX);
                        facing = N;
                        break;
                    case DIR_NORTHEAST:
                        next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y - TILE_SIZE_PX);
                        facing = NE;
                        break;
                    case DIR_EAST:
                        next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y);
                        facing = E;
                        break;
                    case DIR_SOUTHEAST:
                        next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y + TILE_SIZE_PX);
                        facing = SE;
                        break;
                    case DIR_SOUTH:
                        next.Set(tile.m_x, tile.m_y + TILE_SIZE_PX);
                        facing = S;
                        break;
                    case DIR_SOUTHWEST:
                        next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y + TILE_SIZE_PX);
                        facing = SW;
                        break;
                    case DIR_WEST:
                        next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y);
                        facing = W;
                        break;
                    case DIR_NORTHWEST:
                        next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y - TILE_SIZE_PX);
                        facing = NW;
                        break;
                }
                Coord targetCell = ScreenTile(next);
                CMapMgr* mapMgr = g_gameReg->GetMapMgr();
                i32 blockedMask = m_arrivalFlags | BRICKZ_CELL_OCCUPIED;
                if (mapMgr->CanStepBetween(
                        lastTileX,
                        lastTileY,
                        targetCell.m_x,
                        targetCell.m_y,
                        blockedMask,
                        m_passableMask | PASSABLE_FLAGS_INVOLUNTARY
                    )
                    != false) {
                    found = true;
                } else {
                    directions.RemoveAt(index, 1);
                }
            }
            if (found == false) {
                return false;
            }
        }
    }

    m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
    SetFacing(1000, facing);
    m_commitPx = m_lastTilePx;
    i32 oldY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 oldX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 newX = next.m_x >> TILE_SHIFT_PX;
    i32 newY = next.m_y >> TILE_SHIFT_PX;
    g_gameReg->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
    g_gameReg->GetMapMgr()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);

    m_lastTilePx = next;
    CalcSpeed(1.0);
    m_arrivalPending = true;
    m_toyTileIndex++;
    return true;
}

RVA(0x00052c70, 0x1e0)
b32 CGrunt::ClaimSwitchTile() {
    Coord tile = LastTilePx();
    Coord next;
    switch (m_facing.m_direction) {
        case DIR_NORTH:
            next.Set(tile.m_x, tile.m_y - TILE_SIZE_PX);
            break;
        case DIR_NORTHEAST:
            next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y - TILE_SIZE_PX);
            break;
        case DIR_EAST:
            next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y);
            break;
        case DIR_SOUTHEAST:
            next.Set(tile.m_x + TILE_SIZE_PX, tile.m_y + TILE_SIZE_PX);
            break;
        case DIR_SOUTH:
            next.Set(tile.m_x, tile.m_y + TILE_SIZE_PX);
            break;
        case DIR_SOUTHWEST:
            next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y + TILE_SIZE_PX);
            break;
        case DIR_WEST:
            next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y);
            break;
        case DIR_NORTHWEST:
            next.Set(tile.m_x - TILE_SIZE_PX, tile.m_y - TILE_SIZE_PX);
            break;
    }

    Coord cell = ScreenTile(next);
    i32 flags = g_gameReg->GetMapMgr()->CellFlagsAt(cell.m_x, cell.m_y);
    if ((flags & (BRICKZ_CELL_OCCUPIED | BRICKZ_BLOCKED_MASK)) || (flags & IDX(CELL_FLAG_ARROW))) {
        return false;
    }

    m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);

    m_commitPx = m_lastTilePx;
    Coord oldCell = ScreenTile(LastTilePx());
    g_gameReg->GetMapMgr()->ReleaseCellOccupancy(oldCell.m_x, oldCell.m_y);
    g_gameReg->GetMapMgr()->AcquireCellOccupancy(cell.m_x, cell.m_y, m_playerIndex, m_unitIndex);

    m_lastTilePx = next;
    CalcSpeed(1.0);
    m_arrivalPending = true;
    return true;
}

RVA(0x00052ed0, 0x42)
b32 CGrunt::SetGruntActionTarget(
    i32 targetPlayerIndex,
    i32 targetUnitIndex,
    i32 targetPxX,
    i32 targetPxY
) {
    Coord identity;
    identity.Set(targetPlayerIndex, targetUnitIndex);
    m_arrivalCell = identity;
    m_actionTargetsGrunt = true;
    m_defenderPx.Set(
        (targetPxX & ~TILE_MASK_PX) + TILE_HALF_PX,
        (targetPxY & ~TILE_MASK_PX) + TILE_HALF_PX
    );
    return true;
}

RVA(0x00052f40, 0x4b)
void CGrunt::ConsiderArrival(b32 clearArrivalState) {
    Coord center = ScreenPos(m_object);
    Coord tile = LastTilePx();
    center.m_x = (center.m_x & ~TILE_MASK_PX) + TILE_HALF_PX;
    center.m_y = (center.m_y & ~TILE_MASK_PX) + TILE_HALF_PX;
    if ((center.m_x != tile.m_x || center.m_y != tile.m_y) && IsDropReady(clearArrivalState)) {
        return;
    }
    SnapToLastTile(clearArrivalState);
}

RVA(0x00052fb0, 0x96e)
b32 CGrunt::Teleport(i32 tileX, i32 tileY, b32 useSecretColor, b32 spawnWormhole) {
    if (m_entranceCommitted == false) {
        return true;
    }
    i32 flags = g_gameReg->GetMapMgr()->CellFlagsAt(tileX, tileY);
    if ((flags & (BRICKZ_BLOCKED_MASK | IDX(CELL_FLAG_SPIKES)))
        || (flags & IDX(CELL_FLAG_SPECIAL | CELL_FLAG_ARROW))) {
        return false;
    }

    if (GetAnimationActName() != "A" && GetAnimationActName() != "D") {
        if (GetAnimationActName() == "I") {
            if (m_activePickupType == PICKUP_WAND) {
                g_gameReg->VoiceMgr()->StopVoice(m_object->GetObjectId());
            }
            CancelToolAnimationEffects();
            if (m_activePickupType == PICKUP_BOMB) {
                m_triggerMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
                return true;
            }
        } else if (GetAnimationActName() == "G" || GetAnimationActName() == "L"
                   || GetAnimationActName() == "P") {
            RESTORE_TOOL_AFTER_TOY_USE(1)
        } else if (GetAnimationActName() == "O") {
            SettleKnockback();
        } else if (GetAnimationActName() == "Q") {
            return true;
        } else if (GetAnimationActName() == "J") {
            RestorePreviousAppearance();
            ApplyPendingPickup();
        } else if (GetAnimationActName() == "N") {
            SettleTubeMove();
        } else if (GetAnimationActName() == "M") {
            m_triggerMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
            return true;
        }
    }

    if (m_wingzEnabled != false) {
        SetWingz(false);
    }
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    m_triggerMgr->ApplySwitch(this, m_object->m_screenX, m_object->m_screenY);
    {
        DECLARE_TILE_CENTER_PIXEL_PAIR(spawnPx, spawnPy, tileX, tileY)
        SET_SCREEN_POS(m_object, spawnPx, spawnPy);
        g_gameReg->GetMapMgr()->ReleaseCellOccupancy(
            m_lastTilePx.m_x >> TILE_SHIFT_PX,
            m_lastTilePx.m_y >> TILE_SHIFT_PX
        );
        m_lastTilePx.Set(-1, -1);
        SetEntrancePos(true, true);
        this->RecycleCoords();
        if (m_aiType == AI_BATTLEZ_PATH) {
            m_aiState = AISTATE_SEEK;
            m_routePassableMask = 0;
        }
        if (spawnWormhole != false) {
            CSprite* spawned = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                spawnPx,
                spawnPy,
                0,
                "Wormhole",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (spawned != NULL) {
                if (useSecretColor != false) {
                    spawned->SetSmarts(g_buteMgr.GetInt("Wormhole", "SecretColor", 1));
                } else {
                    spawned->SetSmarts(g_buteMgr.GetInt("Wormhole", "EntranceColor", 3));
                }
            }
        }
    }
    SetEnter(GRUNT_ENTRANCE_WORMHOLE);
    return true;
}

RVA(0x00053b80, 0x340)
i32 CGrunt::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return 0;
    }

    SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, object)

    if (CWapX::Archive(ar, mode, typeId, object) == 0) {
        return 0;
    }
    switch (mode) {
        case SERIAL_SAVE:

            if (Save(ar) == false) {
                return 0;
            }
            break;
        case SERIAL_LOAD:

            if (Load(ar) == false) {
                return 0;
            }
            break;
        case SERIAL_POSTLOAD:
            m_triggerMgr = g_gameReg->GetTriggerMgr();
            break;
    }
    m_facing.Archive(ar, mode, typeId, object);
    m_toyTiming.Archive(ar, mode, typeId, object);
    m_idleDelayTiming.Archive(ar, mode, typeId, object);
    m_idleWindowTiming.Archive(ar, mode, typeId, object);
    m_entranceTiming.Archive(ar, mode, typeId, object);
    m_flashTiming.Archive(ar, mode, typeId, object);
    m_attackTiming.Archive(ar, mode, typeId, object);
    m_combatTiming.Archive(ar, mode, typeId, object);
    m_hudRetireTiming.Archive(ar, mode, typeId, object);
    m_wingzTiming.Archive(ar, mode, typeId, object);
    m_powerupTiming.Archive(ar, mode, typeId, object);
    m_shimmerTiming.Archive(ar, mode, typeId, object);
    m_walkVoiceTiming.Archive(ar, mode, typeId, object);
    m_arrivalRerollTiming.Archive(ar, mode, typeId, object);
    m_holdTiming.Archive(ar, mode, typeId, object);
    return 1;
}

RVA(0x00053f90, 0x11d0)
b32 CGrunt::Save(CArchiver* ar) {
    if (!ar) {
        return false;
    }

    CWap* world = m_ownerLogicRecord->GetWorld();
    if (!world) {
        return false;
    }
    i32 count;
    char nameBuffer[SERIAL_NAME_LEN];
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_selectedSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_toySprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_healthSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_staminaSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_toyTimeSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_wingzTimeSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CSprite* sprite = m_powerupSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    memset(nameBuffer, 0, SERIAL_NAME_LEN);
    strcpy(nameBuffer, static_cast<const char*>(m_animSetName));
    ar->Write(nameBuffer, SERIAL_NAME_LEN);
    g_serialCounter++;
    memset(nameBuffer, 0, SERIAL_NAME_LEN);
    strcpy(nameBuffer, m_frameSetName);
    ar->Write(nameBuffer, SERIAL_NAME_LEN);
    g_serialCounter++;
    memset(nameBuffer, 0, SERIAL_NAME_LEN);
    strcpy(nameBuffer, m_deathFrameSetName);
    ar->Write(nameBuffer, SERIAL_NAME_LEN);
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, m_poseWalk);
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseAttack, GRUNT_ATTACK1));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseAttack, GRUNT_ATTACK2));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, m_poseAttackIdle);
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseStruck, GRUNT_STRUCK1));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseStruck, GRUNT_STRUCK2));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseIdle, GRUNT_IDLE1));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseIdle, GRUNT_IDLE2));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseIdle, GRUNT_IDLE3));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseIdle, GRUNT_IDLE4));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseIdle, GRUNT_IDLE5));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, m_poseDeath);
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseToy, GRUNT_TOY1));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseToy, GRUNT_TOY2));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseToy, GRUNT_TOY_BREAK));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseItem, GRUNT_ITEM1));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, AT(m_poseItem, GRUNT_ITEM2));
    SERIAL_WRITE_ANIMATION(ar, world, nameBuffer, m_pickupAnimation);
    ar->Write(&m_reserved18c, sizeof(m_reserved18c));
    ar->Write(&m_toyVariantThreshold, sizeof(m_toyVariantThreshold));
    ar->Write(&m_brickPickupType, sizeof(m_brickPickupType));
    ar->Write(&m_activePickupType, sizeof(m_activePickupType));
    ar->Write(&m_carriedToyType, sizeof(m_carriedToyType));
    ar->Write(&m_savedToolType, sizeof(m_savedToolType));
    ar->Write(&m_pendingPickupType, sizeof(m_pendingPickupType));
    ar->Write(&m_helpMessageId, sizeof(m_helpMessageId));
    ar->Write(&m_reserved1a8, sizeof(m_reserved1a8));
    ar->Write(&m_reserved1ac, sizeof(m_reserved1ac));
    ar->Write(&m_reserved1b0, sizeof(m_reserved1b0));
    ar->Write(&m_reserved1b4, sizeof(m_reserved1b4));
    ar->Write(&m_selected, sizeof(m_selected));
    ar->Write(&m_entrancePx, sizeof(m_entrancePx));
    ar->Write(&m_lastTilePx, sizeof(m_lastTilePx));
    ar->Write(&m_commitPx, sizeof(m_commitPx));
    ar->Write(&m_reserved1dc, sizeof(m_reserved1dc));
    ar->Write(&m_busy, sizeof(m_busy));
    ar->Write(&m_arrivalPending, sizeof(m_arrivalPending));
    ar->Write(&m_playerIndex, sizeof(m_playerIndex));
    ar->Write(&m_unitIndex, sizeof(m_unitIndex));
    ar->Write(&m_colorIndex, sizeof(m_colorIndex));
    ar->Write(&m_savedColorIndex, sizeof(m_savedColorIndex));
    ar->Write(&m_entranceCommitted, sizeof(m_entranceCommitted));
    ar->Write(&m_attackTarget, sizeof(m_attackTarget));
    ar->Write(&m_attackTargetPx, sizeof(m_attackTargetPx));
    ar->Write(&m_reserved210, sizeof(m_reserved210));
    ar->Write(&m_struckPose, sizeof(m_struckPose));
    ar->Write(&m_attackWindupActive, sizeof(m_attackWindupActive));
    ar->Write(&m_attackQueued, sizeof(m_attackQueued));
    ar->Write(&m_inCombat, sizeof(m_inCombat));
    ar->Write(&m_daFlag, sizeof(m_daFlag));
    ar->Write(&m_toyBreakStarted, sizeof(m_toyBreakStarted));
    ar->Write(&m_bombRunStarting, sizeof(m_bombRunStarting));
    ar->Write(&m_actionTargetsGrunt, sizeof(m_actionTargetsGrunt));
    ar->Write(&m_reachRect, sizeof(m_reachRect));
    ar->Write(&m_reachExclusionRect, sizeof(m_reachExclusionRect));
    ar->Write(&m_toyUseRect, sizeof(m_toyUseRect));
    ar->Write(&m_toyUseExclusionRect, sizeof(m_toyUseExclusionRect));
    ar->Write(&m_health, sizeof(m_health));
    ar->Write(&m_stamina, sizeof(m_stamina));
    ar->Write(&m_toyTime, sizeof(m_toyTime));
    ar->Write(&m_wingzTime, sizeof(m_wingzTime));
    ar->Write(&m_moveSpeed, sizeof(m_moveSpeed));
    ar->Write(&m_reserved418, sizeof(m_reserved418));
    ar->Write(&m_reserved42c, sizeof(m_reserved42c));
    ar->Write(&m_reserved430, sizeof(m_reserved430));
    ar->Write(&m_startingItemId, sizeof(m_startingItemId));
    ar->Write(&m_recordedFrameTick, sizeof(m_recordedFrameTick));
    ar->Write(&m_aiType, sizeof(m_aiType));
    ar->Write(&m_aiState, sizeof(m_aiState));
    ar->Write(&m_battlezTask, sizeof(m_battlezTask));
    ar->Write(&m_defenderRadius, sizeof(m_defenderRadius));
    ar->Write(&m_defenderQueuePosition, sizeof(m_defenderQueuePosition));
    ar->Write(&m_defenderPickupType, sizeof(m_defenderPickupType));
    ar->Write(&m_dwell, sizeof(m_dwell));
    ar->Write(&m_arrivalCell, sizeof(m_arrivalCell));
    ar->Write(&m_defenderPx, sizeof(m_defenderPx));
    ar->Write(&m_toolConfigured, sizeof(m_toolConfigured));
    ar->Write(&m_neighborScanEnabled, sizeof(m_neighborScanEnabled));
    ar->Write(&m_tileMoveCommitted, sizeof(m_tileMoveCommitted));
    ar->Write(&m_reserved3dc, sizeof(m_reserved3dc));
    ar->Write(&m_toolTargetTile, sizeof(m_toolTargetTile));
    ar->Write(&m_arrivalAction, sizeof(m_arrivalAction));
    ar->Write(&m_timePerTile, sizeof(m_timePerTile));
    ar->Write(&m_movePosX, sizeof(m_movePosX));
    ar->Write(&m_movePosY, sizeof(m_movePosY));
    ar->Write(&m_reserved8d0, sizeof(m_reserved8d0));
    ar->Write(&m_toobWaterMode, sizeof(m_toobWaterMode));
    ar->Write(&m_wingzEnabled, sizeof(m_wingzEnabled));
    ar->Write(&m_freezeDelayDone, sizeof(m_freezeDelayDone));
    ar->Write(&m_freezeUnfrozen, sizeof(m_freezeUnfrozen));
    ar->Write(&m_idleVariantActive, sizeof(m_idleVariantActive));
    ar->Write(&m_arrivalFlags, sizeof(m_arrivalFlags));
    ar->Write(&m_passableMask, sizeof(m_passableMask));
    ar->Write(&m_powerupType, sizeof(m_powerupType));
    ar->Write(&m_entranceArmed, sizeof(m_entranceArmed));
    ar->Write(&m_deathType, sizeof(m_deathType));
    ar->Write(&m_spawnProtectionActive, sizeof(m_spawnProtectionActive));
    ar->Write(&m_hasExtent, sizeof(m_hasExtent));
    ar->Write(&m_unusedBattleCell, sizeof(m_unusedBattleCell));
    ar->Write(&m_cellRemovalNotified, sizeof(m_cellRemovalNotified));
    ar->Write(&m_pendingTrigger, sizeof(m_pendingTrigger));
    ar->Write(&m_killerPlayerIndex, sizeof(m_killerPlayerIndex));
    ar->Write(&m_guarding, sizeof(m_guarding));
    ar->Write(&m_deathAnimStarted, sizeof(m_deathAnimStarted));
    ar->Write(&m_pendingTriggerPx, sizeof(m_pendingTriggerPx));
    ar->Write(&m_routeBlockedMask, sizeof(m_routeBlockedMask));
    ar->Write(&m_routePassableMask, sizeof(m_routePassableMask));
    ar->Write(&m_wandSpellOverride, sizeof(m_wandSpellOverride));
    ar->Write(&m_scrollSpell, sizeof(m_scrollSpell));
    ar->Write(&m_activeSpell, sizeof(m_activeSpell));
    ar->Write(&m_coordRetryCount, sizeof(m_coordRetryCount));
    ar->Write(&m_toyTileIndex, sizeof(m_toyTileIndex));
    ar->Write(&m_blockedVoicePending, sizeof(m_blockedVoicePending));
    ar->Write(&m_powerupDuration, sizeof(m_powerupDuration));
    ar->Write(&m_warpstoneAnchorIndex, sizeof(m_warpstoneAnchorIndex));
    ar->Write(&m_lowStaminaCued, sizeof(m_lowStaminaCued));
    ar->Write(&m_battlezTargetPlayerIndex, sizeof(m_battlezTargetPlayerIndex));
    ar->Write(&m_arrivalTargetPx, sizeof(m_arrivalTargetPx));

    {
        i32 row, col;
        for (row = 0; row < 3; row++) {
            for (col = 0; col < 3; col++) {
                if (m_directionData[3 * row + col].Save(ar) == false) {
                    return false;
                }
            }
        }
    }

    {
        count = CoordCount();
        ar->Write(&count, sizeof(count));
        POSITION cpos = m_coordList.GetHeadPosition();
        while (cpos != NULL) {
            ar->Write(GetNextCoord(cpos), sizeof(Coord));
        }
    }
    {
        count = m_orders.GetCount();
        ar->Write(&count, sizeof(count));
        POSITION pos = m_orders.GetHeadPosition();
        while (pos != NULL) {
            ar->Write(m_orders.GetNext(pos), sizeof(GruntOrder));
        }
    }
    return true;
}

RVA(0x000555e0, 0x12f8)
b32 CGrunt::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* dir = g_gameReg->World();
    if (dir == NULL) {
        return false;
    }

    char buf[SERIAL_NAME_LEN];

    m_vehicleLoopSound = NULL;
    m_powerupLoopSound = NULL;
    m_selectionClickCount = 0;
    m_selectionClickResetTimer.Clear();

    SERIALREF(m_selectedSprite);
    SERIALREF(m_toySprite);
    SERIALREF(m_healthSprite);
    SERIALREF(m_staminaSprite);
    SERIALREF(m_toyTimeSprite);
    SERIALREF(m_wingzTimeSprite);
    SERIALREF(m_powerupSprite);

    READCSTR(m_animSetName);
    READCSTR(m_frameSetName);
    READCSTR(m_deathFrameSetName);

    SERIAL_READ_ANIMATION(ar, dir, buf, m_poseWalk);
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseAttack, GRUNT_ATTACK1));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseAttack, GRUNT_ATTACK2));
    SERIAL_READ_ANIMATION(ar, dir, buf, m_poseAttackIdle);
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseStruck, GRUNT_STRUCK1));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseStruck, GRUNT_STRUCK2));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseIdle, GRUNT_IDLE1));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseIdle, GRUNT_IDLE2));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseIdle, GRUNT_IDLE3));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseIdle, GRUNT_IDLE4));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseIdle, GRUNT_IDLE5));
    SERIAL_READ_ANIMATION(ar, dir, buf, m_poseDeath);
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseToy, GRUNT_TOY1));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseToy, GRUNT_TOY2));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseToy, GRUNT_TOY_BREAK));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseItem, GRUNT_ITEM1));
    SERIAL_READ_ANIMATION(ar, dir, buf, AT(m_poseItem, GRUNT_ITEM2));
    SERIAL_READ_ANIMATION(ar, dir, buf, m_pickupAnimation);

    ar->Read(&m_reserved18c, sizeof(m_reserved18c));
    ar->Read(&m_toyVariantThreshold, sizeof(m_toyVariantThreshold));
    ar->Read(&m_brickPickupType, sizeof(m_brickPickupType));
    ar->Read(&m_activePickupType, sizeof(m_activePickupType));
    ar->Read(&m_carriedToyType, sizeof(m_carriedToyType));
    ar->Read(&m_savedToolType, sizeof(m_savedToolType));
    ar->Read(&m_pendingPickupType, sizeof(m_pendingPickupType));
    ar->Read(&m_helpMessageId, sizeof(m_helpMessageId));
    ar->Read(&m_reserved1a8, sizeof(m_reserved1a8));
    ar->Read(&m_reserved1ac, sizeof(m_reserved1ac));
    ar->Read(&m_reserved1b0, sizeof(m_reserved1b0));
    ar->Read(&m_reserved1b4, sizeof(m_reserved1b4));
    ar->Read(&m_selected, sizeof(m_selected));
    ar->Read(&m_entrancePx, sizeof(m_entrancePx));
    ar->Read(&m_lastTilePx, sizeof(m_lastTilePx));
    ar->Read(&m_commitPx, sizeof(m_commitPx));
    ar->Read(&m_reserved1dc, sizeof(m_reserved1dc));
    ar->Read(&m_busy, sizeof(m_busy));
    ar->Read(&m_arrivalPending, sizeof(m_arrivalPending));
    ar->Read(&m_playerIndex, sizeof(m_playerIndex));
    ar->Read(&m_unitIndex, sizeof(m_unitIndex));
    ar->Read(&m_colorIndex, sizeof(m_colorIndex));
    ar->Read(&m_savedColorIndex, sizeof(m_savedColorIndex));
    ar->Read(&m_entranceCommitted, sizeof(m_entranceCommitted));
    ar->Read(&m_attackTarget, sizeof(m_attackTarget));
    ar->Read(&m_attackTargetPx, sizeof(m_attackTargetPx));
    ar->Read(&m_reserved210, sizeof(m_reserved210));
    ar->Read(&m_struckPose, sizeof(m_struckPose));
    ar->Read(&m_attackWindupActive, sizeof(m_attackWindupActive));
    ar->Read(&m_attackQueued, sizeof(m_attackQueued));
    ar->Read(&m_inCombat, sizeof(m_inCombat));
    ar->Read(&m_daFlag, sizeof(m_daFlag));
    ar->Read(&m_toyBreakStarted, sizeof(m_toyBreakStarted));
    ar->Read(&m_bombRunStarting, sizeof(m_bombRunStarting));
    ar->Read(&m_actionTargetsGrunt, sizeof(m_actionTargetsGrunt));
    ar->Read(&m_reachRect, sizeof(m_reachRect));
    ar->Read(&m_reachExclusionRect, sizeof(m_reachExclusionRect));
    ar->Read(&m_toyUseRect, sizeof(m_toyUseRect));
    ar->Read(&m_toyUseExclusionRect, sizeof(m_toyUseExclusionRect));
    ar->Read(&m_health, sizeof(m_health));
    ar->Read(&m_stamina, sizeof(m_stamina));
    ar->Read(&m_toyTime, sizeof(m_toyTime));
    ar->Read(&m_wingzTime, sizeof(m_wingzTime));
    ar->Read(&m_moveSpeed, sizeof(m_moveSpeed));
    ar->Read(&m_reserved418, sizeof(m_reserved418));
    ar->Read(&m_reserved42c, sizeof(m_reserved42c));
    ar->Read(&m_reserved430, sizeof(m_reserved430));
    ar->Read(&m_startingItemId, sizeof(m_startingItemId));
    ar->Read(&m_recordedFrameTick, sizeof(m_recordedFrameTick));
    ar->Read(&m_aiType, sizeof(m_aiType));
    ar->Read(&m_aiState, sizeof(m_aiState));
    ar->Read(&m_battlezTask, sizeof(m_battlezTask));
    ar->Read(&m_defenderRadius, sizeof(m_defenderRadius));
    ar->Read(&m_defenderQueuePosition, sizeof(m_defenderQueuePosition));
    ar->Read(&m_defenderPickupType, sizeof(m_defenderPickupType));
    ar->Read(&m_dwell, sizeof(m_dwell));
    ar->Read(&m_arrivalCell, sizeof(m_arrivalCell));
    ar->Read(&m_defenderPx, sizeof(m_defenderPx));
    ar->Read(&m_toolConfigured, sizeof(m_toolConfigured));
    ar->Read(&m_neighborScanEnabled, sizeof(m_neighborScanEnabled));
    ar->Read(&m_tileMoveCommitted, sizeof(m_tileMoveCommitted));
    ar->Read(&m_reserved3dc, sizeof(m_reserved3dc));
    ar->Read(&m_toolTargetTile, sizeof(m_toolTargetTile));
    ar->Read(&m_arrivalAction, sizeof(m_arrivalAction));
    ar->Read(&m_timePerTile, sizeof(m_timePerTile));
    ar->Read(&m_movePosX, sizeof(m_movePosX));
    ar->Read(&m_movePosY, sizeof(m_movePosY));
    ar->Read(&m_reserved8d0, sizeof(m_reserved8d0));
    ar->Read(&m_toobWaterMode, sizeof(m_toobWaterMode));
    ar->Read(&m_wingzEnabled, sizeof(m_wingzEnabled));
    ar->Read(&m_freezeDelayDone, sizeof(m_freezeDelayDone));
    ar->Read(&m_freezeUnfrozen, sizeof(m_freezeUnfrozen));
    ar->Read(&m_idleVariantActive, sizeof(m_idleVariantActive));
    ar->Read(&m_arrivalFlags, sizeof(m_arrivalFlags));
    ar->Read(&m_passableMask, sizeof(m_passableMask));
    ar->Read(&m_powerupType, sizeof(m_powerupType));
    ar->Read(&m_entranceArmed, sizeof(m_entranceArmed));
    ar->Read(&m_deathType, sizeof(m_deathType));
    ar->Read(&m_spawnProtectionActive, sizeof(m_spawnProtectionActive));
    ar->Read(&m_hasExtent, sizeof(m_hasExtent));
    ar->Read(&m_unusedBattleCell, sizeof(m_unusedBattleCell));
    ar->Read(&m_cellRemovalNotified, sizeof(m_cellRemovalNotified));
    ar->Read(&m_pendingTrigger, sizeof(m_pendingTrigger));
    ar->Read(&m_killerPlayerIndex, sizeof(m_killerPlayerIndex));
    ar->Read(&m_guarding, sizeof(m_guarding));
    ar->Read(&m_deathAnimStarted, sizeof(m_deathAnimStarted));
    ar->Read(&m_pendingTriggerPx, sizeof(m_pendingTriggerPx));
    ar->Read(&m_routeBlockedMask, sizeof(m_routeBlockedMask));
    ar->Read(&m_routePassableMask, sizeof(m_routePassableMask));
    ar->Read(&m_wandSpellOverride, sizeof(m_wandSpellOverride));
    ar->Read(&m_scrollSpell, sizeof(m_scrollSpell));
    ar->Read(&m_activeSpell, sizeof(m_activeSpell));
    ar->Read(&m_coordRetryCount, sizeof(m_coordRetryCount));
    ar->Read(&m_toyTileIndex, sizeof(m_toyTileIndex));
    ar->Read(&m_blockedVoicePending, sizeof(m_blockedVoicePending));
    ar->Read(&m_powerupDuration, sizeof(m_powerupDuration));
    ar->Read(&m_warpstoneAnchorIndex, sizeof(m_warpstoneAnchorIndex));
    ar->Read(&m_lowStaminaCued, sizeof(m_lowStaminaCued));
    ar->Read(&m_battlezTargetPlayerIndex, sizeof(m_battlezTargetPlayerIndex));
    ar->Read(&m_arrivalTargetPx, sizeof(m_arrivalTargetPx));

    CGruntDirectionData* row = m_directionData;
    for (i32 gi = 0; gi < 3; ++gi, row += 3) {
        CGruntDirectionData* cell = row;
        for (i32 gj = 0; gj < 3; ++gj, ++cell) {
            if (cell->Load(ar) == false) {
                return false;
            }
        }
    }

    this->RecycleCoords();

    i32 count;
    ar->Read(&count, sizeof(count));
    for (i32 a = 0; a < count; ++a) {
        Coord* item = g_coordPool.Pop();
        ar->Read(item, sizeof(Coord));
        AddTailCoord(item);
    }

    while (HeadOrder() != NULL) {
        DeleteHeadOrder();
    }

    ar->Read(&count, sizeof(count));
    for (i32 b = 0; b < count; ++b) {
        GruntOrder* order = new GruntOrder;
        ar->Read(order, sizeof(GruntOrder));
        m_orders.AddTail(order);
    }

    b32 flag = (m_activePickupType >= PICKUP_TOYZ_FIRST);
    CShadeTable* r = g_gameReg->GruntPalettes()->GetShadeTable(IDX(m_colorIndex), flag);
    CSprite* cb = m_object;
    cb->SetDrawFill(SHADE_PAL_16, r);

    if (m_powerupType == GRUNT_GHOST) {
        CSprite* cb2 = m_object;
        i32 v = g_buteMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 224);
        SET_DRAW_FILL_FRACTION(cb2, SHADE_PAL_ALPHA_16, v);
    }
    return true;
}

RVA(0x00056da0, 0xc7)
b32 CGruntDirectionData::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    char buf[SERIAL_NAME_LEN];
    i32 i;
    for (i = 0; i < 5; i++) {
        memset(buf, 0, sizeof(buf));
        strcpy(buf, m_names[i]);
        ar->Write(buf, sizeof(buf));
    }

    ar->Write(&m_rects[0], sizeof(m_rects[0]));
    ar->Write(&m_rects[1], sizeof(m_rects[1]));
    ar->Write(&m_rects[2], sizeof(m_rects[2]));
    ar->Write(&m_motion, sizeof(m_motion));
    return true;
}

RVA(0x00056eb0, 0x94)
b32 CGruntDirectionData::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    char buf[SERIAL_NAME_LEN];
    i32 i;
    for (i = 0; i < 5; i++) {
        ar->Read(buf, sizeof(buf));
        m_names[i] = buf;
    }

    ar->Read(&m_rects[0], sizeof(m_rects[0]));
    ar->Read(&m_rects[1], sizeof(m_rects[1]));
    ar->Read(&m_rects[2], sizeof(m_rects[2]));
    ar->Read(&m_motion, sizeof(m_motion));
    return true;
}

RVA(0x00056f80, 0xb0)
Coord* CGrunt::EntranceTileOffset(Coord* out) {
    Coord pos = LastTilePx();
    switch (m_facing.m_direction) {
        case DIR_NORTH:
            pos.m_y -= TILE_SIZE_PX;
            break;
        case DIR_NORTHEAST:
            pos.m_x += TILE_SIZE_PX;
            pos.m_y -= TILE_SIZE_PX;
            break;
        case DIR_EAST:
            pos.m_x += TILE_SIZE_PX;
            break;
        case DIR_SOUTHEAST:
            pos.m_x += TILE_SIZE_PX;
            pos.m_y += TILE_SIZE_PX;
            break;
        case DIR_SOUTH:
            pos.m_y += TILE_SIZE_PX;
            break;
        case DIR_SOUTHWEST:
            pos.m_x -= TILE_SIZE_PX;
            pos.m_y += TILE_SIZE_PX;
            break;
        case DIR_WEST:
            pos.m_x -= TILE_SIZE_PX;
            break;
        case DIR_NORTHWEST:
            pos.m_x -= TILE_SIZE_PX;
            pos.m_y -= TILE_SIZE_PX;
            break;
    }
    *out = pos;
    return out;
}

RVA(0x00057060, 0x72)
void CGrunt::CalcSpeed(double dt) {
    CSprite* h = m_object;
    double dx = static_cast<double>(m_lastTilePx.m_x) - static_cast<double>(h->m_screenX);
    double dy = static_cast<double>(m_lastTilePx.m_y) - static_cast<double>(h->m_screenY);

    m_moveSpeed = (sqrt(SQR(dx) + SQR(dy)) / static_cast<double>(m_timePerTile)) * dt;
    m_movePosX = static_cast<double>(h->m_screenX);
    m_movePosY = static_cast<double>(h->m_screenY);
}

RVA(0x00057100, 0x590)
b32 CGrunt::CastSpell(i32 spellOverride) {
    SpellId spell = static_cast<SpellId>(spellOverride);
    if (spellOverride == IDX(SPELL_RANDOM)) {
        i32 spellCount = SPELL_COUNT_QUESTZ;
        if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
            spellCount = SPELL_COUNT_BATTLEZ;
        }
        if (spellCount == 0) {
            i32 randomBit = static_cast<char>(rand());
            spell = static_cast<SpellId>(randomBit & 1);
        } else {
            spell = static_cast<SpellId>(rand() % spellCount + 1);
        }
    }

    CSoundMgr* sounds = (static_cast<CWap*>(m_ownerLogicRecord->GetWorld()))->SoundRegistry();
    sounds->PlayCue("GAME_ATTACK");

    switch (spell) {
        case SPELL_FREEZE: {
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                9,
                true
            );
            return m_triggerMgr->ApplyGruntAreaEffect(
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                g_buteMgr.GetInt("Spellz", "FreezeRadius", 8),
                GRUNT_AREA_EFFECT_FREEZE,
                -1
            );
        }
        case SPELL_HEALTH: {
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                2,
                true
            );
            return m_triggerMgr->ApplyGruntAreaEffect(
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                g_buteMgr.GetInt("Spellz", "HealthRadius", 8),
                GRUNT_AREA_EFFECT_HEAL,
                -1
            );
        }
        case SPELL_RESURRECTION: {
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                8,
                true
            );
            return m_triggerMgr->ResurrectGruntsInArea(
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                g_buteMgr.GetInt("Spellz", "RessurectionRadius", 8)
            );
        }
        case SPELL_RANDOM_TOYZ: {
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                7,
                true
            );
            return m_triggerMgr->ApplyGruntAreaEffect(
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                g_buteMgr.GetInt("Spellz", "ToyzRadius", 8),
                GRUNT_AREA_EFFECT_GIVE_TOY,
                -1
            );
        }
        case SPELL_TELEPORT: {
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                3,
                true
            );
            return m_triggerMgr->ApplyGruntAreaEffect(
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                g_buteMgr.GetInt("Spellz", "TeleportRadius", 8),
                GRUNT_AREA_EFFECT_TELEPORT,
                -1
            );
        }
        case SPELL_ROLLING_BALLZ: {
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                m_lastTilePx.m_x,
                m_lastTilePx.m_y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                1,
                true
            );

            CSprite* northBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x,
                m_lastTilePx.m_y - TILE_SIZE_PX,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            northBall->SetImageSetByName("LEVEL_ROLLINGBALL_NORTH");
            CLogic* northBallLogic = northBall->GetLogicRecord();
            northBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            northBall->SetSmarts(0);
            northBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );

            CSprite* eastBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x + TILE_SIZE_PX,
                m_lastTilePx.m_y,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            eastBall->SetImageSetByName("LEVEL_ROLLINGBALL_EAST");
            CLogic* eastBallLogic = eastBall->GetLogicRecord();
            eastBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            eastBall->SetSmarts(0);
            eastBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );

            CSprite* southBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x,
                m_lastTilePx.m_y + TILE_SIZE_PX,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            southBall->SetImageSetByName("LEVEL_ROLLINGBALL_SOUTH");
            CLogic* southBallLogic = southBall->GetLogicRecord();
            southBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            southBall->SetSmarts(0);
            southBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );

            CSprite* westBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x - TILE_SIZE_PX,
                m_lastTilePx.m_y,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            westBall->SetImageSetByName("LEVEL_ROLLINGBALL_WEST");
            CLogic* westBallLogic = westBall->GetLogicRecord();
            westBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            westBall->SetSmarts(0);
            westBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );
            return true;
        }
        default:
            return false;
    }
}

RVA(0x00057800, 0x64)
void CGrunt::SetColor(i32 colorIndex) {
    if (IDX(m_colorIndex) == colorIndex) {
        return;
    }
    m_colorIndex = static_cast<PickupType>(colorIndex);
    if (colorIndex < 0 || colorIndex >= IDX(PICKUP_TIMEBOMB)) {
        m_colorIndex = PICKUP_NONE;
    }
    CShadeTable* sel = g_gameReg->GruntPalettes()->GetShadeTable(
        IDX(m_colorIndex),
        m_activePickupType >= PICKUP_TOYZ_FIRST
    );
    CSprite* h = m_object;
    h->SetDrawFill(SHADE_PAL_16, sel);
}

RVA(0x00057890, 0x19c)
b32 CGrunt::LoseItem() {
    FinishActiveAction();
    PickupType toolType = m_activePickupType;
    if (toolType != PICKUP_TOOB && toolType != PICKUP_WINGZ && toolType != PICKUP_SPRING) {
        return false;
    }

    CSprite* lossAnimation = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_ACTOR,
        "SingleAnimation",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    lossAnimation->SetImageSetByName("GRUNTZ_" + m_animSetName + "_LOSEITEM");
    lossAnimation->SetAnimationByName("GRUNTZ_" + m_animSetName + "_LOSEITEM", 0);

    PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_LOSEITEM);

    GiveItem(PICKUP_NONE, true, IDX(SPELL_RANDOM), true);
    m_busy = false;
    return true;
}

RVA(0x00057aa0, 0x9b)
b32 CGrunt::DropTool() {
    PickupType toolType = m_activePickupType;
    if (toolType <= PICKUP_NONE || toolType >= PICKUP_TOYZ_FIRST) {
        return false;
    }
    CSprite* sprite = m_object;
    i32 screenX = sprite->m_screenX;
    i32 screenY = sprite->m_screenY;
    i32 centerX = (screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 centerY = (screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 tileX = centerX >> TILE_SHIFT_PX;
    i32 tileY = centerY >> TILE_SHIFT_PX;
    i32 cellFlags = g_gameReg->GetMapMgr()->CellFlagsAt(tileX, tileY);
    if ((cellFlags & BRICKZ_BLOCKED_MASK) || (cellFlags & IDX(CELL_FLAG_SPECIAL))) {
        return false;
    }
    m_triggerMgr->SpawnPickup(toolType, centerX, centerY, 0, 1, 0);
    return true;
}

RVA(0x00057b70, 0x77)
void CGrunt::EnsureVehicleLoopSound(const char* key) {
    CDirectSoundBuffer*& sound = m_vehicleLoopSound;
    if (sound != NULL) {
        return;
    }
    if (g_gameReg->IsSoundEnabled() == false) {
        return;
    }
    CWap* world = g_gameReg->World();
    CSound* cue = world->SoundRegistry()->FindCue(key);
    if (cue == NULL) {
        return;
    }
    if (cue->GetSound() == NULL) {
        return;
    }
    sound = static_cast<CDirectSoundBuffer*>(cue->GetSound()->AcquireInstance());
    if (sound == NULL) {
        return;
    }
    sound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
}

RVA(0x00057c10, 0x1e)
void CGrunt::StopVehicleLoopSound() {
    CDirectSoundBuffer* sound = m_vehicleLoopSound;
    if (sound) {
        sound->Stop();
        m_vehicleLoopSound = NULL;
    }
}

RVA(0x00057c40, 0x71)
void CGrunt::EnsurePowerupLoopSound(const char* key) {
    CDirectSoundBuffer*& sound = m_powerupLoopSound;
    if (sound != NULL) {
        return;
    }
    CSound* cue = g_gameReg->World()->SoundRegistry()->FindCue(key);
    if (cue == NULL) {
        return;
    }
    if (cue->GetSound() == NULL) {
        return;
    }
    sound = static_cast<CDirectSoundBuffer*>(cue->GetSound()->AcquireInstance());
    if (sound == NULL) {
        return;
    }
    sound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
}

RVA(0x00057ce0, 0x1e)
void CGrunt::StopPowerupLoopSound() {
    CDirectSoundBuffer* sound = m_powerupLoopSound;
    if (sound) {
        sound->Stop();
        m_powerupLoopSound = NULL;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00057d10, 0x4e)
void CGrunt::RestartLoopingSounds() {
    if (g_gameReg->IsSoundEnabled() == false) {
        return;
    }
    CDirectSoundBuffer* vehicleSound = m_vehicleLoopSound;
    if (vehicleSound != NULL) {
        vehicleSound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
    }
    CDirectSoundBuffer* powerupSound = m_powerupLoopSound;
    if (powerupSound != NULL) {
        powerupSound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
    }
}

RVA(0x00057d80, 0x11)
void CGrunt::DestroyAnims() {
    STOP_GRUNT_LOOP_SOUNDS;
}

RVA(0x00057db0, 0x8f8)
b32 CGrunt::PathScan() {
    CMapMgr* grid = g_gameReg->GetMapMgr();

    CPtrList* coordz = GetCoordList();
    if (CoordsEmpty()) {
        return true;
    }

    POSITION node = coordz->GetHeadPosition();

    Coord start = ScreenTile(this);

    {
        CRect rs(start.m_x - 2, start.m_y - 2, start.m_x + 2, start.m_y + 2);
        grid->Clip(&rs);
    }

    Coord target = *GetTailCoord();
    i32 hits = 0;

    while (node != NULL) {
        Coord* co = static_cast<Coord*>(coordz->GetNext(node));
        if (co != NULL) {

            if ((grid->CellFlagsAtUnchecked(co->m_x, co->m_y) & BRICKZ_CELL_OCCUPIED) == 0
                || *co == target) {

                CPtrList s(10);
                i32 res = grid->FindPathWithEndpointOverrides(
                    start.m_x,
                    start.m_y,
                    co->m_x,
                    co->m_y,
                    &s,
                    1,
                    m_arrivalFlags | BRICKZ_CELL_OCCUPIED,
                    m_passableMask
                );
                if (res != 0) {
                    if (!s.IsEmpty()) {

                        while (node != NULL) {
                            Coord* src = static_cast<Coord*>(coordz->GetNext(node));
                            s.AddTail(g_coordPool.PopCopy(*src));
                        }

                        this->RecycleCoords();

                        POSITION p = s.GetHeadPosition();
                        while (p != NULL) {
                            Coord* d = static_cast<Coord*>(s.GetNext(p));
                            if (d != NULL) {
                                if (*d != start) {
                                    coordz->AddTail(d);
                                }
                            }
                        }
                        RECYCLE_HEAD_COORD(s)
                        s.RemoveAll();
                        grid->Clip(NULL);
                        return true;
                    }
                } else {
                    hits++;
                }
            }
        }

        if (hits == GRUNT_COMBAT_FULL_SCAN_HITS) {
            grid->Clip(NULL);
            break;
        }
    }

    grid->Clip(NULL);

    CRect nb(target.m_x - 4, target.m_y - 4, target.m_x + 4, target.m_y + 4);
    if (::PtInRect(&nb, start.m_x, start.m_y)) {

        grid->Clip(&nb);

        for (i32 dy = -1; dy < 2; dy++) {
            for (i32 dx = -1; dx < 2; dx++) {
                if (dy == 0 && dx == 0) {
                    continue;
                }
                i32 rr = target.m_y + dy;
                i32 cc = target.m_x + dx;

                i32 cf = grid->CellFlagsAt(cc, rr);
                if (!CanEnterCell(
                        cf,
                        m_arrivalFlags
                            | (BRICKZ_CELL_OCCUPIED | IDX(CELL_FLAG_OBJECT | CELL_FLAG_SPECIAL)),
                        m_passableMask
                    )) {
                    continue;
                }
                CPtrList s(10);
                i32 res = grid->FindPathWithEndpointOverrides(
                    start.m_x,
                    start.m_y,
                    cc,
                    rr,
                    &s,
                    0,
                    m_arrivalFlags
                        | (BRICKZ_CELL_OCCUPIED | IDX(CELL_FLAG_OBJECT | CELL_FLAG_SPECIAL)),
                    m_passableMask
                );
                if (res != 0) {

                    if (!s.IsEmpty()) {
                        RECYCLE_HEAD_COORD(s)
                        if (!s.IsEmpty()) {

                            this->RecycleCoords();

                            POSITION p = s.GetHeadPosition();
                            while (p != NULL) {
                                coordz->AddTail(s.GetNext(p));
                            }
                            s.RemoveAll();

                            if (grid->FindPathWithEndpointOverrides(
                                    cc,
                                    rr,
                                    target.m_x,
                                    target.m_y,
                                    &s,
                                    1,
                                    m_arrivalFlags,
                                    m_passableMask
                                )
                                != 0) {
                                if (!s.IsEmpty()) {
                                    RECYCLE_HEAD_COORD(s)
                                    if (!s.IsEmpty()) {
                                        POSITION q = s.GetHeadPosition();
                                        while (q != NULL) {
                                            coordz->AddTail(s.GetNext(q));
                                        }
                                        s.RemoveAll();
                                    }
                                }
                            }
                            grid->Clip(NULL);
                            return true;
                        }
                    }
                    grid->Clip(NULL);
                    return false;
                }
            }
        }
    }
    grid->Clip(NULL);
    return false;
}

RVA(0x000588f0, 0x1ea)
void CGrunt::PlaySelectionVoice(b32 isOwnedByLocalPlayer) {
    m_selectionClickResetTimer.Start(4000);
    i32 clickCount = ++m_selectionClickCount;

    if (isOwnedByLocalPlayer == false) {
        if (m_powerupType == GRUNT_GHOST) {
            return;
        }
        if (clickCount < 5) {
            PLAY_VOICE_IN_VIEW(VOICE_ENEMYSELECT);
            return;
        }
        PLAY_VOICE_IN_VIEW(VOICE_ENEMYSELECT2);
        m_selectionClickCount = 0;
        return;
    }

    if (clickCount < 5) {
        PLAY_VOICE_IN_VIEW(VOICE_ACKNOWLEDGE_SELECTGRUNT1);
        return;
    }
    if (clickCount < 10) {
        PLAY_VOICE_IN_VIEW(VOICE_ACKNOWLEDGE_SELECTGRUNT2);
        return;
    }
    m_selectionClickCount = 0;
    PLAY_VOICE_IN_VIEW(VOICE_ACKNOWLEDGE_SELECTGRUNT3);
}

RVA(0x00058b60, 0x2d)
void CSprite::SetAni(CAni* animation, i32 advanceImmediately){
    SET_ANIMATION_AND_MAYBE_ADVANCE(this, animation, advanceImmediately)
}

RVA(0x00058bc0, 0xa1)
i32 CMotionMgr::Init(
    double posX,
    double posY,
    double posZ,
    double velX,
    double velY,
    double velZ,
    double accelX,
    double accelY,
    double accelZ,
    double clock,
    double dt
) {
    m_position.Init(posX, posY, posZ);
    m_velocity.Init(velX, velY, velZ);
    m_acceleration.Init(accelX, accelY, accelZ);
    m_time = clock;
    m_deltaTime = dt;
    return 1;
}

RVA(0x00058ca0, 0x19)
void CMotionMgr::SetMaxStep(double maxStep) {
    m_maxStep.Init(maxStep, maxStep, maxStep);
}

RVA(0x00058cd0, 0x195)
CUserLogic::CUserLogic(CDynamic* obj) {
    USERLOGIC_ATTACH_TO_OBJECT(obj);
}
