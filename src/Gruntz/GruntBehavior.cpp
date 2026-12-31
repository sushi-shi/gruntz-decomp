#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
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
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/ArrivalFlagsPreset.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStats.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCombat.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntCombatDirection.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntEntranceArrival.h>
#include <Gruntz/GruntEntranceMove.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntRouteInline.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapTraversalInline.h>
#include <Gruntz/MotionState.h>
#include <Gruntz/MovingDeathTileId.h>
#include <Gruntz/MovingLogicSerial.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SortKeyMacros.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/State.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceManager.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wap32/Wap32.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdObjMgrInline.h>
#include <Wwd/WwdSpriteAnimationInline.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA_DYNINIT(0x0005b820, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x0005b840, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x0005b870, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x0005b890, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x0005b8c0, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x0005b8e0, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x0005b910, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x0005b930, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x0005b960, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x0005b980, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x0005b9b0, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x0005b9d0, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x0005ba00, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x0005ba20, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x0005ba50, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x0005ba70, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x0005baa0, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x0005bac0, 0x1a, s_gruntDirCenter)

RVA(0x0005baf0, 0xf4)
i32 DispatchGruntLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGrunt)
}

RVA_DYNINIT(0x0005bc30, 0xa, CActRegPool<CGrunt>::s_table)
RVA_DYNINIT(0x0005bc50, 0x15, CActRegPool<CGrunt>::s_table)
RVA_DYNINIT(0x0005bc80, 0xe, CActRegPool<CGrunt>::s_table)
RVA_DYNINIT(0x0005bca0, 0x1f, CActRegPool<CGrunt>::s_table)
template<> DATA(0x00244af0)
CActReg CActRegPool<CGrunt>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0005bcd0, 0x102)
void CGrunt::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0005be30, 0x9e5)
void RegisterGruntActions() {
    CActReg& registry = CActRegPool<CGrunt>::s_table;
    REGISTER_ACT(registry, "A", &CGrunt::UpdateIdleAnimation);
    REGISTER_ACT(registry, "B", &CGrunt::UpdateExitAnimation);
    REGISTER_ACT(registry, "C", &CGrunt::UpdateDeathAnimation);
    REGISTER_ACT(registry, "D", &CGrunt::UpdateWalkAnimation);
    REGISTER_ACT(registry, "E", &CGrunt::UpdateAttackIdleAnimation);
    REGISTER_ACT(registry, "F", &CGrunt::StepAttackAction);
    REGISTER_ACT(registry, "G", &CGrunt::UpdateToyUseAnimation);
    REGISTER_ACT(registry, "H", &CGrunt::FinishStruckAnimation);
    REGISTER_ACT(registry, "I", &CGrunt::UpdateToolUseAnimation);
    REGISTER_ACT(registry, "J", &CGrunt::UpdatePickupAnimation);
    REGISTER_ACT(registry, "K", &CGrunt::UpdateEntranceAnimation);
    REGISTER_ACT(registry, "L", &CGrunt::UpdateVehicleUseAnimation);
    REGISTER_ACT(registry, "M", &CGrunt::UpdateBombRunAnimation);
    REGISTER_ACT(registry, "N", &CGrunt::FinishToobMoveAnimation);
    REGISTER_ACT(registry, "O", &CGrunt::FinishKnockbackAnimation);
    REGISTER_ACT(registry, "P", &CGrunt::UpdateScrollUseAnimation);
    REGISTER_ACT(registry, "Q", &CGrunt::UpdateFreezeAnimation);
    REGISTER_ACT(registry, "R", &CGrunt::UpdateDecayFade);
    REGISTER_ACT(registry, "S", &CGrunt::UpdateMovingDeathAnimation);
}

RVA(0x0005caa0, 0x5e4)
void CGrunt::Activate() {
    double diag = sqrt(2.0);

    double s = 1.0 / diag;

    VEC2_SET(
        m_directionData[3 * s_gruntDirNorth.m_row + s_gruntDirNorth.m_column].m_motion.m_direction,
        0.0,
        -1.0
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirNorth.m_row + s_gruntDirNorth.m_column].m_motion.m_step,
        0.0,
        -0.5
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirNorthEast.m_row + s_gruntDirNorthEast.m_column]
            .m_motion.m_direction,
        s,
        -1.0 / diag
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirNorthEast.m_row + s_gruntDirNorthEast.m_column]
            .m_motion.m_step,
        0.5,
        -0.5
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirEast.m_row + s_gruntDirEast.m_column].m_motion.m_direction,
        1.0,
        0.0
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirEast.m_row + s_gruntDirEast.m_column].m_motion.m_step,
        0.5,
        0.0
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirSouthEast.m_row + s_gruntDirSouthEast.m_column]
            .m_motion.m_direction,
        s,
        s
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirSouthEast.m_row + s_gruntDirSouthEast.m_column]
            .m_motion.m_step,
        0.5,
        0.5
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirSouth.m_row + s_gruntDirSouth.m_column].m_motion.m_direction,
        0.0,
        1.0
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirSouth.m_row + s_gruntDirSouth.m_column].m_motion.m_step,
        0.0,
        0.5
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirSouthWest.m_row + s_gruntDirSouthWest.m_column]
            .m_motion.m_direction,
        -1.0 / diag,
        s
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirSouthWest.m_row + s_gruntDirSouthWest.m_column]
            .m_motion.m_step,
        -0.5,
        0.5
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirWest.m_row + s_gruntDirWest.m_column].m_motion.m_direction,
        -1.0,
        0.0
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirWest.m_row + s_gruntDirWest.m_column].m_motion.m_step,
        -0.5,
        0.0
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirNorthWest.m_row + s_gruntDirNorthWest.m_column]
            .m_motion.m_direction,
        -1.0 / diag,
        -1.0 / diag
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirNorthWest.m_row + s_gruntDirNorthWest.m_column]
            .m_motion.m_step,
        -0.5,
        -0.5
    );

    VEC2_SET(
        m_directionData[3 * s_gruntDirCenter.m_row + s_gruntDirCenter.m_column]
            .m_motion.m_direction,
        0.0,
        0.0
    );
    VEC2_SET(
        m_directionData[3 * s_gruntDirCenter.m_row + s_gruntDirCenter.m_column].m_motion.m_step,
        0.0,
        0.0
    );

    CWwdSpriteObject* h = m_object;
    i32 px = h->m_screenX;
    m_commitPx.m_x = px;
    m_lastTilePx.m_x = px;
    m_entrancePx.m_x = px;
    i32 py = h->m_screenY;
    m_commitPx.m_y = py;
    m_lastTilePx.m_y = py;
    m_entrancePx.m_y = py;
    m_reserved1dc.Set(0, 0);
    m_health = HEALTH_FULL;
    m_stamina = STAMINA_FULL;
    m_toyTime = 0;
    m_wingzTime = 0;
    m_busy = false;
    m_arrivalPending = false;
    m_aiType = AI_NONE;
    m_inCombat = false;
    m_idleVariantActive = false;
    m_arrivalFlags = ARRIVAL_FLAGS_PLAYER;
    m_passableMask = 0;
    m_deathAnimStarted = false;
    m_guarding = false;
}

DATA(0x001e9a68)
const double s_fpZero = 0.0;

static inline i32 PercentOfInterval(const ClockInterval& timer, u32 ticks) {
    return static_cast<i32>(
        static_cast<double>(ticks) / static_cast<u32>(timer.GetInterval()) * 100.0 - (-0.5)
    );
}

static inline i32 RemainingPercent(const ClockInterval& timer) {
    return PercentOfInterval(timer, timer.Remaining());
}

static inline i32 ElapsedPercent(const ClockInterval& timer) {
    return PercentOfInterval(timer, timer.Elapsed());
}

static inline void ExpireBattlezCombatState(CGrunt* grunt) {
    if (grunt->IsInCombat() && grunt->GetStamina() >= STAMINA_FULL) {
        bool canExpire = grunt->IsAnimationAct("E");
        if (!canExpire) {
            canExpire = grunt->IsAnimationAct("A");
        }
        if (canExpire && grunt->m_inCombat != false && grunt->m_attackQueued == false) {
            RESET_GRUNT_COMBAT_STATE(grunt)
        }
    }
}

static inline void ClipGruntSearch(const RECT* bounds) {
    g_gameReg->GetTileGrid()->Clip(bounds);
}

RVA(0x0005d210, 0x1554)
void CGrunt::StepBehavior(char*) {
    if (m_selectionClickResetTimer.Expired()) {
        m_selectionClickCount = 0;
    }
    m_dwell += g_frameDelta;

    if (m_spawnProtectionActive != false) {
        bool differs = IsNotAnimationAct("A");
        if (differs) {
            differs = IsNotAnimationAct("K");
            if (differs) {
                goto expireSpawnProtection;
            }
        }

        if (m_entranceTiming.Expired()) {
        expireSpawnProtection: {
            CWwdSpriteObject* obj = m_object;
            m_spawnProtectionActive = false;
            SET_DRAW_FILL_MODE(obj, SHADE_PAL_16);
        }
            m_entranceTiming.m_intervalLo = 0;
            m_entranceTiming.m_intervalHi = 0;
        } else if (m_flashTiming.Expired()) {
            CWwdSpriteObject* obj = m_object;
            if (obj->GetShadeMode() == SHADE_PAL_ALPHA_16) {
                SET_DRAW_FILL_MODE(obj, SHADE_PAL_16);
            } else {
                i32 fade = g_buteMgr.GetInt("Grunt", "FadeTransparency", 0xc0);
                CWwdSpriteObject* o2 = m_object;
                SET_DRAW_FILL_FRACTION(o2, SHADE_PAL_ALPHA_16, fade);
            }
            i32 flash = g_buteMgr.GetInt("Grunt", "SafeFlashTime", 0x32);
            if (g_buteMgr.GetInt("Grunt", "AccelerateFlash", 0) == 1) {
                u32 elapsed = m_entranceTiming.Elapsed();

                double span =
                    static_cast<double>(g_buteMgr.GetDword("Grunt", "EntranceSafeTime", 0x1388));
                double frac = static_cast<double>(elapsed) / span - 1.0;
                flash = static_cast<i32>(SQR(frac) * 750.0);
            }
            if (flash < 0x1e) {
                flash = 0x1e;
            }
            m_flashTiming.Start(flash);
        }
    }

    if (m_deathAnimStarted != false) {
        return;
    }

    if (IsGruntAtSavedScreenPos(this)) {
        CGruntzMgr* reg = g_gameReg;
        CMapMgr* grid = reg->GetTileGrid();
        i32 tx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 ty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 cellObj = grid->ObjectIdAt(tx, ty);
        if (cellObj != 0) {
            CGameObject* found = NULL;
            CGameObject* result =
                reg->World()->ChildGroup()->LookupRegisteredObject(cellObj, found) ? found : NULL;
            if (result == NULL) {
                g_gameReg->GetTileGrid()->SetObjectIdAt(tx, ty, 0);
            } else {
                CInGameIcon* icon =
                    static_cast<CInGameIcon*>(result->GetLogicRecord()->UserLogic());
                icon->TryGivePickupToGrunt(m_playerIndex, m_unitIndex);
            }
        }

        PickupType currentTool = GetActivePickupType();
        b32 hasToob = false;
        b32 hasWingz = false;
        if (currentTool == PICKUP_TOOB) {
            hasToob = true;
        } else if (currentTool == PICKUP_WINGZ) {
            hasWingz = true;
        }

        CGruntzMgr* reg2 = g_gameReg;
        i32 flags;
        {
            CMapMgr* bd = reg2->GetTileGrid();
            flags = bd->CellFlagsAt(tx, ty);
        }
        if (flags & 0x100000) {
            reg2->GetPlayer(0)
                .GetBattlezAiController()
                ->ClaimCellFromRow(m_playerIndex, m_unitIndex, tx, ty);
        } else if (flags & 0x200000) {
            reg2->GetPlayer(1)
                .GetBattlezAiController()
                ->ClaimCellFromRow(m_playerIndex, m_unitIndex, tx, ty);
        } else if (flags & 0x400000) {
            reg2->GetPlayer(2)
                .GetBattlezAiController()
                ->ClaimCellFromRow(m_playerIndex, m_unitIndex, tx, ty);
        } else if (flags & 0x800000) {
            reg2->GetPlayer(3)
                .GetBattlezAiController()
                ->ClaimCellFromRow(m_playerIndex, m_unitIndex, tx, ty);
        }

        if (hasWingz) {
            if (flags
                & IDX(
                    CELL_FLAG_SPECIAL | CELL_FLAG_WATER | CELL_FLAG_SPIKES | CELL_FLAG_SINK_HAZARD
                )) {
                if (m_wingzEnabled == false) {
                    SetWingzEnabled(true);
                    return;
                }
            } else if (m_wingzEnabled != false) {
                SetWingzEnabled(false);
                return;
            }
        } else if (hasToob) {
            if (flags & IDX(CELL_FLAG_WATER)) {
                if (m_toobWaterMode == false) {
                    StartToolUseAnimation(
                        m_lastTilePx.m_x >> TILE_SHIFT_PX,
                        m_lastTilePx.m_y >> TILE_SHIFT_PX
                    );
                    return;
                }
            } else if (m_toobWaterMode != false) {
                StartToolUseAnimation(
                    m_lastTilePx.m_x >> TILE_SHIFT_PX,
                    m_lastTilePx.m_y >> TILE_SHIFT_PX
                );
                return;
            }
        }

        if ((flags & IDX(CELL_FLAG_SPECIAL)) == 0 || m_wingzEnabled != false) {
            i32 mask = m_arrivalFlags & flags;
            if (!(mask & BRICKZ_CELL_OCCUPIED)) {
                if (mask == 0) {
                    goto tileKindDone;
                }
                if (flags & m_passableMask) {
                    goto tileKindDone;
                }
            }
        }

        {
            i32 ptx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
            i32 pty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
            CGameLevel* level = g_gameReg->World()->GetLevel();
            TileCollisionKind kind = LookupTileOriginCollisionDirect(level, ptx, pty);

            b32 gate = true;
            GruntDeathType hazard;
            switch (kind) {
                case TILEKIND_REVEALED_POWERUP:
                    hazard = DEATH_HOLE;
                    break;
                case TILEKIND_WATER:
                case TILEKIND_WATERBRIDGE_UP:
                case TILEKIND_TOGGLEWATERBRIDGE_UP:
                    hazard = DEATH_SINK;
                    break;
                case TILEKIND_SPIKES:
                    gate = false;
                    break;
                default: {
                    i32 cellId = g_gameReg->GetTileGrid()->TileIdAt(ptx, pty);
                    if (cellId == -1) {
                        hazard = g_areaPitDeath;
                    } else {
                        hazard = DEATH_EXPLODE;
                        if ((flags & IDX(CELL_FLAG_ARROW)) != 0
                            || (flags & BRICKZ_BLOCKED_MASK) == 0) {
                            gate = false;
                        }
                    }
                    break;
                }
                case TILEKIND_DEATH:
                case TILEKIND_DEATHBRIDGE_UP:
                case TILEKIND_TOGGLEDEATHBRIDGE_UP:
                    hazard = g_areaPitDeath;
                    break;
            }
            if (gate != false) {
                m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, hazard, -1);
                return;
            }
        }

    tileKindDone:
        if (flags & IDX(CELL_FLAG_SPIKES)) {
            PickupType reason = m_activePickupType;
            if (ResolveEquippedToolType(reason) == PICKUP_GRAVITYBOOTZ) {
                goto afterTile;
            }
            if (reason == PICKUP_SPRING || reason == PICKUP_TOOB) {
                LoseMovementTool();
            }
            if (m_wingzEnabled != false) {
                goto afterTile;
            }
            if (m_powerupType == GRUNT_INVULNERABLE) {
                goto afterTile;
            }
            if (m_activePickupType == PICKUP_BOMB) {
                bool nameDiffers = IsNotAnimationAct("M");
                if (!nameDiffers) {
                    goto afterTile;
                }
            }
            if (!m_entranceTiming.Expired()) {
                goto afterTile;
            }
            {
                CGruntzMgr* reg3 = g_gameReg;
                i32 hp;

                if (reg3->GetEasyMode() != false && reg3->GetGameMode() == GAMEMODE_QUESTZ) {
                    i32 bite = GetHealth() - 5;
                    hp = max(0, bite);
                } else {
                    i32 bite = GetHealth() - 0xa;
                    hp = max(0, bite);
                }
                SetHealth(hp);
                if (hp <= 0) {
                    ConsiderArrival(1);
                    m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
                    return;
                }
            }
            PLAY_VOICE_IN_VIEW(VOICE_DAMAGETILE);
            m_entranceTiming.Start(0x3e8);
        } else if (flags & 0x2000000) {
            if (m_activePickupType == PICKUP_TOOB) {
                bool nameDiffers = IsNotAnimationAct("N");
                if (nameDiffers) {
                    LoseMovementTool();
                }
            }
        }
    }

afterTile:
    if (m_busy == false && m_entranceCommitted != false) {
        CWwdSpriteObject* obj = m_object;
        i32 sx = obj->m_screenX;
        if (sx != m_lastTilePx.m_x) {
            goto afterArrival;
        }
        i32 sy = obj->m_screenY;
        if (sy != m_lastTilePx.m_y) {
            goto afterArrival;
        }
        {
            i32 hp = GetHealth();
            if (hp <= 5 && hp > 0 && (m_aiType == AI_SMARTCHASER || m_aiType == AI_HITANDRUNNER)) {
                if (static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
                    i32 baseRow = sy >> TILE_SHIFT_PX;
                    i32 baseCol = sx >> TILE_SHIFT_PX;
                    i32 wanderRow = GetRandom(5) + baseRow - 3;
                    i32 wanderCol = GetRandom(5) + baseCol - 3;
                    MoveToTile(wanderCol, wanderRow, 0, m_arrivalFlags, 0, 0);
                    m_dwell = 0;
                }
                goto afterArrival;
            }
        }
        {
            i32 col = m_defenderPx.m_x >> TILE_SHIFT_PX;
            i32 row = m_defenderPx.m_y >> TILE_SHIFT_PX;
            i32 reach = m_defenderRadius + m_reachRect.right;
            RECT bounds;
            SET_RECT_COMPONENTS(bounds, col - reach, row - reach, col + reach + 1, row + reach + 1);
            ClipGruntSearch(&bounds);
        }
        if (m_aiType != AI_NONE) {
            if (!IsHoldPending()) {
                switch (m_aiType) {
                    case AI_DUMBCHASER:
                        StepDumbChaserBehavior();
                        break;
                    case AI_SMARTCHASER:
                        StepSmartChaserBehavior();
                        break;
                    case AI_HITANDRUNNER:
                        StepHitAndRunnerBehavior();
                        break;
                    case AI_DEFENDER:
                        StepDefenderBehavior();
                        break;
                    case AI_POSTGUARD:
                        StepPostGuardBehavior();
                        break;
                    case AI_OBJECTGUARD:
                        StepObjectGuardBehavior();
                        break;
                    case AI_BOMBER:
                        StepBomberBehavior();
                        break;
                    case AI_BRICKLAYER:
                        StepBrickLayerBehavior();
                        break;
                    case AI_GOOSUCKER:
                        StepGooSuckerBehavior();
                        break;
                    case AI_DIGGER:
                        StepDiggerBehavior();
                        break;
                    case AI_GAUNTLETZGRUNT:
                        StepGauntletGruntBehavior();
                        break;
                    case AI_TIMEBOMBER:
                        StepTimeBomberBehavior();
                        break;
                    case AI_TOOLTHIEF:
                        StepToolThiefBehavior();
                        break;
                    case AI_TOYER:
                        StepToyerBehavior();
                        break;
                    case AI_MAGICWANDGRUNT:
                        StepMagicWandGruntBehavior();
                        break;
                    case AI_SCROLLGRUNT:
                        StepScrollGruntBehavior();
                        break;
                }
            }
        } else if (m_inCombat != false && m_attackQueued == false && m_attackWindupActive == false
                   && GetStamina() >= STAMINA_FULL && m_neighborScanEnabled != false) {
            TryAttackRememberedTarget(0);
        }
        ClipGruntSearch(NULL);
    }

afterArrival:
    if (GetToyTimePercent() > 0) {
        m_toyTime = RemainingPercent(m_toyTiming);
        if (m_toyTiming.Remaining() == 0) {
            m_toyTime = 0;
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
        }
    }

    if (GetStamina() < STAMINA_FULL) {
        if (m_attackTiming.Remaining() == 0) {
            m_stamina = STAMINA_FULL;
        } else {
            m_stamina = ElapsedPercent(m_attackTiming);
        }
        if (GetStamina() == STAMINA_FULL) {
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
        }
    }

    if (m_wingzEnabled != false) {
        m_wingzTime =
            static_cast<i32>(static_cast<double>(m_wingzTiming.Remaining()) * 0.01 - (-0.5));
        if (m_wingzTiming.Remaining() == 0) {
            ConsiderArrival(1);
            m_wingzTime = 0;
            SetWingzEnabled(false);
            LoseMovementTool();
        }
    }

    if (m_aiType == AI_BATTLEZ_PATH) {
        ExpireBattlezCombatState(this);
    } else {
        if (IsCombatTimeoutExpired()) {
            if (m_inCombat != false && m_attackQueued == false) {
                RESET_GRUNT_COMBAT_STATE(this)
            }
            if (m_selected == false && m_hudRetireTiming.Expired()) {
                HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
                HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
                HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
            }
        }
    }

updatePowerup:
    if (m_powerupType != GRUNT_NORMAL) {
        if (m_powerupType == GRUNT_CONVERSION) {

            if (!m_powerupTiming.Expired()) {
                return;
            }
            i32 bite = GetHealth() - 5;
            i32 hp = max(0, bite);
            SetHealth(hp);
            if (hp <= 0) {
                ConsiderArrival(1);
                m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
                return;
            }
            m_powerupTiming.Start(g_buteMgr.GetDword("Powerupz", "ConversionTime", 0x1f4));
            return;
        }
        if (m_powerupType == GRUNT_INVULNERABLE) {

            if (m_shimmerTiming.Expired()) {
                i32 pick = GetRandom(15);
                if (pick == IDX(m_colorIndex)) {
                    pick = 0x10;
                }
                ApplyGruntPalette(this, pick, m_activePickupType >= PICKUP_TOYZ_FIRST);
            }
        }
        i32 leftMs = static_cast<i32>(m_powerupTiming.Remaining());
        if (leftMs <= 0xbb8) {
            if (m_powerupType == GRUNT_GHOST) {

                u32 remMs = m_powerupTiming.Remaining();
                i32 frac = static_cast<i32>(
                    static_cast<double>(
                        g_buteMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 0x100)
                    )
                    * static_cast<double>(remMs) * 0.0003333333333333333
                );
                CWwdSpriteObject* obj = m_object;
                SET_DRAW_FILL_FRACTION(obj, SHADE_PAL_ALPHA_16, frac);
            } else {
                CWwdSpriteObject* obj = m_object;
                if (!HAS(obj->m_stateFlags, SPRITE_STATE_FLASH)) {
                    obj->m_flashInterval = 0x7d;
                    obj->m_flashCountdown = 0;
                    m_object->m_stateFlags |= SPRITE_STATE_FLASH;
                }
            }
            if (leftMs == 0) {
                switch (m_powerupType) {
                    case PICKUP_GHOST: {
                        CWwdSpriteObject* obj = m_object;
                        m_powerupType = GRUNT_NORMAL;
                        SET_DRAW_FILL_MODE(obj, SHADE_PAL_16);
                        break;
                    }
                    case PICKUP_INVULNERABILITY:
                        m_powerupType = GRUNT_NORMAL;
                        break;
                    case PICKUP_SUPERSPEED:
                    case PICKUP_ROIDZ:
                    case PICKUP_REACTIVEARMOR: {
                        m_powerupType = GRUNT_NORMAL;
                        HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
                        break;
                    }
                    case PICKUP_DEATHTOUCH: {
                        m_powerupType = GRUNT_NORMAL;
                        HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
                        PickupType typeId = m_savedToolType;
                        m_activePickupType = PICKUP_INVALID;
                        ApplyPickup(typeId, 1, 0, 0);
                        break;
                    }
                }
                m_object->StopFlashing();
                ReadConfigFromButeMgr();
                PickupType reason = m_activePickupType;
                i32 vehicle = (reason >= PICKUP_TOYZ_FIRST) ? 1 : 0;
                i32 variant = 0;
                if (vehicle != 0) {
                    switch (reason) {
                        case PICKUP_BABYWALKER:
                        case PICKUP_BIGWHEEL:
                        case PICKUP_GOKART:
                        case PICKUP_POGOSTICK:
                            variant = 1;
                            break;
                    }
                }
                BuildImageSetNames(vehicle, variant);
                LoadAnimationSet(vehicle, variant);
            }
        }
    }

    if (m_pendingTrigger != false && GetStamina() >= STAMINA_FULL) {
        m_triggerMgr->UseEquippedToolAt(
            m_playerIndex,
            m_unitIndex,
            m_pendingTriggerPx.m_x,
            m_pendingTriggerPx.m_y
        );
        m_pendingTrigger = false;
    }
}

inline void CGrunt::AdvanceAlongFacing() {
    double dirX = FacingData()->m_motion.m_direction.m_x;
    double dirY = FacingData()->m_motion.m_direction.m_y;
    m_movePosX = static_cast<double>(g_frameDelta) * dirX * m_moveSpeed + m_movePosX;
    m_movePosY = static_cast<double>(g_frameDelta) * dirY * m_moveSpeed + m_movePosY;
    i32 x = static_cast<i32>(FacingData()->m_motion.m_step.m_x + m_movePosX);
    i32 y = static_cast<i32>(FacingData()->m_motion.m_step.m_y + m_movePosY);
    if (dirX > s_fpZero) {
        CLAMP_UPPER_INPLACE(x, m_lastTilePx.m_x);
    } else if (dirX < s_fpZero && x < m_lastTilePx.m_x) {
        x = m_lastTilePx.m_x;
    }
    if (dirY > s_fpZero) {
        CLAMP_UPPER_INPLACE(y, m_lastTilePx.m_y);
    } else if (dirY < s_fpZero && y < m_lastTilePx.m_y) {
        y = m_lastTilePx.m_y;
    }
    m_object->m_screenX = x;
    m_object->m_screenY = y;
}

RVA(0x0005ecd0, 0x4f3)
void CGrunt::FinalizeStep(char* name) {
    CUserLogic::FinalizeStep(name);
    AdvanceMotion();
    if (m_vehicleLoopSound != NULL) {
        bool neL = IsNotAnimationAct("L");
        if (neL) {
            bool neG = IsNotAnimationAct("G");
            if (neG) {
                StopVehicleLoopSound();
            }
        }
    }
    if (m_powerupLoopSound != NULL) {
        if (m_powerupType == GRUNT_NORMAL) {
            StopPowerupLoopSound();
        } else {
            CGruntzMgr* g = g_gameReg;
            i32 y = m_object->m_screenY;
            i32 x = m_object->m_screenX;
            if (!::PtInRect(g->GetViewBounds(), x, y)) {
                StopPowerupLoopSound();
            }
        }
    }
    bool eqO = IsAnimationAct("O");
    if (eqO && !IsGruntAtSavedScreenPos(this)) {
        GruntDirectionCell c = m_facing;
        i32 row = OppositeGridIndex(c.m_row);
        i32 column = OppositeGridIndex(c.m_column);
        double moveDirectionX = GruntDirectionDataAt(this, row, column)->m_motion.m_direction.m_x;
        double moveDirectionY = GruntDirectionDataAt(this, row, column)->m_motion.m_direction.m_y;
        m_movePosX = static_cast<double>(g_frameDelta) * moveDirectionX * m_moveSpeed + m_movePosX;
        m_movePosY = static_cast<double>(g_frameDelta) * moveDirectionY * m_moveSpeed + m_movePosY;
        i32 nx = static_cast<i32>(
            (GruntDirectionDataAt(this, row, column)->m_motion.m_step.m_x + m_movePosX)
        );
        i32 ny = static_cast<i32>(
            (GruntDirectionDataAt(this, row, column)->m_motion.m_step.m_y + m_movePosY)
        );
        if (moveDirectionX > s_fpZero) {
            if (nx > m_lastTilePx.m_x) {
                nx = m_lastTilePx.m_x;
            }
        } else if (moveDirectionX < s_fpZero && nx < m_lastTilePx.m_x) {
            nx = m_lastTilePx.m_x;
        }
        if (moveDirectionY > s_fpZero) {
            if (ny > m_lastTilePx.m_y) {
                ny = m_lastTilePx.m_y;
            }
        } else if (moveDirectionY < s_fpZero && ny < m_lastTilePx.m_y) {
            ny = m_lastTilePx.m_y;
        }
        SET_SCREEN_POS(m_object, nx, ny);
        CWwdSpriteObject* h = m_object;
        i32 v = h->m_screenY + 0x186a0;
        h->SetSortKey(v);
        return;
    }

    if (IsAnimationAct("S")) {
        if (IsGruntAtSavedScreenPos(this)) {
            return;
        }
        AdvanceAlongFacing();
    }
    return;
}

RVA(0x0005f310, 0xb5e)
void CGrunt::AdvanceMotion() {
    if (m_aiType != AI_BATTLEZ_PATH) {
        bool isIdle = IsAnimationAct("A");
        if (isIdle && !CoordsEmpty()) {
            Coord nextPathTile = *GetHeadCoord();
            i32 nextCellFlags =
                g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(nextPathTile.m_x, nextPathTile.m_y);
            if (!(nextCellFlags & BRICKZ_CELL_OCCUPIED)
                && CanEnterCell(nextCellFlags, m_arrivalFlags, m_passableMask)) {
                Coord destinationTile = *GetTailCoord();
                SET_TILE_CENTER_PIXEL_PAIR(
                    m_entrancePx.m_x,
                    m_entrancePx.m_y,
                    destinationTile.m_x,
                    destinationTile.m_y
                )
                m_coordRetryCount = 0;
                StartWalkAnimation();
            } else if (static_cast<u32>(m_coordRetryCount) <= 5) {
                if (PathScan() != 0) {
                    Coord reroutedDestinationTile = *GetTailCoord();
                    SET_TILE_CENTER_PIXEL_PAIR(
                        m_entrancePx.m_x,
                        m_entrancePx.m_y,
                        reroutedDestinationTile.m_x,
                        reroutedDestinationTile.m_y
                    )
                    if (!CoordsEmpty()) {
                        Coord* reroutedNextTile = GetHeadCoord();
                        i32 reroutedCellFlags = g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(
                            reroutedNextTile->m_x,
                            reroutedNextTile->m_y
                        );
                        if (!(reroutedCellFlags & BRICKZ_CELL_OCCUPIED)) {
                            m_coordRetryCount = 0;
                            StartWalkAnimation();
                        }
                    }
                } else {
                    (m_coordRetryCount)++;
                }
            }
        }
    }

    if (IsNotAnimationAct("D")) {
        if (IsNotAnimationAct("N")) {
            if (IsNotAnimationAct("L")) {
                if (IsNotAnimationAct("M")) {
                    return;
                }
                if (m_bombRunStarting != false) {
                    return;
                }
            } else if (m_toyBreakStarted != false) {
                return;
            }
        }
    }
    if (GRUNT_AT_SAVED_SCREEN_POS(this)) {
        if (m_arrivalPending != false) {
            m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
            m_arrivalPending = false;

            if (m_arrivalAction != ARRIVAL_ACTION_NONE) {
                i32 result = -1;
                if (m_arrivalAction == ARRIVAL_ACTION_USE_TOOL) {
                    if (m_actionTargetsGrunt != false) {
                        CGrunt* other = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
                        if (other != NULL) {
                            i32 otherPxX = other->m_object->m_screenX;
                            i32 otherPxY = other->m_object->m_screenY;
                            i32 x = (otherPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
                            i32 y = (otherPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
                            if (m_defenderPx.m_x != x || m_defenderPx.m_y != y) {
                                m_defenderPx.Set(x, y);
                                if (MoveTo(
                                        m_defenderPx.m_x,
                                        m_defenderPx.m_y,
                                        ARRIVAL_ACTION_USE_TOOL,
                                        -1,
                                        1,
                                        0
                                    )
                                    == ARRIVAL_ACTION_NONE) {
                                    m_arrivalAction = ARRIVAL_ACTION_NONE;
                                }
                            }

                            Coord last = other->LastTilePx();
                            Coord target = last;
                            if (IsWithinReach(x, y) != 0) {
                                target.m_x = otherPxX;
                                target.m_y = otherPxY;
                            } else if (IsWithinReach(last.m_x, last.m_y) != 0) {
                                other->SnapToLastTile(0);
                            } else {
                                target = m_arrivalTargetPx;
                            }
                            result = m_triggerMgr->UseEquippedToolAt(
                                m_playerIndex,
                                m_unitIndex,
                                target.m_x,
                                target.m_y
                            );
                        } else {
                            result = 0;
                        }
                    } else {
                        result = m_triggerMgr->UseEquippedToolAt(
                            m_playerIndex,
                            m_unitIndex,
                            m_arrivalTargetPx.m_x,
                            m_arrivalTargetPx.m_y
                        );
                    }
                } else if (m_arrivalAction == ARRIVAL_ACTION_USE_TOY) {
                    if (m_actionTargetsGrunt != false) {
                        CGrunt* other = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
                        if (other != NULL) {
                            i32 otherPxX = other->m_object->m_screenX;
                            i32 otherPxY = other->m_object->m_screenY;
                            i32 x = (otherPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
                            i32 y = (otherPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
                            if (m_defenderPx.m_x != x || m_defenderPx.m_y != y) {
                                m_defenderPx.Set(x, y);
                                if (MoveTo(
                                        m_defenderPx.m_x,
                                        m_defenderPx.m_y,
                                        ARRIVAL_ACTION_USE_TOY,
                                        -1,
                                        1,
                                        0
                                    )
                                    == ARRIVAL_ACTION_NONE) {
                                    m_arrivalAction = ARRIVAL_ACTION_NONE;
                                }
                            }

                            Coord last = other->LastTilePx();
                            Coord target = last;
                            if (IsInToyUseRange(x, y) != 0) {
                                target.m_x = otherPxX;
                                target.m_y = otherPxY;
                            } else if (IsInToyUseRange(last.m_x, last.m_y) != 0) {
                                other->SnapToLastTile(0);
                            } else {
                                target = m_arrivalTargetPx;
                            }
                            result =
                                m_triggerMgr
                                    ->UseToyAt(m_playerIndex, m_unitIndex, target.m_x, target.m_y);
                        } else {
                            result = 0;
                        }
                    } else {
                        result = m_triggerMgr->UseToyAt(
                            m_playerIndex,
                            m_unitIndex,
                            m_arrivalTargetPx.m_x,
                            m_arrivalTargetPx.m_y
                        );
                    }
                }

                if (result == 0 || result == 1) {
                    if (result == 1) {
                        SetEntrancePos(1, 1);
                        return;
                    }
                    m_arrivalAction = 0;
                }
            }
        }

        if (IsAnimationAct("N")) {
            return;
        }
        if (IsAnimationAct("L")) {
            if (StepCompassMove() != 0) {
                return;
            }
            m_toyTiming.m_interval = 0;
            return;
        }
        if (IsAnimationAct("M")) {
            if (ClaimSwitchTile() != 0) {
                return;
            }
            m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
            return;
        }
        Coord entrance = EntrancePx();
        if (m_lastTilePx.m_x == entrance.m_x && m_lastTilePx.m_y == entrance.m_y) {
            m_arrivalAction = 0;
            ResetIdleAnimation(1, 0, 0);
            return;
        }
        if (StepGruntMovement() == 0) {
            return;
        }
    }

    AdvanceAlongFacing();
    CWwdSpriteObject* o = m_object;
    i32 sortKey = o->m_screenY + 0x186a0;
    o->SetSortKey(sortKey);
}

static const char s_normalgruntDeath[] = "GRUNTZ_NORMALGRUNT_DEATH";

RVA(0x00060150, 0xdd0)
i32 CGrunt::StartDeath(GruntDeathType deathType, i32 killerPlayerIndex) {
    if (m_deathAnimStarted != false) {
        return 0;
    }

    FinishActiveAction();
    STOP_GRUNT_LOOP_SOUNDS;

    m_object->StopFlashing();
    m_deathAnimStarted = true;
    m_health = 0;
    m_entranceCommitted = false;

    HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_selectedSprite)

    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    m_triggerMgr->RemoveUnitFromSelection(m_playerIndex, m_unitIndex, 1);

    SET_ANIMATION_ACT("C");

    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    {
        CWwdSpriteObject* o = m_object;
        o->SetSortKey(SORTKEY_GRUNT_DEATH);
    }

    if (killerPlayerIndex != -1) {
        m_killerPlayerIndex = killerPlayerIndex;
        g_gameReg->GetGameStats()->RecordKill(killerPlayerIndex, m_playerIndex);
    }

    switch (deathType) {
        case DEATH_SQUASH:
            if (m_activePickupType == PICKUP_BOMB) {
                SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
                goto pathA;
            }
            m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                "GRUNTZ_DEATHZ_SQUASH"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_SQUASH", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_SQUASH);
            goto finalize;

        case DEATH_DROP:
            m_triggerMgr->UnregisterUnit(m_playerIndex, m_unitIndex, 0);
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            goto tail;

        case DEATH_SINK:
            m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                "GRUNTZ_DEATHZ_SINK"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_SINK", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_SINK);
            m_triggerMgr->UnregisterUnit(m_playerIndex, m_unitIndex, 0);
            StartDeathMovement();
            goto tail;

        case DEATH_HOLE:
            m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                "GRUNTZ_DEATHZ_HOLE"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_HOLE", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_HOLE);
            goto finalize;

        case DEATH_SHATTER:
            m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                "GRUNTZ_DEATHZ_SHATTER"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_FREEZE", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_EXPLODE);
            goto finalize;

        case DEATH_BURN:
            m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                "GRUNTZ_DEATHZ_BURN"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_BURN", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_BURN);
            goto finalize;

        case DEATH_QUICKFALL:
            SNAP_OBJECT_TO_TILE_CENTER(m_object)
            m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                "GRUNTZ_DEATHZ_QUICKFALL"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_FALL", DEATH_FRAME());
            {
                CWwdSpriteObject* o = m_object;
                o->SetSortKey(-1);
            }
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_HOLE);
            goto finalize;

        case DEATH_FALL: {
            CMapMgr* grid = g_gameReg->GetTileGrid();
            TileCollisionKind attr = grid->CellTypeAt(
                m_object->m_screenX >> TILE_SHIFT_PX,
                m_object->m_screenY >> TILE_SHIFT_PX
            );
            i32 tag = VOICE_DEATHZ_FALL;
            if (attr == TILEKIND_DEATHBRIDGE_UP || attr == TILEKIND_TOGGLEDEATHBRIDGE_UP) {
                tag = VOICE_DEATHZ_HOLE;
                m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                    "GRUNTZ_DEATHZ_QUICKFALL"
                );
                {
                    CWwdSpriteObject* o = m_object;
                    o->SetSortKey(-1);
                }
                SNAP_OBJECT_TO_TILE_CENTER(m_object)
            } else {
                m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                    "GRUNTZ_DEATHZ_FALL"
                );
            }
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_FALL", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(tag);
            m_triggerMgr->UnregisterUnit(m_playerIndex, m_unitIndex, 0);
            StartDeathMovement();
            goto tail;
        }

        case DEATH_FALL2: {
            CMapMgr* grid = g_gameReg->GetTileGrid();
            TileCollisionKind attr = grid->CellTypeAt(
                m_object->m_screenX >> TILE_SHIFT_PX,
                m_object->m_screenY >> TILE_SHIFT_PX
            );
            i32 tag = VOICE_DEATHZ_FALL;
            if (attr == TILEKIND_DEATHBRIDGE_UP || attr == TILEKIND_TOGGLEDEATHBRIDGE_UP) {
                tag = VOICE_DEATHZ_HOLE;
                m_poseDeath = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation(
                    "GRUNTZ_DEATHZ_QUICKFALL2"
                );
                {
                    CWwdSpriteObject* o = m_object;
                    o->SetSortKey(-1);
                }
                SNAP_OBJECT_TO_TILE_CENTER(m_object)
            } else {
                m_poseDeath = MapFind<CAnimationSequence>(
                    m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                    "GRUNTZ_DEATHZ_FALL2"
                );
            }
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_FALL", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(tag);
            m_triggerMgr->UnregisterUnit(m_playerIndex, m_unitIndex, 0);
            StartDeathMovement();
            goto tail;
        }

        case DEATH_ELECTROCUTE: {
            m_poseDeath = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_DEATHZ_ELECTROCUTE"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_ELECTROCUTE", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_ELECTROCUTE);
            goto finalize;
        }

        case DEATH_MELT: {
            SnapToLastTile(1);
            m_poseDeath = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_DEATHZ_MELT"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_MELT", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_MELT);
            goto finalize;
        }

        case DEATH_KAROKE: {
            m_poseDeath = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_DEATHZ_KAROKE"
            );
            SwitchAnimationAndMaybeAdvance(m_poseDeath, 0);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_KAROKE", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_KARAOKE);
            goto tail;
        }

        case DEATH_EXPLODE: {
            if (m_activePickupType == PICKUP_BOMB) {
                SwitchAnimation(m_poseDeath);
                goto pathA;
            }
            m_poseDeath = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_DEATHZ_EXPLODE"
            );
            SwitchAnimation(m_poseDeath);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_EXPLODE", DEATH_FRAME());
            PLAY_VOICE_IF_VISIBLE(VOICE_DEATHZ_EXPLODE);
            goto finalize;
        }

        case DEATH_DRAIN: {
            m_poseDeath = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_EXITZ_DRAIN"
            );
            SwitchAnimation(m_poseDeath);
            APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_EXITZ", DEATH_FRAME());
            SET_ANIMATION_ACT("B");
            goto tail;
        }

        default:
            SwitchAnimation(m_poseDeath);
            APPLY_NAME_INLINE(static_cast<const char*>(m_deathFrameSetName));
            PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_DEATH);

            if (m_activePickupType == PICKUP_WARPSTONE
                && g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                SwitchAnimationByName("GRUNTZ_NORMALGRUNT_DEATH", 0);
                APPLY_NAME_INLINE("GRUNTZ_NORMALGRUNT_DEATH");
            }
            goto tail;
    }

pathA:
    APPLY_NAME_INLINE(static_cast<const char*>(m_deathFrameSetName));
    PLAY_GRUNT_CUE_IF_VISIBLE(GRUNT_VOICE_DEATH);
    deathType = DEATH_NORMAL;
    goto tail;

finalize:
    m_triggerMgr->UnregisterUnit(m_playerIndex, m_unitIndex, 0);

tail:

    if (m_activePickupType == PICKUP_WARPSTONE && g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        m_triggerMgr->DropBattlezWarpStone(
            m_object->m_screenX,
            m_object->m_screenY,
            m_warpstoneAnchorIndex
        );
    }
    if (m_aiType == AI_TOOLTHIEF) {
        TryDropToolAtCurrentTile();
    }
    m_powerupType = GRUNT_NORMAL;
    m_deathType = deathType;
    return 0;
}

#undef DEATH_FRAME

RVA(0x000612a0, 0x23c)
i32 CGrunt::UpdateDeathAnimation() {
    if (m_deathType == DEATH_DROP) {
        return 0;
    }
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) == 1) {
        if (m_activePickupType == PICKUP_BOMB && m_deathType != DEATH_MELT) {
            m_triggerMgr
                ->ApplyExplosion(m_object->m_screenX, m_object->m_screenY, 1, m_playerIndex);
        } else {
            m_triggerMgr->SpawnPuddle(
                m_object->m_screenX,
                m_object->m_screenY,
                m_playerIndex,
                IDX(m_colorIndex),
                m_deathType != DEATH_MELT,
                0x19
            );
        }
    }
    CAniAdvanceCursor* sub = &m_wwdObject->GetAnimationCursor();
    if (!sub->IsComplete()) {
        return 0;
    }
    GruntDeathType mode = m_deathType;
    if (mode == DEATH_NORMAL || mode == DEATH_SQUASH || mode == DEATH_EXPLODE
        || mode == DEATH_SHATTER) {
        SET_ANIMATION_ACT("R");
        UnregisterFromBoard(0);
        i32 dt = static_cast<i32>(g_buteMgr.GetDword("Grunt", "DecayTime", 0xbb8));
        i32 epoch;
        ClockInterval* clock = &m_idleWindowTiming;
        if (m_object->GetShadeMode() == SHADE_PAL_ALPHA_16) {
            epoch = static_cast<i32>(g_frameTime) - m_object->m_fillFraction * dt / 256;
            clock->m_interval = static_cast<u32>(dt);
            clock->m_start = static_cast<u32>(epoch);
        } else {
            clock->m_interval = static_cast<u32>(dt);
            epoch = static_cast<i32>(g_frameTime);
            clock->m_start = static_cast<u32>(epoch);
        }
        u32 elapsed = m_idleWindowTiming.Elapsed();
        CWwdSpriteObject* o = m_object;
        i32 r = static_cast<i32>(
            (static_cast<double>(elapsed) * 256.0
             / static_cast<double>(g_buteMgr.GetDword("Grunt", "DecayTime", 0xbb8)))
        );
        SET_DRAW_FILL_FRACTION(o, SHADE_PAL_ALPHA_16, r);
        return 0;
    }
    UnregisterFromBoard(0);
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return 0;
}

RVA(0x00061570, 0x11d)
i32 CGrunt::UpdateDecayFade() {
    if (m_idleWindowTiming.Expired()) {
        Hide();
        m_wwdObject->GetImageSet()->SetAllShadeModes(SHADE_COPY);
        UnregisterFromBoard(0);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return 0;
    }
    u32 elapsed = m_idleWindowTiming.Elapsed();
    CWwdSpriteObject* o = m_object;
    i32 r = static_cast<i32>(
        (static_cast<double>(elapsed) * 256.0
         / static_cast<double>(g_buteMgr.GetDword("Grunt", "DecayTime", 0xbb8)))
    );
    SET_DRAW_FILL_FRACTION(o, SHADE_PAL_ALPHA_16, r);
    return 0;
}

RVA(0x000616e0, 0xa8)
i32 CGrunt::StartAttackIdleAnimation() {
    SwitchAnimation(m_poseAttackIdle);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

    const char* name = FacingData()->AttackName().GetBuffer(0);
    SetImageFrameByName(name, frame);

    SET_ANIMATION_ACT("E");
    return 0;
}

RVA(0x000617c0, 0x127)
i32 CGrunt::UpdateAttackIdleAnimation() {
    if (m_inCombat == false) {
        ResetIdleAnimation(1, 0, 0);
        return 0;
    }

    m_wwdObject->GetAnimationCursor().Advance(static_cast<u32>(g_engineFrameDelta));

    if (m_stamina >= STAMINA_FULL) {
        if (m_attackQueued != false) {
            m_attackQueued = false;
            CGrunt* n =
                m_triggerMgr->UnitAt(m_attackTarget.m_playerIndex, m_attackTarget.m_unitIndex);
            if (n != NULL && n->IsEntranceCommitted() != false) {
                if (IsWithinReach(
                        n->GetSpriteObject()->m_screenX,
                        n->GetSpriteObject()->m_screenY
                    )) {
                    AttackGrunt(
                        m_attackTarget.m_playerIndex,
                        m_attackTarget.m_unitIndex,
                        n->GetSpriteObject()->m_screenX,
                        n->GetSpriteObject()->m_screenY
                    );
                }
            }
        }
    } else if (m_stamina > STAMINA_HALF) {
        if (m_lowStaminaCued == false) {
            PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_ATTACKIDLE);
            m_lowStaminaCued = true;
        }
    }
    return 0;
}

// @early-stop
RVA(0x00061940, 0x200)
i32 CGrunt::StartTargetedAttackAnimation(i32 targetPlayerIndex, i32 targetUnitIndex) {
    if (m_activePickupType >= PICKUP_TOYZ_FIRST) {
        return 0;
    }

    SetAttackTargetIdentity(targetPlayerIndex, targetUnitIndex);
    SET_ANIMATION_ACT("F");

    m_attackWindupActive = true;

    GruntAttackPose pose;
    switch (m_activePickupType) {
        case PICKUP_BOOMERANG:
            if (m_aiType != AI_NONE) {
                m_busy = true;
            }
            pose = GRUNT_ATTACK2;
            break;
        case PICKUP_GUNHAT:
        case PICKUP_NERFGUN:
        case PICKUP_ROCK:
        case PICKUP_TIMEBOMB:
        case PICKUP_WARPSTONE:
        case PICKUP_WELDER:
        case PICKUP_WINGZ:
            pose = GRUNT_ATTACK2;
            break;
        default:
            pose = static_cast<GruntAttackPose>(GetRandom(1));
            break;
    }

    CreateHealthSprite();

    ArmCombatTimeout();

    PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_ATTACK);

    {
        CWwdSpriteObject* sprite = m_object;
        i32 sortKey = sprite->m_screenY + 0x186c1;
        sprite->SetSortKey(sortKey);
    }

    SwitchAnimation(AT(m_poseAttack, pose));

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, el)

    char* imageSetName = FacingData()->AttackName().GetBuffer(0);
    SetImageFrameByName(imageSetName, frame);
    m_struckPose = 1;
    return 0;
}

// @early-stop
RVA(0x00061bc0, 0xb2)
i32 CGrunt::StartRangedAttackAnimation() {
    SET_ANIMATION_ACT("F");

    SwitchAnimation(AT(m_poseAttack, GRUNT_ATTACK2));

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, el)

    char* buf = FacingData()->AttackName().GetBuffer(0);
    SetImageFrameByName(buf, frame);
    m_struckPose = 1;
    return 0;
}

RVA(0x00061cb0, 0x380)
i32 CGrunt::StepAttackFire() {
    i32 advanced = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    i32 flag = 0;
    if (advanced == ANIM_EVENT_EFFECT_FRAME) {

        switch (m_activePickupType) {
            case GRUNT_GUNHAT:
            case GRUNT_NERFGUN:
            case GRUNT_ROCK:
            case GRUNT_WELDER:
            case GRUNT_WINGZ: {
                CWwdSpriteObject* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
                    0,
                    m_object->m_screenX,
                    m_object->m_screenY,
                    0,
                    "Projectile",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                spr->GetLogicRecord()->Dispatch(spr);
                CProjectile* s = static_cast<CProjectile*>(spr->GetLogicRecord()->UserLogic());
                if (s->LaunchProjectile(
                        m_activePickupType,
                        m_playerIndex,
                        m_unitIndex,
                        m_attackTargetPx.m_x,
                        m_attackTargetPx.m_y,
                        m_object->m_screenX,
                        m_object->m_screenY
                    )
                    == 0) {
                    s->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                }
                break;
            }
            case GRUNT_BOOMERANG: {
                CWwdSpriteObject* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
                    0,
                    m_object->m_screenX,
                    m_object->m_screenY,
                    0,
                    "Boomerang",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                spr->GetLogicRecord()->Dispatch(spr);
                CProjectile* s = static_cast<CProjectile*>(spr->GetLogicRecord()->UserLogic());
                if (s->LaunchProjectile(
                        m_activePickupType,
                        m_playerIndex,
                        m_unitIndex,
                        m_attackTargetPx.m_x,
                        m_attackTargetPx.m_y,
                        m_object->m_screenX,
                        m_object->m_screenY
                    )
                    == 0) {
                    s->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                }
                break;
            }
            case GRUNT_TIMEBOMB: {
                Coord pos;
                EntranceTileOffset(&pos);
                CGameObject* spr = g_gameReg->World()->ChildGroup()->CreateSprite(
                    0,
                    pos.m_x,
                    pos.m_y,
                    0xf,
                    "TimeBomb",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                spr->SetDamage(0);
                spr->GetLogicRecord()->Dispatch(spr);
                spr->SetSmarts(m_playerIndex);
                break;
            }
            default: {

                CGrunt* tgt =
                    m_triggerMgr->UnitAt(m_attackTarget.m_playerIndex, m_attackTarget.m_unitIndex);
                if (tgt != NULL) {
                    tgt->StepCombatReaction(
                        m_activePickupType,
                        m_struckPose,
                        m_playerIndex,
                        m_unitIndex,
                        m_object->m_screenX,
                        m_object->m_screenY,
                        0,
                        m_powerupType
                    );
                    PickupType t = tgt->GetEquippedToolType();
                    if (t == PICKUP_BOMB && m_powerupType != GRUNT_INVULNERABLE) {
                        m_triggerMgr->StartUnitDeath(
                            m_playerIndex,
                            m_unitIndex,
                            DEATH_EXPLODE,
                            m_attackTarget.m_playerIndex
                        );
                        return 0;
                    }
                    break;
                }
                flag = 1;
                break;
            }
        }

        m_busy = true;
        u32 dt = g_buteMgr.GetDword(static_cast<const char*>(m_animSetName), "AttackDowntime");
        if (m_powerupType == GRUNT_ROIDZ) {
            dt = 0;
        }
        m_attackTiming.Start(dt);
        m_lowStaminaCued = false;
        m_stamina = 0;
        if (m_healthSprite != NULL) {
            CreateStaminaSprite();
        }
        m_attackWindupActive = false;
    }

    CAniAdvanceCursor* cur = &m_wwdObject->GetAnimationCursor();
    if (!cur->IsComplete() && flag == 0) {
        return 0;
    }
    if (m_activePickupType == GRUNT_BOOMERANG) {
        ApplyPickup(PICKUP_NONE, 1, 0, 0);
    }
    CWwdSpriteObject* h = m_object;
    i32 zkey = h->m_screenY + 0x186a0;
    h->SetSortKey(zkey);
    i32 inCombatSnapshot = m_inCombat;
    m_busy = false;
    if (inCombatSnapshot != 0) {
        StartAttackIdleAnimation();
        return 0;
    }
    ResetIdleAnimation(1, 0, 0);
    return 0;
}

RVA(0x00062110, 0x5bc)
i32 CGrunt::UpdateArrival(i32 walking, i32 commit) {
    if (commit != 0) {
        StopVehicleLoopSound();
        if (m_arrivalAction == ARRIVAL_ACTION_USE_TOY && m_actionTargetsGrunt != false) {
            CGrunt* occ = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (occ != NULL) {
                CGameObject* inner = occ->GetSpriteObject();
                i32 innerY = inner->m_screenY;
                i32 innerX = inner->m_screenX;
                i32 xMasked = (innerX & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 yMasked = (innerY & ~TILE_MASK_PX) + TILE_HALF_PX;
                if (IsInToyUseRange(xMasked, yMasked) != 0) {
                    m_triggerMgr->UseToyAt(m_playerIndex, m_unitIndex, innerX, innerY);
                }
            }
        }

        if (m_inCombat != false && m_attackQueued == false) {
            RESET_GRUNT_COMBAT_STATE(this)
        }
        m_busy = true;
        SetEntrancePos(1, 1);

        this->RecycleCoords();

        m_toyBreakStarted = false;
        HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
        HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)

        if (m_activePickupType == PICKUP_SCROLL) {
            SET_ANIMATION_ACT("P");
            i32 toyIdx = GetRandom(1);
            SwitchAnimationAndMaybeAdvance(m_poseToy[toyIdx], 0);

            DECLARE_FIRST_ANIMATION_FRAME(frame, desc, el)
            char* buf = (&m_frameSetName)->GetBuffer(0);
            SetImageFrameByName(buf, frame);

            i32 cueTier = ((toyIdx != 0) ? 0xa : 0) + 0x406;
            i32 activeSpell = m_activeSpell;
            if (activeSpell != 0) {
                i32 tier = cueTier + activeSpell - 1;
                CGruntzMgr* g = g_gameReg;
                const LevelCoordRect* bounds =
                    g->World()->GetLevel()->m_mainPlane->GetPlaneViewRect();
                if (CGameLevel::PointInBounds(bounds, m_object->m_screenX, m_object->m_screenY)
                    != 0) {
                    g->VoiceMgr()->PlayVoice(this, tier, 0, -1, -1, -1);
                }
            } else {
                if (m_scrollSpell == 0) {
                    i32 md = 3;
                    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                        md = 6;
                    }
                    m_scrollSpell = GetRandom(1, md);
                }
                i32 tier = cueTier + m_scrollSpell - 1;
                CGruntzMgr* g = g_gameReg;
                const LevelCoordRect* bounds =
                    g->World()->GetLevel()->m_mainPlane->GetPlaneViewRect();
                if (CGameLevel::PointInBounds(bounds, m_object->m_screenX, m_object->m_screenY)
                    != 0) {
                    g->VoiceMgr()->PlayVoice(this, tier, 0, -1, -1, -1);
                }
            }
            return 0;
        } else {
            DWORD tt = g_buteMgr.GetDword(static_cast<const char*>(m_animSetName), "ToyTime");
            m_toyTiming.Start(tt);
            m_toyTime = 0x64;
            CreateToyTimeSprite();
        }
    }

    if (walking != 0) {

        m_toyTileIndex = 0;
        if (m_inCombat != false && m_attackQueued == false) {
            RESET_GRUNT_COMBAT_STATE(this)
        }
        SET_ANIMATION_ACT("L");
        SwitchAnimation(m_poseWalk);
        char* nm = FacingData()->WalkName().GetBuffer(0);
        SetImageSetByName(nm);

        DWORD tt = g_buteMgr.GetDword(static_cast<const char*>(m_animSetName), "ToyTime");
        m_idleDelayTiming.Start(tt >> 1);
        return 0;
    }

    SET_ANIMATION_ACT("G");

    CWwdSpriteObject* h = m_object;
    i32 z = h->m_screenY + 0xc3500;
    h->SetSortKey(z);

    i32 toy1DurationMs = AT(m_poseToy, GRUNT_TOY1)->GetDurationMs();
    i32 toy2DurationMs = AT(m_poseToy, GRUNT_TOY2)->GetDurationMs();
    i32 availableMs = static_cast<i32>(m_toyTiming.Remaining());
    i32 toy1ExcessMs = 0;
    if (static_cast<u32>(toy1DurationMs) > static_cast<u32>(availableMs)) {
        toy1ExcessMs = toy1DurationMs - availableMs;
    }
    i32 toy2ExcessMs = 0;
    if (static_cast<u32>(toy2DurationMs) > static_cast<u32>(availableMs)) {
        toy2ExcessMs = toy2DurationMs - availableMs;
    }
    i32 sel;
    if (toy1ExcessMs == 0 && toy2ExcessMs == 0) {
        i32 r = GetRandom(1, 100);
        sel = (r >= m_toyVariantThreshold) ? 1 : 0;
    } else if (toy1ExcessMs != 0 && toy2ExcessMs == 0) {
        sel = 0;
    } else if (toy2ExcessMs != 0 && toy1ExcessMs == 0) {
        sel = 1;
    } else {
        sel = (static_cast<u32>(toy1ExcessMs) < static_cast<u32>(toy2ExcessMs)) ? 0 : 1;
    }

    CAnimationSequence* want = m_poseToy[sel];
    if (m_wwdObject->GetAnimationCursor().GetAnimation() != want) {
        SwitchAnimation(want);
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, el)
        char* buf = (&m_frameSetName)->GetBuffer(0);
        SetImageFrameByName(buf, frame);
    }

    CWwdSpriteObject* object = m_object;
    CGruntzMgr* g = g_gameReg;
    i32 yy = object->m_screenY;
    i32 xx = object->m_screenX;

    if (sel == 0) {
        if (::PtInRect(g->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(), xx, yy)) {
            g->VoiceMgr()->PlayGruntVoiceCue(this, GRUNT_VOICE_TOY1, -1, -1, -1);
        }
    } else {
        if (::PtInRect(g->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(), xx, yy)) {
            g->VoiceMgr()->PlayGruntVoiceCue(this, GRUNT_VOICE_TOY2, -1, -1, -1);
        }
    }
    return 0;
}

RVA(0x00062840, 0x25d)
i32 CGrunt::UpdateToyUseAnimation() {
    b32 ready = m_wwdObject->GetAnimationCursor().Advance(static_cast<u32>(g_engineFrameDelta));
    CAniAdvanceCursor* sub = &m_wwdObject->GetAnimationCursor();
    if (sub->IsComplete()) {
        if (m_selected != false) {
            CreateHealthSprite();
            CreateStaminaSprite();
            CreateToySprite();
        }
        SET_ANIMATION_ACT("A");
        ApplyPickup(m_savedToolType, 1, 0, 0);
        m_busy = false;
        CGruntzMgr* g = g_gameReg;
        CMapMgr* grid = g->GetTileGrid();
        i32 tx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 ty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 flags = grid->CellFlagsAt(tx, ty);
        if (flags & 0x80) {
            SetEntrancePos(1, 1);
            m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
            return 0;
        }
        CWwdSpriteObject* h = m_object;
        i32 v = h->m_screenY + 0x186a0;
        h->SetSortKey(v);
        return 0;
    }

    i64 diff = static_cast<i64>(g_frameTime) - m_toyTiming.GetStartTime();
    if (diff >= m_toyTiming.GetInterval() && m_toyBreakStarted == false && ready == true) {
        HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
        SwitchAnimation(AT(m_poseToy, GRUNT_TOY_BREAK));
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
        char* nm = (&m_frameSetName)->GetBuffer(0);
        SetImageFrameByName(nm, frame);
        m_toyBreakStarted = true;
        PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_TOYBREAK);
        return 0;
    }
    StopVehicleLoopSound();
    if (ready == true) {
        UpdateArrival(0, 0);
    }
    return 0;
}

RVA(0x00062b40, 0x11)
i32 CGrunt::RecordFrameTick() {
    m_recordedFrameTick = g_frameTicks;
    return 1;
}

// @early-stop
RVA(0x00062b70, 0x205)
i32 CGrunt::RectSegProbe(RECT* p, POINT* e1, POINT* e2) {
    i32 e1y = e1->y;
    i32 e2y = e2->y;

    i32 py = p->top;
    if ((e1y < py) != (e2y < py)) {
        float t = static_cast<float>((py - e1y)) / static_cast<float>((e2y - e1y));
        float ix = static_cast<float>(e1->x) + t * static_cast<float>((e2->x - e1->x));

        if (ix >= static_cast<float>(p->left) && ix <= static_cast<float>(p->right)) {
            return 1;
        }
    }

    i32 pyc = p->bottom;
    if ((e1y < pyc) != (e2y < pyc)) {
        float t = static_cast<float>((pyc - e1y)) / static_cast<float>((e2y - e1y));
        float ix = static_cast<float>(e1->x) + t * static_cast<float>((e2->x - e1->x));

        if (ix >= static_cast<float>(p->left) && ix <= static_cast<float>(p->right)) {
            return 1;
        }
    }

    i32 e1x = e1->x;
    i32 px = p->left;
    i32 e2x = e2->x;
    if ((e1x > px) != (e2x > px)) {

        float t = static_cast<float>((px - e1x)) / static_cast<float>((e2x - e1x));
        float iy = static_cast<float>(e1y) + t * static_cast<float>((e2y - e1y));

        if (iy < static_cast<float>(p->bottom) && iy > static_cast<float>(p->top)) {
            return 1;
        }
    }

    i32 pxr = p->right;
    if ((e1x > pxr) != (e2x > pxr)) {

        float t = static_cast<float>((pxr - e1x)) / static_cast<float>((e2x - e1x));
        float iy = static_cast<float>(e1y) + t * static_cast<float>((e2y - e1y));

        if (iy < static_cast<float>(p->bottom) && iy > static_cast<float>(p->top)) {
            return 1;
        }
    }

    return 0;
}

// @early-stop
RVA(0x00062e10, 0x4a0)
void CGrunt::ResetIdleAnimation(i32 refreshFrame, i32 chooseIdleVariant, i32 playVoiceCue) {
    m_idleVariantActive = false;

    i32 applied = 0;

    if (IsNotAnimationAct("A") && chooseIdleVariant == 0) {

        SwitchAnimation(AT(m_poseIdle, GRUNT_IDLE1));
        m_idleWindowTiming.Start(0x3a98);
        i32 d = static_cast<i32>(g_buteMgr.GetDword("Grunt", "IdleDelay", 0x7530));
        m_idleDelayTiming.Start(0x7530 + GetRandom(0, d));
        applied = 1;
    } else if (AT(m_poseIdle, GRUNT_IDLE2) != NULL) {
        if (chooseIdleVariant != 0) {

            i32 idx = 1;
            if (AT(m_poseIdle, GRUNT_IDLE3) != NULL) {
                idx = 2;
            }
            idx = GetRandom(1, idx);
            if (playVoiceCue != 0) {
                g_gameReg->Rand();
                b32 focused = (m_playerIndex == g_curPlayer);
                if (focused && idx > 0x5a) {
                    PLAY_GRUNT_CUE_IF_VISIBLE(GRUNT_VOICE_IDLE1);
                } else if (focused || m_activePickupType != PICKUP_NONE) {
                    switch (idx) {
                        case GRUNT_IDLE_VARIANT_PRIMARY:
                            PLAY_GRUNT_CUE_IF_VISIBLE(GRUNT_VOICE_IDLE2);
                            break;
                        case GRUNT_IDLE_VARIANT_SECONDARY:
                            PLAY_GRUNT_CUE_IF_VISIBLE(GRUNT_VOICE_IDLE3);
                            break;
                        default:
                            break;
                    }
                }
            }
            SwitchAnimation(m_poseIdle[idx]);
            m_idleVariantActive = true;
            applied = 1;
        } else {

            if (m_wwdObject->GetAnimationCursor().GetAnimation() != AT(m_poseIdle, GRUNT_IDLE1)) {
                SwitchAnimation(AT(m_poseIdle, GRUNT_IDLE1));
                {
                    i32 d = static_cast<i32>(g_buteMgr.GetDword("Grunt", "IdleDelay", 0x7530));
                    applied = 1;
                    m_idleDelayTiming.Start(GetRandom(0x4e20, d));
                }
            }
        }
    } else {

        SwitchAnimation(AT(m_poseIdle, GRUNT_IDLE1));
    }

    SET_ANIMATION_ACT("A");

    if (!applied && refreshFrame == 0) {
        return;
    }

    GruntDirectionCell cell = m_facing;
    if (m_wwdObject->GetAnimationCursor().GetAnimation() != AT(m_poseIdle, GRUNT_IDLE1)) {
        switch (m_facing.m_direction) {
            case DIR_NORTHEAST:
                cell = s_gruntDirEast;
                break;
            case DIR_SOUTHEAST:
            case DIR_SOUTHWEST:
                cell = s_gruntDirSouth;
                break;
            case DIR_NORTHWEST:
                cell = s_gruntDirWest;
                break;
            default:
                break;
        }
    }

    {
        i32 col = cell.m_column + cell.m_row * 2;
        i32 base = cell.m_row + col;
        CString key = m_directionData[base].IdleName();

        APPLY_FIRST_ANIMATION_FRAME_SPRITE(key, desc, elem)
    }
}

// @early-stop
RVA(0x000633e0, 0x2f1)
i32 CGrunt::UpdateIdleAnimation() {
    if (m_busy != false && IsGruntAtSavedScreenPos(this)) {
        CGruntzMgr* g = g_gameReg;
        CMapMgr* grid = g->GetTileGrid();
        i32 tx = m_object->m_screenX >> TILE_SHIFT_PX;
        i32 ty = m_object->m_screenY >> TILE_SHIFT_PX;
        i32 flags = grid->CellFlagsAt(tx, ty);
        if (!(flags & 0x80)) {
            m_busy = false;
        }
    }

    b32 ready = m_wwdObject->GetAnimationCursor().Advance(static_cast<u32>(g_engineFrameDelta));

    if (m_idleWindowTiming.Expired()) {
        CGruntzMgr* g = g_gameReg;
        GameModeId mode = g->GetGameMode();
        if (mode != GAMEMODE_QUESTZ) {
            GruntzPlayer* slot = &g->GetPlayer(m_playerIndex);
            if (slot != NULL && slot->IsHumanControlled() != false) {
                if (m_guarding == false && m_guardCommandPending == false
                    && mode == GAMEMODE_MULTIPLAYER && g_curPlayer == m_playerIndex
                    && m_selected == false) {
                    m_triggerMgr->EnqueueGuardBegin(m_playerIndex, m_unitIndex);
                    m_guardCommandPending = true;
                    goto tail;
                }
                if (mode != GAMEMODE_MULTIPLAYER && g_curPlayer == m_playerIndex
                    && m_selected == false && m_guarding != true) {
                    BEGIN_GUARD(this);
                }
            }
        }
    }

tail:
    if (m_wwdObject->GetAnimationCursor().GetAnimation() != AT(m_poseIdle, GRUNT_IDLE1)) {

        if (m_wwdObject->GetAnimationCursor().IsComplete()) {
            ResetIdleAnimation(0, 0, 0);
        }
        return 0;
    }
    if (m_idleDelayTiming.Expired() && ready == true) {
        ResetIdleAnimation(0, 1, 1);
    }
    return 0;
}

// @early-stop
RVA(0x000637a0, 0x2f8)
i32 CGrunt::StartWalkAnimation() {
    if (IsAnimationAct("D")) {
        return 0;
    }
    if (IsAnimationAct("L")) {
        return 0;
    }

    m_walkVoiceTiming.Start(0x7530);
    m_neighborScanEnabled = false;

    if (IsAnimationAct("I")) {
        CancelToolAnimationEffects();
    }
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    m_tileMoveCommitted = false;
    if (CoordsEmpty()) {
        return 0;
    }

    Coord* targetCoord = GetHeadCoord();
    CMapMgr* tileGrid = g_gameReg->GetTileGrid();
    i32 targetCellFlags = tileGrid->CellFlagsAt(targetCoord->m_x, targetCoord->m_y);
    if (!(targetCellFlags & BRICKZ_CELL_OCCUPIED)) {
        SET_ANIMATION_ACT("D");
        SwitchAnimation(m_poseWalk);
        char* walkAnimationName = FacingData()->WalkName().GetBuffer(0);
        SetImageSetByName(walkAnimationName);
        return 0;
    } else {

        Coord currentTile = ScreenTile(this);
        i32 currentCellFlags = tileGrid->CellFlagsAt(currentTile.m_x, currentTile.m_y);
        if (!(currentCellFlags & 0x80)) {
            return 0;
        }
        m_busy = true;
        SET_ANIMATION_ACT("D");
        SwitchAnimation(m_poseWalk);
        char* walkAnimationName = FacingData()->WalkName().GetBuffer(0);
        SetImageSetByName(walkAnimationName);
        return 0;
    }
}

// @early-stop
RVA(0x00063b60, 0x1cf)
i32 CGrunt::UpdateWalkAnimation() {
    m_wwdObject->GetAnimationCursor().Advance(static_cast<u32>(g_engineFrameDelta));
    u32 elapsed = m_walkVoiceTiming.Elapsed();
    if (elapsed <= 0x2710) {
        return 0;
    }
    if (elapsed % MILLIS_PER_SECOND != 0) {
        return 0;
    }
    i32 v;
    i32 range = 0x7531 - elapsed;
    if (range == 0) {
        if ((GetRandomNumber() & 1)) {
            v = elapsed;
        } else {
            v = 0x7530;
        }
    } else {
        v = GetRandomNumber() % range + elapsed;
    }
    if (v <= 0x7148) {
        return 0;
    }
    i32 pick = GetRandomNumber() % 0x65;
    if (pick > 0x19) {
        PLAY_VOICE_IN_VIEW(VOICE_NORMALGRUNT_WALK);
    } else {
        PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_WALK);
    }
    return 0;
}

RVA(0x00063db0, 0x32f)
i32 CGrunt::UpdateVehicleUseAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, static_cast<u32>(g_engineFrameDelta))
    if (sub->IsComplete()) {
        if (m_selected) {
            CreateHealthSprite();
            CreateStaminaSprite();
            CreateToySprite();
        }
        SET_ANIMATION_ACT("A");
        ApplyPickup(m_savedToolType, 1, 0, 0);
        m_busy = false;

        CMapMgr* grid = g_gameReg->GetTileGrid();
        i32 tileX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 tileY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 cellFlags = grid->CellFlagsAt(tileX, tileY);
        if (cellFlags & 0x80) {
            SetEntrancePos(1, 1);
            m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        }
        return 0;
    }

    i64 toyElapsedMs = static_cast<i64>(g_frameTime) - m_toyTiming.GetStartTime();
    if (toyElapsedMs >= m_toyTiming.GetInterval()) {
        if (m_toyBreakStarted == false && IsGruntAtSavedScreenPos(this)) {
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
            SetEntrancePos(1, 1);
            m_toyBreakStarted = true;
            SwitchAnimationAndMaybeAdvance(AT(m_poseToy, GRUNT_TOY_BREAK), 0);

            DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
            char* frameSetName = (&m_frameSetName)->GetBuffer(0);
            SetImageFrameByName(frameSetName, frame);

            CWwdSpriteObject* gruntSprite = m_object;
            CGruntzMgr* game = g_gameReg;
            i32 screenY = gruntSprite->m_screenY;
            i32 screenX = gruntSprite->m_screenX;
            const RECT& rect = *game->World()->GetLevel()->m_mainPlane->GetPlaneViewRect();
            if (::PtInRect(&rect, screenX, screenY)) {
                game->VoiceMgr()->PlayGruntVoiceCue(this, GRUNT_VOICE_TOYBREAK, -1, -1, -1);
                StopVehicleLoopSound();
                return 0;
            }
        }
        StopVehicleLoopSound();
        return 0;
    }

    i64 idleCueElapsedMs = static_cast<i64>(g_frameTime) - m_idleDelayTiming.GetStartTime();
    if (idleCueElapsedMs >= m_idleDelayTiming.GetInterval()) {
        PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_TOYWALK);
    }

    CWwdSpriteObject* vehicleSprite = m_object;
    CGruntzMgr* game = g_gameReg;
    i32 vehicleScreenY = vehicleSprite->m_screenY;
    i32 vehicleScreenX = vehicleSprite->m_screenX;
    if (::PtInRect(game->GetViewBounds(), vehicleScreenX, vehicleScreenY)) {
        if (m_activePickupType == PICKUP_GOKART) {
            EnsureVehicleLoopSound("GRUNTZ_GOKARTGRUNT_GOKARTGRUNTLOOP");
            return 0;
        }
        if (m_activePickupType == PICKUP_BIGWHEEL) {
            EnsureVehicleLoopSound("GRUNTZ_BIGWHEELGRUNT_BIGWHEELGRUNTLOOP");
            return 0;
        }
        return 0;
    }
    StopVehicleLoopSound();
    return 0;
}

RVA(0x000641b0, 0x2c1)
i32 CGrunt::StartExitAnimation() {
    if (m_deathAnimStarted != false) {
        return 0;
    }

    FinishActiveAction();
    STOP_GRUNT_LOOP_SOUNDS;

    m_object->StopFlashing();
    m_entranceCommitted = false;
    m_deathAnimStarted = true;

    HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_selectedSprite)

    m_powerupType = GRUNT_NORMAL;
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }

    SetBusyAndDeselect();

    SET_ANIMATION_ACT("B");

    CAnimationSequence* found;
    i32 r = GetRandom(480);
    if (r > 0x140) {
        found = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation("GRUNTZ_EXITZ_ONE");
        PLAY_VOICE_IF_VISIBLE(VOICE_EXITZ_ONE);
    } else if (r > 0xa0) {
        found = m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation("GRUNTZ_EXITZ_TWO");
        PLAY_VOICE_IF_VISIBLE(VOICE_EXITZ_TWO);
    } else {
        found =
            m_wwdObject->GetWorld()->GetAnimationRegistry()->FindAnimation("GRUNTZ_EXITZ_THREE");
        PLAY_VOICE_IF_VISIBLE(VOICE_EXITZ_THREE);
    }

    CWapX::ApplyAnimation(found, 0);
    i32 frame = static_cast<CAniFrameRecord*>(
                    m_wwdObject->GetAnimationCursor().GetAnimation()->AtChecked(0)
    )
                    ->GetFrameParameter();
    SetImageFrameByName("GRUNTZ_EXITZ", frame);
    return 0;
}

// @early-stop
RVA(0x00064540, 0x11c)
i32 CGrunt::UpdateExitAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, g_engineFrameDelta)
    if (sub->IsComplete()) {
        if (m_deathType == GRUNT_DEATH_WARPOUT) {
            CState* st = g_gameReg->GetCurrentState();
            i32 lvl = st->m_levelIndex + 0x64;
            CString s;
            s.Format("WORLDZ\\LEVEL%i", lvl);
            if (st->m_levelResources->GetRezFromPath(static_cast<LPCTSTR>(s), REZ_TAG_WWD)) {
                PostMessageA(
                    g_gameReg->GetGameWindow()->GetHwnd(),
                    WM_COMMAND,
                    IDX(CMD_LOAD_WORLD),
                    lvl
                );
            }
        }
        UnregisterFromBoard(1);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000646b0, 0x9c8)
i32 CGrunt::StepCombatReaction(
    PickupType attackKind,
    i32 struckPose,
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 srcPxX,
    i32 srcPxY,
    i32 fromProjectile,
    PickupType attackerPowerupType
) {
    if (m_entranceCommitted == false || m_spawnProtectionActive != false) {
        return 0;
    }
    {
        CWwdSpriteObject* h = m_object;
        i32 v = h->m_screenY + 0x186a0;
        h->SetSortKey(v);
    }

    if (!IsNotAnimationAct("A")) {
        goto tail;
    }
    if (!IsNotAnimationAct("D")) {
        goto tail;
    }
    if (IsAnimationAct("I")) {
        if (m_activePickupType == PICKUP_WAND) {
            g_gameReg->VoiceMgr()->StopVoice(m_object->GetObjectId());
        }
        CancelToolAnimationEffects();
        goto tail;
    }
    if (GRUNT_IS_USING_TOY()) {
        goto restoreTool;
    }
    if (SettleActiveKnockback()) {
        goto tail;
    }
    if (IsAnimationAct("Q")) {
        m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_SHATTER, srcPlayerIndex);
        return 0;
    }
    if (COMPLETE_ACTIVE_PICKUP()) {
        goto tail;
    }
    SETTLE_ACTIVE_TUBE_MOVE();
    goto tail;

restoreTool:
    RESTORE_TOOL_AFTER_TOY_USE(1)

tail:
    CreateHealthSprite();
    ArmCombatTimeout();
    if (GRUNT_NOT_AT_SAVED_SCREEN_POS(this)) {
        ConsiderArrival(1);
    }
    if (ApplyCombatHitEffects(
            attackKind,
            struckPose,
            srcPlayerIndex,
            srcUnitIndex,
            srcPxX,
            srcPxY,
            fromProjectile,
            attackerPowerupType
        )
        == 0) {
        return 0;
    }

    {
        CString* rec = &g_typeColl[m_logicRecord->m_eventCode];
        if (*rec == "F") {
            if (m_entranceCommitted != false) {
                return 0;
            }
        }
    }
    m_busy = true;
    {
        CString* rec = &g_typeColl[m_logicRecord->m_eventCode];
        if (*rec != "O") {
            SET_ANIMATION_ACT("H");
            CGrunt* cellObj = m_triggerMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
            if (cellObj != NULL) {
                CGameObject* oh = cellObj->GetSpriteObject();
                i32 cx = oh->m_screenX;
                i32 cy = oh->m_screenY;
                if (m_neighborScanEnabled != false && m_entranceCommitted != false
                    && IsWithinReach(cx, cy)) {
                    if (!(g_gameReg->GetTileGrid()->CellFlagsAt(
                              m_lastTilePx.m_x >> TILE_SHIFT_PX,
                              m_lastTilePx.m_y >> TILE_SHIFT_PX
                          )
                          & 0x80)) {
                        AttackGrunt(srcPlayerIndex, srcUnitIndex, cx, cy);
                    }
                }
            }
        }
    }

    m_attackWindupActive = false;
    CAnimationSequence* pose = m_poseStruck[struckPose];
    SwitchAnimation(pose);
    i32 frame;
    {
        CAnimationSequence* desc = m_wwdObject->GetAnimationCursor().GetAnimation();
        CAniFrameRecord* elem = desc->RecordAt(0);
        frame = elem->m_frameParameter;
    }
    {
        char* cn = FacingData()->StruckName().GetBuffer(0);
        SetImageFrameByName(cn, frame);
    }
    PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_STRUCK);
    return 0;
}

RVA(0x00065300, 0x148)
i32 CGrunt::FinishStruckAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, static_cast<u32>(g_engineFrameDelta))
    if (!sub->IsComplete()) {
        return 0;
    }
    if (m_health <= 0) {
        m_entranceCommitted = false;
        m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, m_killerPlayerIndex);
        return 0;
    }
    m_busy = false;

    CMapMgr* grid = g_gameReg->GetTileGrid();
    i32 tx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 ty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 flags = grid->CellFlagsAt(tx, ty);
    if (flags & 0x80) {
        SetEntrancePos(1, 1);
        m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        return 0;
    }
    if (m_neighborScanEnabled == false && m_tileMoveCommitted != false) {
        MoveTo(m_commitPx.m_x, m_commitPx.m_y, 0, -1, 1, 0);
        return 0;
    }
    if (m_activePickupType == PICKUP_WARPSTONE) {
        ResetIdleAnimation(1, 0, 0);
        return 0;
    }
    StartAttackIdleAnimation();
    return 0;
}

RVA(0x000654b0, 0x130)
i32 CGrunt::FinishKnockbackAnimation() {

    ADVANCE_CURRENT_ANIMATION_CURSOR(sub, static_cast<u32>(g_engineFrameDelta))
    if (!sub->IsComplete()) {
        return 0;
    }
    m_busy = false;
    SnapToLastTile(1);
    SetEntrancePos(1, 1);

    m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
    if (m_health <= 0) {
        m_entranceCommitted = false;
        m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, m_killerPlayerIndex);
        return 0;
    }
    CGruntzMgr* g = g_gameReg;
    CMapMgr* grid = g->GetTileGrid();
    i32 tx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 ty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 flags = grid->CellFlagsAt(tx, ty);
    if (flags & 0x80) {
        return 0;
    }
    if (m_neighborScanEnabled == false && m_tileMoveCommitted != false) {
        MoveTo(m_commitPx.m_x, m_commitPx.m_y, 0, -1, 1, 0);
        return 0;
    }
    StartAttackIdleAnimation();
    return 0;
}

// @early-stop
RVA(0x00065630, 0x34b)
i32 CGrunt::StartToolUseAnimation(i32 tileX, i32 tileY) {
    if (IsAnimationAct("I")) {
        CancelToolAnimationEffects();
    } else {
        PLAY_GRUNT_CUE_IF_VISIBLE(GRUNT_VOICE_ITEM);
    }

    FaceTowardTile(tileX, tileY);
    m_toolTargetTile.m_x = tileX;
    m_toolTargetTile.m_y = tileY;
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }

    GruntItemPose pose = GRUNT_ITEM1;
    if (m_activePickupType == PICKUP_BOMB) {
        SET_ANIMATION_ACT("M");
        m_object->StopFlashing();
        m_timePerTile = g_buteMgr.GetDword("BOMBGRUNT", "RunningTimePerTile", 0x64);
        m_busy = true;
        m_bombRunStarting = true;
        SetEntrancePos(1, 1);
    } else if (m_activePickupType == PICKUP_TOOB) {
        m_busy = true;
        SET_ANIMATION_ACT("N");
        m_toobWaterMode = (m_toobWaterMode == false);
    } else if (m_activePickupType == PICKUP_WAND) {
        i32 voiceBase;
        if (GetRandom(99) < 80) {
            pose = GRUNT_ITEM2;
            voiceBase = VOICE_WANDSPELL_FREEZE;
        } else {
            pose = GRUNT_ITEM1;
            voiceBase = VOICE_WANDSPELL_FREEZE2;
        }

        i32 spellOverride = m_wandSpellOverride;
        m_activeSpell = spellOverride;
        if (spellOverride == 0) {
            i32 spellCount = 3;
            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                spellCount = 6;
            }
            m_activeSpell = GetRandom(1, spellCount);
        }

        i32 cueId = voiceBase + m_activeSpell - 1;
        PLAY_VOICE_IN_VIEW(cueId);

        SET_ANIMATION_ACT("I");
        m_busy = true;
        SetEntrancePos(1, 1);
    } else {
        SET_ANIMATION_ACT("I");
        SetEntrancePos(1, 1);
    }

    SwitchAnimation(AT(m_poseItem, pose));

    char* name = FacingData()->ItemName().GetBuffer(0);
    SetImageSetByName(name);
    return 0;
}

RVA(0x00065a60, 0x159)
i32 CGrunt::UpdateToolUseAnimation() {
    i32 advanced = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (advanced > 0) {
        AnimationEventCode cue = static_cast<AnimationEventCode>(advanced);
        if (cue == ANIM_EVENT_TOOL_APPLIES) {
            m_busy = true;
            u32 downtime =
                g_buteMgr.GetDword(static_cast<const char*>(m_animSetName), "ItemDowntime");
            if (m_powerupType == GRUNT_ROIDZ) {
                downtime = 0;
            }
            m_attackTiming.Start(downtime);
            m_lowStaminaCued = false;
            m_stamina = 0;
            if (m_healthSprite != NULL) {
                CreateStaminaSprite();
            }
            if (m_activePickupType == PICKUP_WAND) {
                CastSpell(m_activeSpell);
                i32 hp = m_health - g_buteMgr.GetInt("WANDGRUNT", "HealthLoss", 0x19);
                m_health = Max(0, hp);
                if (m_health <= 0) {
                    m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
                }
            }
        }
        m_triggerMgr->HandleToolAnimationCue(
            m_playerIndex,
            m_unitIndex,
            m_toolTargetTile.m_x,
            m_toolTargetTile.m_y,
            m_activePickupType,
            cue
        );
    }
    CAniAdvanceCursor* sub = &m_wwdObject->GetAnimationCursor();
    if (sub->IsComplete()) {
        m_busy = false;
        ResetIdleAnimation(1, 0, 0);
    }
    return 0;
}

RVA(0x00065c20, 0x1d5)
i32 CGrunt::FinishToobMoveAnimation() {
    i32 advanced = m_wwdObject->GetAnimationCursor().Advance(static_cast<u32>(g_engineFrameDelta));
    if (advanced > 0) {
        AnimationEventCode cue = static_cast<AnimationEventCode>(advanced);
        m_triggerMgr->HandleToolAnimationCue(
            m_playerIndex,
            m_unitIndex,
            m_toolTargetTile.m_x,
            m_toolTargetTile.m_y,
            m_activePickupType,
            cue
        );
    }
    CAniAdvanceCursor* sub = &m_wwdObject->GetAnimationCursor();
    if (!sub->IsComplete()) {
        return 0;
    }
    m_busy = false;
    if (m_selected != false) {
        CreateHealthSprite();
        CreateStaminaSprite();
        CreateToySprite();
    }
    SET_ANIMATION_ACT("D");
    SetToobWaterMode(m_toobWaterMode);
    CGruntzMgr* g = g_gameReg;
    CMapMgr* grid = g->GetTileGrid();
    i32 tx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 ty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 f1 = grid->CellFlagsAt(tx, ty);
    if (f1 & 0x2000000) {
        LoseMovementTool();
        g = g_gameReg;
    }
    grid = g->GetTileGrid();
    i32 objectId = grid->ObjectIdAt(tx, ty);
    if (objectId == 0) {
        return 0;
    }
    CGameObject* found = NULL;
    if (!g->World()->ChildGroup()->LookupRegisteredObject(objectId, found)) {
        found = NULL;
    }
    if (found == NULL) {
        grid = g_gameReg->GetTileGrid();
        grid->SetObjectIdAt(tx, ty, 0);
        return 0;
    }
    CInGameIcon* icon = static_cast<CInGameIcon*>(found->GetLogicRecord()->UserLogic());
    icon->TryGivePickupToGrunt(m_playerIndex, m_unitIndex);
    return 0;
}

RVA(0x00065e80, 0x14a0)
i32 CGrunt::BeginPickupAnimation(
    PickupType type,
    i32 forced,
    i32 helpMessageId,
    i32 pickupParam,
    i32 countStats
) {
    if (m_powerupType == GRUNT_CONVERSION || m_powerupType == GRUNT_DEATHTOUCH) {
        return 0;
    }
    if (forced == 0) {
        if (m_busy != false) {
            return 0;
        }

        bool eqA = IsAnimationAct("A");
        if (!eqA) {
            bool eqD = IsAnimationAct("D");
            if (!eqD) {
                bool eqE = IsAnimationAct("E");
                if (!eqE) {
                    return 0;
                }
            }
        }
    }
    FinishActiveAction();
    if (m_busy != false) {
        return 0;
    }
    if (type >= PICKUP_COLORBRICK_FIRST && type <= PICKUP_BRICKZ_LAST) {
        if (GetEquippedToolType() != PICKUP_BRICK) {
            return 0;
        }
    }
    if (m_toobWaterMode != false) {
        return 0;
    }
    if (m_wingzEnabled != false) {
        return 0;
    }
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    if (m_activePickupType == PICKUP_WARPSTONE) {
        if (type >= PICKUP_EQUIPPABLE_FIRST && type <= PICKUP_EQUIPPABLE_LAST) {
            return 0;
        }
        if (type >= PICKUP_TIMEDPOWERUP_FIRST && type <= PICKUP_TIMEDPOWERUP_LAST) {
            return 0;
        }
    }
    if (countStats != 0) {
        if (type >= PICKUP_EQUIPPABLE_FIRST && type <= PICKUP_EQUIPPABLE_LAST
            && type != PICKUP_WARPSTONE) {
            g_gameReg->GetGameStats()->m_toolzCollected++;
            g_gameReg->GetGameStats()
                ->m_toolPickupsByPlayer[m_playerIndex][IDX(type) - IDX(PICKUP_BOMB)]++;
        } else if (type >= PICKUP_TOYZ_FIRST && type <= PICKUP_TOYZ_LAST) {
            g_gameReg->GetGameStats()->m_toyzCollected++;
            g_gameReg->GetGameStats()
                ->m_toyPickupsByPlayer[m_playerIndex][IDX(type) - IDX(PICKUP_BABYWALKER)]++;
        } else if (type >= PICKUP_TIMEDPOWERUP_FIRST && type <= PICKUP_TIMEDPOWERUP_LAST) {
            g_gameReg->GetGameStats()->m_powerupzCollected++;
            g_gameReg->GetGameStats()
                ->m_timedPowerupPickupsByPlayer[m_playerIndex][IDX(type) - IDX(PICKUP_GHOST)]++;
        } else if (type >= PICKUP_CURSEZ_FIRST && type <= PICKUP_CURSEZ_LAST) {
            g_gameReg->GetGameStats()
                ->m_cursePickupsByPlayer[m_playerIndex][IDX(type) - IDX(PICKUP_RANDOMCOLORZ)]++;
        }
    }

    SET_ANIMATION_ACT("J");

    i32 id = 0;
    forced = 0;
    switch (type) {
        case PICKUP_NONE:
            return 1;
        case PICKUP_BOMB:
            PICKUP("GRUNTZ_PICKUPS_BOMB", VOICE_PICKUPZ_BOMB);
            break;
        case PICKUP_BOOMERANG:
            PICKUP("GRUNTZ_PICKUPS_BOOMERANG", VOICE_PICKUPZ_BOOMERANG);
            break;
        case PICKUP_BRICK:
            PICKUP("GRUNTZ_PICKUPS_BRICK", VOICE_PICKUPZ_BRICK);
            break;
        case PICKUP_CLUB:
            PICKUP("GRUNTZ_PICKUPS_CLUB", VOICE_PICKUPZ_CLUB);
            break;
        case PICKUP_GAUNTLETZ:
            PICKUP("GRUNTZ_PICKUPS_GAUNTLETZ", VOICE_PICKUPZ_GAUNTLETZ);
            break;
        case PICKUP_GLOVEZ:
            PICKUP("GRUNTZ_PICKUPS_GLOVEZ", VOICE_PICKUPZ_GLOVEZ);
            break;
        case PICKUP_GOOBER:
            PICKUP("GRUNTZ_PICKUPS_GOOBER", VOICE_PICKUPZ_GOOBER);
            break;
        case PICKUP_GRAVITYBOOTZ:
            PICKUP("GRUNTZ_PICKUPS_GRAVITYBOOTZ", VOICE_PICKUPZ_GRAVITYBOOTZ);
            break;
        case PICKUP_GUNHAT:
            PICKUP("GRUNTZ_PICKUPS_GUNHAT", VOICE_PICKUPZ_GUNHAT);
            break;
        case PICKUP_NERFGUN:
            PICKUP("GRUNTZ_PICKUPS_NERFGUN", VOICE_PICKUPZ_NERFGUN);
            break;
        case PICKUP_ROCK:
            PICKUP("GRUNTZ_PICKUPS_ROCK", VOICE_PICKUPZ_ROCK);
            break;
        case PICKUP_SHIELD:
            PICKUP("GRUNTZ_PICKUPS_SHIELD", VOICE_PICKUPZ_SHIELD);
            break;
        case PICKUP_SHOVEL:
            PICKUP("GRUNTZ_PICKUPS_SHOVEL", VOICE_PICKUPZ_SHOVEL);
            break;
        case PICKUP_SPRING:
            PICKUP("GRUNTZ_PICKUPS_SPRING", VOICE_PICKUPZ_SPRING);
            break;
        case PICKUP_SPY:
            PICKUP("GRUNTZ_PICKUPS_SPY", VOICE_PICKUPZ_SPY);
            break;
        case PICKUP_SWORD:
            PICKUP("GRUNTZ_PICKUPS_SWORD", VOICE_PICKUPZ_SWORD);
            break;
        case PICKUP_TIMEBOMB:
            PICKUP("GRUNTZ_PICKUPS_TIMEBOMB", VOICE_PICKUPZ_TIMEBOMB);
            break;
        case PICKUP_TOOB:
            PICKUP("GRUNTZ_PICKUPS_TOOB", VOICE_PICKUPZ_TOOB);
            break;
        case PICKUP_WAND:
            PICKUP("GRUNTZ_PICKUPS_WAND", VOICE_PICKUPZ_WAND);
            m_wandSpellOverride = pickupParam;
            break;
        case PICKUP_WARPSTONE:
            PICKUP("GRUNTZ_PICKUPS_WARPSTONE", VOICE_PICKUPZ_WARPSTONE);
            break;
        case PICKUP_WELDER:
            PICKUP("GRUNTZ_PICKUPS_WELDER", VOICE_PICKUPZ_WELDER);
            break;
        case PICKUP_WINGZ:
            PICKUP("GRUNTZ_PICKUPS_WINGZ", VOICE_PICKUPZ_WINGZ);
            break;
        case PICKUP_BABYWALKER:
            PICKUP("GRUNTZ_PICKUPS_BABYWALKER", VOICE_PICKUPZ_BABYWALKER);
            break;
        case PICKUP_BEACHBALL:
            PICKUP("GRUNTZ_PICKUPS_BEACHBALL", VOICE_PICKUPZ_BEACHBALL);
            break;
        case PICKUP_BIGWHEEL:
            PICKUP("GRUNTZ_PICKUPS_BIGWHEEL", VOICE_PICKUPZ_BIGWHEEL);
            break;
        case PICKUP_GOKART:
            PICKUP("GRUNTZ_PICKUPS_GOKART", VOICE_PICKUPZ_GOKART);
            break;
        case PICKUP_JACKINTHEBOX:
            PICKUP("GRUNTZ_PICKUPS_JACKINTHEBOX", VOICE_PICKUPZ_JACKINTHEBOX);
            break;
        case PICKUP_JUMPROPE:
            PICKUP("GRUNTZ_PICKUPS_JUMPROPE", VOICE_PICKUPZ_JUMPROPE);
            break;
        case PICKUP_POGOSTICK:
            PICKUP("GRUNTZ_PICKUPS_POGOSTICK", VOICE_PICKUPZ_POGOSTICK);
            break;
        case PICKUP_SCROLL:
            PICKUP("GRUNTZ_PICKUPS_SCROLL", VOICE_PICKUPZ_SCROLL);
            m_scrollSpell = pickupParam;
            break;
        case PICKUP_SQUEAKTOY:
            PICKUP("GRUNTZ_PICKUPS_SQUEAKTOY", VOICE_PICKUPZ_SQUEAKTOY);
            break;
        case PICKUP_YOYO:
            PICKUP("GRUNTZ_PICKUPS_YOYO", VOICE_PICKUPZ_YOYO);
            break;
        case PICKUP_HEALTH1:
            PICKUP("GRUNTZ_PICKUPS_HEALTH1", VOICE_PICKUPZ_HEALTH1);
            break;
        case PICKUP_HEALTH2:
            PICKUP("GRUNTZ_PICKUPS_HEALTH2", VOICE_PICKUPZ_HEALTH2);
            break;
        case PICKUP_HEALTH3:
            PICKUP("GRUNTZ_PICKUPS_HEALTH3", VOICE_PICKUPZ_HEALTH3);
            break;
        case PICKUP_CONVERSION:
            PICKUP("GRUNTZ_PICKUPS_CONVERSION", VOICE_PICKUPZ_CONVERSION);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_DEATHTOUCH:
            PICKUP("GRUNTZ_PICKUPS_DEATHTOUCH", VOICE_PICKUPZ_DEATHTOUCH);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_GHOST:
            PICKUP("GRUNTZ_PICKUPS_GHOST", VOICE_PICKUPZ_GHOST);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_INVULNERABILITY:
            PICKUP("GRUNTZ_PICKUPS_INVULNERABILITY", VOICE_PICKUPZ_INVULNERABILITY);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_REACTIVEARMOR:
            PICKUP("GRUNTZ_PICKUPS_REACTIVEARMOR", VOICE_PICKUPZ_REACTIVEARMOR);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_ROIDZ:
            PICKUP("GRUNTZ_PICKUPS_ROIDZ", VOICE_PICKUPZ_ROIDZ);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_SUPERSPEED:
            PICKUP("GRUNTZ_PICKUPS_SUPERSPEED", VOICE_PICKUPZ_SUPERSPEED);
            m_powerupDuration = pickupParam;
            break;
        case PICKUP_MEGAPHONE: {
            CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
            CAnimationSequence* pickupAnimation = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_PICKUPS_MEGAPHONE"
            );
            m_pickupAnimation = pickupAnimation;
            PickupType n = static_cast<PickupType>(play->m_statusBar->GetNextResourcePickup());
            if (countStats != 0) {
                if (n >= PICKUP_EQUIPPABLE_FIRST && n <= PICKUP_EQUIPPABLE_LAST
                    && n != PICKUP_WARPSTONE) {
                    g_gameReg->GetGameStats()->m_toolzCollected++;
                    g_gameReg->GetGameStats()
                        ->m_toolPickupsByPlayer[m_playerIndex][IDX(n) - IDX(PICKUP_BOMB)]++;
                } else if (n >= PICKUP_TOYZ_FIRST && n <= PICKUP_TOYZ_LAST) {
                    g_gameReg->GetGameStats()->m_toyzCollected++;
                    g_gameReg->GetGameStats()
                        ->m_toyPickupsByPlayer[m_playerIndex][IDX(n) - IDX(PICKUP_BABYWALKER)]++;
                }
            }
            switch (n) {
                case PICKUP_BOMB:
                    id = VOICE_MEGAPHONEZ_BOMB;
                    break;
                case PICKUP_BOOMERANG:
                    id = VOICE_MEGAPHONEZ_BOOMERANG;
                    break;
                case PICKUP_BRICK:
                    id = VOICE_MEGAPHONEZ_BRICK;
                    break;
                case PICKUP_CLUB:
                    id = VOICE_MEGAPHONEZ_CLUB;
                    break;
                case PICKUP_GAUNTLETZ:
                    id = VOICE_MEGAPHONEZ_GAUNTLETZ;
                    break;
                case PICKUP_GLOVEZ:
                    id = VOICE_MEGAPHONEZ_GLOVEZ;
                    break;
                case PICKUP_GOOBER:
                    id = VOICE_MEGAPHONEZ_GOOBER;
                    break;
                case PICKUP_GRAVITYBOOTZ:
                    id = VOICE_MEGAPHONEZ_GRAVITYBOOTZ;
                    break;
                case PICKUP_GUNHAT:
                    id = VOICE_MEGAPHONEZ_GUNHAT;
                    break;
                case PICKUP_NERFGUN:
                    id = VOICE_MEGAPHONEZ_NERFGUN;
                    break;
                case PICKUP_ROCK:
                    id = VOICE_MEGAPHONEZ_ROCK;
                    break;
                case PICKUP_SHIELD:
                    id = VOICE_MEGAPHONEZ_SHIELD;
                    break;
                case PICKUP_SHOVEL:
                    id = VOICE_MEGAPHONEZ_SHOVEL;
                    break;
                case PICKUP_SPRING:
                    id = VOICE_MEGAPHONEZ_SPRING;
                    break;
                case PICKUP_SPY:
                    id = VOICE_MEGAPHONEZ_SPY;
                    break;
                case PICKUP_SWORD:
                    id = VOICE_MEGAPHONEZ_SWORD;
                    break;
                case PICKUP_TIMEBOMB:
                    id = VOICE_MEGAPHONEZ_TIMEBOMB;
                    break;
                case PICKUP_TOOB:
                    id = VOICE_MEGAPHONEZ_TOOB;
                    break;
                case PICKUP_WAND:
                    id = VOICE_MEGAPHONEZ_WAND;
                    break;
                case PICKUP_WARPSTONE:
                    id = VOICE_MEGAPHONEZ_WARPSTONE;
                    forced = 1;
                    break;
                case PICKUP_WELDER:
                    id = VOICE_MEGAPHONEZ_WELDER;
                    break;
                case PICKUP_WINGZ:
                    id = VOICE_MEGAPHONEZ_WINGZ;
                    break;
                case PICKUP_BABYWALKER:
                    id = VOICE_MEGAPHONEZ_BABYWALKER;
                    break;
                case PICKUP_BEACHBALL:
                    id = VOICE_MEGAPHONEZ_BEACHBALL;
                    break;
                case PICKUP_BIGWHEEL:
                    id = VOICE_MEGAPHONEZ_BIGWHEEL;
                    break;
                case PICKUP_GOKART:
                    id = VOICE_MEGAPHONEZ_GOKART;
                    break;
                case PICKUP_JACKINTHEBOX:
                    id = VOICE_MEGAPHONEZ_JACKINTHEBOX;
                    break;
                case PICKUP_JUMPROPE:
                    id = VOICE_MEGAPHONEZ_JUMPROPE;
                    break;
                case PICKUP_POGOSTICK:
                    id = VOICE_MEGAPHONEZ_POGOSTICK;
                    break;
                case PICKUP_SCROLL:
                    id = VOICE_MEGAPHONEZ_SCROLL;
                    break;
                case PICKUP_SQUEAKTOY:
                    id = VOICE_MEGAPHONEZ_SQUEAKTOY;
                    break;
                case PICKUP_YOYO:
                    id = VOICE_MEGAPHONEZ_YOYO;
                    break;
                case PICKUP_REDBRICK:
                    id = VOICE_MEGAPHONEZ_GAUNTLETBREAKERBRICK;
                    break;
                case PICKUP_BLUEBRICK:
                    id = VOICE_MEGAPHONEZ_TELEPORTBRICK;
                    break;
                case PICKUP_GOLDBRICK:
                    id = VOICE_MEGAPHONEZ_INDESTRUCTIBLEBRICK;
                    break;
                case PICKUP_BLACKBRICK:
                    id = VOICE_MEGAPHONEZ_BOMBBRICK;
                    break;
                default:
                    break;
            }
            break;
        }
        case PICKUP_REDBRICK:
            PICKUP("GRUNTZ_PICKUPS_REDBRICK", VOICE_PICKUPZ_GAUNTLETBREAKERBRICK);
            break;
        case PICKUP_BLUEBRICK:
            PICKUP("GRUNTZ_PICKUPS_BLUEBRICK", VOICE_PICKUPZ_TELEPORTBRICK);
            break;
        case PICKUP_GOLDBRICK:
            PICKUP("GRUNTZ_PICKUPS_GOLDBRICK", VOICE_PICKUPZ_INDESTRUCTIBLEBRICK);
            break;
        case PICKUP_BLACKBRICK:
            PICKUP("GRUNTZ_PICKUPS_BLACKBRICK", VOICE_PICKUPZ_BOMBBRICK);
            break;
        case PICKUP_RANDOMCOLORZ:
            PICKUP("GRUNTZ_PICKUPS_RANDOMCOLORZ", VOICE_PICKUPZ_RANDOMCOLORZ);
            forced = 1;
            break;
        case PICKUP_SCREENSHAKE:
            PICKUP("GRUNTZ_PICKUPS_SCREENSHAKE", VOICE_PICKUPZ_SCREENSHAKE);
            forced = 1;
            break;
        case PICKUP_BLACKSCREEN:
            PICKUP("GRUNTZ_PICKUPS_BLACKSCREEN", VOICE_PICKUPZ_BLACKSCREEN);
            forced = 1;
            break;
        case PICKUP_MINICAM:
            PICKUP("GRUNTZ_PICKUPS_MINICAM", VOICE_PICKUPZ_MINICAM);
            forced = 1;
            break;
        case PICKUP_W:
            PICKUP("GRUNTZ_PICKUPS_W", VOICE_PICKUPZ_GENERIC);
            break;
        case PICKUP_A:
            PICKUP("GRUNTZ_PICKUPS_A", VOICE_PICKUPZ_GENERIC);
            break;
        case PICKUP_R:
            PICKUP("GRUNTZ_PICKUPS_R", VOICE_PICKUPZ_GENERIC);
            break;
        case PICKUP_P:
            PICKUP("GRUNTZ_PICKUPS_P", VOICE_PICKUPZ_GENERIC);
            break;
        case PICKUP_HELPBOX:
            PICKUP("GRUNTZ_PICKUPS_HELPBOX", VOICE_PICKUPZ_HELPBOOK);
            break;
        case PICKUP_COIN:
            PICKUP("GRUNTZ_PICKUPS_COIN", VOICE_PICKUPZ_GENERIC);
            break;
        case PICKUP_STOPWATCH:
            PICKUP("GRUNTZ_PICKUPS_STOPWATCH", VOICE_PICKUPZ_GENERIC);
            break;
        default:
            return 0;
    }

    if (m_pickupAnimation == NULL) {
        return 0;
    }
    if (id != 0) {
        CWwdSpriteObject* object = m_object;
        CGruntzMgr* g = g_gameReg;
        if ((::PtInRect(g->GetViewBounds(), object->m_screenX, object->m_screenY)) || forced != 0) {
            g->VoiceMgr()->PlayVoice(this, id, -1, 0, -1, -1);
        }
    }
    m_busy = true;
    m_pendingPickupType = type;
    m_helpMessageId = helpMessageId;
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
    SwitchAnimation(m_pickupAnimation);
    SetImageSetByName("GRUNTZ_PICKUPS");
    return 1;
}

// @early-stop
RVA(0x00067850, 0x214)
i32 CGrunt::UpdatePickupAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(cur, static_cast<u32>(g_engineFrameDelta))
    if (!(cur->IsComplete() || m_pendingPickupType == PICKUP_NONE)) {
        return 0;
    }

    RestorePreviousAppearance();

    if (m_selected != false) {
        CreateHealthSprite();
        CreateStaminaSprite();
        CreateToySprite();
    }

    PickupType mode = m_pendingPickupType;
    if (mode == PICKUP_INVALID) {
        return 0;
    }
    if (mode >= PICKUP_POWERUPZ_FIRST) {
        return ApplyPickupAndClearPending(mode);
    }
    if (mode >= PICKUP_BRICKZ_FIRST) {
        m_brickPickupType = mode;
        m_pendingPickupType = PICKUP_INVALID;
        return 1;
    }
    if (mode < PICKUP_BRICKZ_FIRST) {
        if (mode >= PICKUP_TOYZ_FIRST) {
            return SetCarriedToy(mode);
        }
        return ApplyPickupAndClearPending(mode);
    }
    return 0;
}

RVA(0x00067b00, 0x92)
i32 CGrunt::GruntInRadius(i32 playerIndex, i32 unitIndex) {
    CGrunt* other = m_triggerMgr->UnitAt(playerIndex, unitIndex);
    if (other != NULL && other->IsEntranceCommitted() != false
        && other->GetPowerupType() != GRUNT_GHOST) {
        i32 ox = other->m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 oy = other->m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 tx = m_defenderPx.m_x >> TILE_SHIFT_PX;
        i32 ty = m_defenderPx.m_y >> TILE_SHIFT_PX;
        i32 dx = ox - tx;
        i32 dy = oy - ty;
        i32 sum = m_defenderRadius + m_reachRect.right;
        i32 dist2 = abs(SquaredDistance(dy, dx));
        return dist2 < SQR(sum) ? 1 : 0;
    }
    return 0;
}

RVA(0x00067bd0, 0x2ef)
i32 CGrunt::StartEntranceAnimation(GruntEntranceMode mode) {
    SET_ANIMATION_ACT("K");

    m_entranceArmed = true;
    m_entranceCommitted = false;
    m_busy = true;
    CWwdSpriteObject* h = m_object;
    h->SetSortKey(SORTKEY_ACTOR);

    Deselect();

    CString key;

    CAnimationSequence* found;

    if (mode == GRUNT_ENTRANCE_WORMHOLE) {
        i32 onScreen = 0;
        {
            i32 y = m_object->m_screenY;
            i32 x = m_object->m_screenX;
            if (::PtInRect(g_gameReg->GetViewBounds(), x, y)) {
                onScreen = 1;
            } else {

                CTriggerMgr* tm = g_gameReg->GetTriggerMgr();
                CGrunt* focus = tm->SoleSelectedGrunt();
                if (this == focus && m_playerIndex == g_curPlayer) {
                    onScreen = 1;
                }
            }
        }

        i32 r = GetRandom(0, 0x1e0);
        if (r > 0x140) {
            found = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_ENTRANCEZ_ONE"
            );
            if (onScreen) {
                g_gameReg->VoiceMgr()->PlayVoice(this, VOICE_ENTRANCEZ_ONE, -1, 0, -1, -1);
            }
            key = "GRUNTZ_ENTRANCEZ";
        } else if (r > 0xa0) {
            found = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_ENTRANCEZ_TWO"
            );
            if (onScreen) {
                g_gameReg->VoiceMgr()->PlayVoice(this, VOICE_ENTRANCEZ_TWO, -1, 0, -1, -1);
            }
            key = "GRUNTZ_ENTRANCEZ";
        } else {
            found = MapFind<CAnimationSequence>(
                m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
                "GRUNTZ_ENTRANCEZ_THREE"
            );
            if (onScreen) {
                g_gameReg->VoiceMgr()->PlayVoice(this, VOICE_ENTRANCEZ_THREE, -1, 0, -1, -1);
            }
            key = "GRUNTZ_ENTRANCEZ";
        }
    } else if (mode == GRUNT_ENTRANCE_DROP) {
        found = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_ENTRANCEZ_DROP"
        );
        key = "GRUNTZ_ENTRANCEZ_DROP";
    } else {
        found = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_ENTRANCEZ_RESSURECT"
        );
        key = "GRUNTZ_DEATHZ_MELT";
    }

    if (!found) {
        ResetIdleAnimation(1, 0, 0);
    } else {
        SwitchAnimation(found);
        APPLY_FIRST_ANIMATION_FRAME_SPRITE(key, desc, elem)
    }
    return 0;
}

#define RESOLVE_ENTRANCE_OCCUPANT()                                                                \
    do {                                                                                           \
        CGruntzMapMgr* grid = g_gameReg->GetTileGrid();                                            \
        Coord tile = ScreenTile(this);                                                             \
        i32 flags = grid->CellFlagsAt(tile.m_x, tile.m_y);                                         \
        if (flags & BRICKZ_CELL_OCCUPIED) {                                                        \
            i32 owner = grid->OccupantAt(static_cast<u32>(tile.m_x), static_cast<u32>(tile.m_y));  \
            i32 playerIndex = GruntIdentity::UnpackPlayerIndex(owner);                             \
            i32 unitIndex = GruntIdentity::UnpackUnitIndex(owner);                                 \
            if (m_playerIndex != playerIndex || m_unitIndex != unitIndex) {                        \
                m_triggerMgr->StartUnitDeath(playerIndex, unitIndex, DEATH_SQUASH, m_playerIndex); \
            }                                                                                      \
        }                                                                                          \
    } while (0)

#define COMPLETE_ENTRANCE_COMMIT()                                                                 \
    do {                                                                                           \
        m_entranceCommitted = true;                                                                \
        i32 sortKey = m_object->m_screenY + 0x186a0;                                               \
        m_object->SetSortKey(sortKey);                                                             \
        CAnimationSequence* found = NULL;                                                          \
        CAnimationSequence* cached = m_wwdObject->GetAnimationCursor().GetAnimation();             \
        MapLookup(                                                                                 \
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,                         \
            "GRUNTZ_ENTRANCEZ_DROP",                                                               \
            found                                                                                  \
        );                                                                                         \
        if (found == cached) {                                                                     \
            if (m_playerIndex == g_curPlayer) {                                                    \
                g_gameReg->VoiceMgr()->PlayVoice(this, VOICE_CURSOR_GOOD, -1, 0, -1, -1);                      \
                m_triggerMgr->SelectUnit(m_playerIndex, m_unitIndex, 0, 0);                        \
            }                                                                                      \
            m_spawnProtectionActive = true;                                                        \
            m_entranceTiming.Start(g_buteMgr.GetDword("Grunt", "EntranceSafeTime", 5000));         \
            m_flashTiming.m_intervalLo = 0;                                                        \
            m_flashTiming.m_intervalHi = 0;                                                        \
        } else if (m_triggerMgr->IsUnitSelected(m_playerIndex, m_unitIndex)) {                     \
            Select();                                                                              \
        }                                                                                          \
        m_busy = false;                                                                            \
        ReadConfigFromButeMgr();                                                                   \
        BuildImageSetNames(0, 0);                                                                  \
        LoadAnimationSet(0, 0);                                                                    \
    } while (0)

RVA(0x00067f80, 0x313)
// @early-stop
i32 CGrunt::UpdateEntranceAnimation() {
    if (m_wwdObject->GetAnimationCursor().Advance(static_cast<u32>(g_engineFrameDelta)) == 1) {
        RESOLVE_ENTRANCE_OCCUPANT();
        CWwdSpriteObject* h = m_object;
        i32 oldX = m_lastTilePx.m_x;
        m_entranceArmed = false;
        i32 newPxX = h->m_screenX;
        i32 newPxY = h->m_screenY;
        i32 oldTileX = oldX >> TILE_SHIFT_PX;
        i32 oldTileY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 newTileX = newPxX >> TILE_SHIFT_PX;
        i32 newTileY = newPxY >> TILE_SHIFT_PX;

        if (oldX != -1 && m_lastTilePx.m_y != -1) {
            CGruntzMapMgr* og = g_gameReg->GetTileGrid();
            og->ReleaseCellOccupancy(oldTileX, oldTileY);
        }
        {
            CGruntzMapMgr* ng = g_gameReg->GetTileGrid();
            ng->AcquireCellOccupancy(newTileX, newTileY, m_playerIndex, m_unitIndex);
        }
        m_lastTilePx.m_x = newPxX;
        m_lastTilePx.m_y = newPxY;
        m_triggerMgr->WireTileSwitchLogic(this, newPxX, newPxY);

        COMPLETE_ENTRANCE_COMMIT();
    }

    CAniAdvanceCursor* cur = &m_wwdObject->GetAnimationCursor();
    if (!cur->IsComplete()) {
        return 0;
    }
    ResetIdleAnimation(1, 0, 0);
    return 0;
}

RVA(0x00068370, 0x14c)
i32 CGrunt::UpdateBombRunAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(cur, static_cast<u32>(g_engineFrameDelta))
    if (cur->IsComplete()) {
        m_bombRunStarting = false;
        SwitchAnimation(AT(m_poseItem, GRUNT_ITEM2));

        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

        const char* name = FacingData()->ItemName().GetBuffer(0);
        SetImageFrameByName(name, frame);
    }

    if (m_bombRunStarting == false) {
        i32 playerIndex;
        i32 unitIndex;
        m_entranceCommitted = false;
        if (m_triggerMgr->FindGruntAtPoint(
                m_object->m_screenX,
                m_object->m_screenY,
                &playerIndex,
                &unitIndex,
                0
            )
            != NULL) {
            m_triggerMgr->StartUnitDeath(playerIndex, unitIndex, DEATH_EXPLODE, -1);
            m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
        } else {
            m_entranceCommitted = true;
        }
    }
    return 0;
}

RVA(0x00068520, 0x2a2)
i32 CGrunt::StartBombGruntRun() {
    FinishActiveAction();
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_selectedSprite)
    m_powerupType = GRUNT_NORMAL;
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    SetBusyAndDeselect();
    SnapToLastTile(1);
    SetEntrancePos(1, 1);
    if (ApplyPickup(PICKUP_BOMB, 1, 0, 1) == 0) {
        CWwdSpriteObject* h = m_object;
        m_triggerMgr->SpawnExplosion(h->m_screenX, h->m_screenY, -1, 0);
        return 0;
    }
    i32 dx = GetRandom(-1, 1);
    i32 dy = GetRandom(-1, 1);
    if (dx == 0 && dy == 0) {
        dx = 1;
    }
    {
        CWwdSpriteObject* h = m_object;
        dx += h->m_screenX >> TILE_SHIFT_PX;
        dy += h->m_screenY >> TILE_SHIFT_PX;
    }
    FaceTowardTile(dx, dy);
    m_toolTargetTile.m_x = dx;
    m_toolTargetTile.m_y = dy;
    SET_ANIMATION_ACT("M");
    m_timePerTile = static_cast<i32>(g_buteMgr.GetDword("BOMBGRUNT", "RunningTimePerTile", 0x64));
    m_bombRunStarting = true;
    PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_ITEM);
    SwitchAnimation(AT(m_poseItem, GRUNT_ITEM1));
    char* cn = FacingData()->ItemName().GetBuffer(0);
    SetImageSetByName(cn);
    return 0;
}

// @early-stop
RVA(0x00068880, 0x67c)
i32 CGrunt::SetWingzEnabled(b32 enable) {
    if (enable != false) {
        m_wingzEnabled = true;
        m_wingzTiming.Start(static_cast<i32>((static_cast<double>(m_wingzTime) * 100.0 - (-0.5))));
        CreateWingzTimeSprite();

        m_directionData[0].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_ITEM";
        m_directionData[1].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionData[2].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_ITEM";
        m_directionData[3].IdleName() = "GRUNTZ_WINGZGRUNT_WEST_ITEM";
        m_directionData[4].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionData[5].IdleName() = "GRUNTZ_WINGZGRUNT_EAST_ITEM";
        m_directionData[6].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_ITEM";
        m_directionData[7].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTH_ITEM";
        m_directionData[8].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_ITEM";
        m_directionData[0].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_ITEM";
        m_directionData[1].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionData[2].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_ITEM";
        m_directionData[3].WalkName() = "GRUNTZ_WINGZGRUNT_WEST_ITEM";
        m_directionData[4].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionData[5].WalkName() = "GRUNTZ_WINGZGRUNT_EAST_ITEM";
        m_directionData[6].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_ITEM";
        m_directionData[7].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTH_ITEM";
        m_directionData[8].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_ITEM";

        m_poseWalk = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_ITEM"
        );
        CAnimationSequence* pose = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_ITEM"
        );
        AT(m_poseIdle, GRUNT_IDLE3) = NULL;
        AT(m_poseIdle, GRUNT_IDLE1) = pose;
        AT(m_poseIdle, GRUNT_IDLE2) = pose;
        AT(m_poseIdle, GRUNT_IDLE4) = NULL;
        AT(m_poseIdle, GRUNT_IDLE5) = NULL;

        PLAY_GRUNT_CUE_IN_VIEW(GRUNT_VOICE_ITEM);
    } else {
        ClearWingz();

        m_directionData[0].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_WALK";
        m_directionData[1].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_WALK";
        m_directionData[2].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_WALK";
        m_directionData[3].WalkName() = "GRUNTZ_WINGZGRUNT_WEST_WALK";
        m_directionData[4].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_WALK";
        m_directionData[5].WalkName() = "GRUNTZ_WINGZGRUNT_EAST_WALK";
        m_directionData[6].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_WALK";
        m_directionData[7].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTH_WALK";
        m_directionData[8].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_WALK";
        m_directionData[0].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_IDLE";
        m_directionData[1].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_IDLE";
        m_directionData[2].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_IDLE";
        m_directionData[3].IdleName() = "GRUNTZ_WINGZGRUNT_WEST_IDLE";
        m_directionData[4].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_IDLE";
        m_directionData[5].IdleName() = "GRUNTZ_WINGZGRUNT_EAST_IDLE";
        m_directionData[6].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_IDLE";
        m_directionData[7].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTH_IDLE";
        m_directionData[8].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_IDLE";

        m_poseWalk = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_WALK"
        );
        AT(m_poseIdle, GRUNT_IDLE1) = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_IDLE1"
        );
        AT(m_poseIdle, GRUNT_IDLE2) = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_IDLE2"
        );
        AT(m_poseIdle, GRUNT_IDLE3) = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_IDLE3"
        );
        AT(m_poseIdle, GRUNT_IDLE4) = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_IDLE4"
        );
        AT(m_poseIdle, GRUNT_IDLE5) = MapFind<CAnimationSequence>(
            m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
            "GRUNTZ_WINGZGRUNT_IDLE5"
        );
    }

    if (IsAnimationAct("D")) {
        SwitchAnimation(m_poseWalk);
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
        char* buf = FacingData()->WalkName().GetBuffer(0);
        SetImageFrameByName(buf, frame);
        return 1;
    }

    if (IsAnimationAct("A")) {
        SwitchAnimation(AT(m_poseIdle, GRUNT_IDLE1));
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
        char* buf = FacingData()->IdleName().GetBuffer(0);
        SetImageFrameByName(buf, frame);
    }
    return 1;
}

RVA(0x000690a0, 0x1c5)
i32 CGrunt::UpdateScrollUseAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(anim, static_cast<u32>(g_engineFrameDelta))
    if (!anim->IsComplete()) {
        return 0;
    }

    if (m_toyBreakStarted == false) {
        SwitchAnimation(AT(m_poseToy, GRUNT_TOY_BREAK));

        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

        char* buf = (&m_frameSetName)->GetBuffer(0);
        SetImageFrameByName(buf, frame);

        m_toyBreakStarted = true;
        i32 activeSpell = m_activeSpell;
        if (activeSpell != 0) {
            CastSpell(activeSpell);
        } else {
            CastSpell(m_scrollSpell);
        }
        return 0;
    }

    if (m_selected != false) {
        CreateHealthSprite();
        CreateStaminaSprite();
        CreateToySprite();
    }

    SET_ANIMATION_ACT("A");
    ApplyPickup(m_savedToolType, 1, 0, 0);
    m_busy = false;

    i32 tx = m_lastTilePx.m_x >> TILE_SHIFT_PX;
    CGruntzMapMgr* board = g_gameReg->GetTileGrid();
    i32 ty = m_lastTilePx.m_y >> TILE_SHIFT_PX;
    i32 flags = board->CellFlagsAt(tx, ty);

    if (flags & 0x80) {
        SetEntrancePos(1, 1);
        m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
        return 0;
    }

    CWwdSpriteObject* h = m_object;
    i32 z = h->m_screenY + 0x186a0;
    h->SetSortKey(z);
    return 0;
}

RVA(0x000692f0, 0x850)
i32 CGrunt::BeginFreezeAnimation() {
    if (m_entranceCommitted == false) {
        return 0;
    }

    bool eq;

    eq = IsNotAnimationAct("A");
    if (!eq) {
        goto finalize;
    }
    eq = IsNotAnimationAct("D");
    if (!eq) {
        goto finalize;
    }
    eq = IsAnimationAct("I");
    if (eq) {
        if (m_activePickupType == PICKUP_WAND) {
            g_gameReg->VoiceMgr()->StopVoice(m_object->GetObjectId());
        }
        CancelToolAnimationEffects();
        if (m_activePickupType != PICKUP_BOMB) {
            goto finalize;
        }
        m_triggerMgr->StartUnitDeath(m_playerIndex, m_unitIndex, DEATH_NORMAL, -1);
        return 0;
    }
    if (GRUNT_IS_USING_TOY()) {
        goto idleReseed;
    }
    if (SettleActiveKnockback()) {
        goto finalize;
    }
    if (COMPLETE_ACTIVE_PICKUP()) {
        goto finalize;
    }

    if (SETTLE_ACTIVE_TUBE_MOVE()) {
        goto finalize;
    }
    if (TERMINATE_ACTIVE_BOMB_RUN(eq)) {
        return 0;
    }
    goto finalize;

idleReseed:
    RESTORE_TOOL_AFTER_TOY_USE(0)

finalize:
    ConsiderArrival(1);
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
    if (m_inCombat != false && m_attackQueued == false) {
        RESET_GRUNT_COMBAT_STATE(this)
    }
    SetBusyAndDeselect();
    SET_ANIMATION_ACT("Q");
    {
        i32 z = m_object->m_screenY + 0x186a0;
        CWwdSpriteObject* o = m_object;
        SET_SORT_KEY_IF_CHANGED(o, z)
    }
    SwitchAnimationByName("GRUNTZ_DEATHZ_FREEZE", 0);
    {
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
        APPLY_LOOKUP_SPRITE_INLINE("GRUNTZ_DEATHZ_FREEZE", frame);
    }
    m_freezeUnfrozen = false;
    m_freezeDelayDone = true;
    return 0;
}

RVA(0x00069d60, 0x1e1)
i32 CGrunt::UpdateFreezeAnimation() {
    ADVANCE_CURRENT_ANIMATION_CURSOR(cur, static_cast<u32>(g_engineFrameDelta))
    if (cur->IsComplete()) {
        if (m_freezeUnfrozen != false) {
            m_busy = false;
            ReadConfigFromButeMgr();
            BuildImageSetNames(0, 0);
            LoadAnimationSet(0, 0);
            ResetIdleAnimation(1, 0, 0);
            Coord tile = ScreenTile(LastTilePx());
            if (g_gameReg->GetTileGrid()->CellFlagsAt(tile.m_x, tile.m_y) & 0x80) {
                m_triggerMgr->WireTileSwitchLogic(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
            }
            return 0;
        }
        SwitchAnimationByName("GRUNTZ_DEATHZ_SPARKLE", 0);
        m_idleDelayTiming.Start(g_buteMgr.GetDword("Spellz", "FreezeDelay", 0x2710));
        m_freezeDelayDone = false;
    }
    if (m_freezeDelayDone == false) {
        if (m_idleDelayTiming.Expired()) {
            SwitchAnimationByName("GRUNTZ_DEATHZ_UNFREEZE", 0);
            PLAY_VOICE_IN_VIEW(VOICE_DEATHZ_UNFREEZE);
            m_freezeUnfrozen = true;
            m_freezeDelayDone = true;
        }
    }
    return 0;
}

RVA(0x00069fd0, 0x69)
i32 CGrunt::UpdateMovingDeathAnimation() {

    ADVANCE_CURRENT_ANIMATION_CURSOR(cur, static_cast<u32>(g_engineFrameDelta))
    if (!cur->IsComplete()) {
        return 0;
    }
    UnregisterFromBoard(0);
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return 0;
}

RVA(0x0006a060, 0x520)
i32 CGrunt::StartDeathMovement() {
    m_moveSpeed = 16.0 / static_cast<double>(g_buteMgr.GetDword("Grunt", "MovingDeathTime", 0x3e8));

    CGruntzMgr* g = g_gameReg;
    CState* state = g->GetCurrentState();
    CGruntzMapMgr* b = g->GetTileGrid();
    CWwdSpriteObject* h = m_object;
    i32 tileY = h->m_screenY >> TILE_SHIFT_PX;
    i32 tileX = h->m_screenX >> TILE_SHIFT_PX;
    i32 tileId = b->TileIdAt(tileX, tileY);

    LevelArea area = state->GetLevelArea();

    if (area < AREA_TILESET_B_FIRST) {
        switch (static_cast<MovingDeathTileSetAId>(tileId)) {
            case MOVING_DEATH_A_S_1:
            case MOVING_DEATH_A_S_2:
                MV_S;
                break;
            case MOVING_DEATH_A_SW_1:
            case MOVING_DEATH_A_SW_2:
            case MOVING_DEATH_A_SW_3:
                MV_SW;
                break;
            case MOVING_DEATH_A_W_1:
            case MOVING_DEATH_A_W_2:
                MV_W;
                break;
            case MOVING_DEATH_A_NW_1:
            case MOVING_DEATH_A_NW_2:
            case MOVING_DEATH_A_NW_3:
                MV_NW;
                break;
            case MOVING_DEATH_A_N_1:
            case MOVING_DEATH_A_N_2:
                MV_N;
                break;
            case MOVING_DEATH_A_NE_1:
            case MOVING_DEATH_A_NE_2:
            case MOVING_DEATH_A_NE_3:
                MV_NE;
                break;
            case MOVING_DEATH_A_E_1:
            case MOVING_DEATH_A_E_2:
                MV_E;
                break;
            case MOVING_DEATH_A_SE_1:
            case MOVING_DEATH_A_SE_2:
            case MOVING_DEATH_A_SE_3:
                MV_SE;
                break;
            default:
                return 0;
        }
    } else {
        switch (static_cast<MovingDeathTileSetBId>(tileId)) {
            case MOVING_DEATH_B_N_1:
            case MOVING_DEATH_B_N_2:
            case MOVING_DEATH_B_N_3:
            case MOVING_DEATH_B_N_4:
                MV_N;
                break;
            case MOVING_DEATH_B_NE_1:
            case MOVING_DEATH_B_NE_2:
            case MOVING_DEATH_B_NE_3:
            case MOVING_DEATH_B_NE_4:
            case MOVING_DEATH_B_NE_5:
                MV_NE;
                break;
            case MOVING_DEATH_B_E_1:
            case MOVING_DEATH_B_E_2:
            case MOVING_DEATH_B_E_3:
            case MOVING_DEATH_B_E_4:
                MV_E;
                break;
            case MOVING_DEATH_B_SE_1:
            case MOVING_DEATH_B_SE_2:
            case MOVING_DEATH_B_SE_3:
            case MOVING_DEATH_B_SE_4:
            case MOVING_DEATH_B_SE_5:
            case MOVING_DEATH_B_SE_6:
                MV_SE;
                break;
            case MOVING_DEATH_B_S_1:
            case MOVING_DEATH_B_S_2:
                MV_S;
                break;
            case MOVING_DEATH_B_SW_1:
            case MOVING_DEATH_B_SW_2:
            case MOVING_DEATH_B_SW_3:
            case MOVING_DEATH_B_SW_4:
            case MOVING_DEATH_B_SW_5:
            case MOVING_DEATH_B_SW_6:
                MV_SW;
                break;
            case MOVING_DEATH_B_W_1:
            case MOVING_DEATH_B_W_2:
            case MOVING_DEATH_B_W_3:
            case MOVING_DEATH_B_W_4:
                MV_W;
                break;
            case MOVING_DEATH_B_NW_1:
            case MOVING_DEATH_B_NW_2:
            case MOVING_DEATH_B_NW_3:
            case MOVING_DEATH_B_NW_4:
            case MOVING_DEATH_B_NW_5:
                MV_NW;
                break;
            default:
                return 0;
        }
    }
#undef MV_VEC
#undef MV_N
#undef MV_S
#undef MV_E
#undef MV_W
#undef MV_NE
#undef MV_NW
#undef MV_SE
#undef MV_SW

    SET_ANIMATION_ACT("S");
    return 1;
}

#define FINISH_ENTRANCE_DROP()                                                                     \
    do {                                                                                           \
        RESOLVE_ENTRANCE_OCCUPANT();                                                               \
        m_entranceArmed = false;                                                                   \
        i32 newX = m_object->m_screenX;                                                            \
        i32 newY = m_object->m_screenY;                                                            \
        i32 oldTx = m_lastTilePx.m_x >> TILE_SHIFT_PX;                                             \
        i32 oldTy = m_lastTilePx.m_y >> TILE_SHIFT_PX;                                             \
        i32 newTx = newX >> TILE_SHIFT_PX;                                                         \
        i32 newTy = newY >> TILE_SHIFT_PX;                                                         \
        if (oldTx != -1 && oldTy != -1) {                                                          \
            CGruntzMapMgr* oldGrid = g_gameReg->GetTileGrid();                                     \
            oldGrid->ReleaseCellOccupancy(oldTx, oldTy);                                           \
        }                                                                                          \
        CGruntzMapMgr* newGrid = g_gameReg->GetTileGrid();                                         \
        newGrid->AcquireCellOccupancy(newTx, newTy, m_playerIndex, m_unitIndex);                   \
        m_lastTilePx.m_x = newX;                                                                   \
        m_lastTilePx.m_y = newY;                                                                   \
        m_triggerMgr->WireTileSwitchLogic(this, newX, newY);                                       \
        COMPLETE_ENTRANCE_COMMIT();                                                                \
    } while (0)

RVA(0x0006a6d0, 0x936)
i32 CGrunt::FinishActiveAction() {
    if (!IsNotAnimationAct("A")) {
        goto retZero;
    }
    if (!IsNotAnimationAct("D")) {
        goto retZero;
    }
    if (IsAnimationAct("I")) {
        if (m_activePickupType == PICKUP_WAND) {
            g_gameReg->VoiceMgr()->StopVoice(m_object->GetObjectId());
        }
        CancelToolAnimationEffects();
        return 1;
    }
    if (GRUNT_IS_USING_TOY()) {
        goto idleReseed;
    }
    if (SettleActiveKnockback()) {
        return 1;
    }
    if (COMPLETE_ACTIVE_PICKUP()) {
        return 1;
    }

    if (SETTLE_ACTIVE_TUBE_MOVE()) {
        return 1;
    }

    if (!IsAnimationAct("K") || m_entranceArmed == false) {
        goto retZero;
    }

    FINISH_ENTRANCE_DROP();
    return 1;

idleReseed:
    RESTORE_TOOL_AFTER_TOY_USE(1)
    return 1;

retZero:
    return 0;
}

#undef RESOLVE_ENTRANCE_OCCUPANT
#undef FINISH_ENTRANCE_DROP
#undef COMPLETE_ENTRANCE_COMMIT

RVA(0x0006b260, 0x5)
i32 CGrunt::StepAttackAction() {

    return StepAttackFire();
}

RVA(0x0006b270, 0x1b)
CObject* CAnimationSequence::AtChecked(i32 i) const {
    return GetAt(i);
}

RVA(0x0006b2a0, 0x23)
CAnimationSequence* AnimationRegistry::FindAnimation(const char* key) {
    CAnimationSequence* animation = MapFind<CAnimationSequence>(m_animations, key);
    return animation;
}

RVA(0x0006b2e0, 0x39)
void CWapX::ApplyAnimation(CAnimationSequence* animation, i32 advanceImmediately) {
    m_previousAnimation = m_wwdObject->GetAnimationCursor().GetAnimation();
    CAniAdvanceCursor* cursor = &m_wwdObject->GetAnimationCursor();
    cursor->SetAnimation(animation);
    if (advanceImmediately != 0) {
        cursor->Advance(static_cast<i32>(g_engineFrameDelta));
    }
}

RVA(0x0006b330, 0x2a)
i32 CGameLevel::PointInBounds(const LevelCoordRect* r, i32 x, i32 y) {
    return ::PtInRect(r, x, y);
}
