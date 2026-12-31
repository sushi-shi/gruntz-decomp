#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/Grunt.h>

#include <Bute/ButeMgr.h>
#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/ArrivalFlagsPreset.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/DirectionClassify.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateRecord.h>
#include <Gruntz/GameStateRecordLoad.h>
#include <Gruntz/GameStats.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCombat.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntCombatDirection.h>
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
#include <Gruntz/MotionState.h>
#include <Gruntz/MovingLogicSerial.h>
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
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/State.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileGrid.h>
#include <Gruntz/Timer.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <MakeRect.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <Rez/FrameClock.h>
#include <Rez/RezArchiveDir.h>
#include <Rez/RezTypeTag.h>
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

RVA_DYNINIT(0x00047740, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x00047760, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x00047790, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x000477b0, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x000477e0, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x00047800, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x00047830, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x00047850, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x00047880, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x000478a0, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x000478d0, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x000478f0, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x00047920, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x00047940, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x00047970, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x00047990, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x000479c0, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x000479e0, 0x1a, s_gruntDirCenter)

DATA(0x001e9750)
const double g_slopeNegHalf = -0.5;
DATA(0x001e9758)
const double g_slopePosHalf = 0.5;
DATA(0x001e9760)
const double s_slopePosTwo = 2.0;
DATA(0x001e9768)
const double s_slopeNegTwo = -2.0;

i32 g_movingSeed;

DATA(0x002455b0)
b32 g_traitorMode;

RVA(0x00047a10, 0x770)
CGrunt::CGrunt(CGameObject* owner) : CMovingLogic(owner, CMovingLogic::GRUNT_SCALE), CWapX(owner) {
    m_facing = s_gruntDirSouth;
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
    RECT reach;
    SET_RECT_COMPONENTS(reach, -1, -1, 1, 1);
    m_reachRect = reach;
    RECT zero;
    SET_RECT_COMPONENTS(zero, 0, 0, 0, 0);
    m_reachExclusionRect = zero;
    m_toyUseRect = zero;
    m_toyUseExclusionRect = zero;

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
    m_unusedBattleCell.Set(-1, -1);
    m_guardCommandPending = false;
    m_aiState = AISTATE_SEEK;
    m_battlezTask = BZTASK_UNASSIGNED;
    {
        CWwdSpriteObject* h = m_object;
        i32 lim = h->m_screenY + 0x186a0;
        SET_SORT_KEY_IF_CHANGED(h, lim);
    }
    m_blockedVoicePending = true;
}

RVA(0x00048360, 0x7e)
void CGrunt::OnObjectRemoved() {
    this->RecycleCoords();

    DeleteAllPayloads();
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
void CGrunt::BuildImageSetNames(i32 toyMode, i32 mobileToy) {
    if (toyMode == 0) {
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
    } else if (mobileToy != 0) {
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
void CGrunt::LoadAnimationSet(i32 toyMode, i32 mobileToy) {
    if (toyMode == 0) {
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

    if (mobileToy != 0) {
        LOAD_POSE(m_poseWalk, "_WALK");
    } else {
        LOAD_POSE(AT(m_poseToy, GRUNT_TOY1), "_TOY1");

        i32 toy1FrameCount = AT(m_poseToy, GRUNT_TOY1)->m_records.GetSize();
        LOAD_POSE(AT(m_poseToy, GRUNT_TOY2), "_TOY2");
        i32 toy2FrameCount = AT(m_poseToy, GRUNT_TOY2)->m_records.GetSize();

        if (toy1FrameCount < toy2FrameCount) {
            double frameShare =
                100.0 / (static_cast<double>(toy2FrameCount) / toy1FrameCount - -1.0)
                - g_slopeNegHalf;
            i32 frameSharePct = static_cast<i32>(frameShare);
            m_toyVariantThreshold = 100 - frameSharePct;
        } else {
            m_toyVariantThreshold = static_cast<i32>(
                (100.0 / (static_cast<double>(toy1FrameCount) / toy2FrameCount - -1.0)
                 - g_slopeNegHalf)
            );
        }
    }

    LOAD_POSE(AT(m_poseToy, GRUNT_TOY_BREAK), "_TOY-BREAK");
}

#undef LOAD_POSE

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0004a780, 0x1ec)
GruntDirectionCell* MotionEntity::GetDirectionTo(MotionEntity* other, char exact) {
    if (other == NULL) {
        return &s_gruntDirCenter;
    }
    i32 horizontalDelta = static_cast<i32>((other->m_positionX - m_positionX));
    double otherY = other->m_positionY;
    i32 verticalDelta = static_cast<i32>((m_positionY - otherY));
    if (horizontalDelta == 0) {
        if (verticalDelta > 0) {
            return &s_gruntDirNorth;
        }
        if (verticalDelta < 0) {
            return &s_gruntDirSouth;
        }
        return &s_gruntDirCenter;
    }

    char onCell = exact;
    if (onCell) {
        onCell =
            (static_cast<i32>(m_positionX) == m_gridX && static_cast<i32>(m_positionY) == m_gridY)
                ? 1
                : 0;
    }
    double ratio = static_cast<double>(verticalDelta) / static_cast<double>(horizontalDelta);

    if (verticalDelta >= 0 && horizontalDelta > 0) {
        if (onCell) {
            return &s_gruntDirNorthEast;
        }
        if (ratio <= g_slopePosHalf) {
            return &s_gruntDirEast;
        }
        if (ratio <= s_slopePosTwo) {
            return &s_gruntDirNorthEast;
        }
        return &s_gruntDirNorth;
    }
    if (verticalDelta >= 0 && horizontalDelta < 0) {
        if (onCell) {
            return &s_gruntDirNorthWest;
        }
        if (ratio <= s_slopeNegTwo) {
            return &s_gruntDirNorth;
        }
        if (ratio <= g_slopeNegHalf) {
            return &s_gruntDirNorthWest;
        }
        return &s_gruntDirWest;
    }
    if (verticalDelta <= 0 && horizontalDelta > 0) {
        if (onCell) {
            return &s_gruntDirSouthEast;
        }
        if (ratio <= s_slopeNegTwo) {
            return &s_gruntDirSouth;
        }
        if (ratio <= g_slopeNegHalf) {
            return &s_gruntDirSouthEast;
        }
        return &s_gruntDirEast;
    }

    if (onCell) {
        return &s_gruntDirSouthWest;
    }
    if (ratio <= g_slopePosHalf) {
        return &s_gruntDirWest;
    }
    if (ratio <= s_slopePosTwo) {
        return &s_gruntDirSouthWest;
    }
    return &s_gruntDirSouth;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0004a9f0, 0x1aa)
i32 CGrunt::IntersectsTileObjectAxes() {
    CGrunt* tgt = m_triggerMgr->FindAtPixel(m_object->m_screenX, m_object->m_screenY);
    if (tgt == NULL) {
        return 0;
    }
    RECT r;
    CopyRect(&r, &tgt->m_wwdObject->m_area);
    CGameObject* th = tgt->GetSpriteObject();
    OffsetRect(&r, th->m_screenX, th->m_screenY);

    POINT a, b;

    SET_POINT_COMPONENTS(b, m_object->m_screenX, m_object->m_screenY - 0x3e8);
    SET_POINT_COMPONENTS(a, m_object->m_screenX, m_object->m_screenY + 0x3e8);
    if (RectSegProbe(&r, &b, &a)) {
        return 1;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 0x3e8, m_object->m_screenY);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 0x3e8, m_object->m_screenY);
    if (RectSegProbe(&r, &b, &a)) {
        return 1;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 0x3e8, m_object->m_screenY - 0x3e8);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 0x3e8, m_object->m_screenY + 0x3e8);
    if (RectSegProbe(&r, &b, &a)) {
        return 1;
    }

    SET_POINT_COMPONENTS(b, m_object->m_screenX - 0x3e8, m_object->m_screenY + 0x3e8);
    SET_POINT_COMPONENTS(a, m_object->m_screenX + 0x3e8, m_object->m_screenY - 0x3e8);
    return RectSegProbe(&r, &b, &a) != 0;
}

// @early-stop
RVA(0x0004ac10, 0x402)
void CGrunt::SetFacing(i32 unused, GruntDirectionCell facing) {
    static_cast<void>(unused);
    if (SameGruntDirection(&m_facing, &facing)) {
        return;
    }

    bool eq;
    eq = IsAnimationAct("F");
    if (eq) {
        return;
    }
    bool ne;
    ne = IsNotAnimationAct("D");
    if (ne) {
        eq = IsAnimationAct("A");
        if (!eq) {
            eq = IsAnimationAct("K");
            if (!eq) {
                eq = IsAnimationAct("E");
                if (eq) {

                    SwitchAnimation(m_poseAttackIdle);
                    {
                        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
                        const char* nm = FacingData()->AttackName().GetBuffer(0);
                        SetImageFrameByName(nm, frame);
                    }
                    goto store;
                }
                eq = IsAnimationAct("I");
                if (!eq) {
                    eq = IsAnimationAct("M");
                    if (!eq) {
                        goto walk;
                    }
                }

                m_facing = facing;
                SwitchAnimation(AT(m_poseIdle, GRUNT_IDLE2));
                ResetIdleAnimation(1, 0, 0);
                return;
            }
        }

        SwitchAnimationAndMaybeAdvance(AT(m_poseIdle, GRUNT_IDLE1), 0);
        {
            DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
            const char* nm = DirectionData(facing)->IdleName().GetBuffer(0);
            SetImageFrameByName(nm, frame);
        }
        goto store;
    }

walk:

    SwitchAnimation(m_poseWalk);
    {
        const char* nm = DirectionData(facing)->WalkName().GetBuffer(0);
        SetImageSetByName(nm);
    }

store:
    m_facing = facing;
}

// @early-stop
RVA(0x0004b130, 0xc8)
i32 CGrunt::Select() {
    if (m_selected != false) {
        return 1;
    }

    if (m_guarding != false && g_gameReg->GetGameMode() == GAMEMODE_MULTIPLAYER) {
        m_triggerMgr->EnqueueGuardEnd(m_playerIndex, m_unitIndex);
    } else if (m_guarding != false) {
        END_GUARD(this);
    }
    CreateSelectedSprite();
    CreateHealthSprite();
    CreateToySprite();
    CreateStaminaSprite();
    CreateToyTimeSprite();
    CreateWingzTimeSprite();
    m_selected = true;
    return 1;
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
i32 CGrunt::MoveToTile(
    i32 col,
    i32 row,
    i32 arrivalAction,
    i32 blockedMask,
    i32 clearEndpointFlags,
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
i32 CGrunt::MoveTo(
    i32 pxX,
    i32 pxY,
    i32 arrivalAction,
    i32 blockedMask,
    i32 clearEndpointFlags,
    i32 extraPassableMask
) {
    Coord* tail;
    Coord lastTile, targetTile;
    i32 passableMask, cnt, headFlags, lastFlags, hit;
    i32 reinit;
    i32 nudged;
    RockNeighborMask free4;
    i32 step, acc, err, walkX, walkY, blocked;
    i32 saved[3][3];
    i32 sx, sy;
    bool eq;

    m_pendingTrigger = false;
    eq = IsNotAnimationAct("D");
    if (!eq && pxX == m_entrancePx.m_x && pxY == m_entrancePx.m_y) {
        goto commitPhase;
    }

    this->RecycleCoords();
    lastTile = ScreenTile(LastTilePx());
    targetTile.Set(pxX, pxY);
    ScreenTile(&targetTile);
    if (blockedMask == -1) {
        blockedMask = m_arrivalFlags;
    }
    m_arrivalTargetPx.Set(pxX, pxY);
    passableMask = extraPassableMask | m_passableMask;
    if (g_gameReg->GetTileGrid()->FindPathWithEndpointOverrides(
            lastTile.m_x,
            lastTile.m_y,
            targetTile.m_x,
            targetTile.m_y,
            GetCoordList(),
            clearEndpointFlags,
            blockedMask,
            passableMask
        )
        != 0) {
        if (!CoordsEmpty()) {
            RecycleHeadCoord();
        }
    pathGate:
        reinit = 1;
        cnt = CoordCount();
        if (cnt == 0) {
            goto commitEntrance;
        }
        tail = GetHeadCoord();
        headFlags = g_gameReg->GetTileGrid()->CellFlagsAt(tail->m_x, tail->m_y);
        lastFlags = g_gameReg->GetTileGrid()->CellFlagsAt(lastTile.m_x, lastTile.m_y);
        if ((lastFlags & 0x80) != 0) {
            goto commitEntrance;
        }
        if ((headFlags & BRICKZ_CELL_OCCUPIED) == 0) {
            hit = headFlags & blockedMask;
            if ((hit & BRICKZ_CELL_OCCUPIED) == 0) {
                if (hit == 0) {
                    goto commitEntrance;
                }
                if ((headFlags & passableMask) != 0) {
                    goto commitEntrance;
                }
            }
        }
        if (cnt == 1 && m_arrivalPending == false) {

            SetEntrancePos(1, 1);
            if (m_object->m_screenX == m_lastTilePx.m_x
                && m_lastTilePx.m_y == m_object->m_screenY) {
                FaceTowardTile(targetTile.m_x, targetTile.m_y);
            }
            return 0;
        }
        if (m_aiType == AI_BATTLEZ_PATH) {
            reinit = 0;
            goto commitEntrance;
        }
        {

            CPtrList probe(10);
            if (g_gameReg->GetTileGrid()->FindPathWithEndpointOverrides(
                    lastTile.m_x,
                    lastTile.m_y,
                    targetTile.m_x,
                    targetTile.m_y,
                    &probe,
                    clearEndpointFlags,
                    blockedMask | BRICKZ_CELL_OCCUPIED,
                    passableMask
                ) != 0
                && !probe.IsEmpty()) {
                if (probe.GetCount() <= cnt + 3) {
                    g_coordPool.Push(probe.RemoveHead());
                    this->RecycleCoords();
                    AppendCoords(probe);
                } else {
                    RecycleCoordList(probe);
                }
                probe.RemoveAll();
            }
        }
    commitEntrance:
        m_entrancePx.Set(pxX, pxY);
        if (reinit != 0) {
            StartWalkAnimation();
        }
    commitPhase:
        m_arrivalAction = arrivalAction;
        return 1;
    }

    nudged = 0;

    CMapMgr* grid = g_gameReg->GetTileGrid();
    if (grid->CellTypeAt(targetTile.m_x, targetTile.m_y) != TILEKIND_GIANT_ROCK) {
        goto nudgeDone;
    }
    free4 = (grid->CellTypeAt(targetTile.m_x, targetTile.m_y + 1) == TILEKIND_GIANT_ROCK)
                ? ROCKADJ_BELOW
                : ROCKADJ_NONE;
    free4 |= (grid->CellTypeAt(targetTile.m_x, targetTile.m_y - 1) == TILEKIND_GIANT_ROCK)
                 ? ROCKADJ_ABOVE
                 : ROCKADJ_NONE;
    free4 |= (grid->CellTypeAt(targetTile.m_x + 1, targetTile.m_y) == TILEKIND_GIANT_ROCK)
                 ? ROCKADJ_RIGHT
                 : ROCKADJ_NONE;
    free4 |= (grid->CellTypeAt(targetTile.m_x - 1, targetTile.m_y) == TILEKIND_GIANT_ROCK)
                 ? ROCKADJ_LEFT
                 : ROCKADJ_NONE;
    switch (free4) {
        case ROCKADJ_RIGHT | ROCKADJ_BELOW:
            targetTile.m_x++;
            targetTile.m_y++;
            break;
        case ROCKADJ_RIGHT | ROCKADJ_ABOVE:
            targetTile.m_x++;
            targetTile.m_y--;
            break;
        case ROCKADJ_RIGHT | ROCKADJ_ABOVE | ROCKADJ_BELOW:
            targetTile.m_x++;
            break;
        case ROCKADJ_LEFT | ROCKADJ_BELOW:
            targetTile.m_x--;
            targetTile.m_y++;
            break;
        case ROCKADJ_LEFT | ROCKADJ_ABOVE:
            targetTile.m_x--;
            targetTile.m_y--;
            break;
        case ROCKADJ_LEFT | ROCKADJ_ABOVE | ROCKADJ_BELOW:
            targetTile.m_x--;
            break;
        case ROCKADJ_LEFT | ROCKADJ_RIGHT | ROCKADJ_BELOW:
            targetTile.m_y++;
            break;
        case ROCKADJ_LEFT | ROCKADJ_RIGHT | ROCKADJ_ABOVE:
            targetTile.m_y--;
            break;
        default:
            break;
    }

    for (sy = targetTile.m_y - 1; sy < targetTile.m_y + 2; sy++) {
        for (sx = targetTile.m_x - 1; sx < targetTile.m_x + 2; sx++) {
            saved[sx - targetTile.m_x + 1][sy - targetTile.m_y + 1] =
                grid->CellFlagsAtUnchecked(sx, sy);
            grid->CellFlagsAtUnchecked(sx, sy) = 0;
        }
    }
    grid = g_gameReg->GetTileGrid();
    if (grid->FindPathWithEndpointOverrides(
            lastTile.m_x,
            lastTile.m_y,
            targetTile.m_x,
            targetTile.m_y,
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
                nudged = 1;
                tail = GetTailCoord();
                pxX = tail->m_x * TILE_SIZE_PX + TILE_HALF_PX;
                pxY = tail->m_y * TILE_SIZE_PX + TILE_HALF_PX;
            }
        }
    }
    for (sy = targetTile.m_y - 1; sy < targetTile.m_y + 2; sy++) {
        for (sx = targetTile.m_x - 1; sx < targetTile.m_x + 2; sx++) {
            grid->CellFlagsAtUnchecked(sx, sy) =
                saved[sx - targetTile.m_x + 1][sy - targetTile.m_y + 1];
        }
    }
    if (0 != nudged) {
        if (CoordCount() == 1 && arrivalAction == IDX(PICKUP_BOOMERANG)
            && m_activePickupType == PICKUP_GAUNTLETZ) {
            m_triggerMgr->UseEquippedToolAt(m_playerIndex, m_unitIndex, pxX, pxY);
            SetEntrancePos(1, 1);
            return 1;
        }
    }
    m_arrivalTargetPx.Set(pxX, pxY);
nudgeDone:
    if (nudged != 0) {
        goto pathGate;
    }
    if (AI_NONE != m_aiType) {
        SetEntrancePos(1, 1);
        return 0;
    }
    if (lastTile == targetTile) {
        goto reCommit;
    }

    blocked = 0;
    walkX = targetTile.m_x;
    walkY = targetTile.m_y;
    if (abs(targetTile.m_x - lastTile.m_x) > abs(targetTile.m_y - lastTile.m_y)) {
        step = ((targetTile.m_y - lastTile.m_y) << 16) / abs(targetTile.m_x - lastTile.m_x);
        CMapMgr* lineGrid = g_gameReg->GetTileGrid();
        acc = lastTile.m_y << 16;
        sx = lastTile.m_x;
        if (targetTile.m_x - lastTile.m_x > 0) {
            while (blocked == 0) {
                sy = acc >> 16;
                err = lineGrid->CellFlagsAt(sx, sy);
                if ((blockedMask & err) != 0 && (m_passableMask & err) == 0) {
                    blocked = 1;
                } else {
                    walkX = sx;
                    walkY = sy;
                }
                acc += step;
                sx++;
            }
        } else {
            while (blocked == 0) {
                sy = acc >> 16;
                err = lineGrid->CellFlagsAt(sx, sy);
                if ((blockedMask & err) != 0 && (m_passableMask & err) == 0) {
                    blocked = 1;
                } else {
                    walkX = sx;
                    walkY = sy;
                }
                acc += step;
                sx--;
            }
        }
    } else {
        step = ((targetTile.m_x - lastTile.m_x) << 16) / abs(targetTile.m_y - lastTile.m_y);
        CMapMgr* lineGrid = g_gameReg->GetTileGrid();
        acc = lastTile.m_x << 16;
        sy = lastTile.m_y;
        if (targetTile.m_y - lastTile.m_y > 0) {
            while (blocked == 0) {
                sx = acc >> 16;
                err = lineGrid->CellFlagsAt(sx, sy);
                if ((blockedMask & err) != 0 && (m_passableMask & err) == 0) {
                    blocked = 1;
                } else {
                    walkY = sy;
                    walkX = sx;
                }
                acc += step;
                sy++;
            }
        } else {
            while (blocked == 0) {
                sx = acc >> 16;
                err = lineGrid->CellFlagsAt(sx, sy);
                if ((blockedMask & err) != 0 && (m_passableMask & err) == 0) {
                    blocked = 1;
                } else {
                    walkY = sy;
                    walkX = sx;
                }
                acc += step;
                sy--;
            }
        }
    }
    if (walkX != lastTile.m_x || lastTile.m_y != walkY) {
        goto reProbe;
    }
reCommit:
    SetEntrancePos(1, 1);
    if (m_arrivalPending == false) {
        return 0;
    }
    m_arrivalAction = arrivalAction;
    return arrivalAction != 0;

reProbe:
    pxX = walkX * TILE_SIZE_PX + TILE_HALF_PX;
    pxY = walkY * TILE_SIZE_PX + TILE_HALF_PX;
    clearEndpointFlags = 1;
    if (g_gameReg->GetTileGrid()->FindPathWithEndpointOverrides(
            lastTile.m_x,
            lastTile.m_y,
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
        goto pathGate;
    }
    SetEntrancePos(1, 1);
    if (IsGruntAtSavedScreenPos(this) != 0) {
        FaceTowardTile(walkX, walkY);
    }
    if (m_arrivalPending == false) {
        return 0;
    }
    m_arrivalAction = arrivalAction;
    return arrivalAction != 0;
}

RVA(0x0004c170, 0xbe7)
i32 CGrunt::StepGruntMovement() {
    Coord destination;
    Coord currentTile;
    GruntDirectionCell moveDirection;
    Coord targetPixel;
    i32 destinationFlags;
    i32 usingToob, usingWingz, usingSpring;
    i32 targetTileX, targetTileY;
    CGruntzMapMgr* tileGrid;

    {
        Coord destinationPixel = EntrancePx();
        if (m_lastTilePx.m_x == destinationPixel.m_x && m_lastTilePx.m_y == destinationPixel.m_y) {
            return 1;
        }
    }
    if (m_aiType == AI_BATTLEZ_PATH) {
        CBattlezAiController* slot = g_gameReg->GetPlayer(m_playerIndex).GetBattlezAiController();
        if (slot != NULL && slot->ValidateUnitPath(this) == 0) {
            SetEntrancePos(1, 1);
            return 0;
        }
    }
    if (CoordsEmpty()) {
        goto stopWithoutPath;
    }
    if (m_aiType != AI_BATTLEZ_PATH) {
        Coord* pathCoord = RemoveHeadCoord();
        destination = *pathCoord;
        g_coordPool.Push(pathCoord);
    } else {
        Coord* pathCoord = GetHeadCoord();
        destination = *pathCoord;
    }

    currentTile = ScreenTile(this);
    moveDirection = MovementDirection(currentTile, destination);

    targetPixel.Set(
        (destination.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
        (destination.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
    );
    tileGrid = g_gameReg->m_tileGrid;
    targetTileX = targetPixel.m_x >> TILE_SHIFT_PX;
    targetTileY = targetPixel.m_y >> TILE_SHIFT_PX;
    destinationFlags = tileGrid->CellFlagsAt(targetTileX, targetTileY);

    {
        EnemyAiType st = m_aiType;
        i32 blockMove = 1;
        if (st == AI_OBJECTGUARD) {
            if (((m_defenderPx.m_x ^ targetPixel.m_x) & 0xffffffe0) == 0
                && ((m_defenderPx.m_y ^ targetPixel.m_y) & 0xffffffe0) == 0) {
                blockMove = 0;
            }
        }
        if (blockMove != 0 && !(destinationFlags & BRICKZ_CELL_OCCUPIED)) {
            i32 mask = m_arrivalFlags & destinationFlags;
            if (!(mask & BRICKZ_CELL_OCCUPIED)) {
                if (mask == 0) {
                    goto prepareTraversal;
                }
                if (destinationFlags & m_passableMask) {
                    goto prepareTraversal;
                }
            }
        }
    }
    if (m_busy == false) {
        i32 lastTileX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 lastTileY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 lastCellFlags = tileGrid->CellFlagsAt(lastTileX, lastTileY);
        if (!(lastCellFlags & 0x80)) {
            if (m_aiType == AI_BATTLEZ_PATH) {
                goto stopBlockedMovement;
            }
            if (CoordsEmpty()) {
                goto stopBlockedMovement;
            }
            {
                i32 mask = m_arrivalFlags & destinationFlags;
                if (mask & BRICKZ_CELL_OCCUPIED) {
                    goto stopBlockedMovement;
                }
                if (mask != 0 && !(destinationFlags & m_passableMask)) {
                    goto stopBlockedMovement;
                }
            }
            if (!(destinationFlags & BRICKZ_CELL_OCCUPIED)) {
                goto prepareTraversal;
            }
            {
                Coord* node = g_coordPool.Pop();
                node->Set(targetTileX, targetTileY);
                AddHeadCoord(node);
            }
            if (PathScan() == 0) {
                SetFacing(0x3e8, moveDirection);
                SetEntrancePos(1, 0);
                return 0;
            }

            if (CoordsEmpty()) {
                goto stopBlockedMovement;
            }
            {
                Coord* pathCoord = GetHeadCoord();
                i32 cx = pathCoord->m_x;
                i32 cy = pathCoord->m_y;
                targetPixel.Set(
                    (cx << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (cy << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                Coord current = ScreenTile(this);
                moveDirection = MovementDirection(current, *pathCoord);
                CGruntzMapMgr* tileGrid = g_gameReg->m_tileGrid;
                if (tileGrid->CellFlagsAtUnchecked(cx, cy) & BRICKZ_CELL_OCCUPIED) {
                    SetFacing(0x3e8, moveDirection);
                    SetEntrancePos(1, 0);
                    return 0;
                }
                Coord* consumedCoord = RemoveHeadCoord();
                g_coordPool.Push(consumedCoord);
                goto prepareTraversal;
            }
        }
    }

    if ((destinationFlags & BRICKZ_CELL_OCCUPIED) && !(destinationFlags & 0x80)) {
        i32 owner = tileGrid->OccupantAt(targetTileX, targetTileY);
        m_triggerMgr->StartUnitDeath(
            GruntIdentity::UnpackPlayerIndex(owner),
            GruntIdentity::UnpackUnitIndex(owner),
            DEATH_SQUASH,
            m_playerIndex
        );
    }

prepareTraversal:
    if (m_aiType == AI_BATTLEZ_PATH && !CoordsEmpty()) {
        Coord* pathCoord = RemoveHeadCoord();
        g_coordPool.Push(pathCoord);
    }
    if (destinationFlags & 0x80) {
        m_busy = true;
    } else {
        if (IsNotAnimationAct("L")) {
            m_busy = false;
        }
    }

    usingToob = 0;
    usingWingz = 0;
    usingSpring = 0;
    if (m_activePickupType == PICKUP_TOOB) {
        usingToob = 1;
    } else if (m_activePickupType == PICKUP_WINGZ) {
        usingWingz = 1;
    } else if (m_activePickupType == PICKUP_SPRING) {
        usingSpring = 1;
    }
    if (usingSpring == 0) {
        goto commitMovement;
    }

    if (!(destinationFlags & 0x1400)) {
        if (!(destinationFlags & 0x2)) {
            goto commitMovement;
        }
    }
    if (targetPixel.m_x == m_entrancePx.m_x && targetPixel.m_y == m_entrancePx.m_y) {
        if ((destinationFlags & BRICKZ_BLOCKED_MASK) == 0) {
            goto validateSpringStep;
        }
        goto stopBlockedMovement;
    }
    {
        Coord beyondPixel;
        beyondPixel.Set(
            targetPixel.m_x * 2 - m_lastTilePx.m_x,
            targetPixel.m_y * 2 - m_lastTilePx.m_y
        );
        i32 beyondTileX = beyondPixel.m_x >> TILE_SHIFT_PX;
        i32 beyondTileY = beyondPixel.m_y >> TILE_SHIFT_PX;
        CGruntzMapMgr* tileGrid = g_gameReg->m_tileGrid;
        i32 beyondCellFlags = tileGrid->CellFlagsAt(beyondTileX, beyondTileY);
        if (beyondCellFlags & 0x20000939) {
            goto stopBlockedMovement;
        }
        if (!CoordsEmpty() && m_aiType != AI_BATTLEZ_PATH) {
            Coord* pathCoord = RemoveHeadCoord();
            if (pathCoord->m_x == beyondTileX && pathCoord->m_y == beyondTileY) {
                g_coordPool.Push(pathCoord);
            } else {
                AddHeadCoord(pathCoord);
            }
        }
        PLAY_GRUNT_CUE_IN_VIEW(8);
        targetPixel = beyondPixel;
    }

validateSpringStep: {
    i32 lastTileX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    targetTileX = targetPixel.m_x >> TILE_SHIFT_PX;
    i32 lastTileY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    targetTileY = targetPixel.m_y >> TILE_SHIFT_PX;
    CGruntzMapMgr* tileGrid = g_gameReg->m_tileGrid;
    if (tileGrid->CanStepBetween(
            lastTileX,
            lastTileY,
            targetTileX,
            targetTileY,
            m_arrivalFlags,
            m_passableMask
        )
        == 0) {
        goto stopBlockedMovement;
    }
    goto commitMovement;
}

stopBlockedMovement:
    SetFacing(0x3e8, moveDirection);
    SetEntrancePos(1, 1);
    return 0;

commitMovement:
    m_reserved210 = 0;
    m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
    m_coordRetryCount = 0;
    SetFacing(0x3e8, moveDirection);
    {
        m_commitPx = m_lastTilePx;
        g_gameReg->GetTileGrid()->ReleaseCellOccupancy(
            m_lastTilePx.m_x >> TILE_SHIFT_PX,
            m_lastTilePx.m_y >> TILE_SHIFT_PX
        );

        targetTileX = targetPixel.m_x >> TILE_SHIFT_PX;
        targetTileY = targetPixel.m_y >> TILE_SHIFT_PX;
        CGruntzMapMgr* occupancyGrid = g_gameReg->m_tileGrid;
        occupancyGrid->AcquireCellOccupancy(targetTileX, targetTileY, m_playerIndex, m_unitIndex);

        m_lastTilePx = targetPixel;
        ComputeFacing(1.0);
    }
    m_arrivalPending = true;
    if (usingToob) {
        if (destinationFlags & 0x100) {
            if (m_toobWaterMode != false) {
                goto movementStarted;
            }
        } else {
            if (m_toobWaterMode == false) {
                return 1;
            }
        }
        StartToolUseAnimation(targetTileX, targetTileY);
        return 1;
    }
    if (usingWingz) {
        if (!(destinationFlags & 0xd02)) {
            return 1;
        }
        if (m_wingzEnabled != false) {
            goto movementStarted;
        }
        SetWingzEnabled(true);
        return 1;
    }
    if (usingSpring) {
        SwitchAnimation(m_poseWalk);
        return 1;
    }
    return 1;

stopWithoutPath:
    SetEntrancePos(1, 1);
    return 0;

movementStarted:
    return 1;
}

RVA(0x0004d060, 0x98)
void CGrunt::SetEntrancePos(i32 clearArrivalState, i32 recycleRoute) {
    m_reserved210 = 0;
    m_entrancePx = m_lastTilePx;
    if (clearArrivalState) {
        m_arrivalAction = 0;
        m_actionTargetsGrunt = false;
    }
    if (recycleRoute && m_aiType != AI_BATTLEZ_PATH && !CoordsEmpty()) {
        this->RecycleCoords();
    }
}

RVA(0x0004d130, 0xb5)
i32 CGrunt::CreateHealthSprite() {
    if (m_healthSprite || m_health <= 0) {
        return 0;
    }

    m_healthSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 0x19,
        SORTKEY_GRUNT_HUD,
        "GruntHealthSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_healthSprite->GetLogicRecord()->Dispatch(m_healthSprite);

    CLogicRecord* record = m_healthSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity, m_health)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_healthSprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d220, 0x9c)
i32 CGrunt::CreateToySprite() {
    if (m_toySprite) {
        return 0;
    }

    m_toySprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 0x19,
        SORTKEY_GRUNT_HUD,
        "GruntToySprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_toySprite->GetLogicRecord()->Dispatch(m_toySprite);

    CLogicRecord* record = m_toySprite->GetLogicRecord();
    CGruntToySprite* logic = static_cast<CGruntToySprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toySprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d2f0, 0xb4)
i32 CGrunt::CreateStaminaSprite() {
    if (m_staminaSprite || m_stamina == STAMINA_FULL) {
        return 0;
    }

    m_staminaSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 0x20,
        SORTKEY_GRUNT_HUD,
        "GruntStaminaSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_staminaSprite->GetLogicRecord()->Dispatch(m_staminaSprite);

    CLogicRecord* record = m_staminaSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity, m_stamina)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_staminaSprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d3e0, 0xf5)
i32 CGrunt::CreateToyTimeSprite() {
    if (m_toyTimeSprite || m_toyTime == 0) {
        return 0;
    }

    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)

    m_toyTimeSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 0x20,
        SORTKEY_GRUNT_HUD,
        "GruntToyTimeSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_toyTimeSprite->GetLogicRecord()->Dispatch(m_toyTimeSprite);

    CLogicRecord* record = m_toyTimeSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity, m_toyTime)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_toyTimeSprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d520, 0xe3)
i32 CGrunt::CreateWingzTimeSprite() {
    if (m_wingzTimeSprite || m_wingzEnabled == false || m_wingzTime == 0) {
        return 0;
    }

    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)

    m_wingzTimeSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY - 0x26,
        SORTKEY_GRUNT_HUD,
        "GruntWingzTimeSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_wingzTimeSprite->GetLogicRecord()->Dispatch(m_wingzTimeSprite);

    CLogicRecord* record = m_wingzTimeSprite->GetLogicRecord();
    CGruntHealthSprite* logic = static_cast<CGruntHealthSprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity, m_wingzTime)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_wingzTimeSprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d650, 0xa1)
i32 CGrunt::CreatePowerupSprite(i32 powerupId) {
    if (m_powerupSprite) {
        return 0;
    }

    m_powerupSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        0x15,
        "GruntPowerupSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_powerupSprite->GetLogicRecord()->Dispatch(m_powerupSprite);

    CLogicRecord* record = m_powerupSprite->GetLogicRecord();
    CGruntPowerupSprite* logic = static_cast<CGruntPowerupSprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity, powerupId)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_powerupSprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d730, 0x96)
i32 CGrunt::CreateSelectedSprite() {
    if (m_selectedSprite) {
        return 0;
    }

    m_selectedSprite = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        0x14,
        "GruntSelectedSprite",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    m_selectedSprite->GetLogicRecord()->Dispatch(m_selectedSprite);

    CLogicRecord* record = m_selectedSprite->GetLogicRecord();
    CGruntSelectedSprite* logic = static_cast<CGruntSelectedSprite*>(record->UserLogic());
    GruntIdentity identity = {m_playerIndex, m_unitIndex};
    if (!logic->BindToGrunt(identity)) {
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_selectedSprite = NULL;
        return 0;
    }
    return 1;
}

RVA(0x0004d800, 0x440)
i32 CGrunt::Place(
    class CTriggerMgr* board,
    i32 playerIndex,
    i32 unitIndex,
    PickupType colorIndex,
    PickupType typeKind,
    i32 carriedToyType,
    EnemyAiType aiType,
    i32 defenderRadiusMinusOne,
    i32 defenderQueuePosition,
    i32 defenderPickupType,
    RECT* span,
    GruntEntranceMode entranceMode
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
    m_aiType = aiType;
    m_brickPickupType = PICKUP_BROWNBRICK;
    m_playerIndex = playerIndex;
    m_defenderQueuePosition = defenderQueuePosition;
    m_unitIndex = unitIndex;
    m_arrivalCell.Set(-1, -1);
    m_defenderPickupType = static_cast<PickupType>(defenderPickupType);
    m_defenderRadius = defenderRadiusMinusOne + 1;
    m_arrivalRerollTiming.Clear();
    m_holdTiming.Clear();
    m_colorIndex = colorIndex;
    m_triggerMgr = board;
    m_daFlag = 1;
    m_arrivalAction = 0;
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
    ApplyPickup(typeKind, 1, 0, 0);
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
        StartEntranceAnimation(entranceMode);
        return 1;
    }

    g_gameReg->GetTileGrid()->AcquireCellOccupancy(
        m_lastTilePx.m_x >> TILE_SHIFT_PX,
        m_lastTilePx.m_y >> TILE_SHIFT_PX,
        m_playerIndex,
        m_unitIndex
    );
    m_busy = false;
    ReadConfigFromButeMgr();
    BuildImageSetNames(0, 0);
    LoadAnimationSet(0, 0);
    ResetIdleAnimation(1, 0, 0);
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
                m_defenderPx = *defender.Set(
                    (defenderQueuePosition << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (defenderPickupType << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                MoveTo(defender.m_x, defender.m_y - TILE_SIZE_PX, 0, -1, 1, 0);
            }
            break;
        case AI_DEFENDER:
        case AI_BOMBER:
            m_defenderPx = m_lastTilePx;
            break;
    }
    return 1;
}

RVA(0x0004dd50, 0x2400)
i32 CGrunt::ApplyPickup(PickupType pickupType, i32 fresh, i32 scrollSpell, i32 defer) {
    if (pickupType == PICKUP_INVALID) {
        goto fail;
    }
    if (m_powerupType == GRUNT_CONVERSION) {
        goto fail;
    }
    if (m_powerupType == GRUNT_DEATHTOUCH) {
        goto fail;
    }
    if (fresh == 0) {
        if (m_busy != false) {
            goto fail;
        }
        if (IsNotAnimationAct("A")) {
            if (IsNotAnimationAct("D")) {
                goto fail;
            }
        }
    }
    if (m_activePickupType == pickupType) {
        if (pickupType != PICKUP_WINGZ) {
            return 1;
        }
        m_wingzTime = 0x64;
        SetWingzEnabled(m_wingzEnabled);
        return 1;
    }
    if (defer == 0) {
        if (FinishActiveAction() != 0) {
            if (m_powerupType == GRUNT_CONVERSION) {
                goto fail;
            }
            if (m_powerupType == GRUNT_DEATHTOUCH) {
                goto fail;
            }
            if (m_activePickupType == pickupType) {
                if (pickupType != PICKUP_WINGZ) {
                    return 1;
                }
                m_wingzTime = 0x64;
                SetWingzEnabled(m_wingzEnabled);
                return 1;
            }
        }
    }
    if (m_toobWaterMode != false) {
        goto fail;
    }
    if (pickupType != PICKUP_WINGZ) {
        ClearWingz();
    }
    fresh = 0;
    defer = 0;
    if (m_activePickupType < PICKUP_EQUIPPABLE_END) {
        m_savedToolType = m_activePickupType;
    }
    switch (pickupType) {
        case PICKUP_NONE: {
            m_animSetName = "NORMALGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BOMB: {
            m_animSetName = "BOMBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BOOMERANG: {
            m_animSetName = "BOOMERANGGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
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
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_CLUB: {
            m_animSetName = "CLUBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GAUNTLETZ: {
            m_animSetName = "GAUNTLETZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GLOVEZ: {
            m_animSetName = "GLOVEZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GOOBER: {
            m_animSetName = "GOOBERGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            if (m_aiType == AI_BATTLEZ_PATH) {
                if (m_battlezTask != BZTASK_ADVANCE) {
                    this->RecycleCoords();
                    DeleteAllPayloads();
                    i32* mem = new i32[0xb];
                    i32* payload;
                    if (mem != NULL) {
                        memset(mem, 0, 0x2c);
                        payload = mem;
                    } else {
                        payload = NULL;
                    }
                    payload[0] = 9;
                    m_payloads.AddHead(payload);
                }
            }
            break;
        }
        case PICKUP_GRAVITYBOOTZ: {
            m_animSetName = "GRAVITYBOOTZGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0x400;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_GUNHAT: {
            m_animSetName = "GUNHATGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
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
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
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
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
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
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SHOVEL: {
            m_animSetName = "SHOVELGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SPRING: {
            m_animSetName = "SPRINGGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0x1000;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SPY: {
            m_animSetName = "SPYGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_SWORD: {
            m_animSetName = "SWORDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_TIMEBOMB: {
            m_animSetName = "TIMEBOMBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_TOOB: {
            m_animSetName = "TOOBGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_toobWaterMode = false;
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0x100;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WAND: {
            m_animSetName = "WANDGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_WARPSTONE: {
            m_animSetName = "WARPSTONEGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            m_passableMask = 0;
            m_toolConfigured = false;
            break;
        }
        case PICKUP_WELDER: {
            m_animSetName = "WELDERGRUNT";
            LOAD_GRUNT_TOOL_REACH()
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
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
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            if (m_aiType == AI_DEFENDER) {
                m_defenderRadius = 1;
            }
            m_passableMask = 0xd02;
            m_wingzEnabled = false;
            m_wingzTime = 0x64;
            m_toolConfigured = true;
            break;
        }
        case PICKUP_BABYWALKER: {
            ResetToyMovement();
            m_animSetName = "BABYWALKERGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            defer = 1;
            break;
        }
        case PICKUP_BEACHBALL: {
            ResetToyMovement();
            m_animSetName = "BEACHBALLGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            break;
        }
        case PICKUP_BIGWHEEL: {
            ResetToyMovement();
            m_animSetName = "BIGWHEELGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            defer = 1;
            break;
        }
        case PICKUP_GOKART: {
            ResetToyMovement();
            m_animSetName = "GOKARTGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            defer = 1;
            break;
        }
        case PICKUP_JACKINTHEBOX: {
            ResetToyMovement();
            m_animSetName = "JACKINTHEBOXGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            break;
        }
        case PICKUP_JUMPROPE: {
            ResetToyMovement();
            m_animSetName = "JUMPROPEGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            break;
        }
        case PICKUP_POGOSTICK: {
            ResetToyMovement();
            m_animSetName = "POGOSTICKGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            defer = 1;
            break;
        }
        case PICKUP_SCROLL: {
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_activeSpell = scrollSpell;
            m_passableMask = 0;
            m_animSetName = "SCROLLGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            break;
        }
        case PICKUP_SQUEAKTOY: {
            ResetToyMovement();
            m_animSetName = "SQUEAKTOYGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            break;
        }
        case PICKUP_YOYO: {
            ResetToyMovement();
            m_animSetName = "YOYOGRUNT";
            if (IsAnimationAct("D")) {
                ConsiderArrival(0);
            }
            fresh = 1;
            break;
        }
        case PICKUP_HEALTH1: {
            i32 h = g_buteMgr.GetInt("Powerupz", "Health1", 0x19) + m_health;
            m_health = min(h, HEALTH_FULL);
            return 1;
        }
        case PICKUP_HEALTH2: {
            i32 h = g_buteMgr.GetInt("Powerupz", "Health2", 0x19) + m_health;
            m_health = min(h, HEALTH_FULL);
            return 1;
        }
        case PICKUP_HEALTH3: {
            i32 h = g_buteMgr.GetInt("Powerupz", "Health3", 0x19) + m_health;
            m_health = min(h, HEALTH_FULL);
            return 1;
        }
        case PICKUP_CONVERSION: {
            m_savedToolType = m_activePickupType;
            m_reachRect = MakeRect(-1, -1, 1, 1);
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            fresh = 0;
            m_animSetName = "HAREKRISHNAGRUNT";
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_powerupType = GRUNT_CONVERSION;
            m_powerupTiming.m_interval = g_buteMgr.GetDword("Powerupz", "ConversionTime", 0x1f4);
            m_powerupTiming.m_start = g_frameTime;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_CONVERSIONLOOP");
            break;
        }
        case PICKUP_DEATHTOUCH: {
            m_savedToolType = m_activePickupType;
            m_reachRect = MakeRect(-1, -1, 1, 1);
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            fresh = 0;
            m_animSetName = "REAPERGRUNT";
            ResetArrivalFlags();
            MarkQuestzArrival(this);
            m_passableMask = 0;
            m_powerupType = GRUNT_DEATHTOUCH;
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "DeathTouchTime", 0x4e20);
            }
            m_powerupTiming.m_interval = static_cast<u32>(m_powerupDuration);
            m_powerupTiming.m_start = g_frameTime;
            m_shimmerTiming.m_intervalLo = 0;
            m_shimmerTiming.m_intervalHi = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_DEATHTOUCHLOOP");
            break;
        }
        case PICKUP_GHOST: {
            m_powerupType = GRUNT_GHOST;
            i32 t = g_buteMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 0xe0);
            SET_DRAW_FILL_FRACTION(m_object, SHADE_PAL_ALPHA_16, t);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "GhostTime", 0x4e20);
            }
            m_powerupTiming.m_interval = static_cast<u32>(m_powerupDuration);
            m_powerupTiming.m_start = g_frameTime;
            m_shimmerTiming.m_intervalLo = 0;
            m_shimmerTiming.m_intervalHi = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_GHOSTLOOP");
            return 1;
        }
        case PICKUP_INVULNERABILITY: {
            m_powerupType = GRUNT_INVULNERABLE;
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "InvulnerabilityTime", 0x4e20);
            }
            m_powerupTiming.m_interval = static_cast<u32>(m_powerupDuration);
            m_powerupTiming.m_start = g_frameTime;
            m_shimmerTiming.m_intervalLo = 0;
            m_shimmerTiming.m_intervalHi = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_INVULNERABILITYLOOP");
            return 1;
        }
        case PICKUP_REACTIVEARMOR: {
            m_powerupType = GRUNT_REACTIVEARMOR;
            CreatePowerupSprite(3);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "ReactiveArmorTime", 0x4e20);
            }
            m_powerupTiming.m_interval = static_cast<u32>(m_powerupDuration);
            m_powerupTiming.m_start = g_frameTime;
            m_shimmerTiming.m_intervalLo = 0;
            m_shimmerTiming.m_intervalHi = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_REACTIVEARMORLOOP");
            return 1;
        }
        case PICKUP_ROIDZ: {
            m_powerupType = GRUNT_ROIDZ;
            CreatePowerupSprite(1);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "RoidzTime", 0x4e20);
            }
            m_powerupTiming.m_interval = static_cast<u32>(m_powerupDuration);
            m_powerupTiming.m_start = g_frameTime;
            m_shimmerTiming.m_intervalLo = 0;
            m_shimmerTiming.m_intervalHi = 0;
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_ROIDZLOOP");
            return 1;
        }
        case PICKUP_SUPERSPEED: {
            m_powerupType = GRUNT_SUPERSPEED;
            CreatePowerupSprite(2);
            if (m_powerupDuration == 0) {
                m_powerupDuration = g_buteMgr.GetDword("Powerupz", "SuperSpeedTime", 0x4e20);
            }
            m_powerupTiming.m_interval = static_cast<u32>(m_powerupDuration);
            m_powerupTiming.m_start = g_frameTime;
            m_shimmerTiming.m_intervalLo = 0;
            m_shimmerTiming.m_intervalHi = 0;
            ReadConfigFromButeMgr();
            BuildImageSetNames(0, 0);
            LoadAnimationSet(0, 0);
            StopPowerupLoopSound();
            EnsurePowerupLoopSound("GAME_SUPERSPEEDLOOP");
            return 1;
        }
        case PICKUP_MEGAPHONE: {
            CPlay* play = static_cast<CPlay*>(g_gameReg->m_curState);
            CStatusBarMgr* sb = play->m_statusBar;
            if (sb->m_layoutLocked == false) {
                if (sb->GetDockState() == STATUSBAR_HIDDEN) {
                    sb->RestoreStatusBar();
                }
                if (sb->GetActiveTab() != TAB_RESOURCE) {
                    sb->SetButtonState(SBICMD_TAB_RESOURCE, MENUITEM_SELECTED);
                }
                sb->RequestRedraw();
            }
            play->m_statusBar->RequestResourceDelivery();
            return 1;
        }
        case PICKUP_RANDOMCOLORZ: {
            m_triggerMgr->SetRandomGruntColors(m_playerIndex, true);
            return 1;
        }
        case PICKUP_SCREENSHAKE: {
            if (m_playerIndex == g_curPlayer) {
                return 1;
            }
            (static_cast<CPlay*>(g_gameReg->m_curState))->SetMonitorCurse(true);
            return 1;
        }
        case PICKUP_BLACKSCREEN: {
            if (m_playerIndex == g_curPlayer) {
                return 1;
            }
            (static_cast<CPlay*>(g_gameReg->m_curState))->SetDarknessCurse(true);
            return 1;
        }
        case PICKUP_MINICAM: {
            if (m_playerIndex == g_curPlayer) {
                return 1;
            }
            (static_cast<CPlay*>(g_gameReg->m_curState))->SetTinyViewportCurse(true);
            return 1;
        }
        case PICKUP_W:
        case PICKUP_A:
        case PICKUP_R:
        case PICKUP_P: {
            g_gameReg->m_gameStats->m_warpLetterFound = true;
            return 1;
        }
        case PICKUP_HELPBOX: {
            (static_cast<CPlay*>(g_gameReg->m_curState))->ShowHelpMessage(m_helpMessageId);
            return 1;
        }
        case PICKUP_COIN: {
            g_gameReg->m_gameStats->m_coinsCollected++;
            return 1;
        }
        case PICKUP_STOPWATCH: {
            CPlay* play = static_cast<CPlay*>(g_gameReg->m_curState);
            if (play->m_levelTimer == NULL) {
                return 1;
            }
            i32 mins = g_buteMgr.GetInt("Powerupz", "StopwatchMinutes", 1);
            i32 secs = g_buteMgr.GetInt("Powerupz", "StopwatchSeconds", 0);
            if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                secs += secs;
                mins += mins;
                if (secs > 0x3b) {
                    mins++;
                    secs -= 0x3c;
                }
            }
            play->m_levelTimer->AddTime(mins, secs);
            return 1;
        }
        default: {
            m_reachRect = MakeRect(-1, -1, 1, 1);
            m_reachExclusionRect = MakeRect(0, 0, 0, 0);
            fresh = 0;
            m_animSetName = "NORMALGRUNT";
            break;
        }
    }

    {
        CPlay* play = static_cast<CPlay*>(g_gameReg->m_curState);
        if (pickupType == PICKUP_TOOB) {
            play->SetGruntTypeAssetsLoaded(PICKUP_TOOB, 1, 1, NULL);
        } else {
            play->SetAssetGroupLoaded(m_animSetName, 1, 1, NULL);
        }
    }
    m_activePickupType = pickupType;
    ReadConfigFromButeMgr();
    BuildImageSetNames(fresh, defer);
    LoadAnimationSet(fresh, defer);
    if (fresh == 0) {
        if (IsAnimationAct("H")) {
            DECLARE_FIRST_ANIMATION_FRAME(handle, el, first)
            SetImageFrameByName(FacingData()->StruckName().GetBuffer(0), handle);
        } else {
            if (m_inCombat != false && m_attackQueued == false) {
                RESET_GRUNT_COMBAT_STATE(this)
            }
            if (IsAnimationAct("D")) {
                SetImageSetByName(FacingData()->WalkName().GetBuffer(0));
                SwitchAnimation(m_poseWalk);
            } else {
                ResetIdleAnimation(1, 0, 0);
                if (m_arrivalPending == false) {
                    m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
                }
            }
        }
        i32 col = m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 row = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        TileCollisionKind tk = g_gameReg->m_tileGrid->m_rows[row][col].m_typeCode;
        if (tk == TILEKIND_CHECKPOINT || tk == TILEKIND_CHECKPOINT_UP) {
            if (GRUNT_AT_SAVED_SCREEN_POS(this)) {
                m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
                m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
            }
        }
    } else {
        UpdateArrival(defer, 1);
    }
    if (m_selected != false) {
        if (m_playerIndex == g_curPlayer) {
            m_triggerMgr->CancelTargeting();
        }
    }
    if (pickupType == PICKUP_WARPSTONE) {
        m_triggerMgr->CollectLevelWarpStone(m_object->m_screenX, m_object->m_screenY);
    }
    return 1;
fail:
    return 0;
}

// @early-stop
RVA(0x00050a50, 0x1c5)
i32 CGrunt::SetToobWaterMode(b32 isWater) {
    m_reachRect = CRect(-1, -1, 1, 1);
    m_reachExclusionRect = CRect(0, 0, 0, 0);
    m_toobWaterMode = isWater;

    if (isWater != false) {
        m_animSetName = "TOOBWATERGRUNT";
    } else {
        m_animSetName = "TOOBGRUNT";
    }
    g_gameReg->GetCurrentState()->SetAssetGroupLoaded(m_animSetName, 1, 1, NULL);
    ReadConfigFromButeMgr();
    BuildImageSetNames(0, 0);
    LoadAnimationSet(0, 0);

    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }

    if (IsAnimationAct("D")) {
        GruntDirectionCell cell = m_facing;
        i32 col = cell.m_column + cell.m_row * 2;
        i32 base = cell.m_row + col;
        char* buf = m_directionData[base].WalkName().GetBuffer(0);
        SetImageSetByName(buf);
        SwitchAnimation(m_poseWalk);
        return 1;
    }
    ResetIdleAnimation(1, 0, 0);
    return 1;
}

RVA(0x00050ca0, 0x2b)
i32 CGrunt::ApplyPickupAndClearPending(PickupType pickupType) {

    i32 applied = ApplyPickup(pickupType, 0, 0, 0);
    m_pendingPickupType = PICKUP_INVALID;
    m_helpMessageId = 0;
    return applied;
}

// @early-stop
RVA(0x00050ce0, 0x3c4)
i32 CGrunt::SetCarriedToy(PickupType toyType) {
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

    g_gameReg->GetCurrentState()->SetAssetGroupLoaded(name, 1, 1, NULL);

    TileCollisionKind tileKind = g_gameReg->GetTileGrid()->CellTypeAt(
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
    return 1;
}
RVA(0x000511b0, 0x246)
void CGrunt::FaceTowardPixel(i32 x, i32 y) {
    CWwdSpriteObject* h = m_object;
    i32 dy = y - h->m_screenY;
    i32 dx = x - h->m_screenX;
    i32 cx = h->m_screenX;

    if (dx == 0) {
        if (y > h->m_screenY) {
            SetFacing(1000, s_gruntDirSouth);
        } else if (y < h->m_screenY) {
            SetFacing(1000, s_gruntDirNorth);
        }
        return;
    }

    float ratio = static_cast<float>(dy) / dx;
    if (ratio > 2.0f || ratio < -2.0f) {
        if (y > h->m_screenY) {
            SetFacing(1000, s_gruntDirSouth);
        } else {
            SetFacing(1000, s_gruntDirNorth);
        }
        return;
    }
    if (ratio <= g_slopePosHalf && ratio >= g_slopeNegHalf) {
        if (x > cx) {
            SetFacing(1000, s_gruntDirEast);
        } else {
            SetFacing(1000, s_gruntDirWest);
        }
        return;
    }
    if (ratio > g_slopePosHalf) {
        if (x > cx) {
            SetFacing(1000, s_gruntDirSouthEast);
        } else {
            SetFacing(1000, s_gruntDirNorthWest);
        }
        return;
    }
    if (ratio < g_slopeNegHalf) {
        if (x > cx) {
            SetFacing(1000, s_gruntDirNorthEast);
        } else {
            SetFacing(1000, s_gruntDirSouthWest);
        }
    }
}

RVA(0x000514a0, 0x26)
i32 CGrunt::CanShowStamina() {
    if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL && m_busy == false) {
        return 1;
    }
    return 0;
}

RVA(0x000514e0, 0x1e)
void CGrunt::FaceTowardTile(i32 tileX, i32 tileY) {
    FaceTowardPixel(tileX * 0x20 + 0x10, tileY * 0x20 + 0x10);
}

RVA(0x00051510, 0x20f)
i32 CGrunt::IsDropReady(i32 clearArrivalState) {
    {
        CGruntzMapMgr* board = g_gameReg->GetTileGrid();
        i32 x = m_commitPx.m_x >> TILE_SHIFT_PX;
        i32 y = m_commitPx.m_y >> TILE_SHIFT_PX;
        i32 owner = board->OccupantAt(x, y);
        if (owner != -1) {
            return 0;
        }
    }

    CWwdSpriteObject* object = m_object;
    i32 lastX = m_lastTilePx.m_x;
    if (object->m_screenX == lastX) {
        i32 lastY = m_lastTilePx.m_y;
        if (object->m_screenY == lastY) {
            return 0;
        }
    }

    if (!CoordsEmpty()) {
        Coord tile;
        tile.Set(m_lastTilePx.m_x >> TILE_SHIFT_PX, m_lastTilePx.m_y >> TILE_SHIFT_PX);
        AddHeadCoord(g_coordPool.PopCopy(tile));
    }

    SET_SCREEN_POS(m_object, m_commitPx.m_x, m_commitPx.m_y);
    object = m_object;
    object->SetSortKey(object->m_screenY + 0x186a0);

    i32 oldY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 oldX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 newX = m_commitPx.m_x >> TILE_SHIFT_PX;
    i32 newY = m_commitPx.m_y >> TILE_SHIFT_PX;
    g_gameReg->GetTileGrid()->ReleaseCellOccupancy(oldX, oldY);
    g_gameReg->GetTileGrid()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);

    m_lastTilePx = m_commitPx;
    m_commitPx = m_entrancePx;
    m_tileMoveCommitted = true;

    SetEntrancePos(clearArrivalState, 1);
    if (m_arrivalPending != false) {
        m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        m_arrivalPending = false;
    }
    return 1;
}

RVA(0x000517b0, 0x7d)
void CGrunt::SnapToLastTile(i32 clearArrivalState) {
    SET_SCREEN_POS(m_object, m_lastTilePx.m_x, m_lastTilePx.m_y);
    CWwdSpriteObject* h = m_object;
    h->SetSortKey(h->m_screenY + 0x186a0);
    SetEntrancePos(clearArrivalState, 1);
    if (m_arrivalPending != false) {

        m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        m_arrivalPending = false;
    }
}

RVA(0x00051850, 0x165)
i32 CGrunt::IsWithinReach(i32 x, i32 y) {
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
                return 1;
            }
            return 0;
        }
        return 0;
    }

    if (::PtInRect(&reachBounds, x, y)) {

        if (!::PtInRect(&exclusionBounds, x, y)) {
            return 1;
        }
    }
    return 0;
}

RVA(0x00051a20, 0x17d)
i32 CGrunt::IsInToyUseRange(i32 x, i32 y) {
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
        return 0;
    }

    if (IsRectEmpty(&useBounds) || IsRectEmpty(&exclusionBounds)) {
        if (IsRectEmpty(&exclusionBounds)) {
            if (::PtInRect(&useBounds, x, y)) {
                return 1;
            }
            return 0;
        }
        return 0;
    }
    if (::PtInRect(&useBounds, x, y)) {

        if (!::PtInRect(&exclusionBounds, x, y)) {
            return 1;
        }
    }
    return 0;
}

RVA(0x00051c00, 0xd20)
i32 CGrunt::StepCompassMove() {
    Coord tile = LastTilePx();
    CGruntzMapMgr* board = g_gameReg->GetTileGrid();
    i32 lastTileX = tile.m_x >> TILE_SHIFT_PX;
    i32 lastTileY = tile.m_y >> TILE_SHIFT_PX;
    i32 result = 0;
    Coord next;
    GruntDirectionCell facing;

    if (board->CellFlagsAt(lastTileX, lastTileY) & 0x80) {

        TileCollisionKind cmd = board->CellTypeAt(lastTileX, lastTileY);
        switch (cmd) {
            case TILEKIND_ARROW_UP_A:
            case TILEKIND_ARROW_UP_B:
                tile.m_y -= 0x20;
                next = tile;
                facing = GruntDirectionCell(s_gruntDirNorth);
                break;
            case TILEKIND_ARROW_RIGHT_A:
            case TILEKIND_ARROW_RIGHT_B:
                tile.m_x += 0x20;
                next = tile;
                facing = GruntDirectionCell(s_gruntDirEast);
                break;
            case TILEKIND_ARROW_DOWN_A:
            case TILEKIND_ARROW_DOWN_B:
                tile.m_y += 0x20;
                next = tile;
                facing = GruntDirectionCell(s_gruntDirSouth);
                break;
            case TILEKIND_ARROW_LEFT_A:
            case TILEKIND_ARROW_LEFT_B:
                tile.m_x -= 0x20;
                next = tile;
                facing = GruntDirectionCell(s_gruntDirWest);
                break;
            case TILEKIND_ARROW_CURRENT:
                switch (m_facing.m_direction) {
                    case DIR_NORTH:
                        tile.m_y -= 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirNorth);
                        break;
                    case DIR_EAST:
                        tile.m_x += 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirEast);
                        break;
                    case DIR_SOUTH:
                        tile.m_y += 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirSouth);
                        break;
                    case DIR_WEST:
                        tile.m_x -= 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirWest);
                        break;
                    case DIR_NORTHEAST:
                        tile.m_x += 0x20;
                        tile.m_y -= 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirNorthEast);
                        break;
                    case DIR_SOUTHEAST:
                        tile.m_x += 0x20;
                        tile.m_y += 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirSouthEast);
                        break;
                    case DIR_SOUTHWEST:
                        tile.m_x -= 0x20;
                        tile.m_y += 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirSouthWest);
                        break;
                    case DIR_NORTHWEST:
                        tile.m_x -= 0x20;
                        tile.m_y -= 0x20;
                        next = tile;
                        facing = GruntDirectionCell(s_gruntDirNorthWest);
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
        i32 mtx = next.m_x >> TILE_SHIFT_PX;
        i32 mty = next.m_y >> TILE_SHIFT_PX;
        i32 tflags = board->CellFlagsAt(mtx, mty);
        if ((tflags & BRICKZ_CELL_OCCUPIED) && !(tflags & 0x80)) {

            i32 owner = board->OccupantAt(mtx, mty);
            m_triggerMgr->StartUnitDeath(
                GruntIdentity::UnpackPlayerIndex(owner),
                GruntIdentity::UnpackUnitIndex(owner),
                DEATH_SQUASH,
                m_playerIndex
            );
        }
    } else {
        if (m_toyTileIndex > 0) {
            CString str;
            switch (m_activePickupType) {
                case PICKUP_BABYWALKER:
                    str = "BABYWALKERGRUNT";
                    break;
                case PICKUP_BIGWHEEL:
                    str = "BIGWHEELGRUNT";
                    break;
                case PICKUP_GOKART:
                    str = "GOKARTGRUNT";
                    break;
                case PICKUP_POGOSTICK:
                    str = "POGOSTICKGRUNT";
                    break;
                default:
                    break;
            }
            u32 toyCount = g_buteMgr.GetDword(static_cast<LPCTSTR>(str), "ToyTiles", 1);
            if (m_toyTileIndex < toyCount) {
                switch (m_facing.m_direction) {
                    case DIR_NORTH:
                        next.Set(tile.m_x, tile.m_y - 0x20);
                        facing = s_gruntDirNorth;
                        break;
                    case DIR_NORTHEAST:
                        next.Set(tile.m_x + 0x20, tile.m_y - 0x20);
                        facing = s_gruntDirNorthEast;
                        break;
                    case DIR_EAST:
                        next.Set(tile.m_x + 0x20, tile.m_y);
                        facing = s_gruntDirEast;
                        break;
                    case DIR_SOUTHEAST:
                        next.Set(tile.m_x + 0x20, tile.m_y + 0x20);
                        facing = s_gruntDirSouthEast;
                        break;
                    case DIR_SOUTH:
                        next.Set(tile.m_x, tile.m_y + 0x20);
                        facing = s_gruntDirSouth;
                        break;
                    case DIR_SOUTHWEST:
                        next.Set(tile.m_x - 0x20, tile.m_y + 0x20);
                        facing = s_gruntDirSouthWest;
                        break;
                    case DIR_WEST:
                        next.Set(tile.m_x - 0x20, tile.m_y);
                        facing = s_gruntDirWest;
                        break;
                    case DIR_NORTHWEST:
                        next.Set(tile.m_x - 0x20, tile.m_y - 0x20);
                        facing = s_gruntDirNorthWest;
                        break;
                    default:
                        next = tile;
                        break;
                }
                Coord targetCell = ScreenTile(next);
                CMapMgr* grid = g_gameReg->GetTileGrid();
                i32 blockedMask = m_arrivalFlags | BRICKZ_CELL_OCCUPIED;
                if (grid->CanStepBetween(
                        lastTileX,
                        lastTileY,
                        targetCell.m_x,
                        targetCell.m_y,
                        blockedMask,
                        m_passableMask | 0x18000482
                    )
                    != 0) {
                    result = 1;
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
        if (result == 0) {
            CByteArray bag;
            bag.Add(1);
            bag.Add(2);
            bag.Add(3);
            bag.Add(4);
            bag.Add(5);
            bag.Add(6);
            bag.Add(7);
            bag.Add(8);
            while (result == 0 && bag.GetSize() > 0) {
                i32 idx = GetRandom(0, bag.GetUpperBound());
                i32 dir = bag.GetAt(idx);
                switch (static_cast<GruntDirection>(dir)) {
                    case DIR_NORTH:
                        next.Set(tile.m_x, tile.m_y - 0x20);
                        facing = s_gruntDirNorth;
                        break;
                    case DIR_NORTHEAST:
                        next.Set(tile.m_x + 0x20, tile.m_y - 0x20);
                        facing = s_gruntDirNorthEast;
                        break;
                    case DIR_EAST:
                        next.Set(tile.m_x + 0x20, tile.m_y);
                        facing = s_gruntDirEast;
                        break;
                    case DIR_SOUTHEAST:
                        next.Set(tile.m_x + 0x20, tile.m_y + 0x20);
                        facing = s_gruntDirSouthEast;
                        break;
                    case DIR_SOUTH:
                        next.Set(tile.m_x, tile.m_y + 0x20);
                        facing = s_gruntDirSouth;
                        break;
                    case DIR_SOUTHWEST:
                        next.Set(tile.m_x - 0x20, tile.m_y + 0x20);
                        facing = s_gruntDirSouthWest;
                        break;
                    case DIR_WEST:
                        next.Set(tile.m_x - 0x20, tile.m_y);
                        facing = s_gruntDirWest;
                        break;
                    case DIR_NORTHWEST:
                        next.Set(tile.m_x - 0x20, tile.m_y - 0x20);
                        facing = s_gruntDirNorthWest;
                        break;
                }
                Coord targetCell = ScreenTile(next);
                CMapMgr* grid = g_gameReg->GetTileGrid();
                i32 blockedMask = m_arrivalFlags | BRICKZ_CELL_OCCUPIED;
                if (grid->CanStepBetween(
                        lastTileX,
                        lastTileY,
                        targetCell.m_x,
                        targetCell.m_y,
                        blockedMask,
                        m_passableMask | 0x18000482
                    )
                    != 0) {
                    result = 1;
                } else {
                    bag.RemoveAt(idx, 1);
                }
            }
            if (result == 0) {
                return 0;
            }
        }
    }

    m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
    SetFacing(0x3e8, facing);
    m_commitPx = m_lastTilePx;
    i32 oldY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 oldX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 newX = next.m_x >> TILE_SHIFT_PX;
    i32 newY = next.m_y >> TILE_SHIFT_PX;
    g_gameReg->GetTileGrid()->ReleaseCellOccupancy(oldX, oldY);
    g_gameReg->GetTileGrid()->AcquireCellOccupancy(newX, newY, m_playerIndex, m_unitIndex);

    m_lastTilePx = next;
    ComputeFacing(1.0);
    m_arrivalPending = true;
    m_toyTileIndex += 1;
    return 1;
}

RVA(0x00052c70, 0x1e0)
i32 CGrunt::ClaimSwitchTile() {
    Coord tile = LastTilePx();
    Coord next;
    switch (m_facing.m_direction) {
        case DIR_NORTH:
            next.Set(tile.m_x, tile.m_y - 0x20);
            break;
        case DIR_NORTHEAST:
            next.Set(tile.m_x + 0x20, tile.m_y - 0x20);
            break;
        case DIR_EAST:
            next.Set(tile.m_x + 0x20, tile.m_y);
            break;
        case DIR_SOUTHEAST:
            next.Set(tile.m_x + 0x20, tile.m_y + 0x20);
            break;
        case DIR_SOUTH:
            next.Set(tile.m_x, tile.m_y + 0x20);
            break;
        case DIR_SOUTHWEST:
            next.Set(tile.m_x - 0x20, tile.m_y + 0x20);
            break;
        case DIR_WEST:
            next.Set(tile.m_x - 0x20, tile.m_y);
            break;
        case DIR_NORTHWEST:
            next.Set(tile.m_x - 0x20, tile.m_y - 0x20);
            break;
    }

    Coord cell = ScreenTile(next);
    i32 flags = g_gameReg->GetTileGrid()->CellFlagsAt(cell.m_x, cell.m_y);
    if ((flags & 0x20000939) || (flags & 0x80)) {
        return 0;
    }

    m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);

    m_commitPx = m_lastTilePx;
    Coord oldCell = ScreenTile(LastTilePx());
    g_gameReg->GetTileGrid()->ReleaseCellOccupancy(oldCell.m_x, oldCell.m_y);
    g_gameReg->GetTileGrid()->AcquireCellOccupancy(cell.m_x, cell.m_y, m_playerIndex, m_unitIndex);

    m_lastTilePx = next;
    ComputeFacing(1.0);
    m_arrivalPending = true;
    return 1;
}

RVA(0x00052ed0, 0x42)
i32 CGrunt::SetGruntActionTarget(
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
    return 1;
}

// @early-stop
RVA(0x00052f40, 0x4b)
void CGrunt::ConsiderArrival(i32 clearArrivalState) {
    CWwdSpriteObject* h = m_object;
    Coord tile = LastTilePx();
    i32 tx = tile.m_x;
    i32 ty = tile.m_y;
    DECLARE_SNAPPED_SCREEN_PIXEL_PAIR(h, px, py)
    if (PIXEL_PAIR_NOT_AT_POSITION(px, py, tx, ty)) {
        if (IsDropReady(clearArrivalState)) {
            return;
        }
    }
    SnapToLastTile(clearArrivalState);
}

RVA(0x00052fb0, 0x96e)
i32 CGrunt::TryTeleportToCell(i32 tileX, i32 tileY, b32 useSecretColor, b32 spawnWormhole) {
    if (m_entranceCommitted == false) {
        return 1;
    }
    i32 flags = g_gameReg->GetTileGrid()->CellFlagsAt(tileX, tileY);
    if ((flags & 0xd39) || (flags & 0x82)) {
        return 0;
    }

    bool eq;
    eq = IsNotAnimationAct("A");
    if (!eq) {
        goto applyTail;
    }
    eq = IsNotAnimationAct("D");
    if (!eq) {
        goto applyTail;
    }
    eq = IsAnimationAct("I");
    if (eq) {
        if (m_activePickupType == PICKUP_WAND) {
            g_gameReg->VoiceMgr()->StopVoice(m_object->GetObjectId());
        }
        CancelToolAnimationEffects();
        if (m_activePickupType != PICKUP_BOMB) {
            goto applyTail;
        }
        m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
        return 1;
    }
    if (GRUNT_IS_USING_TOY()) {
        goto idleReseed;
    }
    if (SettleActiveKnockback()) {
        goto applyTail;
    }
    eq = IsAnimationAct("Q");
    if (eq) {
        return 1;
    }
    if (COMPLETE_ACTIVE_PICKUP()) {
        goto applyTail;
    }
    // Direct comparison keeps the animation-name array access inline at this site.
    eq = GetAnimationActName() == "N";
    if (eq) {
        SettleTubeMove();
        goto applyTail;
    }
    if (TERMINATE_ACTIVE_BOMB_RUN(eq)) {
        return 1;
    }
    goto applyTail;

idleReseed:
    RestoreToolAfterToyUse(1);

applyTail:

    if (m_wingzEnabled != false) {
        SetWingzEnabled(false);
    }
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    m_triggerMgr->ApplySwitch(this, m_object->m_screenX, m_object->m_screenY);
    {
        DECLARE_TILE_CENTER_PIXEL_PAIR(spawnPx, spawnPy, tileX, tileY)
        SET_SCREEN_POS(m_object, spawnPx, spawnPy);
        g_gameReg->m_tileGrid->ReleaseCellOccupancy(
            m_lastTilePx.m_x >> TILE_SHIFT_PX,
            m_lastTilePx.m_y >> TILE_SHIFT_PX
        );
        m_lastTilePx.Set(-1, -1);
        SetEntrancePos(1, 1);
        this->RecycleCoords();
        if (m_aiType == AI_BATTLEZ_PATH) {
            m_aiState = AISTATE_SEEK;
            m_routePassableMask = 0;
        }
        if (spawnWormhole != false) {
            CWwdSpriteObject* spawned = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                spawnPx,
                spawnPy,
                0,
                "Wormhole",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (spawned != NULL) {
                if (useSecretColor != false) {
                    spawned->m_smarts = g_buteMgr.GetInt("Wormhole", "SecretColor", 1);
                } else {
                    spawned->m_smarts = g_buteMgr.GetInt("Wormhole", "EntranceColor", 3);
                }
            }
        }
    }
    StartEntranceAnimation(GRUNT_ENTRANCE_WORMHOLE);
    return 1;
}

RVA(0x00053b80, 0x340)
i32 CGrunt::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (ar == NULL) {
        return 0;
    }

    SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, object)

    if (CWapX::SerializeAnimationState(ar, mode, typeId, object) == 0) {
        return 0;
    }
    switch (mode) {
        case SERIAL_SAVE:

            if (Save(ar) == 0) {
                return 0;
            }
            break;
        case SERIAL_LOAD:

            if (LoadStateRecord(ar) == 0) {
                return 0;
            }
            break;
        case SERIAL_POSTLOAD:
            m_triggerMgr = g_gameReg->GetTriggerMgr();
            break;
    }
    m_facing.Serialize(ar, mode, typeId, object);
    m_toyTiming.Serialize(ar, mode, typeId, object);
    m_idleDelayTiming.Serialize(ar, mode, typeId, object);
    m_idleWindowTiming.Serialize(ar, mode, typeId, object);
    m_entranceTiming.Serialize(ar, mode, typeId, object);
    m_flashTiming.Serialize(ar, mode, typeId, object);
    m_attackTiming.Serialize(ar, mode, typeId, object);
    m_combatTiming.Serialize(ar, mode, typeId, object);
    m_hudRetireTiming.Serialize(ar, mode, typeId, object);
    m_wingzTiming.Serialize(ar, mode, typeId, object);
    m_powerupTiming.Serialize(ar, mode, typeId, object);
    m_shimmerTiming.Serialize(ar, mode, typeId, object);
    m_walkVoiceTiming.Serialize(ar, mode, typeId, object);
    m_arrivalRerollTiming.Serialize(ar, mode, typeId, object);
    m_holdTiming.Serialize(ar, mode, typeId, object);
    return 1;
}

RVA(0x00053f90, 0x11d0)
i32 CGrunt::Save(CFileMemBase* ar) {
    if (!ar) {
        return 0;
    }

    CGameWorld* world = m_ownerLogicRecord->GetWorld();
    if (!world) {
        return 0;
    }
    i32 count;
    char nameBuffer[SERIAL_NAME_LEN];
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_selectedSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_toySprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_healthSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_staminaSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_toyTimeSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_wingzTimeSprite;
        if (sprite) {
            spriteObjectId = sprite->GetObjectId();
        }
        ar->Write(&spriteObjectId, sizeof(spriteObjectId));
    }
    g_serialCounter++;
    {
        i32 spriteObjectId = 0;
        CWwdSpriteObject* sprite = m_powerupSprite;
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
                if (m_directionData[3 * row + col].Save(ar) == 0) {
                    return 0;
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
        count = m_payloads.GetCount();
        ar->Write(&count, sizeof(count));
        POSITION pos = m_payloads.GetHeadPosition();
        while (pos != NULL) {
            ar->Write(m_payloads.GetNext(pos), 0x2c);
        }
    }
    return 1;
}

RVA(0x000555e0, 0x12f8)
i32 CGrunt::LoadStateRecord(CFileMemBase* ar) {
    if (ar == NULL) {
        return 0;
    }
    CGameWorld* dir = g_gameReg->World();
    if (dir == NULL) {
        return 0;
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
            if (cell->Load(ar) == 0) {
                return 0;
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

    DeleteAllPayloads();

    ar->Read(&count, sizeof(count));
    for (i32 b = 0; b < count; ++b) {
        i32* mem = new i32[0xb];
        i32* item;
        if (mem != NULL) {
            memset(mem, 0, 0xb * 4);
            item = mem;
        } else {
            item = NULL;
        }
        ar->Read(item, 0x2c);
        m_payloads.AddTail(item);
    }

    b32 flag = (m_activePickupType >= PICKUP_TOYZ_FIRST);
    CShadeTable* r = g_gameReg->GruntPalettes()->GetShadeTable(IDX(m_colorIndex), flag);
    CWwdSpriteObject* cb = m_object;
    cb->SetDrawFill(SHADE_PAL_16, r);

    if (m_powerupType == GRUNT_GHOST) {
        CWwdSpriteObject* cb2 = m_object;
        i32 v = g_buteMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 0xe0);
        SET_DRAW_FILL_FRACTION(cb2, SHADE_PAL_ALPHA_16, v);
    }
    return 1;
}

RVA(0x00056da0, 0xc7)
i32 CGruntDirectionData::Save(CFileMemBase* ar) {
    if (ar == NULL) {
        return 0;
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
    return 1;
}

RVA(0x00056eb0, 0x94)
i32 CGruntDirectionData::Load(CFileMemBase* ar) {
    if (ar == NULL) {
        return 0;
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
    return 1;
}

RVA(0x00056f80, 0xb0)
Coord* CGrunt::EntranceTileOffset(Coord* out) {
    Coord pos = LastTilePx();
    switch (m_facing.m_direction) {
        case DIR_NORTH:
            pos.m_y -= 0x20;
            break;
        case DIR_NORTHEAST:
            pos.m_x += 0x20;
            pos.m_y -= 0x20;
            break;
        case DIR_EAST:
            pos.m_x += 0x20;
            break;
        case DIR_SOUTHEAST:
            pos.m_x += 0x20;
            pos.m_y += 0x20;
            break;
        case DIR_SOUTH:
            pos.m_y += 0x20;
            break;
        case DIR_SOUTHWEST:
            pos.m_x -= 0x20;
            pos.m_y += 0x20;
            break;
        case DIR_WEST:
            pos.m_x -= 0x20;
            break;
        case DIR_NORTHWEST:
            pos.m_x -= 0x20;
            pos.m_y -= 0x20;
            break;
    }
    *out = pos;
    return out;
}

RVA(0x00057060, 0x72)
void CGrunt::ComputeFacing(double dt) {
    CWwdSpriteObject* h = m_object;
    double dx = static_cast<double>(m_lastTilePx.m_x) - static_cast<double>(h->m_screenX);
    double dy = static_cast<double>(m_lastTilePx.m_y) - static_cast<double>(h->m_screenY);

    m_moveSpeed = (sqrt(SQR(dx) + SQR(dy)) / static_cast<double>(m_timePerTile)) * dt;
    m_movePosX = static_cast<double>(h->m_screenX);
    m_movePosY = static_cast<double>(h->m_screenY);
}

RVA(0x00057100, 0x590)
i32 CGrunt::CastSpell(i32 spellOverride) {
    SpellId spell = static_cast<SpellId>(spellOverride);
    if (spellOverride == 0) {
        i32 spellCount = 3;
        if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
            spellCount = 6;
        }
        if (spellCount == 0) {
            i32 randomBit = static_cast<char>(rand());
            spell = static_cast<SpellId>(randomBit & 1);
        } else {
            spell = static_cast<SpellId>(rand() % spellCount + 1);
        }
    }

    SoundCueRegistry* sounds =
        (static_cast<CGameWorld*>(m_ownerLogicRecord->GetWorld()))->SoundRegistry();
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

            CWwdSpriteObject* northBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x,
                m_lastTilePx.m_y - 0x20,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            northBall->SetImageSetByName("LEVEL_ROLLINGBALL_NORTH");
            CLogicRecord* northBallLogic = northBall->GetLogicRecord();
            northBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 0x3e8))
            );
            northBall->SetSmarts(0);
            northBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 0x3e8))
            );

            CWwdSpriteObject* eastBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x + 0x20,
                m_lastTilePx.m_y,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            eastBall->SetImageSetByName("LEVEL_ROLLINGBALL_EAST");
            CLogicRecord* eastBallLogic = eastBall->GetLogicRecord();
            eastBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 0x3e8))
            );
            eastBall->SetSmarts(0);
            eastBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 0x3e8))
            );

            CWwdSpriteObject* southBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x,
                m_lastTilePx.m_y + 0x20,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            southBall->SetImageSetByName("LEVEL_ROLLINGBALL_SOUTH");
            CLogicRecord* southBallLogic = southBall->GetLogicRecord();
            southBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 0x3e8))
            );
            southBall->SetSmarts(0);
            southBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 0x3e8))
            );

            CWwdSpriteObject* westBall = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                m_lastTilePx.m_x - 0x20,
                m_lastTilePx.m_y,
                0,
                "RollingBall",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            westBall->SetImageSetByName("LEVEL_ROLLINGBALL_WEST");
            CLogicRecord* westBallLogic = westBall->GetLogicRecord();
            westBallLogic->SetSpeed(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzSpeed", 0x3e8))
            );
            westBall->SetSmarts(0);
            westBall->SetPoints(
                static_cast<i32>(g_buteMgr.GetDword("Spellz", "RollingBallzTime", 0x3e8))
            );
            return 1;
        }
        default:
            return 0;
    }
}

RVA(0x00057800, 0x64)
void CGrunt::SetColorIndex(i32 colorIndex) {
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
    CWwdSpriteObject* h = m_object;
    h->SetDrawFill(SHADE_PAL_16, sel);
}

RVA(0x00057890, 0x19c)
i32 CGrunt::LoseMovementTool() {
    FinishActiveAction();
    PickupType toolType = m_activePickupType;
    if (toolType != PICKUP_TOOB && toolType != PICKUP_WINGZ && toolType != PICKUP_SPRING) {
        return 0;
    }

    CWwdSpriteObject* lossAnimation = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_ACTOR,
        "SingleAnimation",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    lossAnimation->SetImageSetByName("GRUNTZ_" + m_animSetName + "_LOSEITEM");
    lossAnimation->SetAnimationByName("GRUNTZ_" + m_animSetName + "_LOSEITEM", 0);

    PLAY_GRUNT_CUE_IN_VIEW(0xe);

    ApplyPickup(PICKUP_NONE, 1, 0, 1);
    m_busy = false;
    return 1;
}

RVA(0x00057aa0, 0x9b)
i32 CGrunt::TryDropToolAtCurrentTile() {
    PickupType toolType = m_activePickupType;
    if (toolType <= PICKUP_NONE || toolType >= PICKUP_TOYZ_FIRST) {
        return 0;
    }
    CWwdSpriteObject* sprite = m_object;
    i32 screenX = sprite->m_screenX;
    i32 screenY = sprite->m_screenY;
    i32 centerX = (screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 centerY = (screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
    i32 tileX = centerX >> TILE_SHIFT_PX;
    i32 tileY = centerY >> TILE_SHIFT_PX;
    i32 cellFlags = g_gameReg->GetTileGrid()->CellFlagsAt(tileX, tileY);
    if ((cellFlags & BRICKZ_BLOCKED_MASK) || (cellFlags & IDX(CELL_FLAG_SPECIAL))) {
        return 0;
    }
    m_triggerMgr->SpawnPickup(toolType, centerX, centerY, 0, 1, 0);
    return 1;
}

RVA(0x00057b70, 0x77)
void CGrunt::EnsureVehicleLoopSound(const char* key) {
    SoundBuffer*& sound = m_vehicleLoopSound;
    if (sound != NULL) {
        return;
    }
    if (g_gameReg->IsSoundEnabled() == false) {
        return;
    }
    CGameWorld* world = g_gameReg->World();
    SoundCue* cue = world->SoundRegistry()->FindCue(key);
    if (cue == NULL) {
        return;
    }
    if (cue->GetSound() == NULL) {
        return;
    }
    sound = static_cast<SoundBuffer*>(cue->GetSound()->AcquireInstance());
    if (sound == NULL) {
        return;
    }
    sound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
}

RVA(0x00057c10, 0x1e)
void CGrunt::StopVehicleLoopSound() {
    SoundBuffer* sound = m_vehicleLoopSound;
    if (sound) {
        sound->StopAndRewind();
        m_vehicleLoopSound = NULL;
    }
}

RVA(0x00057c40, 0x71)
void CGrunt::EnsurePowerupLoopSound(const char* key) {
    SoundBuffer*& sound = m_powerupLoopSound;
    if (sound != NULL) {
        return;
    }
    SoundCue* cue = g_gameReg->World()->SoundRegistry()->FindCue(key);
    if (cue == NULL) {
        return;
    }
    if (cue->GetSound() == NULL) {
        return;
    }
    sound = static_cast<SoundBuffer*>(cue->GetSound()->AcquireInstance());
    if (sound == NULL) {
        return;
    }
    sound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
}

RVA(0x00057ce0, 0x1e)
void CGrunt::StopPowerupLoopSound() {
    SoundBuffer* sound = m_powerupLoopSound;
    if (sound) {
        sound->StopAndRewind();
        m_powerupLoopSound = NULL;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00057d10, 0x4e)
void CGrunt::ReapplyLoopSoundParams() {
    if (g_gameReg->IsSoundEnabled() == false) {
        return;
    }
    SoundBuffer* vehicleSound = m_vehicleLoopSound;
    if (vehicleSound != NULL) {
        vehicleSound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
    }
    SoundBuffer* powerupSound = m_powerupLoopSound;
    if (powerupSound != NULL) {
        powerupSound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
    }
}

RVA(0x00057d80, 0x11)
void CGrunt::DestroyAnims() {
    STOP_GRUNT_LOOP_SOUNDS;
}

RVA(0x00057db0, 0x8f8)
i32 CGrunt::PathScan() {
    CMapMgr* grid = g_gameReg->GetTileGrid();

    CPtrList* coordz = GetCoordList();
    if (CoordsEmpty()) {
        return 1;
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

                CPtrList s(0xa);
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
                        return 1;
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
                if (!CanEnterCell(cf, m_arrivalFlags | 0x20040002, m_passableMask)) {
                    continue;
                }
                CPtrList s(0xa);
                i32 res = grid->FindPathWithEndpointOverrides(
                    start.m_x,
                    start.m_y,
                    cc,
                    rr,
                    &s,
                    0,
                    m_arrivalFlags | 0x20040002,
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
                            return 1;
                        }
                    }
                    grid->Clip(NULL);
                    return 0;
                }
            }
        }
    }
    grid->Clip(NULL);
    return 0;
}

RVA(0x000588f0, 0x1ea)
void CGrunt::PlaySelectionVoice(b32 isOwnedByLocalPlayer) {
    m_selectionClickResetTimer.Start(0xfa0);
    i32 clickCount = ++m_selectionClickCount;

    if (isOwnedByLocalPlayer == false) {
        if (m_powerupType == GRUNT_GHOST) {
            return;
        }
        if (clickCount < 5) {
            PLAY_VOICE_IN_VIEW(0x370);
            return;
        }
        PLAY_VOICE_IN_VIEW(0x371);
        m_selectionClickCount = 0;
        return;
    }

    if (clickCount < 5) {
        PLAY_VOICE_IN_VIEW(0x320);
        return;
    }
    if (clickCount < 0xa) {
        PLAY_VOICE_IN_VIEW(0x321);
        return;
    }
    m_selectionClickCount = 0;
    PLAY_VOICE_IN_VIEW(0x322);
}

RVA(0x00058b60, 0x2d)
void CWwdSpriteObject::SetAnimation(CAnimationSequence* animation, i32 advanceImmediately){
    SET_ANIMATION_AND_MAYBE_ADVANCE(this, animation, advanceImmediately)
}

RVA(0x00058bc0, 0xa1)
i32 CMotionState::SetKinematics(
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
void CMotionState::SetMaxStep(double maxStep) {
    m_maxStep.Init(maxStep, maxStep, maxStep);
}

RVA(0x00058cd0, 0x195)
CUserLogic::CUserLogic(CGameObject* obj) {
    USERLOGIC_ATTACH_TO_OBJECT(obj);
}
