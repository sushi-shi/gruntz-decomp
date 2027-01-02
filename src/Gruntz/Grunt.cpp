#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Grunt.h>

#include <ButeMgr/ButeMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActId.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/BlockedMaskPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntConfigMacros.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirectionInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntIndicatorLogic.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/HazardConstants.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/RockNeighborMask.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialImageRefMacros.h>
#include <Gruntz/SerialRecordMacros.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/UserLogicInline.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WapSerializationInline.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Logic/UserLogic.h>
#include <Motion/MovingLogicSerial.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap/AniMgr.h>
#include <Wap/Dynamic.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wap32/Wap32.h>
#include <Wwd/Ani.h>
#include <Wwd/AniAdvance.h>
#include <Wwd/AniAdvanceCursor.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/LogicState.h>
#include <Wwd/MoveMode.h>
#include <Wwd/RenderStateInline.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdObjectType.h>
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
CGrunt::CGrunt(CDynamic* owner) : CMovingLogic(owner), CWapX(owner) {
    m_facing = S;
    m_startingItemId = m_object->m_powerup;
    m_recordedFrameTick = g_frameTicks;
    m_object->SetMoveMode(MOVE_GROUNDED);
    m_unusedSound2 = 0;
    m_unusedSound1 = 0;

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
    m_wwdObject->m_bumpTypeMask |= WWD_OBJECT_TYPE_GENERIC | WWD_OBJECT_TYPE_PLAYER
                                   | WWD_OBJECT_TYPE_ENEMY | WWD_OBJECT_TYPE_POWERUP
                                   | WWD_OBJECT_TYPE_SHOT | WWD_OBJECT_TYPE_PSHOT
                                   | WWD_OBJECT_TYPE_USER_1;
    m_wwdObject->m_attackTypeMask = WWD_OBJECT_TYPE_GENERIC;
    m_playerIndex = IDX(PLAYER_SLOT_NONE);
    m_unitIndex = TM_UNIT_NONE;
    m_attackTarget.x = IDX(PLAYER_SLOT_NONE);
    m_attackTarget.y = TM_UNIT_NONE;
    m_warpstoneAnchorIndex = 0;
    m_activePickupType = PICKUP_NONE;
    m_carriedToyType = PICKUP_NONE;
    m_brickPickupType = PICKUP_NONE;
    m_powerupType = PICKUP_NONE;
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
    m_unusedStep = 0;
    m_attackWindupActive = false;
    m_attackQueued = false;
    m_actionTargetsGrunt = false;
    m_toobWaterMode = false;
    m_wingzEnabled = false;
    m_vehicleLoopSound = NULL;
    m_powerupLoopSound = NULL;
    m_toolAA = CRect(-1, -1, 1, 1);
    m_toolAAHole = CRect(0, 0, 0, 0);
    m_toyAA = CRect(0, 0, 0, 0);
    m_toyAAHole = CRect(0, 0, 0, 0);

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
    m_battlezTask = BZTASK_DEFEND;
    m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
    m_enemyDetectVoicePending = true;
}

RVA(0x00048360, 0x7e)
void CGrunt::Term() {
    DeletePathList();

    while (HeadOrder() != NULL) {
        DeleteHeadOrder();
    }
}

RVA(0x00048400, 0x47)
void CGrunt::SetAttributes() {
    m_unusedAttribute1 = 0;
    m_unusedAttribute2 = 0;

    m_timePerTile =
        g_ButeMgr.GetDword(static_cast<const char*>(m_animSetName), "TimePerTile", 1000);

    if (m_powerupType == PICKUP_SUPERSPEED) {
        m_timePerTile >>= 1;
    }
}

RVA(0x00048470, 0x131b)
void CGrunt::SetImages(b32 toyMode, b32 mobileToy) {
    if (toyMode == false) {
        m_directionInfo[0].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_WALK";
        m_directionInfo[1].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH_WALK";
        m_directionInfo[2].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_WALK";
        m_directionInfo[3].WalkName() = "GRUNTZ_" + m_animSetName + "_WEST_WALK";
        m_directionInfo[4].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH_WALK";
        m_directionInfo[5].WalkName() = "GRUNTZ_" + m_animSetName + "_EAST_WALK";
        m_directionInfo[6].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_WALK";
        m_directionInfo[7].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTH_WALK";
        m_directionInfo[8].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_WALK";
        m_directionInfo[0].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_STRUCK";
        m_directionInfo[1].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTH_STRUCK";
        m_directionInfo[2].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_STRUCK";
        m_directionInfo[3].StruckName() = "GRUNTZ_" + m_animSetName + "_WEST_STRUCK";
        m_directionInfo[4].StruckName() = "GRUNTZ_" + m_animSetName + "_NORTH_STRUCK";
        m_directionInfo[5].StruckName() = "GRUNTZ_" + m_animSetName + "_EAST_STRUCK";
        m_directionInfo[6].StruckName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_STRUCK";
        m_directionInfo[7].StruckName() = "GRUNTZ_" + m_animSetName + "_SOUTH_STRUCK";
        m_directionInfo[8].StruckName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_STRUCK";
        m_directionInfo[0].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_ATTACK";
        m_directionInfo[1].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTH_ATTACK";
        m_directionInfo[2].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_ATTACK";
        m_directionInfo[3].AttackName() = "GRUNTZ_" + m_animSetName + "_WEST_ATTACK";
        m_directionInfo[4].AttackName() = "GRUNTZ_" + m_animSetName + "_NORTH_ATTACK";
        m_directionInfo[5].AttackName() = "GRUNTZ_" + m_animSetName + "_EAST_ATTACK";
        m_directionInfo[6].AttackName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_ATTACK";
        m_directionInfo[7].AttackName() = "GRUNTZ_" + m_animSetName + "_SOUTH_ATTACK";
        m_directionInfo[8].AttackName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_ATTACK";
        m_directionInfo[0].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_IDLE";
        m_directionInfo[1].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTH_IDLE";
        m_directionInfo[2].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_IDLE";
        m_directionInfo[3].IdleName() = "GRUNTZ_" + m_animSetName + "_WEST_IDLE";
        m_directionInfo[4].IdleName() = "GRUNTZ_" + m_animSetName + "_NORTH_IDLE";
        m_directionInfo[5].IdleName() = "GRUNTZ_" + m_animSetName + "_EAST_IDLE";
        m_directionInfo[6].IdleName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_IDLE";
        m_directionInfo[7].IdleName() = "GRUNTZ_" + m_animSetName + "_SOUTH_IDLE";
        m_directionInfo[8].IdleName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_IDLE";
        m_directionInfo[0].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST_ITEM";
        m_directionInfo[1].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTH_ITEM";
        m_directionInfo[2].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST_ITEM";
        m_directionInfo[3].ItemName() = "GRUNTZ_" + m_animSetName + "_WEST_ITEM";
        m_directionInfo[4].ItemName() = "GRUNTZ_" + m_animSetName + "_NORTH_ITEM";
        m_directionInfo[5].ItemName() = "GRUNTZ_" + m_animSetName + "_EAST_ITEM";
        m_directionInfo[6].ItemName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST_ITEM";
        m_directionInfo[7].ItemName() = "GRUNTZ_" + m_animSetName + "_SOUTH_ITEM";
        m_directionInfo[8].ItemName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST_ITEM";
        m_deathFrameSetName = "GRUNTZ_" + m_animSetName + "_DEATH";
    } else if (mobileToy != false) {
        m_directionInfo[0].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHWEST";
        m_directionInfo[1].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH";
        m_directionInfo[2].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTHEAST";
        m_directionInfo[3].WalkName() = "GRUNTZ_" + m_animSetName + "_WEST";
        m_directionInfo[4].WalkName() = "GRUNTZ_" + m_animSetName + "_NORTH";
        m_directionInfo[5].WalkName() = "GRUNTZ_" + m_animSetName + "_EAST";
        m_directionInfo[6].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHWEST";
        m_directionInfo[7].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTH";
        m_directionInfo[8].WalkName() = "GRUNTZ_" + m_animSetName + "_SOUTHEAST";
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

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0004a780, 0x1ec)
CDirection* CGrunt::GetDirectionTo(CGrunt* other, bool preferDiagonal) {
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
        preferDiagonal = static_cast<i32>(m_motion.m_position.m_x) == m_previousScreenX
                         && static_cast<i32>(m_motion.m_position.m_y) == m_previousScreenY;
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
    CGrunt* target = m_gruntMgr->GetClosestGrunt(m_object->m_screenX, m_object->m_screenY);
    if (target == NULL) {
        return false;
    }
    RECT r;
    CopyRect(&r, &target->m_wwdObject->m_hitRect);
    CDynamic* targetObject = target->GetSpriteObject();
    OffsetRect(&r, targetObject->m_screenX, targetObject->m_screenY);

    POINT a, b;

    SET_POINT_COMPONENTS(b, m_object->m_screenX, m_object->m_screenY - 1000);
    SET_POINT_COMPONENTS(a, m_object->m_screenX, m_object->m_screenY + 1000);
    if (SegmentCrossesRect(&r, &b, &a)) {
        return true;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 1000, m_object->m_screenY);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 1000, m_object->m_screenY);
    if (SegmentCrossesRect(&r, &b, &a)) {
        return true;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 1000, m_object->m_screenY - 1000);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 1000, m_object->m_screenY + 1000);
    if (SegmentCrossesRect(&r, &b, &a)) {
        return true;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 1000, m_object->m_screenY + 1000);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 1000, m_object->m_screenY - 1000);
    return SegmentCrossesRect(&r, &b, &a) != false;
}

RVA(0x0004ac10, 0x402)
void CGrunt::SetDirection(i32 unused, CDirection facing) {
    if (m_facing == facing) {
        return;
    }
    if (IsAnimationAct("F")) {
        return;
    }

    if (IsNotAnimationAct("D")) {
        if (IsAnimationAct("A") || IsAnimationAct("K")) {
            SetAni(AT(m_poseIdle, GRUNT_IDLE1), false);
            DECLARE_FIRST_ANIMATION_FRAME(frame, animation, record)
            SetImageFrameByName(DirectionInfo(facing)->IdleName().GetBuffer(0), frame);
        } else if (IsAnimationAct("E")) {
            SetAni(m_poseAttackIdle, false);
            DECLARE_FIRST_ANIMATION_FRAME(frame, animation, record)
            // Retail bug: the picture is taken for the old direction, since m_facing is set only
            // below. A grunt that turns in its attack stance keeps looking the old way; the other
            // arms use DirectionInfo(facing).
            SetImageFrameByName(FacingInfo()->AttackName().GetBuffer(0), frame);
        } else if (IsAnimationAct("I") || IsAnimationAct("M")) {
            m_facing = facing;
            SetAni(AT(m_poseIdle, GRUNT_IDLE2), false);
            SetIdle(true, false, false);
            return;
        } else {
            SetAni(m_poseWalk, false);
            m_wwdObject->SetImageSetByName(DirectionInfo(facing)->WalkName().GetBuffer(0));
        }
    } else {
        SetAni(m_poseWalk, false);
        m_wwdObject->SetImageSetByName(DirectionInfo(facing)->WalkName().GetBuffer(0));
    }
    m_facing = facing;
}

RVA(0x0004b130, 0xc8)
b32 CGrunt::Select() {
    if (m_selected != false) {
        return true;
    }

    if (m_guarding != false && g_pGruntzMgr->GetGameMode() == GAMEMODE_MULTIPLAYER) {
        m_gruntMgr->ClearPlayerDefender(m_playerIndex, m_unitIndex);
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
    return SetFinalDestination(
        CPoint((col << TILE_SHIFT_PX) + TILE_HALF_PX, (row << TILE_SHIFT_PX) + TILE_HALF_PX),
        arrivalAction,
        blockedMask,
        clearEndpointFlags,
        extraPassableMask
    );
}

// @early-stop
// One address takes its row as the index where retail takes it as the base: the numbers
// of its two temporaries have to be 51 to 82 higher, so some forty names are missing in
// front of it. Two reloads behind it stand in the other order.
RVA(0x0004b370, 0xb30)
b32 CGrunt::SetFinalDestination(
    POINT targetPx,
    i32 arrivalAction,
    i32 blockedMask,
    b32 clearEndpointFlags,
    i32 extraPassableMask
) {
    m_pendingTrigger = false;
    if (GetAnimationActName() != "D" || targetPx.x != m_destinationPx.x
        || targetPx.y != m_destinationPx.y) {
        DeletePathList();

        CPoint start = ScreenTile(TilePx());
        CPoint goal(targetPx.x, targetPx.y);
        ScreenTile(&goal);
        if (blockedMask == BLOCKED_MASK_OWN) {
            blockedMask = m_blockedMask;
        }
        m_arrivalTargetPx.x = targetPx.x;
        m_arrivalTargetPx.y = targetPx.y;
        i32 passableMask = extraPassableMask | m_passableMask;
        b32 startWalking;
        i32 stepCount;
        if (g_pGruntzMgr->GetMapMgr()->FindPathWithEndpointOverrides(
                start.x,
                start.y,
                goal.x,
                goal.y,
                GetCoordList(),
                clearEndpointFlags,
                blockedMask,
                passableMask
            )
            != false) {
            if (!CoordsEmpty()) {
                RecycleHeadCoord();
            }
        walk:
            startWalking = true;
            stepCount = CoordCount();
            if (stepCount != 0) {
                CPoint* step = GetHeadCoord();
                i32 stepFlags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(step->x, step->y);
                i32 startFlags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(start.x, start.y);
                if (!(startFlags & IDX(CELL_FLAG_ARROW))
                    && ((stepFlags & IDX(CELL_FLAG_OCCUPIED))
                        || !IsCellPassable(stepFlags, blockedMask, passableMask))) {
                    if (stepCount == 1 && m_betweenTiles == false) {
                        StopGrunt(true, true);
                        if (IsGruntAtSavedScreenPos(this)) {
                            FaceTowardTile(goal.x, goal.y);
                        }
                        return false;
                    }
                    if (m_aiType != AI_BATTLEZ_PATH) {
                        CPtrList detour(10);
                        if (g_pGruntzMgr->GetMapMgr()->FindPathWithEndpointOverrides(
                                start.x,
                                start.y,
                                goal.x,
                                goal.y,
                                &detour,
                                clearEndpointFlags,
                                blockedMask | IDX(CELL_FLAG_OCCUPIED),
                                passableMask
                            ) != false
                            && !detour.IsEmpty()) {
                            if (detour.GetCount() <= stepCount + 3) {
                                g_coordPool.Push(detour.RemoveHead());
                                DeletePathList();
                                AppendCoords(detour);
                            } else {
                                RecycleCoordList(detour);
                            }
                            detour.RemoveAll();
                        }
                    } else {
                        startWalking = false;
                    }
                }
            }
            m_destinationPx.x = targetPx.x;
            m_destinationPx.y = targetPx.y;
            if (startWalking != false) {
                SetMoving();
            }
        } else {
            b32 rerouted = false;
            CGruntzMapMgr* map = g_pGruntzMgr->GetMapMgr();
            if (map->CellTypeAt(goal.x, goal.y) == TILEKIND_GIANT_ROCK) {
                RockNeighborMask rocks =
                    (map->CellTypeAt(goal.x, goal.y + 1) == TILEKIND_GIANT_ROCK) ? ROCKADJ_BELOW
                                                                                 : ROCKADJ_NONE;
                rocks |= (map->CellTypeAt(goal.x, goal.y - 1) == TILEKIND_GIANT_ROCK)
                             ? ROCKADJ_ABOVE
                             : ROCKADJ_NONE;
                rocks |= (map->CellTypeAt(goal.x + 1, goal.y) == TILEKIND_GIANT_ROCK)
                             ? ROCKADJ_RIGHT
                             : ROCKADJ_NONE;
                rocks |= (map->CellTypeAt(goal.x - 1, goal.y) == TILEKIND_GIANT_ROCK)
                             ? ROCKADJ_LEFT
                             : ROCKADJ_NONE;
                switch (rocks) {
                    case ROCKADJ_RIGHT | ROCKADJ_BELOW:
                        goal.x++;
                        goal.y++;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_BELOW:
                        goal.x--;
                    case ROCKADJ_LEFT | ROCKADJ_RIGHT | ROCKADJ_BELOW:
                        goal.y++;
                        break;
                    case ROCKADJ_RIGHT | ROCKADJ_ABOVE | ROCKADJ_BELOW:
                        goal.x++;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_ABOVE | ROCKADJ_BELOW:
                        goal.x--;
                        break;
                    case ROCKADJ_RIGHT | ROCKADJ_ABOVE:
                        goal.x++;
                        goal.y--;
                        break;
                    case ROCKADJ_LEFT | ROCKADJ_ABOVE:
                        goal.x--;
                    case ROCKADJ_LEFT | ROCKADJ_RIGHT | ROCKADJ_ABOVE:
                        goal.y--;
                        break;
                    default:
                        break;
                }

                i32 savedFlags[3][3];
                i32 x, y;
                for (y = goal.y - 1; y < goal.y + 2; y++) {
                    for (x = goal.x - 1; x < goal.x + 2; x++) {
                        savedFlags[x - goal.x + 1][y - goal.y + 1] =
                            map->CellFlagsAtUnchecked(x, y);
                        map->CellFlagsAtUnchecked(x, y) = 0;
                    }
                }
                if (g_pGruntzMgr->GetMapMgr()->FindPathWithEndpointOverrides(
                        start.x,
                        start.y,
                        goal.x,
                        goal.y,
                        GetCoordList(),
                        clearEndpointFlags,
                        blockedMask,
                        passableMask
                    ) != false
                    && !CoordsEmpty()) {
                    RecycleHeadCoord();
                    if (!CoordsEmpty()) {
                        g_coordPool.Push(RemoveTailCoord());
                        if (!CoordsEmpty()) {
                            rerouted = true;
                            CPoint* tail = GetTailCoord();
                            targetPx.x = tail->x * TILE_SIZE_PX + TILE_HALF_PX;
                            targetPx.y = tail->y * TILE_SIZE_PX + TILE_HALF_PX;
                        }
                    }
                }
                for (y = goal.y - 1; y < goal.y + 2; y++) {
                    for (x = goal.x - 1; x < goal.x + 2; x++) {
                        map->CellFlagsAtUnchecked(x, y) =
                            savedFlags[x - goal.x + 1][y - goal.y + 1];
                    }
                }
                if (rerouted != false && CoordCount() == 1
                    && arrivalAction == ARRIVAL_ACTION_USE_TOOL
                    && m_activePickupType == PICKUP_GAUNTLETZ) {
                    m_gruntMgr->UseTool(m_playerIndex, m_unitIndex, targetPx.x, targetPx.y);
                    StopGrunt(true, true);
                    return true;
                }
                m_arrivalTargetPx.x = targetPx.x;
                m_arrivalTargetPx.y = targetPx.y;
            }

            if (rerouted == false) {
                if (m_aiType == AI_NONE) {
                    if (start == goal) {
                        StopGrunt(true, true);
                        if (m_betweenTiles) {
                            m_arrivalAction = arrivalAction;
                            if (arrivalAction != ARRIVAL_ACTION_NONE) {
                                return true;
                            }
                        }
                        return false;
                    }
                    b32 blocked = false;
                    i32 deltaX = goal.x - start.x;
                    i32 deltaY = goal.y - start.y;
                    if (abs(deltaX) > abs(deltaY)) {
                        i32 slope = (deltaY << 16) / abs(deltaX);
                        i32 position = start.y << 16;
                        if (deltaX > 0) {
                            for (i32 tileX = start.x; blocked == false; tileX++) {
                                i32 tileY = position >> 16;
                                i32 cellFlags =
                                    g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY);
                                if ((cellFlags & blockedMask) != 0
                                    && (cellFlags & m_passableMask) == 0) {
                                    blocked = true;
                                } else {
                                    goal.x = tileX;
                                    goal.y = tileY;
                                }
                                position += slope;
                            }
                        } else {
                            for (i32 tileX = start.x; blocked == false; tileX--) {
                                i32 tileY = position >> 16;
                                i32 cellFlags =
                                    g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY);
                                if ((cellFlags & blockedMask) != 0
                                    && (cellFlags & m_passableMask) == 0) {
                                    blocked = true;
                                } else {
                                    goal.x = tileX;
                                    goal.y = tileY;
                                }
                                position += slope;
                            }
                        }
                    } else {
                        i32 slope = (deltaX << 16) / abs(deltaY);
                        i32 position = start.x << 16;
                        if (deltaY > 0) {
                            for (i32 tileY = start.y; blocked == false; tileY++) {
                                i32 tileX = position >> 16;
                                i32 cellFlags =
                                    g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY);
                                if ((cellFlags & blockedMask) != 0
                                    && (cellFlags & m_passableMask) == 0) {
                                    blocked = true;
                                } else {
                                    goal.y = tileY;
                                    goal.x = tileX;
                                }
                                position += slope;
                            }
                        } else {
                            for (i32 tileY = start.y; blocked == false; tileY--) {
                                i32 tileX = position >> 16;
                                i32 cellFlags =
                                    g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY);
                                if ((cellFlags & blockedMask) != 0
                                    && (cellFlags & m_passableMask) == 0) {
                                    blocked = true;
                                } else {
                                    goal.y = tileY;
                                    goal.x = tileX;
                                }
                                position += slope;
                            }
                        }
                    }
                    if (start == goal) {
                        StopGrunt(true, true);
                        if (m_betweenTiles) {
                            m_arrivalAction = arrivalAction;
                            if (arrivalAction != ARRIVAL_ACTION_NONE) {
                                return true;
                            }
                        }
                        return false;
                    }
                    targetPx.x = goal.x * TILE_SIZE_PX + TILE_HALF_PX;
                    targetPx.y = goal.y * TILE_SIZE_PX + TILE_HALF_PX;
                    clearEndpointFlags = true;
                    if (g_pGruntzMgr->GetMapMgr()->FindPathWithEndpointOverrides(
                            start.x,
                            start.y,
                            goal.x,
                            goal.y,
                            GetCoordList(),
                            clearEndpointFlags,
                            blockedMask,
                            passableMask
                        )
                        != false) {
                        if (!CoordsEmpty()) {
                            RecycleHeadCoord();
                        }
                    } else {
                        StopGrunt(true, true);
                        if (IsGruntAtSavedScreenPos(this)) {
                            FaceTowardTile(goal.x, goal.y);
                        }
                        if (m_betweenTiles) {
                            m_arrivalAction = arrivalAction;
                            if (arrivalAction != ARRIVAL_ACTION_NONE) {
                                return true;
                            }
                        }
                        return false;
                    }
                } else {
                    StopGrunt(true, true);
                    return false;
                }
            }
            goto walk;
        }
    }
    m_arrivalAction = arrivalAction;
    return true;
}

// @early-stop
// The blocks and the exits stand as in retail. The row of the detour's first tile, the
// four coordinates of the spring's step and the flags are kept in other registers.
RVA(0x0004c170, 0xbe7)
b32 CGrunt::SetCurrentDestination() {
    CPoint destination = GetFinalDestination();
    if (m_tilePx != destination) {
        if (m_aiType == AI_BATTLEZ_PATH) {
            CCompConAI* ai = g_pGruntzMgr->GetPlayer(m_playerIndex).GetCompConAI();
            if (ai != NULL && ai->ValidateUnitPath(this) == false) {
                StopGrunt(true, true);
                return false;
            }
        }
        if (!CoordsEmpty()) {
            CPoint step;
            if (m_aiType != AI_BATTLEZ_PATH) {
                CPoint* head = RemoveHeadCoord();
                step = *head;
                g_coordPool.Push(head);
            } else {
                step = *GetHeadCoord();
            }

            CPoint current = ScreenTile(this);
            CDirection direction;
            direction = MovementDirection(current, step);
            CPoint target(
                (step.x << TILE_SHIFT_PX) + TILE_HALF_PX,
                (step.y << TILE_SHIFT_PX) + TILE_HALF_PX
            );
            i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
                target.x >> TILE_SHIFT_PX,
                target.y >> TILE_SHIFT_PX
            );

            b32 testCell = true;
            if (m_aiType == AI_OBJECTGUARD) {
                if ((m_defenderPx.x >> TILE_SHIFT_PX) == (target.x >> TILE_SHIFT_PX)
                    && (m_defenderPx.y >> TILE_SHIFT_PX) == (target.y >> TILE_SHIFT_PX)) {
                    testCell = false;
                }
            }
            if (testCell == false || (flags & IDX(CELL_FLAG_OCCUPIED))
                || !CAN_ENTER_CELL(flags, m_blockedMask, m_passableMask)) {
                if (m_busy == false
                    && !(
                        g_pGruntzMgr->GetMapMgr()
                            ->CellFlagsAt(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX)
                        & IDX(CELL_FLAG_ARROW)
                    )) {
                    if (m_aiType != AI_BATTLEZ_PATH) {
                        if (CoordsEmpty()) {
                            SetDirection(1000, direction);
                            StopGrunt(true, true);
                            return false;
                        }
                    } else {
                        SetDirection(1000, direction);
                        StopGrunt(true, true);
                        return false;
                    }
                    if (!IsCellPassable(flags, m_blockedMask, m_passableMask)) {
                        SetDirection(1000, direction);
                        StopGrunt(true, true);
                        return false;
                    }
                    if (flags & IDX(CELL_FLAG_OCCUPIED)) {
                        CPoint* blocked = g_coordPool.Pop();
                        *blocked = CPoint(target.x >> TILE_SHIFT_PX, target.y >> TILE_SHIFT_PX);
                        AddHeadCoord(blocked);
                        if (FindAltPath() == false) {
                            SetDirection(1000, direction);
                            StopGrunt(true, false);
                            return false;
                        }
                        if (!CoordsEmpty()) {
                            CPoint* head = GetHeadCoord();
                            target.x = (head->x << TILE_SHIFT_PX) + TILE_HALF_PX;
                            target.y = (head->y << TILE_SHIFT_PX) + TILE_HALF_PX;
                            current.x = m_object->m_screenX >> TILE_SHIFT_PX;
                            current.y = m_object->m_screenY >> TILE_SHIFT_PX;
                            direction = MovementDirection(current, *head);
                            if (g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(head->x, head->y)
                                & IDX(CELL_FLAG_OCCUPIED)) {
                                SetDirection(1000, direction);
                                StopGrunt(true, false);
                                return false;
                            }
                            g_coordPool.Push(RemoveHeadCoord());
                        } else {
                            SetDirection(1000, direction);
                            StopGrunt(true, true);
                            return false;
                        }
                    }
                } else if ((flags & IDX(CELL_FLAG_OCCUPIED)) && !(flags & IDX(CELL_FLAG_ARROW))) {
                    i32 occupant = g_pGruntzMgr->GetMapMgr()->OccupantAt(
                        target.x >> TILE_SHIFT_PX,
                        target.y >> TILE_SHIFT_PX
                    );
                    m_gruntMgr->RemoveGrunt(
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
                && ((flags & IDX(CELL_FLAG_SPIKEZ | CELL_FLAG_WATER_CROSSING))
                    || (flags & IDX(CELL_FLAG_DEATH)))) {
                if (target == GetFinalDestination()) {
                    if (flags & BLOCKED_MASK_TERRAIN) {
                        SetDirection(1000, direction);
                        StopGrunt(true, true);
                        return false;
                    }
                } else {
                    CPoint beyond(target.x * 2 - m_tilePx.x, target.y * 2 - m_tilePx.y);
                    if (!(g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
                              (beyond.x >> TILE_SHIFT_PX),
                              (beyond.y >> TILE_SHIFT_PX)
                          )
                          & (IDX(CELL_FLAG_OCCUPIED) | BLOCKED_MASK_TERRAIN))) {
                        if (!CoordsEmpty() && m_aiType != AI_BATTLEZ_PATH) {
                            CPoint* head = RemoveHeadCoord();
                            if (head->x == (beyond.x >> TILE_SHIFT_PX)
                                && head->y == (beyond.y >> TILE_SHIFT_PX)) {
                                g_coordPool.Push(head);
                            } else {
                                AddHeadCoord(head);
                            }
                        }
                        PlayGruntVoiceInView(GRUNT_VOICE_ITEM);
                        target = beyond;
                    } else {
                        SetDirection(1000, direction);
                        StopGrunt(true, true);
                        return false;
                    }
                }
                CPoint from = ScreenTile(TilePx());
                CPoint to(target.x >> TILE_SHIFT_PX, target.y >> TILE_SHIFT_PX);
                if (g_pGruntzMgr->GetMapMgr()
                        ->CanStepBetween(from.x, from.y, to.x, to.y, m_blockedMask, m_passableMask)
                    == false) {
                    SetDirection(1000, direction);
                    StopGrunt(true, true);
                    return false;
                }
            }

            m_unusedStep = 0;
            m_gruntMgr->StepOffTile(this, m_tilePx);
            m_coordRetryCount = 0;
            SetDirection(1000, direction);
            m_previousTilePx = m_tilePx;
            i32 oldX = m_tilePx.x >> TILE_SHIFT_PX;
            i32 oldY = m_tilePx.y >> TILE_SHIFT_PX;
            i32 newX = target.x >> TILE_SHIFT_PX;
            i32 newY = target.y >> TILE_SHIFT_PX;
            g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
            g_pGruntzMgr->GetMapMgr()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);
            m_tilePx = target;
            CalcSpeed(1.0);
            m_betweenTiles = true;
            if (usingToob) {
                if (flags & IDX(CELL_FLAG_WATER)) {
                    if (m_toobWaterMode == false) {
                        SetUsingItem(newX, newY);
                    }
                } else if (m_toobWaterMode != false) {
                    SetUsingItem(newX, newY);
                }
            } else if (usingWingz) {
                if ((flags
                     & IDX(
                         CELL_FLAG_DEATH | CELL_FLAG_WATER | CELL_FLAG_SPIKEZ | CELL_FLAG_WATER_EDGE
                     ))
                    && m_wingzEnabled == false) {
                    SetWingz(true);
                }
            } else if (usingSpring) {
                SetAni(m_poseWalk, false);
            }
        } else {
            StopGrunt(true, true);
            return false;
        }
    }
    return true;
}

RVA(0x0004d060, 0x98)
void CGrunt::StopGrunt(b32 clearArrivalState, b32 recycleRoute) {
    m_unusedStep = 0;
    m_destinationPx = m_tilePx;
    if (clearArrivalState) {
        m_arrivalAction = ARRIVAL_ACTION_NONE;
        m_actionTargetsGrunt = false;
    }
    if (recycleRoute && m_aiType != AI_BATTLEZ_PATH && !CoordsEmpty()) {
        DeletePathList();
    }
}

RVA(0x0004d130, 0xb5)
b32 CGrunt::ShowHealthSprite() {
    if (m_healthSprite || m_health <= 0) {
        return false;
    }

    m_healthSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 25,
        SORTKEY_GRUNT_SPRITE,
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

    m_toySprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 25,
        SORTKEY_GRUNT_SPRITE,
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

    m_staminaSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 32,
        SORTKEY_GRUNT_SPRITE,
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

    HideStaminaSprite();
    HideWingzTimeSprite();

    m_toyTimeSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 32,
        SORTKEY_GRUNT_SPRITE,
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

    HideToyTimeSprite();

    m_wingzTimeSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 38,
        SORTKEY_GRUNT_SPRITE,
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
    // Retail bug: a powerup taken while another one lasts gets no sign of its own, and the old
    // sign stays above the grunt. The old sprite should be removed first.
    if (m_powerupSprite) {
        return false;
    }

    m_powerupSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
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

    m_selectedSprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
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
    CGruntMgr* board,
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
            m_blockedMask = BLOCKED_MASK_ENEMY;
        } else {
            m_blockedMask = BLOCKED_MASK_BATTLEZ;
        }
    } else {
        m_blockedMask = BLOCKED_MASK_PLAYER;
        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
            m_blockedMask = BLOCKED_MASK_PLAYER_QUESTZ;
        }
    }
    m_arrivalTargetPx.x = COORD_NONE;
    m_arrivalTargetPx.y = COORD_NONE;
    m_defenderPx.x = COORD_NONE;
    m_defenderPx.y = COORD_NONE;
    m_powerupDuration = 0;
    m_enemyDetectVoicePending = true;
    m_selectionClickCount = 0;
    m_toyTileIndex = 0;
    m_pendingPickupType = PICKUP_INVALID;
    m_coordRetryCount = 0;
    m_scrollSpell = IDX(SPELL_RANDOM);
    m_wandSpellOverride = IDX(SPELL_RANDOM);
    m_activeSpell = IDX(SPELL_RANDOM);
    m_helpMessageId = 0;
    m_brickPickupType = PICKUP_BROWNBRICK;
    m_playerIndex = playerIndex;
    m_unitIndex = unitIndex;
    m_aiType = static_cast<EnemyAiType>(aiType);
    m_defenderQueuePosition = defenderQueuePosition;
    m_arrivalCell.x = COORD_NONE;
    m_arrivalCell.y = COORD_NONE;
    m_defenderPickupType = static_cast<PickupType>(defenderPickupType);
    m_defenderRadius = defenderRadiusMinusOne + 1;
    m_arrivalRerollTiming.Clear();
    m_holdTiming.Clear();
    m_colorIndex = static_cast<ColorTint>(colorIndex);
    m_gruntMgr = board;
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
    m_unregisteredFromBoard = false;
    m_killerPlayerIndex = IDX(PLAYER_SLOT_NONE);
    m_passableMask = 0;
    m_savedColorIndex = TINT_NONE;
    m_lowStaminaCued = false;
    m_battlezTargetPlayerIndex = IDX(PLAYER_SLOT_NONE);
    AcquireToy(carriedToyType);
    GiveItem(typeKind, true, IDX(SPELL_RANDOM), false);
    if (span != NULL) {
        SET_RECT_XY_EXTENTS(
            m_object->m_moveRect,
            (m_tilePx.x >> TILE_SHIFT_PX) - span->left,
            span->right + (m_tilePx.x >> TILE_SHIFT_PX),
            (m_tilePx.y >> TILE_SHIFT_PX) - span->top,
            span->bottom + (m_tilePx.y >> TILE_SHIFT_PX)
        );
    }
    RECT reach;
    CopyRect(&reach, &m_object->m_moveRect);
    if (reach.right - reach.left == 0 && reach.top - reach.bottom == 0) {
        m_hasExtent = false;
    } else {
        m_hasExtent = true;
    }
    if (IDX(m_colorIndex) < 0 || IDX(m_colorIndex) >= TINT_COUNT) {
        m_colorIndex = TINT_ORANGE;
    }
    CShadeTable* shade = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(m_colorIndex), false);
    if (shade == NULL) {
        shade = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
    }
    m_object->SetShadeOverride(SHADE_PAL_16, shade);
    if (entranceMode != GRUNT_ENTRANCE_NONE) {
        SetEnter(entranceMode);
    } else {

        g_pGruntzMgr->GetMapMgr()->AcquireCellOccupancy(
            m_tilePx.x >> TILE_SHIFT_PX,
            m_tilePx.y >> TILE_SHIFT_PX,
            m_playerIndex,
            m_unitIndex
        );
        m_busy = false;
        SetAttributes();
        SetImages(false, false);
        SetAnis(false, false);
        SetIdle(true, false, false);
        switch (aiType) {
            case AI_DEFENDER:
                m_defenderPx = m_tilePx;
                break;
            case AI_POSTGUARD:
                m_defenderPx = m_tilePx;
                break;
            case AI_OBJECTGUARD:
                if (defenderQueuePosition == 0 && defenderPickupType == 0) {
                    m_defenderPx = m_tilePx;
                    m_aiType = AI_POSTGUARD;
                } else {
                    CPoint defender(
                        (defenderQueuePosition << TILE_SHIFT_PX) + TILE_HALF_PX,
                        (defenderPickupType << TILE_SHIFT_PX) + TILE_HALF_PX
                    );
                    m_defenderPx = defender;
                    CPoint approach = defender;
                    approach.y -= TILE_SIZE_PX;
                    SetFinalDestination(approach, ARRIVAL_ACTION_NONE, BLOCKED_MASK_OWN, true, 0);
                }
                break;
            case AI_BOMBER:
                m_defenderPx = m_tilePx;
                break;
        }
    }
    return true;
}

RVA(0x0004dd50, 0x2400)
b32 CGrunt::GiveItem(i32 pickupType, b32 fresh, i32 scrollSpell, b32 defer) {
    if (pickupType == PICKUP_INVALID || m_powerupType == PICKUP_CONVERSION
        || m_powerupType == PICKUP_DEATHTOUCH) {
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
        if (m_powerupType == PICKUP_CONVERSION || m_powerupType == PICKUP_DEATHTOUCH) {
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
    b32 toyMode = false;
    b32 mobileToy = false;
    if (m_activePickupType < PICKUP_TOOLZ_END) {
        m_savedToolType = m_activePickupType;
    }
    switch (pickupType) {
        case PICKUP_NONE: {
            m_animSetName = "NORMALGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BOMB: {
            m_animSetName = "BOMBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BOOMERANG: {
            m_animSetName = "BOOMERANGGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BRICK: {
            m_animSetName = "BRICKGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_CLUB: {
            m_animSetName = "CLUBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GAUNTLETZ: {
            m_animSetName = "GAUNTLETZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GLOVEZ: {
            m_animSetName = "GLOVEZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GOOBER: {
            m_animSetName = "GOOBERGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            if (m_aiType == AI_BATTLEZ_PATH) {
                if (m_battlezTask != BZTASK_ADVANCE) {
                    DeletePathList();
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
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = IDX(CELL_FLAG_SPIKEZ);
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GUNHAT: {
            m_animSetName = "GUNHATGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_NERFGUN: {
            m_animSetName = "NERFGUNGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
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
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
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
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SHOVEL: {
            m_animSetName = "SHOVELGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SPRING: {
            m_animSetName = "SPRINGGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = IDX(CELL_FLAG_WATER_CROSSING);
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SPY: {
            m_animSetName = "SPYGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SWORD: {
            m_animSetName = "SWORDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_TIMEBOMB: {
            m_animSetName = "TIMEBOMBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_TOOB: {
            m_animSetName = "TOOBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            m_toobWaterMode = false;
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = IDX(CELL_FLAG_WATER);
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WAND: {
            m_animSetName = "WANDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WARPSTONE: {
            m_animSetName = "WARPSTONEGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            m_passableMask = 0;
            m_toolConfigured = false;
            break;
        }
        case PICKUP_WELDER: {
            m_animSetName = "WELDERGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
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
            m_toolAAHole = CRect(0, 0, 0, 0);
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            m_passableMask =
                IDX(CELL_FLAG_DEATH | CELL_FLAG_WATER | CELL_FLAG_SPIKEZ | CELL_FLAG_WATER_EDGE);
            m_wingzEnabled = false;
            m_wingzTime = 100;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BABYWALKER: {
            ResetToyMovement();
            m_animSetName = "BABYWALKERGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            mobileToy = true;
            break;
        }
        case PICKUP_BEACHBALL: {
            ResetToyMovement();
            m_animSetName = "BEACHBALLGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            break;
        }
        case PICKUP_BIGWHEEL: {
            ResetToyMovement();
            m_animSetName = "BIGWHEELGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            mobileToy = true;
            break;
        }
        case PICKUP_GOKART: {
            ResetToyMovement();
            m_animSetName = "GOKARTGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            mobileToy = true;
            break;
        }
        case PICKUP_JACKINTHEBOX: {
            ResetToyMovement();
            m_animSetName = "JACKINTHEBOXGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            break;
        }
        case PICKUP_JUMPROPE: {
            ResetToyMovement();
            m_animSetName = "JUMPROPEGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            break;
        }
        case PICKUP_POGOSTICK: {
            ResetToyMovement();
            m_animSetName = "POGOSTICKGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            mobileToy = true;
            break;
        }
        case PICKUP_SCROLL: {
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_activeSpell = scrollSpell;
            m_animSetName = "SCROLLGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            break;
        }
        case PICKUP_SQUEAKTOY: {
            ResetToyMovement();
            m_animSetName = "SQUEAKTOYGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            break;
        }
        case PICKUP_YOYO: {
            ResetToyMovement();
            m_animSetName = "YOYOGRUNT";
            if (GetAnimationActName() == "D") {
                SnapGrunt(false);
            }
            toyMode = true;
            break;
        }
        case PICKUP_HEALTH1: {
            i32 h = g_ButeMgr.GetInt("Powerupz", "Health1", 25) + m_health;
            m_health = min(h, HEALTH_FULL);
            return true;
        }
        case PICKUP_HEALTH2: {
            i32 h = g_ButeMgr.GetInt("Powerupz", "Health2", 25) + m_health;
            m_health = min(h, HEALTH_FULL);
            return true;
        }
        case PICKUP_HEALTH3: {
            i32 h = g_ButeMgr.GetInt("Powerupz", "Health3", 25) + m_health;
            m_health = min(h, HEALTH_FULL);
            return true;
        }
        case PICKUP_CONVERSION: {
            m_savedToolType = m_activePickupType;
            pickupType = PICKUP_NONE;
            m_toolAA = CRect(-1, -1, 1, 1);
            m_toolAAHole = CRect(0, 0, 0, 0);
            m_animSetName = "HAREKRISHNAGRUNT";
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_powerupType = PICKUP_CONVERSION;
            m_powerupTiming.Start(g_ButeMgr.GetDword("Powerupz", "ConversionTime", 500));
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_CONVERSIONLOOP");
            break;
        }
        case PICKUP_DEATHTOUCH: {
            m_savedToolType = m_activePickupType;
            pickupType = PICKUP_NONE;
            m_toolAA = CRect(-1, -1, 1, 1);
            m_toolAAHole = CRect(0, 0, 0, 0);
            m_animSetName = "REAPERGRUNT";
            ResetBlockedMask();
            BlockQuestzExitArea(this);
            m_passableMask = 0;
            m_powerupType = PICKUP_DEATHTOUCH;
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_ButeMgr.GetDword("Powerupz", "DeathTouchTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.Stop();
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_DEATHTOUCHLOOP");
            break;
        }
        case PICKUP_GHOST: {
            m_powerupType = PICKUP_GHOST;
            i32 t = g_ButeMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 224);
            CSprite* object = m_object;
            SET_SHADE_OVERRIDE_ALPHA(object, SHADE_PAL_ALPHA_16, t);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_ButeMgr.GetDword("Powerupz", "GhostTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.Stop();
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_GHOSTLOOP");
            return true;
        }
        // Retail bug: this powerup and the three below do not end a ghost that is still running.
        // Only the end of the ghost itself makes the grunt solid again, so a ghost that takes
        // another powerup stays transparent.
        case PICKUP_INVULNERABILITY: {
            m_powerupType = PICKUP_INVULNERABILITY;
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_ButeMgr.GetDword("Powerupz", "InvulnerabilityTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.Stop();
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_INVULNERABILITYLOOP");
            return true;
        }
        case PICKUP_REACTIVEARMOR: {
            m_powerupType = PICKUP_REACTIVEARMOR;
            CreatePowerupSprite(LMCT_BLUE);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_ButeMgr.GetDword("Powerupz", "ReactiveArmorTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.Stop();
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_REACTIVEARMORLOOP");
            return true;
        }
        case PICKUP_ROIDZ: {
            m_powerupType = PICKUP_ROIDZ;
            CreatePowerupSprite(LMCT_RED);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_ButeMgr.GetDword("Powerupz", "RoidzTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.Stop();
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_ROIDZLOOP");
            return true;
        }
        case PICKUP_SUPERSPEED: {
            m_powerupType = PICKUP_SUPERSPEED;
            CreatePowerupSprite(LMCT_GREEN);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_ButeMgr.GetDword("Powerupz", "SuperSpeedTime", 20000);
            }
            m_powerupTiming.Start(m_powerupDuration);
            m_shimmerTiming.Stop();
            SetAttributes();
            SetImages(false, false);
            SetAnis(false, false);
            StopLoopingPowerupSound();
            StartLoopingPowerupSound("GAME_SUPERSPEEDLOOP");
            return true;
        }
        case PICKUP_MEGAPHONE: {
            CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
            CGruntzStatusBar* sb = play->GetStatusBar();
            if (sb->IsLayoutLocked() == false) {
                if (sb->GetPos() == STATUSBAR_HIDDEN) {
                    sb->Restore();
                }
                if (sb->GetActiveTab() != TAB_RESOURCE) {
                    sb->SetMenuItemState(SBICMD_TAB_RESOURCE, MENUITEM_SELECTED);
                }
                sb->Redraw();
            }
            // Retail bug: this runs the machine of the player at this computer, whoever picked the
            // megaphone up. It should run only when m_playerIndex is the local player.
            play->GetStatusBar()->StartGruntMachine();
            return true;
        }
        case PICKUP_RANDOMCOLORZ: {
            m_gruntMgr->DoRandomColors(m_playerIndex, true);
            return true;
        }
        case PICKUP_SCREENSHAKE: {
            if (m_playerIndex != g_curPlayer) {
                static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())->DoScreenShake(true);
            }
            return true;
        }
        case PICKUP_BLACKSCREEN: {
            if (m_playerIndex != g_curPlayer) {
                static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())->DoBlackScreen(true);
            }
            return true;
        }
        case PICKUP_MINICAM: {
            if (m_playerIndex != g_curPlayer) {
                static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())->SetTinyViewportCurse(true);
            }
            return true;
        }
        case PICKUP_W:
        case PICKUP_A:
        case PICKUP_R:
        case PICKUP_P: {
            g_pGruntzMgr->m_statsMgr->m_warpLetterFound = true;
            return true;
        }
        case PICKUP_HELPBOX: {
            (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                ->ShowHelpMessage(m_helpMessageId);
            return true;
        }
        case PICKUP_COIN: {
            g_pGruntzMgr->m_statsMgr->m_coinsCollected++;
            return true;
        }
        case PICKUP_STOPWATCH: {
            CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
            if (play->m_levelTimer != NULL) {
                i32 mins = g_ButeMgr.GetInt("Powerupz", "StopwatchMinutes", 1);
                i32 secs = g_ButeMgr.GetInt("Powerupz", "StopwatchSeconds", 0);
                if (g_pGruntzMgr->IsEasyMode()) {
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
            m_toolAA = CRect(-1, -1, 1, 1);
            m_toolAAHole = CRect(0, 0, 0, 0);
            m_animSetName = "NORMALGRUNT";
            break;
        }
    }

    {
        CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
        if (pickupType == PICKUP_TOOB) {
            play->LoadGrunt(PICKUP_TOOB, true, true, NULL);
        } else {
            play->LoadGrunt(m_animSetName, true, true, NULL);
        }
    }
    m_activePickupType = static_cast<PickupType>(pickupType);
    SetAttributes();
    SetImages(toyMode, mobileToy);
    SetAnis(toyMode, mobileToy);
    if (toyMode == false) {
        if (GetAnimationActName() == "H") {
            DECLARE_FIRST_ANIMATION_FRAME(handle, el, first)
            SetImageFrameByName(FacingInfo()->StruckName().GetBuffer(0), handle);
        } else {
            FinishCombat();
            if (GetAnimationActName() == "D") {
                SetImageSetByName(FacingInfo()->WalkName().GetBuffer(0));
                SetAni(m_poseWalk, false);
            } else {
                SetIdle(true, false, false);
                if (m_betweenTiles == false) {
                    m_gruntMgr->StepOnTile(this, m_tilePx);
                }
            }
        }
        TileCollisionKind tk = g_pGruntzMgr->GetMapMgr()->CellTypeAt(
            m_tilePx.x >> TILE_SHIFT_PX,
            m_tilePx.y >> TILE_SHIFT_PX
        );
        if (tk == TILEKIND_CHECKPOINT || tk == TILEKIND_CHECKPOINT_DOWN) {
            if (IsGruntAtSavedScreenPos(this)) {
                m_gruntMgr->StepOffTile(this, m_tilePx);
                m_gruntMgr->StepOnTile(this, m_tilePx);
            }
        }
    } else {
        SetUsingToy(mobileToy, true);
    }
    if (m_selected != false) {
        if (m_playerIndex == g_curPlayer) {
            m_gruntMgr->ResetActionCursor();
        }
    }
    if (pickupType == PICKUP_WARPSTONE) {
        m_gruntMgr->FoundWarpStone(m_object->m_screenX, m_object->m_screenY);
    }
    return true;
}

RVA(0x00050a50, 0x1c5)
b32 CGrunt::SetToobWaterMode(b32 isWater) {
    m_toolAA = CRect(-1, -1, 1, 1);
    m_toolAAHole = CRect(0, 0, 0, 0);
    m_toobWaterMode = isWater;

    if (isWater != false) {
        m_animSetName = "TOOBWATERGRUNT";
    } else {
        m_animSetName = "TOOBGRUNT";
    }
    static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())
        ->LoadGrunt(m_animSetName, true, true, NULL);
    SetAttributes();
    SetImages(false, false);
    SetAnis(false, false);

    FinishCombat();

    if (GetAnimationActName() == "D") {
        SetImageSetByName(FacingInfo()->WalkName().GetBuffer(0));
        SetAni(m_poseWalk, false);
        return true;
    }
    SetIdle(true, false, false);
    return true;
}

RVA(0x00050ca0, 0x2b)
b32 CGrunt::AcquireTool(i32 pickupType) {

    i32 applied = GiveItem(pickupType, false, IDX(SPELL_RANDOM), false);
    m_pendingPickupType = PICKUP_INVALID;
    m_helpMessageId = 0;
    return applied;
}

RVA(0x00050ce0, 0x3c4)
b32 CGrunt::AcquireToy(i32 toyType) {
    m_carriedToyType = static_cast<PickupType>(toyType);
    m_pendingPickupType = PICKUP_INVALID;

    CString name;

    switch (static_cast<PickupType>(toyType)) {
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

    static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState())->LoadGrunt(name, true, true, NULL);

    TileCollisionKind tileKind = g_pGruntzMgr->GetMapMgr()->CellTypeAt(
        m_tilePx.x >> TILE_SHIFT_PX,
        m_tilePx.y >> TILE_SHIFT_PX
    );
    if (tileKind == TILEKIND_CHECKPOINT || tileKind == TILEKIND_CHECKPOINT_DOWN) {
        if (IsGruntAtSavedScreenPos(this)) {
            m_gruntMgr->StepOffTile(this, m_tilePx);
            m_gruntMgr->StepOnTile(this, m_tilePx);
        }
    }
    return true;
}
RVA(0x000511b0, 0x246)
void CGrunt::TurnToFace(i32 x, i32 y) {
    CSprite* object = m_object;
    i32 dy = y - object->m_screenY;
    i32 dx = x - object->m_screenX;
    i32 screenX = object->m_screenX;

    if (dx == 0) {
        if (y > object->m_screenY) {
            SetDirection(1000, S);
        } else if (y < object->m_screenY) {
            SetDirection(1000, N);
        }
        return;
    }

    float slope = static_cast<float>(dy) / dx;
    if (slope > 2.0f || slope < -2.0f) {
        if (y > object->m_screenY) {
            SetDirection(1000, S);
        } else {
            SetDirection(1000, N);
        }
        return;
    }
    if (slope <= 0.5 && slope >= -0.5) {
        if (x > screenX) {
            SetDirection(1000, E);
        } else {
            SetDirection(1000, W);
        }
        return;
    }
    if (slope > 0.5) {
        if (x > screenX) {
            SetDirection(1000, SE);
        } else {
            SetDirection(1000, NW);
        }
        return;
    }
    if (slope < -0.5) {
        if (x > screenX) {
            SetDirection(1000, NE);
        } else {
            SetDirection(1000, SW);
        }
    }
}

RVA(0x000514a0, 0x26)
b32 CGrunt::CanUseItem() {
    if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL && m_busy == false) {
        return true;
    }
    return false;
}

RVA(0x000514e0, 0x1e)
void CGrunt::FaceTowardTile(i32 tileX, i32 tileY) {
    TurnToFace(tileX * TILE_SIZE_PX + TILE_HALF_PX, tileY * TILE_SIZE_PX + TILE_HALF_PX);
}

RVA(0x00051510, 0x20f)
b32 CGrunt::SnapBack(b32 clearArrivalState) {
    {
        CGruntzMapMgr* board = g_pGruntzMgr->GetMapMgr();
        i32 x = m_previousTilePx.x >> TILE_SHIFT_PX;
        i32 y = m_previousTilePx.y >> TILE_SHIFT_PX;
        i32 owner = board->OccupantAt(x, y);
        if (owner != GRUNT_IDENTITY_NONE) {
            return false;
        }
    }

    CSprite* object = m_object;
    i32 lastX = m_tilePx.x;
    if (object->m_screenX == lastX) {
        i32 lastY = m_tilePx.y;
        if (object->m_screenY == lastY) {
            return false;
        }
    }

    if (!CoordsEmpty()) {
        CPoint tile(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX);
        AddHeadCoord(g_coordPool.PopCopy(tile));
    }

    m_object->SetScreenX(m_previousTilePx.x);
    m_object->SetScreenY(m_previousTilePx.y);
    object = m_object;
    object->SetSortKey(object->m_screenY + SORTKEY_SCREEN_Y_BASE);

    i32 oldY = m_tilePx.y >> TILE_SHIFT_PX;
    i32 oldX = m_tilePx.x >> TILE_SHIFT_PX;
    i32 newX = m_previousTilePx.x >> TILE_SHIFT_PX;
    i32 newY = m_previousTilePx.y >> TILE_SHIFT_PX;
    g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
    g_pGruntzMgr->GetMapMgr()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);

    m_tilePx = m_previousTilePx;
    m_previousTilePx = m_destinationPx;
    m_tileMoveCommitted = true;

    StopGrunt(clearArrivalState, true);
    if (m_betweenTiles != false) {
        m_gruntMgr->StepOnTile(this, m_tilePx);
        m_betweenTiles = false;
    }
    return true;
}

RVA(0x000517b0, 0x7d)
void CGrunt::SnapForward(b32 clearArrivalState) {
    m_object->SetScreenX(m_tilePx.x);
    m_object->SetScreenY(m_tilePx.y);
    CSprite* object = m_object;
    object->SetSortKey(object->m_screenY + SORTKEY_SCREEN_Y_BASE);
    StopGrunt(clearArrivalState, true);
    if (m_betweenTiles != false) {

        m_gruntMgr->StepOnTile(this, m_tilePx);
        m_betweenTiles = false;
    }
}

RVA(0x00051850, 0x165)
b32 CGrunt::IsPtInToolAA(i32 x, i32 y) {
    i32 originTileX = TilePx().x >> TILE_SHIFT_PX;
    i32 originTileY = TilePx().y >> TILE_SHIFT_PX;
    x >>= TILE_SHIFT_PX;
    y >>= TILE_SHIFT_PX;

    RECT reachBounds = m_toolAA;
    RECT exclusionBounds = m_toolAAHole;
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
b32 CGrunt::IsPtInToyAA(i32 x, i32 y) {
    i32 originTileX = TilePx().x >> TILE_SHIFT_PX;
    i32 originTileY = TilePx().y >> TILE_SHIFT_PX;
    x >>= TILE_SHIFT_PX;
    y >>= TILE_SHIFT_PX;

    RECT useBounds = m_toyAA;
    RECT exclusionBounds = m_toyAAHole;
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
b32 CGrunt::SetRandomDestination() {
    CPoint tile = TilePx();
    i32 lastTileX = m_tilePx.x >> TILE_SHIFT_PX;
    i32 lastTileY = m_tilePx.y >> TILE_SHIFT_PX;
    b32 found = false;
    CPoint next;
    CDirection facing;
    i32 index;

    if (g_pGruntzMgr->GetMapMgr()->CellFlagsAt(lastTileX, lastTileY) & IDX(CELL_FLAG_ARROW)) {

        switch (g_pGruntzMgr->GetMapMgr()->CellTypeAt(lastTileX, lastTileY)) {
            case TILEKIND_ARROW_UP:
            case TILEKIND_TWO_DIRECTIONAL_ARROW_UP:
                next = CPoint(tile.x, tile.y - TILE_SIZE_PX);
                facing = N;
                break;
            case TILEKIND_ARROW_RIGHT:
            case TILEKIND_TWO_DIRECTIONAL_ARROW_RIGHT:
                next = CPoint(tile.x + TILE_SIZE_PX, tile.y);
                facing = E;
                break;
            case TILEKIND_ARROW_DOWN:
            case TILEKIND_TWO_DIRECTIONAL_ARROW_DOWN:
                next = CPoint(tile.x, tile.y + TILE_SIZE_PX);
                facing = S;
                break;
            case TILEKIND_ARROW_LEFT:
            case TILEKIND_TWO_DIRECTIONAL_ARROW_LEFT:
                next = CPoint(tile.x - TILE_SIZE_PX, tile.y);
                facing = W;
                break;
            case TILEKIND_ARROW_ANY_DIRECTION:
                switch (m_facing.m_direction) {
                    case DIR_NORTH:
                        next = CPoint(tile.x, tile.y - TILE_SIZE_PX);
                        facing = N;
                        break;
                    case DIR_EAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y);
                        facing = E;
                        break;
                    case DIR_SOUTH:
                        next = CPoint(tile.x, tile.y + TILE_SIZE_PX);
                        facing = S;
                        break;
                    case DIR_WEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y);
                        facing = W;
                        break;
                    case DIR_NORTHEAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
                        facing = NE;
                        break;
                    case DIR_SOUTHEAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
                        facing = SE;
                        break;
                    case DIR_SOUTHWEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
                        facing = SW;
                        break;
                    case DIR_NORTHWEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
                        facing = NW;
                        break;
                }
                break;
        }
        CPoint nextTile(next.x >> TILE_SHIFT_PX, next.y >> TILE_SHIFT_PX);
        i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(nextTile.x, nextTile.y);
        if ((flags & IDX(CELL_FLAG_OCCUPIED)) && !(flags & IDX(CELL_FLAG_ARROW))) {

            i32 occupant = g_pGruntzMgr->GetMapMgr()->OccupantAt(nextTile.x, nextTile.y);
            m_gruntMgr->RemoveGrunt(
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
            u32 toyTiles = g_ButeMgr.GetDword(static_cast<LPCTSTR>(toyName), "ToyTiles", 1);
            if (m_toyTileIndex < toyTiles) {
                switch (m_facing.m_direction) {
                    case DIR_NORTH:
                        next = CPoint(tile.x, tile.y - TILE_SIZE_PX);
                        facing = N;
                        break;
                    case DIR_NORTHEAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
                        facing = NE;
                        break;
                    case DIR_EAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y);
                        facing = E;
                        break;
                    case DIR_SOUTHEAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
                        facing = SE;
                        break;
                    case DIR_SOUTH:
                        next = CPoint(tile.x, tile.y + TILE_SIZE_PX);
                        facing = S;
                        break;
                    case DIR_SOUTHWEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
                        facing = SW;
                        break;
                    case DIR_WEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y);
                        facing = W;
                        break;
                    case DIR_NORTHWEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
                        facing = NW;
                        break;
                }
                CPoint targetCell(next.x >> TILE_SHIFT_PX, next.y >> TILE_SHIFT_PX);
                if (g_pGruntzMgr->GetMapMgr()->CanStepBetween(
                        lastTileX,
                        lastTileY,
                        targetCell.x,
                        targetCell.y,
                        m_blockedMask | IDX(CELL_FLAG_OCCUPIED),
                        m_passableMask | PASSABLE_FLAGS_INVOLUNTARY
                    )
                    != false) {
                    found = true;
                } else {
                    m_toyTileIndex = 0;
                }
            } else {
                m_toyTileIndex = 0;
            }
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
                index = GetRandom(0, directions.GetUpperBound());
                i32 direction = directions.GetAt(index);
                switch (static_cast<GruntDirection>(direction)) {
                    case DIR_NORTH:
                        next = CPoint(tile.x, tile.y - TILE_SIZE_PX);
                        facing = N;
                        break;
                    case DIR_NORTHEAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
                        facing = NE;
                        break;
                    case DIR_EAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y);
                        facing = E;
                        break;
                    case DIR_SOUTHEAST:
                        next = CPoint(tile.x + TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
                        facing = SE;
                        break;
                    case DIR_SOUTH:
                        next = CPoint(tile.x, tile.y + TILE_SIZE_PX);
                        facing = S;
                        break;
                    case DIR_SOUTHWEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
                        facing = SW;
                        break;
                    case DIR_WEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y);
                        facing = W;
                        break;
                    case DIR_NORTHWEST:
                        next = CPoint(tile.x - TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
                        facing = NW;
                        break;
                }
                CPoint targetCell(next.x >> TILE_SHIFT_PX, next.y >> TILE_SHIFT_PX);
                if (g_pGruntzMgr->GetMapMgr()->CanStepBetween(
                        lastTileX,
                        lastTileY,
                        targetCell.x,
                        targetCell.y,
                        m_blockedMask | IDX(CELL_FLAG_OCCUPIED),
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

    m_gruntMgr->StepOffTile(this, m_tilePx);
    SetDirection(1000, facing);
    m_previousTilePx = m_tilePx;
    i32 oldY = m_tilePx.y >> TILE_SHIFT_PX;
    i32 oldX = m_tilePx.x >> TILE_SHIFT_PX;
    i32 newX = next.x >> TILE_SHIFT_PX;
    i32 newY = next.y >> TILE_SHIFT_PX;
    g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
    g_pGruntzMgr->GetMapMgr()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);

    m_tilePx = next;
    CalcSpeed(1.0);
    m_betweenTiles = true;
    m_toyTileIndex++;
    return true;
}

RVA(0x00052c70, 0x1e0)
b32 CGrunt::SetBombDestination() {
    CPoint tile = TilePx();
    CPoint next;
    switch (m_facing.m_direction) {
        case DIR_NORTH:
            next = CPoint(tile.x, tile.y - TILE_SIZE_PX);
            break;
        case DIR_NORTHEAST:
            next = CPoint(tile.x + TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
            break;
        case DIR_EAST:
            next = CPoint(tile.x + TILE_SIZE_PX, tile.y);
            break;
        case DIR_SOUTHEAST:
            next = CPoint(tile.x + TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
            break;
        case DIR_SOUTH:
            next = CPoint(tile.x, tile.y + TILE_SIZE_PX);
            break;
        case DIR_SOUTHWEST:
            next = CPoint(tile.x - TILE_SIZE_PX, tile.y + TILE_SIZE_PX);
            break;
        case DIR_WEST:
            next = CPoint(tile.x - TILE_SIZE_PX, tile.y);
            break;
        case DIR_NORTHWEST:
            next = CPoint(tile.x - TILE_SIZE_PX, tile.y - TILE_SIZE_PX);
            break;
    }

    i32 flags =
        g_pGruntzMgr->GetMapMgr()->CellFlagsAt(next.x >> TILE_SHIFT_PX, next.y >> TILE_SHIFT_PX);
    if ((flags & (IDX(CELL_FLAG_OCCUPIED) | BLOCKED_MASK_TERRAIN))
        || (flags & IDX(CELL_FLAG_ARROW))) {
        return false;
    }

    m_gruntMgr->StepOffTile(this, m_tilePx);

    m_previousTilePx = m_tilePx;
    CPoint oldCell = ScreenTile(TilePx());
    g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldCell.x, oldCell.y);
    g_pGruntzMgr->GetMapMgr()->AcquireCellOccupancy(
        next.x >> TILE_SHIFT_PX,
        next.y >> TILE_SHIFT_PX,
        m_playerIndex,
        m_unitIndex
    );

    m_tilePx = next;
    CalcSpeed(1.0);
    m_betweenTiles = true;
    return true;
}

RVA(0x00052ed0, 0x42)
b32 CGrunt::SetGruntActionTarget(
    i32 targetPlayerIndex,
    i32 targetUnitIndex,
    i32 targetPxX,
    i32 targetPxY
) {
    CPoint identity(targetPlayerIndex, targetUnitIndex);
    m_arrivalCell = identity;
    m_actionTargetsGrunt = true;
    m_defenderPx.x = (targetPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_defenderPx.y = (targetPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
    return true;
}

RVA(0x00052f40, 0x4b)
void CGrunt::SnapGrunt(b32 clearArrivalState) {
    CPoint center = ScreenPos(m_object);
    CPoint tile = TilePx();
    center.x = (center.x & ~TILE_MASK_PX) + TILE_HALF_PX;
    center.y = (center.y & ~TILE_MASK_PX) + TILE_HALF_PX;
    if ((center.x != tile.x || center.y != tile.y) && SnapBack(clearArrivalState)) {
        return;
    }
    SnapForward(clearArrivalState);
}

RVA(0x00052fb0, 0x96e)
b32 CGrunt::Teleport(i32 tileX, i32 tileY, b32 useSecretColor, b32 spawnWormhole) {
    if (m_entranceCommitted == false) {
        return true;
    }
    i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY);
    if ((flags & (BLOCKED_MASK_TERRAIN | IDX(CELL_FLAG_SPIKEZ)))
        || (flags & IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW))) {
        return false;
    }

    if (GetAnimationActName() != "A" && GetAnimationActName() != "D") {
        if (GetAnimationActName() == "I") {
            if (m_activePickupType == PICKUP_WAND) {
                g_pGruntzMgr->GetVoiceMgr()->StopGruntTalking(m_object->GetObjectId());
            }
            CancelToolAnimationEffects();
            if (m_activePickupType == PICKUP_BOMB) {
                m_gruntMgr
                    ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
                return true;
            }
        } else if (GetAnimationActName() == "G" || GetAnimationActName() == "L"
                   || GetAnimationActName() == "P") {
            RESTORE_TOOL_AFTER_TOY_USE(true)
        } else if (GetAnimationActName() == "O") {
            SettleKnockback();
        } else if (GetAnimationActName() == "Q") {
            return true;
        } else if (GetAnimationActName() == "J") {
            RESTORE_PREVIOUS_APPEARANCE();
            ApplyPendingPickup();
        } else if (GetAnimationActName() == "N") {
            SettleTubeMove();
        } else if (GetAnimationActName() == "M") {
            m_gruntMgr
                ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
            return true;
        }
    }

    if (m_wingzEnabled != false) {
        SetWingz(false);
    }
    FinishCombat();
    CPoint pos = ScreenPos(m_object);
    m_gruntMgr->StepOffTile(this, pos);
    {
        DECLARE_TILE_CENTER_PIXEL_PAIR(spawnPx, spawnPy, tileX, tileY)
        m_object->m_screenX = spawnPx;
        m_object->m_screenY = spawnPy;
        i32 oldX = m_tilePx.x >> TILE_SHIFT_PX;
        i32 oldY = m_tilePx.y >> TILE_SHIFT_PX;
        g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
        m_tilePx.x = COORD_NONE;
        m_tilePx.y = COORD_NONE;
        StopGrunt(true, true);
        DeletePathList();
        if (m_aiType == AI_BATTLEZ_PATH) {
            m_aiState = AISTATE_SEEK;
            m_routePassableMask = 0;
        }
        if (spawnWormhole != false) {
            CSprite* spawned = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                0,
                spawnPx,
                spawnPy,
                0,
                "Wormhole",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (spawned != NULL) {
                if (useSecretColor != false) {
                    spawned->SetSmarts(g_ButeMgr.GetInt("Wormhole", "SecretColor", 1));
                } else {
                    spawned->SetSmarts(g_ButeMgr.GetInt("Wormhole", "EntranceColor", 3));
                }
            }
        }
    }
    SetEnter(GRUNT_ENTRANCE_WORMHOLE);
    return true;
}

RVA(0x00053b80, 0x340)
b32 CGrunt::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return false;
    }

    SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, object)

    if (CWapX::Archive(ar, mode, typeId, object) == false) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:

            if (Save(ar) == false) {
                return false;
            }
            break;
        case SERIAL_LOAD:

            if (Load(ar) == false) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD:
            m_gruntMgr = g_pGruntzMgr->GetGruntMgr();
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
    return true;
}

RVA(0x00053f90, 0x11d0)
b32 CGrunt::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    CWap* world = m_ownerLogicRecord->GetWorld();
    if (world == NULL) {
        return false;
    }
    i32 count;
    char name[SERIAL_NAME_LEN];
    SERIAL_WRITE_OBJECT_REF(ar, m_selectedSprite);
    SERIAL_WRITE_OBJECT_REF(ar, m_toySprite);
    SERIAL_WRITE_OBJECT_REF(ar, m_healthSprite);
    SERIAL_WRITE_OBJECT_REF(ar, m_staminaSprite);
    SERIAL_WRITE_OBJECT_REF(ar, m_toyTimeSprite);
    SERIAL_WRITE_OBJECT_REF(ar, m_wingzTimeSprite);
    SERIAL_WRITE_OBJECT_REF(ar, m_powerupSprite);
    g_syncCount++;
    memset(name, 0, SERIAL_NAME_LEN);
    strcpy(name, static_cast<const char*>(m_animSetName));
    ar->Write(name, SERIAL_NAME_LEN);
    g_syncCount++;
    memset(name, 0, SERIAL_NAME_LEN);
    strcpy(name, m_frameSetName);
    ar->Write(name, SERIAL_NAME_LEN);
    g_syncCount++;
    memset(name, 0, SERIAL_NAME_LEN);
    strcpy(name, m_deathFrameSetName);
    ar->Write(name, SERIAL_NAME_LEN);
    SERIAL_WRITE_ANIMATION(ar, world, name, m_poseWalk);
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseAttack, GRUNT_ATTACK1));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseAttack, GRUNT_ATTACK2));
    SERIAL_WRITE_ANIMATION(ar, world, name, m_poseAttackIdle);
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseStruck, GRUNT_STRUCK1));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseStruck, GRUNT_STRUCK2));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseIdle, GRUNT_IDLE1));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseIdle, GRUNT_IDLE2));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseIdle, GRUNT_IDLE3));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseIdle, GRUNT_IDLE4));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseIdle, GRUNT_IDLE5));
    SERIAL_WRITE_ANIMATION(ar, world, name, m_poseDeath);
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseToy, GRUNT_TOY1));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseToy, GRUNT_TOY2));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseToy, GRUNT_TOY_BREAK));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseItem, GRUNT_ITEM1));
    SERIAL_WRITE_ANIMATION(ar, world, name, AT(m_poseItem, GRUNT_ITEM2));
    SERIAL_WRITE_ANIMATION(ar, world, name, m_pickupAnimation);
    ar->Write(&m_unusedAttribute1, sizeof(m_unusedAttribute1));
    ar->Write(&m_toyVariantThreshold, sizeof(m_toyVariantThreshold));
    ar->Write(&m_brickPickupType, sizeof(m_brickPickupType));
    ar->Write(&m_activePickupType, sizeof(m_activePickupType));
    ar->Write(&m_carriedToyType, sizeof(m_carriedToyType));
    ar->Write(&m_savedToolType, sizeof(m_savedToolType));
    ar->Write(&m_pendingPickupType, sizeof(m_pendingPickupType));
    ar->Write(&m_helpMessageId, sizeof(m_helpMessageId));
    ar->Write(&m_unusedSaved1, sizeof(m_unusedSaved1));
    ar->Write(&m_unusedSaved2, sizeof(m_unusedSaved2));
    ar->Write(&m_unusedSaved3, sizeof(m_unusedSaved3));
    ar->Write(&m_unusedSaved4, sizeof(m_unusedSaved4));
    ar->Write(&m_selected, sizeof(m_selected));
    ar->Write(&m_destinationPx, sizeof(m_destinationPx));
    ar->Write(&m_tilePx, sizeof(m_tilePx));
    ar->Write(&m_previousTilePx, sizeof(m_previousTilePx));
    ar->Write(&m_unusedPx, sizeof(m_unusedPx));
    ar->Write(&m_busy, sizeof(m_busy));
    ar->Write(&m_betweenTiles, sizeof(m_betweenTiles));
    ar->Write(&m_playerIndex, sizeof(m_playerIndex));
    ar->Write(&m_unitIndex, sizeof(m_unitIndex));
    ar->Write(&m_colorIndex, sizeof(m_colorIndex));
    ar->Write(&m_savedColorIndex, sizeof(m_savedColorIndex));
    ar->Write(&m_entranceCommitted, sizeof(m_entranceCommitted));
    ar->Write(&m_attackTarget, sizeof(m_attackTarget));
    ar->Write(&m_attackTargetPx, sizeof(m_attackTargetPx));
    ar->Write(&m_unusedStep, sizeof(m_unusedStep));
    ar->Write(&m_attackPose, sizeof(m_attackPose));
    ar->Write(&m_attackWindupActive, sizeof(m_attackWindupActive));
    ar->Write(&m_attackQueued, sizeof(m_attackQueued));
    ar->Write(&m_inCombat, sizeof(m_inCombat));
    ar->Write(&m_daFlag, sizeof(m_daFlag));
    ar->Write(&m_toyBreakStarted, sizeof(m_toyBreakStarted));
    ar->Write(&m_bombRunStarting, sizeof(m_bombRunStarting));
    ar->Write(&m_actionTargetsGrunt, sizeof(m_actionTargetsGrunt));
    ar->Write(&m_toolAA, sizeof(m_toolAA));
    ar->Write(&m_toolAAHole, sizeof(m_toolAAHole));
    ar->Write(&m_toyAA, sizeof(m_toyAA));
    ar->Write(&m_toyAAHole, sizeof(m_toyAAHole));
    ar->Write(&m_health, sizeof(m_health));
    ar->Write(&m_stamina, sizeof(m_stamina));
    ar->Write(&m_toyTime, sizeof(m_toyTime));
    ar->Write(&m_wingzTime, sizeof(m_wingzTime));
    ar->Write(&m_moveSpeed, sizeof(m_moveSpeed));
    ar->Write(&m_unusedAttribute2, sizeof(m_unusedAttribute2));
    ar->Write(&m_unusedSound1, sizeof(m_unusedSound1));
    ar->Write(&m_unusedSound2, sizeof(m_unusedSound2));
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
    ar->Write(&m_unusedSavedPair, sizeof(m_unusedSavedPair));
    ar->Write(&m_toolTargetTile, sizeof(m_toolTargetTile));
    ar->Write(&m_arrivalAction, sizeof(m_arrivalAction));
    ar->Write(&m_timePerTile, sizeof(m_timePerTile));
    ar->Write(&m_movePosX, sizeof(m_movePosX));
    ar->Write(&m_movePosY, sizeof(m_movePosY));
    ar->Write(&m_unusedSaved5, sizeof(m_unusedSaved5));
    ar->Write(&m_toobWaterMode, sizeof(m_toobWaterMode));
    ar->Write(&m_wingzEnabled, sizeof(m_wingzEnabled));
    ar->Write(&m_freezeDelayDone, sizeof(m_freezeDelayDone));
    ar->Write(&m_freezeUnfrozen, sizeof(m_freezeUnfrozen));
    ar->Write(&m_idleVariantActive, sizeof(m_idleVariantActive));
    ar->Write(&m_blockedMask, sizeof(m_blockedMask));
    ar->Write(&m_passableMask, sizeof(m_passableMask));
    ar->Write(&m_powerupType, sizeof(m_powerupType));
    ar->Write(&m_entranceArmed, sizeof(m_entranceArmed));
    ar->Write(&m_deathType, sizeof(m_deathType));
    ar->Write(&m_spawnProtectionActive, sizeof(m_spawnProtectionActive));
    ar->Write(&m_hasExtent, sizeof(m_hasExtent));
    ar->Write(&m_unusedBattleCell, sizeof(m_unusedBattleCell));
    ar->Write(&m_unregisteredFromBoard, sizeof(m_unregisteredFromBoard));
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
    ar->Write(&m_enemyDetectVoicePending, sizeof(m_enemyDetectVoicePending));
    ar->Write(&m_powerupDuration, sizeof(m_powerupDuration));
    ar->Write(&m_warpstoneAnchorIndex, sizeof(m_warpstoneAnchorIndex));
    ar->Write(&m_lowStaminaCued, sizeof(m_lowStaminaCued));
    ar->Write(&m_battlezTargetPlayerIndex, sizeof(m_battlezTargetPlayerIndex));
    ar->Write(&m_arrivalTargetPx, sizeof(m_arrivalTargetPx));

    i32 row, column;
    for (row = 0; row < GRUNT_DIRECTION_GRID_WIDTH; row++) {
        for (column = 0; column < GRUNT_DIRECTION_GRID_WIDTH; column++) {
            if (m_directionInfo[GRUNT_DIRECTION_GRID_WIDTH * row + column].Save(ar) == false) {
                return false;
            }
        }
    }

    count = CoordCount();
    ar->Write(&count, sizeof(count));
    POSITION position = m_coordList.GetHeadPosition();
    while (position != NULL) {
        ar->Write(GetNextCoord(position), sizeof(CPoint));
    }

    count = m_orders.GetCount();
    ar->Write(&count, sizeof(count));
    position = m_orders.GetHeadPosition();
    while (position != NULL) {
        ar->Write(m_orders.GetNext(position), sizeof(GruntOrder));
    }
    return true;
}

RVA(0x000555e0, 0x12f8)
b32 CGrunt::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = g_pGruntzMgr->World();
    if (world == NULL) {
        return false;
    }

    char buf[SERIAL_NAME_LEN];

    m_vehicleLoopSound = NULL;
    m_powerupLoopSound = NULL;
    m_selectionClickCount = 0;
    m_selectionClickResetTimer.Clear();

    SERIAL_READ_OBJECT_REF(ar, world, m_selectedSprite);
    SERIAL_READ_OBJECT_REF(ar, world, m_toySprite);
    SERIAL_READ_OBJECT_REF(ar, world, m_healthSprite);
    SERIAL_READ_OBJECT_REF(ar, world, m_staminaSprite);
    SERIAL_READ_OBJECT_REF(ar, world, m_toyTimeSprite);
    SERIAL_READ_OBJECT_REF(ar, world, m_wingzTimeSprite);
    SERIAL_READ_OBJECT_REF(ar, world, m_powerupSprite);

    SERIAL_READ_STRING(m_animSetName);
    SERIAL_READ_STRING(m_frameSetName);
    SERIAL_READ_STRING(m_deathFrameSetName);

    SERIAL_READ_ANIMATION(ar, world, buf, m_poseWalk);
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseAttack, GRUNT_ATTACK1));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseAttack, GRUNT_ATTACK2));
    SERIAL_READ_ANIMATION(ar, world, buf, m_poseAttackIdle);
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseStruck, GRUNT_STRUCK1));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseStruck, GRUNT_STRUCK2));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseIdle, GRUNT_IDLE1));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseIdle, GRUNT_IDLE2));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseIdle, GRUNT_IDLE3));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseIdle, GRUNT_IDLE4));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseIdle, GRUNT_IDLE5));
    SERIAL_READ_ANIMATION(ar, world, buf, m_poseDeath);
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseToy, GRUNT_TOY1));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseToy, GRUNT_TOY2));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseToy, GRUNT_TOY_BREAK));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseItem, GRUNT_ITEM1));
    SERIAL_READ_ANIMATION(ar, world, buf, AT(m_poseItem, GRUNT_ITEM2));
    SERIAL_READ_ANIMATION(ar, world, buf, m_pickupAnimation);

    ar->Read(&m_unusedAttribute1, sizeof(m_unusedAttribute1));
    ar->Read(&m_toyVariantThreshold, sizeof(m_toyVariantThreshold));
    ar->Read(&m_brickPickupType, sizeof(m_brickPickupType));
    ar->Read(&m_activePickupType, sizeof(m_activePickupType));
    ar->Read(&m_carriedToyType, sizeof(m_carriedToyType));
    ar->Read(&m_savedToolType, sizeof(m_savedToolType));
    ar->Read(&m_pendingPickupType, sizeof(m_pendingPickupType));
    ar->Read(&m_helpMessageId, sizeof(m_helpMessageId));
    ar->Read(&m_unusedSaved1, sizeof(m_unusedSaved1));
    ar->Read(&m_unusedSaved2, sizeof(m_unusedSaved2));
    ar->Read(&m_unusedSaved3, sizeof(m_unusedSaved3));
    ar->Read(&m_unusedSaved4, sizeof(m_unusedSaved4));
    ar->Read(&m_selected, sizeof(m_selected));
    ar->Read(&m_destinationPx, sizeof(m_destinationPx));
    ar->Read(&m_tilePx, sizeof(m_tilePx));
    ar->Read(&m_previousTilePx, sizeof(m_previousTilePx));
    ar->Read(&m_unusedPx, sizeof(m_unusedPx));
    ar->Read(&m_busy, sizeof(m_busy));
    ar->Read(&m_betweenTiles, sizeof(m_betweenTiles));
    ar->Read(&m_playerIndex, sizeof(m_playerIndex));
    ar->Read(&m_unitIndex, sizeof(m_unitIndex));
    ar->Read(&m_colorIndex, sizeof(m_colorIndex));
    ar->Read(&m_savedColorIndex, sizeof(m_savedColorIndex));
    ar->Read(&m_entranceCommitted, sizeof(m_entranceCommitted));
    ar->Read(&m_attackTarget, sizeof(m_attackTarget));
    ar->Read(&m_attackTargetPx, sizeof(m_attackTargetPx));
    ar->Read(&m_unusedStep, sizeof(m_unusedStep));
    ar->Read(&m_attackPose, sizeof(m_attackPose));
    ar->Read(&m_attackWindupActive, sizeof(m_attackWindupActive));
    ar->Read(&m_attackQueued, sizeof(m_attackQueued));
    ar->Read(&m_inCombat, sizeof(m_inCombat));
    ar->Read(&m_daFlag, sizeof(m_daFlag));
    ar->Read(&m_toyBreakStarted, sizeof(m_toyBreakStarted));
    ar->Read(&m_bombRunStarting, sizeof(m_bombRunStarting));
    ar->Read(&m_actionTargetsGrunt, sizeof(m_actionTargetsGrunt));
    ar->Read(&m_toolAA, sizeof(m_toolAA));
    ar->Read(&m_toolAAHole, sizeof(m_toolAAHole));
    ar->Read(&m_toyAA, sizeof(m_toyAA));
    ar->Read(&m_toyAAHole, sizeof(m_toyAAHole));
    ar->Read(&m_health, sizeof(m_health));
    ar->Read(&m_stamina, sizeof(m_stamina));
    ar->Read(&m_toyTime, sizeof(m_toyTime));
    ar->Read(&m_wingzTime, sizeof(m_wingzTime));
    ar->Read(&m_moveSpeed, sizeof(m_moveSpeed));
    ar->Read(&m_unusedAttribute2, sizeof(m_unusedAttribute2));
    ar->Read(&m_unusedSound1, sizeof(m_unusedSound1));
    ar->Read(&m_unusedSound2, sizeof(m_unusedSound2));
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
    ar->Read(&m_unusedSavedPair, sizeof(m_unusedSavedPair));
    ar->Read(&m_toolTargetTile, sizeof(m_toolTargetTile));
    ar->Read(&m_arrivalAction, sizeof(m_arrivalAction));
    ar->Read(&m_timePerTile, sizeof(m_timePerTile));
    ar->Read(&m_movePosX, sizeof(m_movePosX));
    ar->Read(&m_movePosY, sizeof(m_movePosY));
    ar->Read(&m_unusedSaved5, sizeof(m_unusedSaved5));
    ar->Read(&m_toobWaterMode, sizeof(m_toobWaterMode));
    ar->Read(&m_wingzEnabled, sizeof(m_wingzEnabled));
    ar->Read(&m_freezeDelayDone, sizeof(m_freezeDelayDone));
    ar->Read(&m_freezeUnfrozen, sizeof(m_freezeUnfrozen));
    ar->Read(&m_idleVariantActive, sizeof(m_idleVariantActive));
    ar->Read(&m_blockedMask, sizeof(m_blockedMask));
    ar->Read(&m_passableMask, sizeof(m_passableMask));
    ar->Read(&m_powerupType, sizeof(m_powerupType));
    ar->Read(&m_entranceArmed, sizeof(m_entranceArmed));
    ar->Read(&m_deathType, sizeof(m_deathType));
    ar->Read(&m_spawnProtectionActive, sizeof(m_spawnProtectionActive));
    ar->Read(&m_hasExtent, sizeof(m_hasExtent));
    ar->Read(&m_unusedBattleCell, sizeof(m_unusedBattleCell));
    ar->Read(&m_unregisteredFromBoard, sizeof(m_unregisteredFromBoard));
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
    ar->Read(&m_enemyDetectVoicePending, sizeof(m_enemyDetectVoicePending));
    ar->Read(&m_powerupDuration, sizeof(m_powerupDuration));
    ar->Read(&m_warpstoneAnchorIndex, sizeof(m_warpstoneAnchorIndex));
    ar->Read(&m_lowStaminaCued, sizeof(m_lowStaminaCued));
    ar->Read(&m_battlezTargetPlayerIndex, sizeof(m_battlezTargetPlayerIndex));
    ar->Read(&m_arrivalTargetPx, sizeof(m_arrivalTargetPx));

    for (i32 row = 0; row < GRUNT_DIRECTION_GRID_WIDTH; row++) {
        for (i32 column = 0; column < GRUNT_DIRECTION_GRID_WIDTH; column++) {
            if (m_directionInfo[GRUNT_DIRECTION_GRID_WIDTH * row + column].Load(ar) == false) {
                return false;
            }
        }
    }

    DeletePathList();

    i32 count;
    ar->Read(&count, sizeof(count));
    for (i32 i = 0; i < count; i++) {
        CPoint* coord = g_coordPool.Pop();
        ar->Read(coord, sizeof(CPoint));
        AddTailCoord(coord);
    }

    while (HeadOrder() != NULL) {
        DeleteHeadOrder();
    }

    ar->Read(&count, sizeof(count));
    for (i32 j = 0; j < count; j++) {
        GruntOrder* order = new GruntOrder;
        ar->Read(order, sizeof(GruntOrder));
        m_orders.AddTail(order);
    }

    b32 usingToy = m_activePickupType >= PICKUP_TOYZ_FIRST;
    CShadeTable* table = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(m_colorIndex), usingToy);
    CSprite* object = m_object;
    object->SetShadeOverride(SHADE_PAL_16, table);

    if (m_powerupType == PICKUP_GHOST) {
        CSprite* ghost = m_object;
        i32 alpha = g_ButeMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 224);
        SET_SHADE_OVERRIDE_ALPHA(ghost, SHADE_PAL_ALPHA_16, alpha);
    }
    return true;
}

RVA(0x00056da0, 0xc7)
b32 CGrunt::CDirectionInfo::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    char name[SERIAL_NAME_LEN];
    for (i32 i = 0; i < NAME_COUNT; i++) {
        memset(name, 0, sizeof(name));
        strcpy(name, m_names[i]);
        ar->Write(name, sizeof(name));
    }

    ar->Write(&m_rects[0], sizeof(m_rects[0]));
    ar->Write(&m_rects[1], sizeof(m_rects[1]));
    ar->Write(&m_rects[2], sizeof(m_rects[2]));
    ar->Write(&m_motion, sizeof(m_motion));
    return true;
}

RVA(0x00056eb0, 0x94)
b32 CGrunt::CDirectionInfo::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    char name[SERIAL_NAME_LEN];
    for (i32 i = 0; i < NAME_COUNT; i++) {
        ar->Read(name, sizeof(name));
        m_names[i] = name;
    }

    ar->Read(&m_rects[0], sizeof(m_rects[0]));
    ar->Read(&m_rects[1], sizeof(m_rects[1]));
    ar->Read(&m_rects[2], sizeof(m_rects[2]));
    ar->Read(&m_motion, sizeof(m_motion));
    return true;
}

RVA(0x00056f80, 0xb0)
POINT CGrunt::GetNextTile() {
    POINT pos = m_tilePx;
    switch (m_facing.m_direction) {
        case DIR_NORTH:
            pos.y -= TILE_SIZE_PX;
            break;
        case DIR_NORTHEAST:
            pos.x += TILE_SIZE_PX;
            pos.y -= TILE_SIZE_PX;
            break;
        case DIR_EAST:
            pos.x += TILE_SIZE_PX;
            break;
        case DIR_SOUTHEAST:
            pos.x += TILE_SIZE_PX;
            pos.y += TILE_SIZE_PX;
            break;
        case DIR_SOUTH:
            pos.y += TILE_SIZE_PX;
            break;
        case DIR_SOUTHWEST:
            pos.x -= TILE_SIZE_PX;
            pos.y += TILE_SIZE_PX;
            break;
        case DIR_WEST:
            pos.x -= TILE_SIZE_PX;
            break;
        case DIR_NORTHWEST:
            pos.x -= TILE_SIZE_PX;
            pos.y -= TILE_SIZE_PX;
            break;
    }
    return pos;
}

RVA(0x00057060, 0x72)
void CGrunt::CalcSpeed(double dt) {
    CSprite* object = m_object;
    double dx = static_cast<double>(m_tilePx.x) - static_cast<double>(object->m_screenX);
    double dy = static_cast<double>(m_tilePx.y) - static_cast<double>(object->m_screenY);

    m_moveSpeed = (sqrt(SQR(dx) + SQR(dy)) / static_cast<double>(m_timePerTile)) * dt;
    m_movePosX = static_cast<double>(object->m_screenX);
    m_movePosY = static_cast<double>(object->m_screenY);
}

RVA(0x00057100, 0x590)
b32 CGrunt::CastRandomSpell(i32 spellOverride) {
    SpellId spell = static_cast<SpellId>(spellOverride);
    if (spellOverride == IDX(SPELL_RANDOM)) {
        i32 spellCount = SPELL_COUNT_QUESTZ;
        if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
            spellCount = SPELL_COUNT_BATTLEZ;
        }
        if (spellCount == 0) {
            i32 randomBit = static_cast<char>(rand());
            spell = static_cast<SpellId>(randomBit & 1);
        } else {
            spell = static_cast<SpellId>(rand() % spellCount + 1);
        }
    }

    CSoundMgr* sounds = (static_cast<CWap*>(m_ownerLogicRecord->GetWorld()))->GetSoundMgr();
    sounds->PlaySound("GAME_ATTACK");

    switch (spell) {
        case SPELL_FREEZE: {
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                m_tilePx.x,
                m_tilePx.y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_GREY,
                true
            );
            return m_gruntMgr->AffectGruntzInRadius(
                m_tilePx.x,
                m_tilePx.y,
                g_ButeMgr.GetInt("Spellz", "FreezeRadius", 8),
                GRUNT_AREA_EFFECT_FREEZE,
                IDX(PLAYER_SLOT_NONE)
            );
        }
        case SPELL_HEALTH: {
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                m_tilePx.x,
                m_tilePx.y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_GREEN,
                true
            );
            return m_gruntMgr->AffectGruntzInRadius(
                m_tilePx.x,
                m_tilePx.y,
                g_ButeMgr.GetInt("Spellz", "HealthRadius", 8),
                GRUNT_AREA_EFFECT_HEAL,
                IDX(PLAYER_SLOT_NONE)
            );
        }
        case SPELL_RESURRECTION: {
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                m_tilePx.x,
                m_tilePx.y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_ORANGE,
                true
            );
            return m_gruntMgr->RessurectGruntzInRadius(
                m_tilePx.x,
                m_tilePx.y,
                g_ButeMgr.GetInt("Spellz", "RessurectionRadius", 8)
            );
        }
        case SPELL_RANDOM_TOYZ: {
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                m_tilePx.x,
                m_tilePx.y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_PURPLE,
                true
            );
            return m_gruntMgr->AffectGruntzInRadius(
                m_tilePx.x,
                m_tilePx.y,
                g_ButeMgr.GetInt("Spellz", "ToyzRadius", 8),
                GRUNT_AREA_EFFECT_GIVE_TOY,
                IDX(PLAYER_SLOT_NONE)
            );
        }
        case SPELL_TELEPORT: {
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                m_tilePx.x,
                m_tilePx.y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_BLUE,
                true
            );
            return m_gruntMgr->AffectGruntzInRadius(
                m_tilePx.x,
                m_tilePx.y,
                g_ButeMgr.GetInt("Spellz", "TeleportRadius", 8),
                GRUNT_AREA_EFFECT_TELEPORT,
                IDX(PLAYER_SLOT_NONE)
            );
        }
        case SPELL_ROLLING_BALLZ: {
            CreateLightFx(
                g_pGruntzMgr->World()->GetDynamicMgr(),
                m_tilePx.x,
                m_tilePx.y,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                LMCT_RED,
                true
            );

            CSprite* northBall = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                0,
                m_tilePx.x,
                m_tilePx.y - TILE_SIZE_PX,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            northBall->SetImageSetByName("LEVEL_ROLLINGBALL_NORTH");
            CLogic* northBallLogic = northBall->GetLogicRecord();
            northBallLogic->SetSpeed(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            northBall->SetSmarts(ROLLINGBALL_EASY_SLOWER);
            northBall->SetPoints(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );

            CSprite* eastBall = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                0,
                m_tilePx.x + TILE_SIZE_PX,
                m_tilePx.y,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            eastBall->SetImageSetByName("LEVEL_ROLLINGBALL_EAST");
            CLogic* eastBallLogic = eastBall->GetLogicRecord();
            eastBallLogic->SetSpeed(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            eastBall->SetSmarts(ROLLINGBALL_EASY_SLOWER);
            eastBall->SetPoints(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );

            CSprite* southBall = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                0,
                m_tilePx.x,
                m_tilePx.y + TILE_SIZE_PX,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            southBall->SetImageSetByName("LEVEL_ROLLINGBALL_SOUTH");
            CLogic* southBallLogic = southBall->GetLogicRecord();
            southBallLogic->SetSpeed(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            southBall->SetSmarts(ROLLINGBALL_EASY_SLOWER);
            southBall->SetPoints(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzTime", 1000))
            );

            CSprite* westBall = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                0,
                m_tilePx.x - TILE_SIZE_PX,
                m_tilePx.y,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            westBall->SetImageSetByName("LEVEL_ROLLINGBALL_WEST");
            CLogic* westBallLogic = westBall->GetLogicRecord();
            westBallLogic->SetSpeed(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzSpeed", 1000))
            );
            westBall->SetSmarts(ROLLINGBALL_EASY_SLOWER);
            westBall->SetPoints(
                static_cast<i32>(g_ButeMgr.GetDword("Spellz", "RollingBallzTime", 1000))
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
    m_colorIndex = static_cast<ColorTint>(colorIndex);
    if (colorIndex < 0 || colorIndex >= TINT_COUNT) {
        m_colorIndex = TINT_ORANGE;
    }
    CShadeTable* table = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
        IDX(m_colorIndex),
        m_activePickupType >= PICKUP_TOYZ_FIRST
    );
    CSprite* object = m_object;
    // Retail bug: this also makes a ghost solid while its powerup still runs. Load puts the
    // transparency back after the same call; here it is forgotten.
    object->SetShadeOverride(SHADE_PAL_16, table);
}

RVA(0x00057890, 0x19c)
b32 CGrunt::LoseItem() {
    FinishActiveAction();
    PickupType toolType = m_activePickupType;
    if (toolType != PICKUP_TOOB && toolType != PICKUP_WINGZ && toolType != PICKUP_SPRING) {
        return false;
    }

    CSprite* lossAnimation = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_ACTOR,
        "SingleAnimation",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    lossAnimation->SetImageSetByName("GRUNTZ_" + m_animSetName + "_LOSEITEM");
    lossAnimation->SetAnimationByName("GRUNTZ_" + m_animSetName + "_LOSEITEM", false);

    PlayGruntVoiceInView(GRUNT_VOICE_LOSEITEM);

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
    i32 cellFlags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY);
    if ((cellFlags & BLOCKED_MASK_TERRAIN) || (cellFlags & IDX(CELL_FLAG_DEATH))) {
        return false;
    }
    m_gruntMgr->AddInGameIcon(toolType, centerX, centerY, 0, 1, 0);
    return true;
}

RVA(0x00057b70, 0x77)
void CGrunt::StartLoopingToySound(const char* key) {
    CDirectSoundBuffer*& sound = m_vehicleLoopSound;
    if (sound != NULL) {
        return;
    }
    if (g_pGruntzMgr->IsSoundEnabled() == false) {
        return;
    }
    CWap* world = g_pGruntzMgr->World();
    CSound* cue = world->GetSoundMgr()->GetSound(key);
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
    sound->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
}

RVA(0x00057c10, 0x1e)
void CGrunt::StopLoopingToySound() {
    CDirectSoundBuffer* sound = m_vehicleLoopSound;
    if (sound) {
        sound->Stop();
        m_vehicleLoopSound = NULL;
    }
}

RVA(0x00057c40, 0x71)
void CGrunt::StartLoopingPowerupSound(const char* key) {
    CDirectSoundBuffer*& sound = m_powerupLoopSound;
    if (sound != NULL) {
        return;
    }
    // Retail bug: nothing asks whether the sound is switched off, as the twin for the toys does.
    // The loop of a powerup is heard even then.
    CSound* cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(key);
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
    sound->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
}

RVA(0x00057ce0, 0x1e)
void CGrunt::StopLoopingPowerupSound() {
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
    if (g_pGruntzMgr->IsSoundEnabled() == false) {
        return;
    }
    CDirectSoundBuffer* vehicleSound = m_vehicleLoopSound;
    if (vehicleSound != NULL) {
        vehicleSound->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
    }
    CDirectSoundBuffer* powerupSound = m_powerupLoopSound;
    if (powerupSound != NULL) {
        powerupSound->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
    }
}

RVA(0x00057d80, 0x11)
void CGrunt::StopAllLoopingSounds() {
    STOP_GRUNT_LOOP_SOUNDS;
}

// @early-stop
// Retail adds dx and the target's x on every pass of the inner loop, ours counts the column up
// beside dx. cl adds them where dx has as many uses in the loop as the column; ours has one less.
RVA(0x00057db0, 0x8f8)
b32 CGrunt::FindAltPath() {
    CGruntzMapMgr* map = g_pGruntzMgr->GetMapMgr();

    CPtrList* route = GetCoordList();
    if (CoordsEmpty()) {
        return true;
    }

    POSITION position = route->GetHeadPosition();

    CPoint start = ScreenTile(this);

    {
        CRect searchBounds(start.x - 2, start.y - 2, start.x + 2, start.y + 2);
        map->SetClipRect(&searchBounds);
    }

    CPoint target = *GetTailCoord();
    i32 failures = 0;

    while (position) {
        CPoint* step = static_cast<CPoint*>(route->GetNext(position));
        if (step) {

            if ((map->CellFlagsAtUnchecked(step->x, step->y) & IDX(CELL_FLAG_OCCUPIED)) == 0
                || *step == target) {

                CPtrList detour(10);
                b32 found = map->FindPathWithEndpointOverrides(
                    start,
                    *step,
                    &detour,
                    true,
                    m_blockedMask | IDX(CELL_FLAG_OCCUPIED),
                    m_passableMask
                );
                if (found != false) {
                    if (!detour.IsEmpty()) {

                        while (position) {
                            CPoint* rest = static_cast<CPoint*>(route->GetNext(position));
                            detour.AddTail(g_coordPool.PopCopy(*rest));
                        }

                        DeletePathList();

                        POSITION detourPosition = detour.GetHeadPosition();
                        while (detourPosition) {
                            CPoint* detourStep =
                                static_cast<CPoint*>(detour.GetNext(detourPosition));
                            if (detourStep) {
                                if (*detourStep != start) {
                                    route->AddTail(detourStep);
                                }
                            }
                        }
                        RECYCLE_HEAD_COORD(detour)
                        detour.RemoveAll();
                        map->SetClipRect(NULL);
                        return true;
                    }
                } else {
                    failures++;
                }
            }
        }

        if (failures == GRUNT_DETOUR_MAX_FAILURES) {
            map->SetClipRect(NULL);
            break;
        }
    }

    map->SetClipRect(NULL);

    CRect nearTarget(target.x - 4, target.y - 4, target.x + 4, target.y + 4);
    if (::PtInRect(&nearTarget, start.x, start.y)) {

        map->SetClipRect(&nearTarget);

        for (i32 dy = -1; dy < 2; dy++) {
            for (i32 dx = -1; dx < 2; dx++) {
                if (dy == 0 && dx == 0) {
                    continue;
                }
                i32 tileY = target.y + dy;
                i32 tileX = target.x + dx;

                i32 flags = map->CellFlagsAt(tileX, tileY);
                if (!IsCellPassable(
                        flags,
                        m_blockedMask
                            | IDX(CELL_FLAG_OCCUPIED | CELL_FLAG_OBJECT | CELL_FLAG_DEATH),
                        m_passableMask
                    )) {
                    continue;
                }
                CPtrList detour(10);
                b32 found = map->FindPathWithEndpointOverrides(
                    start.x,
                    start.y,
                    tileX,
                    tileY,
                    &detour,
                    false,
                    m_blockedMask | IDX(CELL_FLAG_OCCUPIED | CELL_FLAG_OBJECT | CELL_FLAG_DEATH),
                    m_passableMask
                );
                if (found != false) {

                    if (!detour.IsEmpty()) {
                        RECYCLE_HEAD_COORD(detour)
                        if (!detour.IsEmpty()) {

                            DeletePathList();

                            POSITION detourPosition = detour.GetHeadPosition();
                            while (detourPosition) {
                                route->AddTail(detour.GetNext(detourPosition));
                            }
                            detour.RemoveAll();

                            if (map->FindPathWithEndpointOverrides(
                                    tileX,
                                    tileY,
                                    target.x,
                                    target.y,
                                    &detour,
                                    true,
                                    m_blockedMask,
                                    m_passableMask
                                )) {
                                if (!detour.IsEmpty()) {
                                    RECYCLE_HEAD_COORD(detour)
                                    if (!detour.IsEmpty()) {
                                        POSITION lastPosition = detour.GetHeadPosition();
                                        while (lastPosition) {
                                            route->AddTail(detour.GetNext(lastPosition));
                                        }
                                        detour.RemoveAll();
                                    }
                                }
                            }
                            map->SetClipRect(NULL);
                            return true;
                        }
                    }
                    map->SetClipRect(NULL);
                    return false;
                }
            }
        }
    }
    map->SetClipRect(NULL);
    return false;
}

RVA(0x000588f0, 0x1ea)
void CGrunt::OnClicked(b32 isOwnedByLocalPlayer) {
    m_selectionClickResetTimer.Start(4000);
    i32 clickCount = ++m_selectionClickCount;

    if (isOwnedByLocalPlayer == false) {
        if (m_powerupType == PICKUP_GHOST) {
            return;
        }
        if (clickCount < 5) {
            PlayVoiceInView(VOICE_ENEMYSELECT);
            return;
        }
        PlayVoiceInView(VOICE_ENEMYSELECT2);
        m_selectionClickCount = 0;
        return;
    }

    if (clickCount < 5) {
        PlayVoiceInView(VOICE_ACKNOWLEDGE_SELECTGRUNT1);
        return;
    }
    if (clickCount < 10) {
        PlayVoiceInView(VOICE_ACKNOWLEDGE_SELECTGRUNT2);
        return;
    }
    m_selectionClickCount = 0;
    PlayVoiceInView(VOICE_ACKNOWLEDGE_SELECTGRUNT3);
}
