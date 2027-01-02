#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActId.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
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
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/HazardConstants.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/MovingDeathTileId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/State.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Logic/UserLogic.h>
#include <Motion/MovingLogicSerial.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap/AniMgr.h>
#include <Wap/CImage.h>
#include <Wap/Dynamic.h>
#include <Wap/ImageSet.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wap32/Wap32.h>
#include <Wwd/Ani.h>
#include <Wwd/AniAdvance.h>
#include <Wwd/AniAdvanceCursor.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/DynamicMgrLookupInline.h>
#include <Wwd/LogicState.h>
#include <Wwd/RenderStateInline.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA_DYNINIT(0x0005b820, 0x5, N)
RVA_DYNINIT(0x0005b840, 0x1a, N)
RVA_DYNINIT(0x0005b870, 0x5, NE)
RVA_DYNINIT(0x0005b890, 0x1a, NE)
RVA_DYNINIT(0x0005b8c0, 0x5, E)
RVA_DYNINIT(0x0005b8e0, 0x1f, E)
RVA_DYNINIT(0x0005b910, 0x5, SE)
RVA_DYNINIT(0x0005b930, 0x1a, SE)
RVA_DYNINIT(0x0005b960, 0x5, S)
RVA_DYNINIT(0x0005b980, 0x1f, S)
RVA_DYNINIT(0x0005b9b0, 0x5, SW)
RVA_DYNINIT(0x0005b9d0, 0x1f, SW)
RVA_DYNINIT(0x0005ba00, 0x5, W)
RVA_DYNINIT(0x0005ba20, 0x1f, W)
RVA_DYNINIT(0x0005ba50, 0x5, NW)
RVA_DYNINIT(0x0005ba70, 0x17, NW)
RVA_DYNINIT(0x0005baa0, 0x5, None)
RVA_DYNINIT(0x0005bac0, 0x1a, None)

RVA(0x0005baf0, 0xf4)
i32 Grunt(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CGrunt)
}

RVA_DYNINIT(0x0005bc30, 0xa, CGrunt::m_stateMap)
RVA_DYNINIT(0x0005bc50, 0x15, CGrunt::m_stateMap)
RVA_DYNINIT(0x0005bc80, 0xe, CGrunt::m_stateMap)
RVA_DYNINIT(0x0005bca0, 0x1f, CGrunt::m_stateMap)
DATA(0x00244af0)
CActReg CGrunt::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0005bcd0, 0x102)
void CGrunt::ProcessState(u32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0005be30, 0x9e5)
void CGrunt::BuildStateMap() {
    CActReg& registry = CGrunt::m_stateMap;
    REGISTER_ACT(registry, "A", &CGrunt::Idle);
    REGISTER_ACT(registry, "B", &CGrunt::Exit);
    REGISTER_ACT(registry, "C", &CGrunt::Death);
    REGISTER_ACT(registry, "D", &CGrunt::Moving);
    REGISTER_ACT(registry, "E", &CGrunt::AttackIdle);
    REGISTER_ACT(registry, "F", &CGrunt::Attack);
    REGISTER_ACT(registry, "G", &CGrunt::UsingToy);
    REGISTER_ACT(registry, "H", &CGrunt::Struck);
    REGISTER_ACT(registry, "I", &CGrunt::UsingItem);
    REGISTER_ACT(registry, "J", &CGrunt::AcquireItem);
    REGISTER_ACT(registry, "K", &CGrunt::Enter);
    REGISTER_ACT(registry, "L", &CGrunt::MovingToy);
    REGISTER_ACT(registry, "M", &CGrunt::UsingBomb);
    REGISTER_ACT(registry, "N", &CGrunt::FinishToobMoveAnimation);
    REGISTER_ACT(registry, "O", &CGrunt::MovingStruck);
    REGISTER_ACT(registry, "P", &CGrunt::UsingScroll);
    REGISTER_ACT(registry, "Q", &CGrunt::Freeze);
    REGISTER_ACT(registry, "R", &CGrunt::Decay);
    REGISTER_ACT(registry, "S", &CGrunt::MovingDeath);
}

RVA(0x0005caa0, 0x5e4)
void CGrunt::Create() {
    double diagonal = sqrt(2.0);
    double unit = 1.0 / diagonal;

    VEC2_SET(DirectionInfo(N)->m_motion.m_direction, 0.0, -1.0);
    VEC2_SET(DirectionInfo(N)->m_motion.m_step, 0.0, -0.5);

    VEC2_SET(DirectionInfo(NE)->m_motion.m_direction, unit, -1.0 / diagonal);
    VEC2_SET(DirectionInfo(NE)->m_motion.m_step, 0.5, -0.5);

    VEC2_SET(DirectionInfo(E)->m_motion.m_direction, 1.0, 0.0);
    VEC2_SET(DirectionInfo(E)->m_motion.m_step, 0.5, 0.0);

    VEC2_SET(DirectionInfo(SE)->m_motion.m_direction, unit, unit);
    VEC2_SET(DirectionInfo(SE)->m_motion.m_step, 0.5, 0.5);

    VEC2_SET(DirectionInfo(S)->m_motion.m_direction, 0.0, 1.0);
    VEC2_SET(DirectionInfo(S)->m_motion.m_step, 0.0, 0.5);

    VEC2_SET(DirectionInfo(SW)->m_motion.m_direction, -1.0 / diagonal, unit);
    VEC2_SET(DirectionInfo(SW)->m_motion.m_step, -0.5, 0.5);

    VEC2_SET(DirectionInfo(W)->m_motion.m_direction, -1.0, 0.0);
    VEC2_SET(DirectionInfo(W)->m_motion.m_step, -0.5, 0.0);

    VEC2_SET(DirectionInfo(NW)->m_motion.m_direction, -1.0 / diagonal, -1.0 / diagonal);
    VEC2_SET(DirectionInfo(NW)->m_motion.m_step, -0.5, -0.5);

    VEC2_SET(DirectionInfo(None)->m_motion.m_direction, 0.0, 0.0);
    VEC2_SET(DirectionInfo(None)->m_motion.m_step, 0.0, 0.0);

    CSprite* sprite = m_object;
    i32 screenX = sprite->m_screenX;
    m_previousTilePx.x = screenX;
    m_tilePx.x = screenX;
    m_destinationPx.x = screenX;
    i32 screenY = sprite->m_screenY;
    m_previousTilePx.y = screenY;
    m_tilePx.y = screenY;
    m_destinationPx.y = screenY;
    m_unusedPx.x = 0;
    m_unusedPx.y = 0;
    m_health = HEALTH_FULL;
    m_stamina = STAMINA_FULL;
    m_toyTime = 0;
    m_wingzTime = 0;
    m_busy = false;
    m_betweenTiles = false;
    m_aiType = AI_NONE;
    m_inCombat = false;
    m_idleVariantActive = false;
    m_blockedMask = BLOCKED_MASK_PLAYER;
    m_passableMask = 0;
    m_deathAnimStarted = false;
    m_guarding = false;
}

#define PERCENT_OF_INTERVAL(ticks, timer)                                                          \
    static_cast<i32>(                                                                              \
        static_cast<double>(ticks) / static_cast<double>(static_cast<u32>((timer).m_interval))     \
            * 100.0                                                                                \
        - (-0.5)                                                                                   \
    )

static inline void ClipGruntSearch(const RECT* bounds) {
    g_pGruntzMgr->GetMapMgr()->SetClipRect(bounds);
}

#define HIDE_AND_CLEAR_GRUNT_SPRITE(sprite)                                                        \
    if (sprite) {                                                                                  \
        sprite->m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE);                               \
        sprite = NULL;                                                                             \
    }

RVA(0x0005d210, 0x1554)
void CGrunt::PreprocessState(char*) {
    if (m_selectionClickResetTimer.Expired()) {
        m_selectionClickCount = 0;
    }
    AddDwell(g_frameDelta);

    if (m_spawnProtectionActive != false) {
        if ((IsNotAnimationAct("A") && IsNotAnimationAct("K")) || m_entranceTiming.Expired()) {
            m_spawnProtectionActive = false;
            CSprite* sprite = m_object;
            SET_SHADE_OVERRIDE_MODE(sprite, SHADE_PAL_16);
            m_entranceTiming.Stop();
        } else if (m_flashTiming.Expired()) {
            CSprite* sprite = m_object;
            if (sprite->GetShadeMode() == SHADE_PAL_ALPHA_16) {
                SET_SHADE_OVERRIDE_MODE(sprite, SHADE_PAL_16);
            } else {
                i32 fade = g_ButeMgr.GetInt("Grunt", "FadeTransparency", 192);
                sprite = m_object;
                SET_SHADE_OVERRIDE_ALPHA(sprite, SHADE_PAL_ALPHA_16, fade);
            }
            i32 flash = g_ButeMgr.GetInt("Grunt", "SafeFlashTime", 50);
            if (g_ButeMgr.GetInt("Grunt", "AccelerateFlash", 0) == 1) {
                u32 elapsed = m_entranceTiming.Elapsed();

                double span =
                    static_cast<double>(g_ButeMgr.GetDword("Grunt", "EntranceSafeTime", 5000));
                double fraction = static_cast<double>(elapsed) / span - 1.0;
                flash = static_cast<i32>(SQR(fraction) * 750.0);
            }
            if (flash < 30) {
                flash = 30;
            }
            m_flashTiming.Start(flash);
        }
    }

    if (m_deathAnimStarted != false) {
        return;
    }

    if (IsAtSavedScreenPos()) {
        CGruntzMgr* reg = g_pGruntzMgr;
        CMapMgr* grid = reg->GetMapMgr();
        i32 tileX = m_tilePx.x >> TILE_SHIFT_PX;
        i32 tileY = m_tilePx.y >> TILE_SHIFT_PX;
        i32 objectId = grid->ObjectIdAt(tileX, tileY);
        if (objectId != 0) {
            CDynamic* object = reg->World()->GetDynamicMgr()->GetObjectById(objectId);
            if (object == NULL) {
                g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
            } else {
                CInGameIcon* icon =
                    static_cast<CInGameIcon*>(object->GetLogicRecord()->UserLogic());
                icon->GiveToGrunt(m_playerIndex, m_unitIndex);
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

        reg = g_pGruntzMgr;
        i32 flags = reg->GetMapMgr()->CellFlagsAt(tileX, tileY);
        if (flags & IDX(CELL_FLAG_GUARDPOINT_PLAYER0)) {
            reg->GetPlayer(0)
                .GetCompConAI()
                ->AlertToIntruder(m_playerIndex, m_unitIndex, tileX, tileY);
        } else if (flags & IDX(CELL_FLAG_GUARDPOINT_PLAYER1)) {
            reg->GetPlayer(1)
                .GetCompConAI()
                ->AlertToIntruder(m_playerIndex, m_unitIndex, tileX, tileY);
        } else if (flags & IDX(CELL_FLAG_GUARDPOINT_PLAYER2)) {
            reg->GetPlayer(2)
                .GetCompConAI()
                ->AlertToIntruder(m_playerIndex, m_unitIndex, tileX, tileY);
        } else if (flags & IDX(CELL_FLAG_GUARDPOINT_PLAYER3)) {
            reg->GetPlayer(3)
                .GetCompConAI()
                ->AlertToIntruder(m_playerIndex, m_unitIndex, tileX, tileY);
        }

        if (hasWingz != false) {
            if (flags
                & IDX(
                    CELL_FLAG_DEATH | CELL_FLAG_WATER | CELL_FLAG_SPIKEZ | CELL_FLAG_WATER_EDGE
                )) {
                if (m_wingzEnabled == false) {
                    SetWingz(true);
                    return;
                }
            } else if (m_wingzEnabled != false) {
                SetWingz(false);
                return;
            }
        } else if (hasToob != false) {
            if (flags & IDX(CELL_FLAG_WATER)) {
                if (m_toobWaterMode == false) {
                    SetUsingItem(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX);
                    return;
                }
            } else if (m_toobWaterMode != false) {
                SetUsingItem(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX);
                return;
            }
        }

        if (((flags & IDX(CELL_FLAG_DEATH)) && m_wingzEnabled == false)
            || (m_blockedMask & flags & IDX(CELL_FLAG_OCCUPIED))
            || ((m_blockedMask & flags) && !(flags & m_passableMask))) {
            i32 hazardTileX = m_tilePx.x >> TILE_SHIFT_PX;
            i32 hazardTileY = m_tilePx.y >> TILE_SHIFT_PX;
            CWorldMgr* level = g_pGruntzMgr->World()->GetLevel();
            TileCollisionKind tileKind = level->LookupTile(hazardTileX, hazardTileY);

            b32 lethal = true;
            GruntDeathType hazard;
            switch (tileKind) {
                case TILEKIND_HOLE:
                    hazard = DEATH_HOLE;
                    break;
                case TILEKIND_WATER:
                case TILEKIND_WATERBRIDGE_DOWN:
                case TILEKIND_TOGGLEWATERBRIDGE_DOWN:
                    hazard = DEATH_SINK;
                    break;
                case TILEKIND_SPIKEZ:
                    lethal = false;
                    break;
                default: {
                    i32 tileId = g_pGruntzMgr->GetMapMgr()->TileIdAt(hazardTileX, hazardTileY);
                    if (tileId == s_tileInvisible) {
                        hazard = g_nTileDeath;
                    } else {
                        hazard = DEATH_EXPLODE;
                        if ((flags & IDX(CELL_FLAG_ARROW)) != 0
                            || (flags & BLOCKED_MASK_TERRAIN) == 0) {
                            lethal = false;
                        }
                    }
                    break;
                }
                case TILEKIND_DEATH:
                case TILEKIND_DEATHBRIDGE_DOWN:
                case TILEKIND_TOGGLEDEATHBRIDGE_DOWN:
                    hazard = g_nTileDeath;
                    break;
            }
            if (lethal != false) {
                m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, hazard, IDX(PLAYER_SLOT_NONE));
                return;
            }
        }

        if (flags & IDX(CELL_FLAG_SPIKEZ)) {
            PickupType tool = m_activePickupType;
            if (ResolveEquippedToolType(tool) != PICKUP_GRAVITYBOOTZ) {
                if (tool == PICKUP_SPRING || tool == PICKUP_TOOB) {
                    LoseItem();
                }
                if (m_wingzEnabled == false && m_powerupType != PICKUP_INVULNERABILITY
                    && (m_activePickupType != PICKUP_BOMB || IsNotAnimationAct("M"))
                    && m_entranceTiming.Expired()) {
                    i32 health;
                    if (g_pGruntzMgr->IsEasyMode()) {
                        i32 damaged = m_health - 5;
                        health = max(0, damaged);
                    } else {
                        i32 damaged = m_health - 10;
                        health = max(0, damaged);
                    }
                    m_health = health;
                    if (health <= 0) {
                        SnapGrunt(true);
                        m_gruntMgr->RemoveGrunt(
                            m_playerIndex,
                            m_unitIndex,
                            DEATH_NORMAL,
                            IDX(PLAYER_SLOT_NONE)
                        );
                        return;
                    }
                    PlayVoiceInView(VOICE_DAMAGETILE);
                    m_entranceTiming.Start(1000);
                }
            }
        } else if (flags & IDX(CELL_FLAG_TOOBSPIKEZ)) {
            if (m_activePickupType == PICKUP_TOOB) {
                if (IsNotAnimationAct("N")) {
                    LoseItem();
                }
            }
        }
    }

    if (m_busy == false && m_entranceCommitted != false) {
        if (IsAtSavedScreenPos()) {
            if (m_health <= 5 && m_health > 0
                && (m_aiType == AI_SMARTCHASER || m_aiType == AI_CHEAPCHASER)) {
                if (static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
                    i32 row = GetCurLocation().y;
                    i32 col = GetCurLocation().x;
                    CPoint wander;
                    // Retail bug: both offsets run from -3 to 2, so the grunt drifts up and to the left.
                    // They should be even around its tile.
                    wander.y = GetRandom(5) + row - 3;
                    wander.x = GetRandom(5) + col - 3;
                    MoveToTile(wander, 0, m_blockedMask, false, 0);
                    m_dwell = 0;
                }
            } else {
                {
                    i32 reach = m_defenderRadius + m_toolAA.right;
                    POINT post;
                    post.x = m_defenderPx.x >> TILE_SHIFT_PX;
                    post.y = m_defenderPx.y >> TILE_SHIFT_PX;
                    RECT bounds;
                    SET_RECT_COMPONENTS(
                        bounds,
                        post.x - reach,
                        post.y - reach,
                        post.x + reach + 1,
                        post.y + reach + 1
                    );
                    ClipGruntSearch(&bounds);
                }
                if (m_aiType != AI_NONE) {
                    if (!IsHoldPending()) {
                        switch (m_aiType) {
                            case AI_DUMBCHASER:
                                UpdateDumbChaser();
                                break;
                            case AI_SMARTCHASER:
                                UpdateSmartChaser();
                                break;
                            case AI_CHEAPCHASER:
                                UpdateCheapChaser();
                                break;
                            case AI_DEFENDER:
                                UpdateDefender();
                                break;
                            case AI_POSTGUARD:
                                UpdatePostGuard();
                                break;
                            case AI_OBJECTGUARD:
                                UpdateObjectGuard();
                                break;
                            case AI_BOMBER:
                                UpdateBombz();
                                break;
                            case AI_BRICKLAYER:
                                UpdateBrickz();
                                break;
                            case AI_GOOSUCKER:
                                UpdateGooberz();
                                break;
                            case AI_DIGGER:
                                UpdateShovelz();
                                break;
                            case AI_GAUNTLETZGRUNT:
                                UpdateGauntletz();
                                break;
                            case AI_TIMEBOMBER:
                                UpdateTimeBombz();
                                break;
                            case AI_TOOLTHIEF:
                                UpdateToolThief();
                                break;
                            case AI_TOYER:
                                UpdateToyThief();
                                break;
                            case AI_WANDGRUNT:
                                UpdateWandz();
                                break;
                            case AI_SCROLLGRUNT:
                                UpdateScrollz();
                                break;
                        }
                    }
                } else if (m_inCombat != false && m_attackQueued == false
                           && m_attackWindupActive == false && m_stamina >= STAMINA_FULL
                           && m_neighborScanEnabled != false) {
                    TryAttackRememberedTarget(false);
                }
                ClipGruntSearch(NULL);
            }
        }
    }

    if (m_toyTime > 0) {
        m_toyTime = PERCENT_OF_INTERVAL(m_toyTiming.Remaining(), m_toyTiming);
        if (m_toyTiming.Remaining() == 0) {
            m_toyTime = 0;
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
        }
    }

    if (m_stamina < STAMINA_FULL) {
        if (m_attackTiming.Remaining() == 0) {
            m_stamina = STAMINA_FULL;
        } else {
            m_stamina = PERCENT_OF_INTERVAL(m_attackTiming.Elapsed(), m_attackTiming);
        }
        if (m_stamina == STAMINA_FULL) {
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
        }
    }

    if (m_wingzEnabled != false) {
        m_wingzTime =
            static_cast<i32>(static_cast<double>(m_wingzTiming.Remaining()) * 0.01 - (-0.5));
        if (m_wingzTiming.Remaining() == 0) {
            SnapGrunt(true);
            m_wingzTime = 0;
            SetWingz(false);
            LoseItem();
        }
    }

    if (m_aiType == AI_BATTLEZ_PATH) {
        if (m_inCombat != false && m_stamina >= STAMINA_FULL
            && (IsAnimationAct("E") || IsAnimationAct("A"))) {
            FinishCombat();
        }
    } else if (IsCombatTimeoutExpired()) {
        FinishCombat();
        if (m_selected == false && m_hudRetireTiming.Expired()) {
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
            HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
        }
    }

    if (m_powerupType != PICKUP_NONE) {
        if (m_powerupType == PICKUP_CONVERSION) {

            if (!m_powerupTiming.Expired()) {
                return;
            }
            i32 health = m_health - 5;
            m_health = Max(0, health);
            if (m_health <= 0) {
                SnapGrunt(true);
                m_gruntMgr
                    ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
                return;
            }
            m_powerupTiming.Start(g_ButeMgr.GetDword("Powerupz", "ConversionTime", 500));
            return;
        }
        // Retail bug: nothing ever starts this timer, so it is always expired and the grunt
        // changes its colour in every frame.
        if (m_powerupType == PICKUP_INVULNERABILITY && m_shimmerTiming.Expired()) {
            i32 tint = GetRandom(IDX(TINT_CYAN));
            if (tint == IDX(m_colorIndex)) {
                tint = IDX(TINT_WHITE);
            }
            CShadeTable* table = g_pGruntzMgr->m_gruntPalettes->GetShadeTable(
                tint,
                m_activePickupType >= PICKUP_TOYZ_FIRST
            );
            CSprite* sprite = m_object;
            ShadeMode mode = sprite->GetShadeMode();
            SET_SHADE_OVERRIDE_SPLIT(m_object, sprite, mode, table);
        }
        i32 leftMs = static_cast<i32>(m_powerupTiming.Remaining());
        if (leftMs <= 3000) {
            if (m_powerupType == PICKUP_GHOST) {
                u32 fadeMs = m_powerupTiming.Remaining();
                i32 fade = static_cast<i32>(
                    static_cast<double>(
                        g_ButeMgr.GetInt("Powerupz", "GruntGhostTransparencyOn", 256)
                    )
                    * static_cast<double>(fadeMs) * 0.0003333333333333333
                );
                CSprite* sprite = m_object;
                SET_SHADE_OVERRIDE_ALPHA(sprite, SHADE_PAL_ALPHA_16, fade);
            } else {
                CSprite* sprite = m_object;
                if (!HAS(sprite->m_stateFlags, SPRITE_STATE_FLASH)) {
                    sprite->m_flashInterval = 125;
                    sprite->m_flashCountdown = 0;
                    m_object->m_stateFlags |= SPRITE_STATE_FLASH;
                }
            }
            if (leftMs == 0) {
                switch (m_powerupType) {
                    case PICKUP_GHOST: {
                        CSprite* sprite = m_object;
                        m_powerupType = PICKUP_NONE;
                        SET_SHADE_OVERRIDE_MODE(sprite, SHADE_PAL_16);
                        break;
                    }
                    case PICKUP_INVULNERABILITY:
                        m_powerupType = PICKUP_NONE;
                        break;
                    case PICKUP_SUPERSPEED:
                    case PICKUP_ROIDZ:
                    case PICKUP_REACTIVEARMOR: {
                        m_powerupType = PICKUP_NONE;
                        HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
                        break;
                    }
                    case PICKUP_DEATHTOUCH: {
                        m_powerupType = PICKUP_NONE;
                        HIDE_AND_CLEAR_GRUNT_SPRITE(m_powerupSprite)
                        PickupType savedTool = m_savedToolType;
                        m_activePickupType = PICKUP_INVALID;
                        GiveItem(savedTool, true, 0, false);
                        break;
                    }
                }
                m_object->m_stateFlags &= ~SPRITE_STATE_FLASH;
                SetAttributes();
                PickupType activePickup = m_activePickupType;
                b32 toyMode = activePickup >= PICKUP_TOYZ_FIRST;
                b32 mobileToy = false;
                if (toyMode != false) {
                    switch (activePickup) {
                        case PICKUP_BABYWALKER:
                        case PICKUP_BIGWHEEL:
                        case PICKUP_GOKART:
                        case PICKUP_POGOSTICK:
                            mobileToy = true;
                            break;
                    }
                }
                SetImages(toyMode, mobileToy);
                SetAnis(toyMode, mobileToy);
            }
        }
    }

    if (m_pendingTrigger != false && m_stamina >= STAMINA_FULL) {
        m_gruntMgr->UseTool(m_playerIndex, m_unitIndex, m_pendingTriggerPx.x, m_pendingTriggerPx.y);
        m_pendingTrigger = false;
    }
}

static inline i32 OppositeGridIndex(i32 index) {
    switch (index) {
        case GRUNT_DIRECTION_GRID_LOW:
            return GRUNT_DIRECTION_GRID_HIGH;
        case GRUNT_DIRECTION_GRID_HIGH:
            return GRUNT_DIRECTION_GRID_LOW;
        default:
            return index;
    }
}
RVA(0x0005ecd0, 0x4f3)
void CGrunt::PostprocessState(char* name) {
    CMovingLogic::PostprocessState(name);
    if (m_vehicleLoopSound != NULL) {
        if (IsNotAnimationAct("L") && IsNotAnimationAct("G")) {
            StopLoopingToySound();
        }
    }
    if (m_powerupLoopSound != NULL) {
        if (m_powerupType == PICKUP_NONE) {
            StopLoopingPowerupSound();
        } else {
            // Retail bug: the loop stops when the grunt leaves the view and nothing starts it
            // again when the grunt comes back. Only taking a powerup starts it.
            if (!::PtInRect(
                    g_pGruntzMgr->GetViewBounds(),
                    m_object->m_screenX,
                    m_object->m_screenY
                )) {
                StopLoopingPowerupSound();
            }
        }
    }
    if (IsAnimationAct("O") && !IsAtSavedScreenPos()) {
        CDirection opposite = m_facing;
        opposite.m_row = OppositeGridIndex(opposite.m_row);
        opposite.m_column = OppositeGridIndex(opposite.m_column);
        double dirX = DirectionInfo(opposite)->m_motion.m_direction.m_x;
        double dirY = DirectionInfo(opposite)->m_motion.m_direction.m_y;
        m_movePosX = static_cast<double>(g_frameDelta) * dirX * m_moveSpeed + m_movePosX;
        m_movePosY = static_cast<double>(g_frameDelta) * dirY * m_moveSpeed + m_movePosY;
        i32 x = static_cast<i32>((DirectionInfo(opposite)->m_motion.m_step.m_x + m_movePosX));
        i32 y = static_cast<i32>((DirectionInfo(opposite)->m_motion.m_step.m_y + m_movePosY));
        if (dirX > 0.0) {
            if (x > m_tilePx.x) {
                x = m_tilePx.x;
            }
        } else if (dirX < 0.0 && x < m_tilePx.x) {
            x = m_tilePx.x;
        }
        if (dirY > 0.0) {
            if (y > m_tilePx.y) {
                y = m_tilePx.y;
            }
        } else if (dirY < 0.0 && y < m_tilePx.y) {
            y = m_tilePx.y;
        }
        m_object->SetScreenX(x);
        m_object->SetScreenY(y);
        m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
        return;
    }

    if (IsAnimationAct("S") && !IsAtSavedScreenPos()) {
        AdvanceAlongFacing();
    }
}

RVA(0x0005f310, 0xb5e)
void CGrunt::Move() {
    if (m_aiType != AI_BATTLEZ_PATH) {
        if (IsAnimationAct("A") && !CoordsEmpty()) {
            CPoint nextPathTile = *GetHeadCoord();
            i32 nextCellFlags =
                g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(nextPathTile.x, nextPathTile.y);
            if (!(nextCellFlags & IDX(CELL_FLAG_OCCUPIED))
                && CAN_ENTER_CELL(nextCellFlags, m_blockedMask, m_passableMask)) {
                CPoint destinationTile = *GetTailCoord();
                SetDestinationPx(
                    (destinationTile.x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (destinationTile.y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                m_coordRetryCount = 0;
                SetMoving();
            } else if (static_cast<u32>(m_coordRetryCount) <= 5) {
                if (FindAltPath()) {
                    CPoint reroutedDestinationTile = *GetTailCoord();
                    SetDestinationPx(
                        (reroutedDestinationTile.x << TILE_SHIFT_PX) + TILE_HALF_PX,
                        (reroutedDestinationTile.y << TILE_SHIFT_PX) + TILE_HALF_PX
                    );
                    if (!CoordsEmpty()) {
                        CPoint* reroutedHead = GetHeadCoord();
                        CPoint reroutedNextTile(reroutedHead->x, reroutedHead->y);
                        if (!(g_pGruntzMgr->GetMapMgr()
                                  ->CellFlagsAtUnchecked(reroutedNextTile.x, reroutedNextTile.y)
                              & IDX(CELL_FLAG_OCCUPIED))) {
                            m_coordRetryCount = 0;
                            SetMoving();
                        }
                    }
                } else {
                    m_coordRetryCount++;
                }
            }
        }
    }

    if (IsNotAnimationAct("D") && IsNotAnimationAct("N")) {
        if (IsNotAnimationAct("L")) {
            if (IsNotAnimationAct("M")) {
                return;
            }
            if (m_bombRunStarting) {
                return;
            }
        } else if (m_toyBreakStarted) {
            return;
        }
    }
    if (GRUNT_AT_SAVED_SCREEN_POS(this)) {
        if (m_betweenTiles) {
            m_gruntMgr->StepOnTile(this, m_tilePx);
            m_betweenTiles = false;

            if (m_arrivalAction != ARRIVAL_ACTION_NONE) {
                i32 result = UNIT_ACTION_OUT_OF_RANGE;
                if (m_arrivalAction == ARRIVAL_ACTION_USE_TOOL) {
                    if (m_actionTargetsGrunt) {
                        CGrunt* other = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
                        if (other) {
                            i32 otherPxX = other->m_object->m_screenX;
                            i32 otherPxY = other->m_object->m_screenY;
                            i32 x = (otherPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
                            i32 y = (otherPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
                            if (m_defenderPx.x != x || m_defenderPx.y != y) {
                                m_defenderPx.x = x;
                                m_defenderPx.y = y;
                                if (!SetFinalDestination(
                                        m_defenderPx,
                                        ARRIVAL_ACTION_USE_TOOL,
                                        BLOCKED_MASK_OWN,
                                        true,
                                        0
                                    )) {
                                    m_arrivalAction = ARRIVAL_ACTION_NONE;
                                }
                            }

                            i32 lastPxX = other->TilePx().x;
                            i32 lastPxY = other->TilePx().y;
                            i32 targetPxX;
                            i32 targetPxY;
                            if (IsPtInToolAA(x, y)) {
                                targetPxX = otherPxX;
                                targetPxY = otherPxY;
                            } else if (IsPtInToolAA(lastPxX, lastPxY)) {
                                other->SnapForward(false);
                                targetPxX = lastPxX;
                                targetPxY = lastPxY;
                            } else {
                                targetPxX = m_arrivalTargetPx.x;
                                targetPxY = m_arrivalTargetPx.y;
                            }
                            result =
                                m_gruntMgr
                                    ->UseTool(m_playerIndex, m_unitIndex, targetPxX, targetPxY);
                        } else {
                            result = UNIT_ACTION_REFUSED;
                        }
                    } else {
                        result = m_gruntMgr->UseTool(
                            m_playerIndex,
                            m_unitIndex,
                            m_arrivalTargetPx.x,
                            m_arrivalTargetPx.y
                        );
                    }
                } else if (m_arrivalAction == ARRIVAL_ACTION_USE_TOY) {
                    if (m_actionTargetsGrunt) {
                        CGrunt* other = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
                        if (other) {
                            i32 otherPxX = other->m_object->m_screenX;
                            i32 otherPxY = other->m_object->m_screenY;
                            i32 x = (otherPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
                            i32 y = (otherPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
                            if (m_defenderPx.x != x || m_defenderPx.y != y) {
                                m_defenderPx.x = x;
                                m_defenderPx.y = y;
                                if (!SetFinalDestination(
                                        m_defenderPx,
                                        ARRIVAL_ACTION_USE_TOY,
                                        BLOCKED_MASK_OWN,
                                        true,
                                        0
                                    )) {
                                    m_arrivalAction = ARRIVAL_ACTION_NONE;
                                }
                            }

                            i32 lastPxX = other->TilePx().x;
                            i32 lastPxY = other->TilePx().y;
                            i32 targetPxX;
                            i32 targetPxY;
                            if (IsPtInToyAA(x, y)) {
                                targetPxX = otherPxX;
                                targetPxY = otherPxY;
                            } else if (IsPtInToyAA(lastPxX, lastPxY)) {
                                other->SnapForward(false);
                                targetPxX = lastPxX;
                                targetPxY = lastPxY;
                            } else {
                                targetPxX = m_arrivalTargetPx.x;
                                targetPxY = m_arrivalTargetPx.y;
                            }
                            result = m_gruntMgr
                                         ->UseToy(m_playerIndex, m_unitIndex, targetPxX, targetPxY);
                        } else {
                            result = UNIT_ACTION_REFUSED;
                        }
                    } else {
                        result = m_gruntMgr->UseToy(
                            m_playerIndex,
                            m_unitIndex,
                            m_arrivalTargetPx.x,
                            m_arrivalTargetPx.y
                        );
                    }
                }

                if (result == UNIT_ACTION_REFUSED || result == UNIT_ACTION_DONE) {
                    if (result == UNIT_ACTION_DONE) {
                        StopGrunt(true, true);
                        return;
                    }
                    m_arrivalAction = ARRIVAL_ACTION_NONE;
                }
            }
        }

        if (IsAnimationAct("N")) {
            return;
        }
        if (IsAnimationAct("L")) {
            if (!SetRandomDestination()) {
                m_toyTiming.m_interval = 0;
            }
            return;
        }
        if (IsAnimationAct("M")) {
            if (!SetBombDestination()) {
                m_gruntMgr
                    ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
            }
            return;
        }
        CPoint entrance = GetFinalDestination();
        if (m_tilePx.x == entrance.x && m_tilePx.y == entrance.y) {
            m_arrivalAction = ARRIVAL_ACTION_NONE;
            SetIdle(true, false, false);
            return;
        }
        if (!SetCurrentDestination()) {
            return;
        }
    }

    AdvanceAlongFacing();
    m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
}

RVA(0x00060150, 0xdd0)
i32 CGrunt::SetDeath(i32 deathType, i32 killerPlayerIndex) {
    if (m_deathAnimStarted != false) {
        return 0;
    }

    FinishActiveAction();
    STOP_GRUNT_LOOP_SOUNDS;

    m_object->StopFlashing();
    m_deathAnimStarted = true;
    m_health = 0;
    m_entranceCommitted = false;

    HideHealthSprite();
    HideStaminaSprite();
    HideToySprite();
    HideToyTimeSprite();
    HideWingzTimeSprite();
    HidePowerupSprite();
    HideSelectedSprite();

    FinishCombat();
    m_gruntMgr->DeselectGrunt(GetPlayerIndex(), GetUnitIndex(), true);

    SET_ANIMATION_ACT("C");

    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    m_object->SetSortKey(SORTKEY_GRUNT_DEATH);

    if (killerPlayerIndex != IDX(PLAYER_SLOT_NONE)) {
        m_killerPlayerIndex = killerPlayerIndex;
        g_pGruntzMgr->GetStatsMgr()->IncreaseKillz(killerPlayerIndex, m_playerIndex);
    }

    i32 frame;
    switch (deathType) {
        case DEATH_SQUASH:
            if (m_activePickupType == PICKUP_BOMB) {
                SetAni(m_poseDeath, false);
                SetImageSetByName(m_deathFrameSetName);
                PlayGruntVoiceInView(GRUNT_VOICE_DEATH);
                deathType = DEATH_NORMAL;
                break;
            }
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_SQUASH");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_SQUASH", frame);
            PlayVoiceInView(VOICE_DEATHZ_SQUASH);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_REMOVE:
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            break;

        case DEATH_SINK:
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_SINK");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_SINK", frame);
            PlayVoiceInView(VOICE_DEATHZ_SINK);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            SetMovingDeath();
            break;

        case DEATH_HOLE:
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_HOLE");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_HOLE", frame);
            PlayVoiceInView(VOICE_DEATHZ_HOLE);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_SHATTER:
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_SHATTER");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_FREEZE", frame);
            PlayVoiceInView(VOICE_DEATHZ_EXPLODE);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_BURN:
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_BURN");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_BURN", frame);
            PlayVoiceInView(VOICE_DEATHZ_BURN);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_QUICKFALL:
            SNAP_OBJECT_TO_TILE_CENTER(m_object)
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_QUICKFALL");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_FALL", frame);
            m_object->SetSortKey(SORTKEY_BEHIND_ALL);
            PlayVoiceInView(VOICE_DEATHZ_HOLE);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_FALL: {
            CMapMgr* grid = g_pGruntzMgr->GetMapMgr();
            i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
            i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
            TileCollisionKind tileKind = grid->CellTypeAt(tileX, tileY);
            i32 voiceGroup = VOICE_DEATHZ_FALL;
            if (tileKind == TILEKIND_DEATHBRIDGE_DOWN
                || tileKind == TILEKIND_TOGGLEDEATHBRIDGE_DOWN) {
                voiceGroup = VOICE_DEATHZ_HOLE;
                m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_QUICKFALL");
                m_object->SetSortKey(SORTKEY_BEHIND_ALL);
                SNAP_OBJECT_TO_TILE_CENTER(m_object)
            } else {
                m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_FALL");
            }
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_FALL", frame);
            PlayVoiceInView(voiceGroup);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            SetMovingDeath();
            break;
        }

        case DEATH_FALL2: {
            CMapMgr* grid = g_pGruntzMgr->GetMapMgr();
            i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
            i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
            TileCollisionKind tileKind = grid->CellTypeAt(tileX, tileY);
            i32 voiceGroup = VOICE_DEATHZ_FALL;
            if (tileKind == TILEKIND_DEATHBRIDGE_DOWN
                || tileKind == TILEKIND_TOGGLEDEATHBRIDGE_DOWN) {
                voiceGroup = VOICE_DEATHZ_HOLE;
                m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_QUICKFALL2");
                m_object->SetSortKey(SORTKEY_BEHIND_ALL);
                SNAP_OBJECT_TO_TILE_CENTER(m_object)
            } else {
                m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_FALL2");
            }
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_FALL", frame);
            PlayVoiceInView(voiceGroup);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            SetMovingDeath();
            break;
        }

        case DEATH_ELECTROCUTE:
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_ELECTROCUTE");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_ELECTROCUTE", frame);
            PlayVoiceInView(VOICE_DEATHZ_ELECTROCUTE);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_MELT:
            SnapForward(true);
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_MELT");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_MELT", frame);
            PlayVoiceInView(VOICE_DEATHZ_MELT);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_KAROKE:
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_KAROKE");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_KAROKE", frame);
            PlayVoiceInView(VOICE_DEATHZ_KARAOKE);
            break;

        case DEATH_EXPLODE:
            if (m_activePickupType == PICKUP_BOMB) {
                SetAni(m_poseDeath, false);
                SetImageSetByName(m_deathFrameSetName);
                PlayGruntVoiceInView(GRUNT_VOICE_DEATH);
                deathType = DEATH_NORMAL;
                break;
            }
            m_poseDeath = FindAnimation("GRUNTZ_DEATHZ_EXPLODE");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_DEATHZ_EXPLODE", frame);
            PlayVoiceInView(VOICE_DEATHZ_EXPLODE);
            m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), false);
            break;

        case DEATH_DRAIN:
            m_poseDeath = FindAnimation("GRUNTZ_EXITZ_DRAIN");
            SetAni(m_poseDeath, false);
            frame = DEATH_FRAME();
            m_wwdObject->SetImageFrameByName("GRUNTZ_EXITZ", frame);
            SET_ANIMATION_ACT("B");
            break;

        default:
            SetAni(m_poseDeath, false);
            SetImageSetByName(m_deathFrameSetName);
            PlayGruntVoiceInView(GRUNT_VOICE_DEATH);

            if (m_activePickupType == PICKUP_WARPSTONE
                && g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                SwitchAnimationByName("GRUNTZ_NORMALGRUNT_DEATH", false);
                SetImageSetByName("GRUNTZ_NORMALGRUNT_DEATH");
            }
            break;
    }

    if (m_activePickupType == PICKUP_WARPSTONE && g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        m_gruntMgr
            ->PlaceWarpStone(m_object->m_screenX, m_object->m_screenY, m_warpstoneAnchorIndex);
    }
    if (m_aiType == AI_TOOLTHIEF) {
        DropTool();
    }
    m_powerupType = PICKUP_NONE;
    m_deathType = static_cast<GruntDeathType>(deathType);
    return 0;
}

#undef DEATH_FRAME

RVA(0x000612a0, 0x23c)
i32 CGrunt::Death() {
    if (m_deathType == DEATH_REMOVE) {
        return 0;
    }
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) == ANIM_EVENT_KEY_FRAME) {
        if (m_activePickupType == PICKUP_BOMB && m_deathType != DEATH_MELT) {
            m_gruntMgr->ExplodeBomb(m_object->m_screenX, m_object->m_screenY, 1, m_playerIndex);
        } else {
            m_gruntMgr->AddGruntPuddle(
                m_object->m_screenX,
                m_object->m_screenY,
                m_playerIndex,
                IDX(m_colorIndex),
                m_deathType != DEATH_MELT,
                GRUNTPUDDLE_GAUGE_POINTS
            );
        }
    }
    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    if (m_deathType == DEATH_NORMAL || m_deathType == DEATH_SQUASH || m_deathType == DEATH_EXPLODE
        || m_deathType == DEATH_SHATTER) {
        SET_ANIMATION_ACT("R");
        UnregisterFromBoard(false);
        i32 decayTime = static_cast<i32>(g_ButeMgr.GetDword("Grunt", "DecayTime", 3000));
        if (m_object->GetShadeMode() == SHADE_PAL_ALPHA_16) {
            u32 startTime = g_frameTime - m_object->m_shadeAlpha * decayTime / 256;
            m_idleWindowTiming.m_interval = static_cast<u32>(decayTime);
            m_idleWindowTiming.m_start = startTime;
        } else {
            m_idleWindowTiming.Start(decayTime);
        }
        u32 elapsed = m_idleWindowTiming.Elapsed();
        CSprite* sprite = m_object;
        i32 fade = static_cast<i32>(
            static_cast<double>(elapsed) * 256.0
            / static_cast<double>(g_ButeMgr.GetDword("Grunt", "DecayTime", 3000))
        );
        SET_SHADE_OVERRIDE_ALPHA(sprite, SHADE_PAL_ALPHA_16, fade);
        return 0;
    }
    UnregisterFromBoard(false);
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return 0;
}

RVA(0x00061570, 0x11d)
i32 CGrunt::Decay() {
    if (m_idleWindowTiming.Expired()) {
        Hide();
        m_wwdObject->GetImageSet()->SetAllShadeModes(SHADE_COPY);
        UnregisterFromBoard(false);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return 0;
    }
    u32 elapsed = m_idleWindowTiming.Elapsed();
    CSprite* sprite = m_object;
    i32 fade = static_cast<i32>(
        static_cast<double>(elapsed) * 256.0
        / static_cast<double>(g_ButeMgr.GetDword("Grunt", "DecayTime", 3000))
    );
    SET_SHADE_OVERRIDE_ALPHA(sprite, SHADE_PAL_ALPHA_16, fade);
    return 0;
}

RVA(0x000616e0, 0xa8)
i32 CGrunt::SetAttackIdle() {
    SetAni(m_poseAttackIdle, false);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

    SetImageFrameByName(FacingInfo()->AttackName().GetBuffer(0), frame);

    SET_ANIMATION_ACT("E");
    return 0;
}

RVA(0x000617c0, 0x127)
i32 CGrunt::AttackIdle() {
    if (m_inCombat == false) {
        SetIdle(true, false, false);
        return 0;
    }

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    if (m_stamina >= STAMINA_FULL) {
        if (m_attackQueued != false) {
            m_attackQueued = false;
            CGrunt* target = m_gruntMgr->UnitAt(m_attackTarget.x, m_attackTarget.y);
            if (target != NULL && target->IsEntranceCommitted() != false) {
                if (IsPtInToolAA(
                        target->GetSpriteObject()->m_screenX,
                        target->GetSpriteObject()->m_screenY
                    )) {
                    AttackGrunt(
                        m_attackTarget.x,
                        m_attackTarget.y,
                        target->GetSpriteObject()->m_screenX,
                        target->GetSpriteObject()->m_screenY
                    );
                }
            }
        }
    } else if (m_stamina > STAMINA_HALF) {
        if (m_lowStaminaCued == false) {
            PlayGruntVoiceInView(GRUNT_VOICE_ATTACKIDLE);
            m_lowStaminaCued = true;
        }
    }
    return 0;
}

RVA(0x00061940, 0x200)
i32 CGrunt::SetAttack(i32 targetPlayerIndex, i32 targetUnitIndex) {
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

    ShowHealthSprite();

    ArmCombatTimeout();

    PlayGruntVoiceInView(GRUNT_VOICE_ATTACK);

    m_object->SetSortKey(m_object->m_screenY + (SORTKEY_SCREEN_Y_BASE + TILE_SIZE_PX + 1));

    SetAni(AT(m_poseAttack, pose), false);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, el)

    SetImageFrameByName(FacingInfo()->AttackName().GetBuffer(0), frame);
    m_attackPose = IDX(pose);
    return 0;
}

RVA(0x00061bc0, 0xb2)
i32 CGrunt::SetProjectile() {
    SET_ANIMATION_ACT("F");

    SetAni(AT(m_poseAttack, GRUNT_ATTACK2), false);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, el)

    SetImageFrameByName(FacingInfo()->AttackName().GetBuffer(0), frame);
    m_attackPose = IDX(GRUNT_ATTACK2);
    return 0;
}

RVA(0x00061cb0, 0x380)
i32 CGrunt::Attack() {
    i32 advanced = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    b32 targetGone = false;
    if (advanced == ANIM_EVENT_EFFECT_FRAME) {

        switch (m_activePickupType) {
            case PICKUP_GUNHAT:
            case PICKUP_NERFGUN:
            case PICKUP_ROCK:
            case PICKUP_WELDER:
            case PICKUP_WINGZ: {
                CSprite* sprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                    0,
                    m_object->m_screenX,
                    m_object->m_screenY,
                    0,
                    "Projectile",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                sprite->GetLogicRecord()->Dispatch(sprite);
                CProjectile* projectile =
                    static_cast<CProjectile*>(sprite->GetLogicRecord()->UserLogic());
                if (projectile->Init(
                        m_activePickupType,
                        m_playerIndex,
                        m_unitIndex,
                        m_attackTargetPx.x,
                        m_attackTargetPx.y,
                        m_object->m_screenX,
                        m_object->m_screenY
                    )
                    == false) {
                    projectile->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                }
                break;
            }
            case PICKUP_BOOMERANG: {
                CSprite* sprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                    0,
                    m_object->m_screenX,
                    m_object->m_screenY,
                    0,
                    "Boomerang",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                sprite->GetLogicRecord()->Dispatch(sprite);
                CProjectile* projectile =
                    static_cast<CProjectile*>(sprite->GetLogicRecord()->UserLogic());
                if (projectile->Init(
                        m_activePickupType,
                        m_playerIndex,
                        m_unitIndex,
                        m_attackTargetPx.x,
                        m_attackTargetPx.y,
                        m_object->m_screenX,
                        m_object->m_screenY
                    )
                    == false) {
                    projectile->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                }
                break;
            }
            case PICKUP_TIMEBOMB: {
                POINT pos = GetNextTile();
                CDynamic* sprite = g_pGruntzMgr->World()->GetDynamicMgr()->CreateSprite(
                    0,
                    pos.x,
                    pos.y,
                    SORTKEY_PROJECTILE,
                    "TimeBomb",
                    WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                );
                sprite->SetDamage(0);
                sprite->GetLogicRecord()->Dispatch(sprite);
                sprite->SetSmarts(m_playerIndex);
                break;
            }
            default: {

                CGrunt* target = m_gruntMgr->UnitAt(m_attackTarget.x, m_attackTarget.y);
                if (target != NULL) {
                    target->SetStruck(
                        m_activePickupType,
                        m_attackPose,
                        m_playerIndex,
                        m_unitIndex,
                        m_object->m_screenX,
                        m_object->m_screenY,
                        false,
                        m_powerupType
                    );
                    if (target->GetEquippedToolType() == PICKUP_BOMB
                        && m_powerupType != PICKUP_INVULNERABILITY) {
                        m_gruntMgr->RemoveGrunt(
                            m_playerIndex,
                            m_unitIndex,
                            DEATH_EXPLODE,
                            m_attackTarget.x
                        );
                        return 0;
                    }
                    break;
                }
                targetGone = true;
                break;
            }
        }

        m_busy = true;
        u32 downtime =
            g_ButeMgr.GetDword(static_cast<const char*>(m_animSetName), "AttackDowntime");
        if (m_powerupType == PICKUP_ROIDZ) {
            downtime = 0;
        }
        m_attackTiming.Start(downtime);
        m_lowStaminaCued = false;
        m_stamina = 0;
        if (m_healthSprite != NULL) {
            ShowStaminaSprite();
        }
        m_attackWindupActive = false;
    }

    if (!m_wwdObject->GetAnimationCursor().IsComplete() && targetGone == false) {
        return 0;
    }
    if (m_activePickupType == PICKUP_BOOMERANG) {
        GiveItem(PICKUP_NONE, true, 0, false);
    }
    m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
    b32 inCombat = m_inCombat;
    m_busy = false;
    if (inCombat != false) {
        SetAttackIdle();
        return 0;
    }
    SetIdle(true, false, false);
    return 0;
}

RVA(0x00062110, 0x5bc)
i32 CGrunt::SetUsingToy(b32 walking, b32 commit) {
    if (commit != false) {
        StopLoopingToySound();
        if (m_arrivalAction == ARRIVAL_ACTION_USE_TOY && m_actionTargetsGrunt != false) {
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            if (target != NULL) {
                CDynamic* sprite = target->GetSpriteObject();
                i32 screenX = sprite->m_screenX;
                i32 screenY = sprite->m_screenY;
                if (IsPtInToyAA(
                        (screenX & ~TILE_MASK_PX) + TILE_HALF_PX,
                        (screenY & ~TILE_MASK_PX) + TILE_HALF_PX
                    )
                    != false) {
                    m_gruntMgr->UseToy(m_playerIndex, m_unitIndex, screenX, screenY);
                }
            }
        }

        FinishCombat();
        m_busy = true;
        StopGrunt(true, true);

        DeletePathList();

        m_toyBreakStarted = false;
        HideHealthSprite();
        HideToySprite();

        if (m_activePickupType == PICKUP_SCROLL) {
            SET_ANIMATION_ACT("P");
            i32 toyPose = GetRandom(IDX(GRUNT_TOY2));
            SetAni(m_poseToy[toyPose], false);

            i32 frame =
                m_wwdObject->m_animationCursor.GetAnimation()->RecordAt(0)->GetFrameParameter();
            SetImageFrameByName(m_frameSetName.GetBuffer(0), frame);

            i32 firstVoice =
                toyPose != IDX(GRUNT_TOY1) ? VOICE_SCROLLSPELL_FREEZE2 : VOICE_SCROLLSPELL_FREEZE;
            SpellId activeSpell = m_activeSpell;
            if (activeSpell != SPELL_RANDOM) {
                firstVoice += IDX(activeSpell) - IDX(SPELL_FREEZE);
                PlayVoiceInView(firstVoice);
            } else {
                if (m_scrollSpell == SPELL_RANDOM) {
                    i32 spellCount = SPELL_COUNT_QUESTZ;
                    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                        spellCount = SPELL_COUNT_BATTLEZ;
                    }
                    m_scrollSpell = static_cast<SpellId>(GetRandom(IDX(SPELL_FREEZE), spellCount));
                }
                i32 voiceGroup = firstVoice + IDX(m_scrollSpell) - IDX(SPELL_FREEZE);
                PlayVoiceInView(voiceGroup);
            }
            return 0;
        }
        DWORD toyTimeMs = g_ButeMgr.GetDword(static_cast<const char*>(m_animSetName), "ToyTime");
        m_toyTiming.Start(toyTimeMs);
        m_toyTime = 100;
        ShowToyTimeSprite();
    }

    if (walking != false) {

        m_toyTileIndex = 0;
        FinishCombat();
        SET_ANIMATION_ACT("L");
        SetAni(m_poseWalk, false);
        SetImageSetByName(FacingInfo()->WalkName().GetBuffer(0));

        DWORD toyTimeMs = g_ButeMgr.GetDword(static_cast<const char*>(m_animSetName), "ToyTime");
        m_idleDelayTiming.Start(toyTimeMs >> 1);
        return 0;
    }

    SET_ANIMATION_ACT("G");

    m_object->SetSortKey(m_object->m_screenY + SORTKEY_TOY_SCREEN_Y_BASE);

    u32 toy1DurationMs = AT(m_poseToy, GRUNT_TOY1)->GetDurationMs();
    u32 toy2DurationMs = AT(m_poseToy, GRUNT_TOY2)->GetDurationMs();
    u32 availableMs = m_toyTiming.Remaining();
    u32 toy1ExcessMs = 0;
    u32 toy2ExcessMs = 0;
    if (toy1DurationMs > availableMs) {
        toy1ExcessMs = toy1DurationMs - availableMs;
    }
    if (toy2DurationMs > availableMs) {
        toy2ExcessMs = toy2DurationMs - availableMs;
    }
    i32 toyPose;
    if (toy1ExcessMs == 0 && toy2ExcessMs == 0) {
        i32 roll = GetRandom(1, 100);
        toyPose = (roll >= m_toyVariantThreshold) ? IDX(GRUNT_TOY2) : IDX(GRUNT_TOY1);
        // Retail bug: these two arms are exchanged. Each one takes the animation that lasts longer
        // than the time left instead of the one that fits.
    } else if (toy1ExcessMs != 0 && toy2ExcessMs == 0) {
        toyPose = IDX(GRUNT_TOY1);
    } else if (toy2ExcessMs != 0 && toy1ExcessMs == 0) {
        toyPose = IDX(GRUNT_TOY2);
    } else {
        toyPose = toy1ExcessMs < toy2ExcessMs ? IDX(GRUNT_TOY1) : IDX(GRUNT_TOY2);
    }

    CAni* toyAnimation = m_poseToy[toyPose];
    if (m_wwdObject->GetAnimationCursor().GetAnimation() != toyAnimation) {
        SetAni(toyAnimation, false);
        i32 frame = m_wwdObject->m_animationCursor.GetAnimation()->RecordAt(0)->GetFrameParameter();
        SetImageFrameByName(m_frameSetName.GetBuffer(0), frame);
    }

    if (toyPose == IDX(GRUNT_TOY1)) {
        PlayGruntVoiceInView(GRUNT_VOICE_TOY1);
    } else {
        PlayGruntVoiceInView(GRUNT_VOICE_TOY2);
    }
    return 0;
}

RVA(0x00062840, 0x25d)
i32 CGrunt::UsingToy() {
    i32 event = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        if (m_selected != false) {
            ShowHealthSprite();
            ShowStaminaSprite();
            ShowToySprite();
        }
        SET_ANIMATION_ACT("A");
        GiveItem(m_savedToolType, true, 0, false);
        m_busy = false;
        i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
            m_tilePx.x >> TILE_SHIFT_PX,
            m_tilePx.y >> TILE_SHIFT_PX
        );
        if (flags & IDX(CELL_FLAG_ARROW)) {
            StopGrunt(true, true);
            m_gruntMgr->StepOnTile(this, m_tilePx);
            return 0;
        }
        m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
        return 0;
    }

    if (m_toyTiming.Expired() && m_toyBreakStarted == false && event == ANIM_EVENT_KEY_FRAME) {
        HideToyTimeSprite();
        SetToyBreakPose();
        m_toyBreakStarted = true;
        PlayGruntVoiceInView(GRUNT_VOICE_TOYBREAK);
        return 0;
    }
    StopLoopingToySound();
    if (event == ANIM_EVENT_KEY_FRAME) {
        SetUsingToy(false, false);
    }
    return 0;
}

RVA(0x00062b40, 0x11)
i32 CGrunt::Bump() {
    m_recordedFrameTick = g_frameTicks;
    return 1;
}

RVA(0x00062b70, 0x205)
b32 CGrunt::SegmentCrossesRect(RECT* rect, POINT* start, POINT* end) {
    if ((start->y < rect->top) != (end->y < rect->top)) {
        float t = static_cast<float>(rect->top - start->y) / static_cast<float>(end->y - start->y);
        float crossX = static_cast<float>(start->x) + t * static_cast<float>(end->x - start->x);
        if (crossX >= static_cast<float>(rect->left) && crossX <= static_cast<float>(rect->right)) {
            return true;
        }
    }

    if ((start->y < rect->bottom) != (end->y < rect->bottom)) {
        float t =
            static_cast<float>(rect->bottom - start->y) / static_cast<float>(end->y - start->y);
        float crossX = static_cast<float>(start->x) + t * static_cast<float>(end->x - start->x);
        if (crossX >= static_cast<float>(rect->left) && crossX <= static_cast<float>(rect->right)) {
            return true;
        }
    }

    if ((start->x > rect->left) != (end->x > rect->left)) {
        float t = static_cast<float>(rect->left - start->x) / static_cast<float>(end->x - start->x);
        float crossY = static_cast<float>(start->y) + t * static_cast<float>(end->y - start->y);
        if (crossY < static_cast<float>(rect->bottom) && crossY > static_cast<float>(rect->top)) {
            return true;
        }
    }

    if ((start->x > rect->right) != (end->x > rect->right)) {
        float t =
            static_cast<float>(rect->right - start->x) / static_cast<float>(end->x - start->x);
        float crossY = static_cast<float>(start->y) + t * static_cast<float>(end->y - start->y);
        if (crossY < static_cast<float>(rect->bottom) && crossY > static_cast<float>(rect->top)) {
            return true;
        }
    }

    return false;
}

RVA(0x00062e10, 0x4a0)
i32 CGrunt::SetIdle(b32 refreshFrame, b32 chooseIdleVariant, b32 playVoiceCue) {
    m_idleVariantActive = false;

    b32 animationChanged = false;

    if (IsNotAnimationAct("A") && chooseIdleVariant == false) {
        SetAni(AT(m_poseIdle, GRUNT_IDLE1), false);
        m_idleWindowTiming.Start(15000);
        i32 idleDelay = static_cast<i32>(g_ButeMgr.GetDword("Grunt", "IdleDelay", 30000));
        m_idleDelayTiming.Start(30000 + GetRandom(0, idleDelay));
        animationChanged = true;
    } else if (AT(m_poseIdle, GRUNT_IDLE2) != NULL) {
        if (chooseIdleVariant != false) {
            i32 firstIdle = IDX(GRUNT_IDLE2);
            i32 lastIdle = firstIdle;
            if (AT(m_poseIdle, GRUNT_IDLE3) != NULL) {
                lastIdle = IDX(GRUNT_IDLE3);
            }
            i32 idle = GetRandom(firstIdle, lastIdle);
            if (playVoiceCue != false) {
                i32 roll = g_pGruntzMgr->GetRandomNumber(0, 100);
                b32 focused = (m_playerIndex == g_curPlayer);
                // Retail bug: compares the pose, which is 1 or 2, with 90. The roll is
                // never read, so the first idle voice never plays; it should be tested.
                if (focused && idle > 90) {
                    PlayGruntVoiceInView(GRUNT_VOICE_IDLE1);
                } else if (focused || m_activePickupType != PICKUP_NONE) {
                    switch (idle) {
                        case IDX(GRUNT_IDLE2):
                            PlayGruntVoiceInView(GRUNT_VOICE_IDLE2);
                            break;
                        case IDX(GRUNT_IDLE3):
                            PlayGruntVoiceInView(GRUNT_VOICE_IDLE3);
                            break;
                        default:
                            break;
                    }
                }
            }
            SetAni(m_poseIdle[idle], false);
            m_idleVariantActive = true;
            animationChanged = true;
        } else {
            if (m_wwdObject->GetAnimationCursor().GetAnimation() != AT(m_poseIdle, GRUNT_IDLE1)) {
                SetAni(AT(m_poseIdle, GRUNT_IDLE1), false);
                animationChanged = true;
                i32 idleDelay = static_cast<i32>(g_ButeMgr.GetDword("Grunt", "IdleDelay", 30000));
                m_idleDelayTiming.Start(GetRandom(20000, idleDelay));
            }
        }
    } else {
        SetAni(AT(m_poseIdle, GRUNT_IDLE1), false);
    }

    SET_ANIMATION_ACT("A");

    if (animationChanged == false && refreshFrame == false) {
        return 0;
    }

    CDirection cell = m_facing;
    if (m_wwdObject->GetAnimationCursor().GetAnimation() != AT(m_poseIdle, GRUNT_IDLE1)) {
        switch (m_facing.m_direction) {
            case DIR_NORTHEAST:
                cell = E;
                break;
            case DIR_SOUTHEAST:
            case DIR_SOUTHWEST:
                cell = S;
                break;
            case DIR_NORTHWEST:
                cell = W;
                break;
            default:
                break;
        }
    }

    {
        CString imageSetName =
            AT(m_directionInfo[GRUNT_DIRECTION_GRID_WIDTH * cell.m_row + cell.m_column].m_names,
               CDirectionInfo::NAME_IDLE);

        APPLY_FIRST_ANIMATION_FRAME_SPRITE(imageSetName, animation, record)
    }
    return 0;
}

RVA(0x000633e0, 0x2f1)
i32 CGrunt::Idle() {
    if (m_busy != false && IsAtSavedScreenPos()) {
        i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
            m_object->m_screenX >> TILE_SHIFT_PX,
            m_object->m_screenY >> TILE_SHIFT_PX
        );
        if (!(flags & IDX(CELL_FLAG_ARROW))) {
            m_busy = false;
        }
    }

    i32 event = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    if (m_idleWindowTiming.Expired()) {
        CGruntzMgr* g = g_pGruntzMgr;
        GameModeId mode = g->GetGameMode();
        if (mode != GAMEMODE_QUESTZ) {
            CPlayerSlot* player = &g->GetPlayer(m_playerIndex);
            if (player != NULL && player->IsHumanControlled() != false) {
                if (m_guarding == false && m_guardCommandPending == false
                    && mode == GAMEMODE_MULTIPLAYER && g_curPlayer == m_playerIndex
                    && m_selected == false) {
                    m_gruntMgr->SetPlayerDefender(m_playerIndex, m_unitIndex);
                    m_guardCommandPending = true;
                } else if (mode != GAMEMODE_MULTIPLAYER && g_curPlayer == m_playerIndex
                           && m_selected == false && m_guarding != true) {
                    BEGIN_GUARD(this);
                }
            }
        }
    }

    if (m_wwdObject->GetAnimationCursor().GetAnimation() != AT(m_poseIdle, GRUNT_IDLE1)) {

        if (m_wwdObject->GetAnimationCursor().IsComplete()) {
            SetIdle(false, false, false);
        }
        return 0;
    }
    if (m_idleDelayTiming.Expired() && event == ANIM_EVENT_KEY_FRAME) {
        SetIdle(false, true, true);
    }
    return 0;
}

RVA(0x000637a0, 0x2f8)
i32 CGrunt::SetMoving() {
    if (IsAnimationAct("D") || IsAnimationAct("L")) {
        return 0;
    }

    m_walkVoiceTiming.Start(30000);
    m_neighborScanEnabled = false;

    if (IsAnimationAct("I")) {
        CancelToolAnimationEffects();
    }
    FinishCombat();
    m_tileMoveCommitted = false;
    if (CoordsEmpty()) {
        return 0;
    }

    CPoint* targetCoord = GetHeadCoord();
    i32 targetCellFlags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(targetCoord->x, targetCoord->y);
    if (!(targetCellFlags & IDX(CELL_FLAG_OCCUPIED))) {
        SET_ANIMATION_ACT("D");
        SetAni(m_poseWalk, false);
        SetImageSetByName(FacingInfo()->WalkName().GetBuffer(0));
        return 0;
    } else {
        i32 currentCellFlags =
            g_pGruntzMgr->GetMapMgr()->CellFlagsAt(GetScreenTileX(), GetScreenTileY());
        if (!(currentCellFlags & IDX(CELL_FLAG_ARROW))) {
            return 0;
        }
        m_busy = true;
        SET_ANIMATION_ACT("D");
        SetAni(m_poseWalk, false);
        SetImageSetByName(FacingInfo()->WalkName().GetBuffer(0));
        return 0;
    }
}

RVA(0x00063b60, 0x1cf)
i32 CGrunt::Moving() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    u32 elapsed = m_walkVoiceTiming.Elapsed();
    if (elapsed <= 10000) {
        return 0;
    }
    // Retail bug: the time grows by the length of a frame, so it is a whole number of seconds only
    // by chance. The voices of a walking grunt are hardly ever heard; the test was meant to pass
    // once a second.
    if (elapsed % MILLIS_PER_SECOND != 0) {
        return 0;
    }
    if (g_pGruntzMgr->GetRandomNumber(elapsed, 30000) <= 29000) {
        return 0;
    }
    if (g_pGruntzMgr->GetRandomNumber(0, 100) > 25) {
        PlayVoiceInView(VOICE_NORMALGRUNT_WALK);
    } else {
        PlayGruntVoiceInView(GRUNT_VOICE_WALK);
    }
    return 0;
}

RVA(0x00063db0, 0x32f)
i32 CGrunt::MovingToy() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        if (m_selected != false) {
            ShowHealthSprite();
            ShowStaminaSprite();
            ShowToySprite();
        }
        SET_ANIMATION_ACT("A");
        GiveItem(m_savedToolType, true, 0, false);
        m_busy = false;

        i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
            m_tilePx.x >> TILE_SHIFT_PX,
            m_tilePx.y >> TILE_SHIFT_PX
        );
        if (flags & IDX(CELL_FLAG_ARROW)) {
            StopGrunt(true, true);
            m_gruntMgr->StepOnTile(this, m_tilePx);
        }
        return 0;
    }

    if (m_toyTiming.Expired()) {
        if (m_toyBreakStarted == false && IsAtSavedScreenPos()) {
            HideToyTimeSprite();
            StopGrunt(true, true);
            m_toyBreakStarted = true;
            SetToyBreakPose();

            PlayGruntVoiceInView(GRUNT_VOICE_TOYBREAK);
        }
        StopLoopingToySound();
        return 0;
    }

    if (m_idleDelayTiming.Expired()) {
        PlayGruntVoiceInView(GRUNT_VOICE_TOYWALK);
    }

    if (::PtInRect(g_pGruntzMgr->GetViewBounds(), m_object->m_screenX, m_object->m_screenY)) {
        if (m_activePickupType == PICKUP_GOKART) {
            StartLoopingToySound("GRUNTZ_GOKARTGRUNT_GOKARTGRUNTLOOP");
        } else if (m_activePickupType == PICKUP_BIGWHEEL) {
            StartLoopingToySound("GRUNTZ_BIGWHEELGRUNT_BIGWHEELGRUNTLOOP");
        }
    } else {
        StopLoopingToySound();
    }
    return 0;
}

RVA(0x000641b0, 0x2c1)
i32 CGrunt::SetExit() {
    if (m_deathAnimStarted != false) {
        return 0;
    }

    FinishActiveAction();
    STOP_GRUNT_LOOP_SOUNDS;

    m_object->StopFlashing();
    m_entranceCommitted = false;
    m_deathAnimStarted = true;

    HideHealthSprite();
    HideStaminaSprite();
    HideToySprite();
    HideToyTimeSprite();
    HideWingzTimeSprite();
    HidePowerupSprite();
    HideSelectedSprite();

    m_powerupType = PICKUP_NONE;
    FinishCombat();

    SetBusyAndDeselect();

    SET_ANIMATION_ACT("B");

    CAni* exitAnimation;
    i32 roll = GetRandom(480);
    if (roll > 320) {
        exitAnimation = FindAnimation("GRUNTZ_EXITZ_ONE");
        PlayVoiceInView(VOICE_EXITZ_ONE);
    } else if (roll > 160) {
        exitAnimation = FindAnimation("GRUNTZ_EXITZ_TWO");
        PlayVoiceInView(VOICE_EXITZ_TWO);
    } else {
        exitAnimation = FindAnimation("GRUNTZ_EXITZ_THREE");
        PlayVoiceInView(VOICE_EXITZ_THREE);
    }

    SetAni(exitAnimation, false);
    i32 frame = m_wwdObject->GetAnimationCursor().GetAnimation()->RecordAt(0)->GetFrameParameter();
    SetImageFrameByName("GRUNTZ_EXITZ", frame);
    return 0;
}

RVA(0x00064540, 0x11c)
i32 CGrunt::Exit() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        if (m_deathType == DEATH_DRAIN) {
            CState* state = g_pGruntzMgr->GetCurrentState();
            i32 world = state->GetLevelIndex() + QUESTLEVEL_SECRET_OFFSET;
            CString worldName;
            worldName.Format("WORLDZ\\LEVEL%i", world);
            CRezItm* level = state->GetLevelResources()->GetRezFromPath(
                static_cast<LPCTSTR>(worldName),
                REZ_TAG_WWD
            );
            if (level != NULL) {
                PostMessageA(
                    g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                    WM_COMMAND,
                    IDX(CMD_LOAD_LEVEL),
                    world
                );
            }
        }
        UnregisterFromBoard(true);
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000646b0, 0x9c8)
i32 CGrunt::SetStruck(
    i32 attackKind,
    i32 struckPose,
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 srcPxX,
    i32 srcPxY,
    b32 fromProjectile,
    i32 attackerPowerupType
) {
    if (m_entranceCommitted == false || m_spawnProtectionActive != false) {
        return 0;
    }
    m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);

    if (IsNotAnimationAct("A") && IsNotAnimationAct("D")) {
        if (IsAnimationAct("I")) {
            if (m_activePickupType == PICKUP_WAND) {
                g_pGruntzMgr->GetVoiceMgr()->StopGruntTalking(m_object->GetObjectId());
            }
            CancelToolAnimationEffects();
        } else if (GRUNT_IS_USING_TOY()) {
            RESTORE_TOOL_AFTER_TOY_USE(true)
        } else if (IsAnimationAct("O")) {
            SettleKnockback();
        } else if (IsAnimationAct("Q")) {
            m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_SHATTER, srcPlayerIndex);
            return 0;
        } else if (IsAnimationAct("J")) {
            RESTORE_PREVIOUS_APPEARANCE();
            ApplyPendingPickup();
        } else if (IsAnimationAct("N")) {
            SettleTubeMove();
        }
    }
    ShowHealthSprite();
    ArmCombatTimeout();
    if (GRUNT_NOT_AT_SAVED_SCREEN_POS(this)) {
        SnapGrunt(true);
    }
    if (OnStruck(
            attackKind,
            struckPose,
            srcPlayerIndex,
            srcUnitIndex,
            srcPxX,
            srcPxY,
            fromProjectile,
            attackerPowerupType
        )
        == false) {
        return 0;
    }

    if (g_actNames[m_logicRecord->GetState()] == "F" && m_entranceCommitted != false) {
        return 0;
    }
    m_busy = true;
    if (g_actNames[m_logicRecord->GetState()] != "O") {
        SET_ANIMATION_ACT("H");
        CGrunt* attacker = m_gruntMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
        if (attacker != NULL) {
            CDynamic* sprite = attacker->GetSpriteObject();
            i32 attackerPxX = sprite->m_screenX;
            i32 attackerPxY = sprite->m_screenY;
            if (m_neighborScanEnabled != false && m_entranceCommitted != false
                && IsPtInToolAA(attackerPxX, attackerPxY)) {
                if (!(g_pGruntzMgr->GetMapMgr()
                          ->CellFlagsAt(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX)
                      & IDX(CELL_FLAG_ARROW))) {
                    AttackGrunt(srcPlayerIndex, srcUnitIndex, attackerPxX, attackerPxY);
                }
            }
        }
    }

    m_attackWindupActive = false;
    SetAni(m_poseStruck[struckPose], false);

    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

    SetImageFrameByName(FacingInfo()->StruckName().GetBuffer(0), frame);
    PlayGruntVoiceInView(GRUNT_VOICE_STRUCK);
    return 0;
}

RVA(0x00065300, 0x148)
i32 CGrunt::Struck() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    if (m_health <= 0) {
        m_entranceCommitted = false;
        m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, m_killerPlayerIndex);
        return 0;
    }
    m_busy = false;

    i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
        m_tilePx.x >> TILE_SHIFT_PX,
        m_tilePx.y >> TILE_SHIFT_PX
    );
    if (flags & IDX(CELL_FLAG_ARROW)) {
        StopGrunt(true, true);
        m_gruntMgr->StepOnTile(this, m_tilePx);
        return 0;
    }
    if (m_neighborScanEnabled == false && m_tileMoveCommitted != false) {
        SetFinalDestination(m_previousTilePx, ARRIVAL_ACTION_NONE, BLOCKED_MASK_OWN, true, 0);
        return 0;
    }
    if (m_activePickupType == PICKUP_WARPSTONE) {
        SetIdle(true, false, false);
        return 0;
    }
    SetAttackIdle();
    return 0;
}

RVA(0x000654b0, 0x130)
i32 CGrunt::MovingStruck() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    m_busy = false;
    SnapForward(true);
    StopGrunt(true, true);

    m_gruntMgr->StepOnTile(this, m_tilePx);
    if (m_health <= 0) {
        m_entranceCommitted = false;
        m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, m_killerPlayerIndex);
        return 0;
    }
    i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
        m_tilePx.x >> TILE_SHIFT_PX,
        m_tilePx.y >> TILE_SHIFT_PX
    );
    if (flags & IDX(CELL_FLAG_ARROW)) {
        return 0;
    }
    if (m_neighborScanEnabled == false && m_tileMoveCommitted != false) {
        SetFinalDestination(m_previousTilePx, ARRIVAL_ACTION_NONE, BLOCKED_MASK_OWN, true, 0);
        return 0;
    }
    SetAttackIdle();
    return 0;
}

// @early-stop
// The arm of the second wand voice stands at the end of the function in retail.
RVA(0x00065630, 0x34b)
i32 CGrunt::SetUsingItem(i32 tileX, i32 tileY) {
    if (IsAnimationAct("I")) {
        CancelToolAnimationEffects();
    } else {
        PlayGruntVoiceInView(GRUNT_VOICE_ITEM);
    }

    FaceTowardTile(tileX, tileY);
    m_toolTargetTile.x = tileX;
    m_toolTargetTile.y = tileY;
    FinishCombat();

    GruntItemPose pose = GRUNT_ITEM1;
    if (GetActivePickupType() == PICKUP_BOMB) {
        SET_ANIMATION_ACT("M");
        m_object->StopFlashing();
        m_timePerTile = g_ButeMgr.GetDword("BOMBGRUNT", "RunningTimePerTile", 100);
        m_busy = true;
        m_bombRunStarting = true;
        StopGrunt(true, true);
    } else if (GetActivePickupType() == PICKUP_TOOB) {
        m_busy = true;
        SET_ANIMATION_ACT("N");
        m_toobWaterMode = m_toobWaterMode == false;
    } else if (GetActivePickupType() == PICKUP_WAND) {
        if (GetRandom(99) < 80) {
            pose = GRUNT_ITEM2;
        } else {
            pose = GRUNT_ITEM1;
        }
        i32 firstVoice;
        if (pose == GRUNT_ITEM1) {
            firstVoice = VOICE_WANDSPELL_FREEZE2;
        } else {
            firstVoice = VOICE_WANDSPELL_FREEZE;
        }

        m_activeSpell = m_wandSpellOverride;
        if (m_activeSpell == SPELL_RANDOM) {
            i32 spellCount = SPELL_COUNT_QUESTZ;
            if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                spellCount = SPELL_COUNT_BATTLEZ;
            }
            m_activeSpell = static_cast<SpellId>(GetRandom(IDX(SPELL_FREEZE), spellCount));
        }

        g_pGruntzMgr->PlayVoiceAt(
            this,
            firstVoice + IDX(m_activeSpell) - IDX(SPELL_FREEZE),
            m_object->m_screenX,
            m_object->m_screenY
        );

        SET_ANIMATION_ACT("I");
        m_busy = true;
        StopGrunt(true, true);
    } else {
        SET_ANIMATION_ACT("I");
        StopGrunt(true, true);
    }

    SetAni(AT(m_poseItem, pose), false);

    SetImageSetByName(FacingInfo()->ItemName().GetBuffer(0));
    return 0;
}

RVA(0x00065a60, 0x159)
i32 CGrunt::UsingItem() {
    i32 advanced = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (advanced > 0) {
        AnimationEventCode cue = static_cast<AnimationEventCode>(advanced);
        if (cue == ANIM_EVENT_TOOL_APPLIES) {
            m_busy = true;
            u32 downtime =
                g_ButeMgr.GetDword(static_cast<const char*>(m_animSetName), "ItemDowntime");
            if (m_powerupType == PICKUP_ROIDZ) {
                downtime = 0;
            }
            m_attackTiming.Start(downtime);
            m_lowStaminaCued = false;
            m_stamina = 0;
            if (m_healthSprite != NULL) {
                ShowStaminaSprite();
            }
            if (m_activePickupType == PICKUP_WAND) {
                CastRandomSpell(IDX(m_activeSpell));
                i32 health = m_health - g_ButeMgr.GetInt("WANDGRUNT", "HealthLoss", 25);
                m_health = Max(0, health);
                if (m_health <= 0) {
                    m_gruntMgr->RemoveGrunt(
                        m_playerIndex,
                        m_unitIndex,
                        DEATH_NORMAL,
                        IDX(PLAYER_SLOT_NONE)
                    );
                }
            }
        }
        m_gruntMgr->GruntUsingItem(
            m_playerIndex,
            m_unitIndex,
            m_toolTargetTile.x,
            m_toolTargetTile.y,
            m_activePickupType,
            cue
        );
    }
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        m_busy = false;
        SetIdle(true, false, false);
    }
    return 0;
}

RVA(0x00065c20, 0x1d5)
i32 CGrunt::FinishToobMoveAnimation() {
    i32 advanced = m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (advanced > 0) {
        AnimationEventCode cue = static_cast<AnimationEventCode>(advanced);
        m_gruntMgr->GruntUsingItem(
            m_playerIndex,
            m_unitIndex,
            m_toolTargetTile.x,
            m_toolTargetTile.y,
            m_activePickupType,
            cue
        );
    }
    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    m_busy = false;
    if (m_selected != false) {
        ShowHealthSprite();
        ShowStaminaSprite();
        ShowToySprite();
    }
    SET_ANIMATION_ACT("D");
    SetToobWaterMode(m_toobWaterMode);
    i32 tileX = m_tilePx.x >> TILE_SHIFT_PX;
    i32 tileY = m_tilePx.y >> TILE_SHIFT_PX;
    if (g_pGruntzMgr->GetMapMgr()->CellFlagsAt(tileX, tileY) & IDX(CELL_FLAG_TOOBSPIKEZ)) {
        LoseItem();
    }
    i32 objectId = g_pGruntzMgr->GetMapMgr()->ObjectIdAt(tileX, tileY);
    if (objectId != 0) {
        CDynamic* object = g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(objectId);
        if (object == NULL) {
            g_pGruntzMgr->GetMapMgr()->SetObjectIdAt(tileX, tileY, 0);
        } else {
            CInGameIcon* icon = static_cast<CInGameIcon*>(object->GetLogicRecord()->UserLogic());
            icon->GiveToGrunt(m_playerIndex, m_unitIndex);
        }
    }
    return 0;
}

RVA(0x00065e80, 0x14a0)
b32 CGrunt::SetAcquireItem(
    i32 type,
    b32 forced,
    i32 helpMessageId,
    unsigned long pickupParam,
    b32 countStats
) {
    if (m_powerupType == PICKUP_CONVERSION || m_powerupType == PICKUP_DEATHTOUCH) {
        return false;
    }
    if (forced == false) {
        if (m_busy != false) {
            return false;
        }

        if (!IsAnimationAct("A") && !IsAnimationAct("D") && !IsAnimationAct("E")) {
            return false;
        }
    }
    FinishActiveAction();
    if (m_busy != false) {
        return false;
    }
    if (type >= IDX(PICKUP_COLORBRICKZ_FIRST) && type <= IDX(PICKUP_BRICKZ_LAST)) {
        if (GetEquippedToolType() != PICKUP_BRICK) {
            return false;
        }
    }
    if (m_toobWaterMode != false) {
        return false;
    }
    if (m_wingzEnabled != false) {
        return false;
    }
    FinishCombat();
    if (m_activePickupType == PICKUP_WARPSTONE) {
        if (type >= IDX(PICKUP_TOOLZ_FIRST) && type <= IDX(PICKUP_TOOLZ_LAST)) {
            return false;
        }
        if (type >= IDX(PICKUP_TIMED_POWERUPZ_FIRST) && type <= IDX(PICKUP_TIMED_POWERUPZ_LAST)) {
            return false;
        }
    }
    if (countStats != false) {
        if (type >= IDX(PICKUP_TOOLZ_FIRST) && type <= IDX(PICKUP_TOOLZ_LAST)
            && type != IDX(PICKUP_WARPSTONE)) {
            g_pGruntzMgr->GetStatsMgr()->RecordToolFound();
            g_pGruntzMgr->GetStatsMgr()->RecordToolPickup(
                m_playerIndex,
                static_cast<PickupType>(type)
            );
        } else if (type >= IDX(PICKUP_TOYZ_FIRST) && type <= IDX(PICKUP_TOYZ_LAST)) {
            g_pGruntzMgr->GetStatsMgr()->RecordToyFound();
            g_pGruntzMgr->GetStatsMgr()->RecordToyPickup(
                m_playerIndex,
                static_cast<PickupType>(type)
            );
        } else if (type >= IDX(PICKUP_TIMED_POWERUPZ_FIRST)
                   && type <= IDX(PICKUP_TIMED_POWERUPZ_LAST)) {
            g_pGruntzMgr->GetStatsMgr()->RecordPowerupFound();
            g_pGruntzMgr->GetStatsMgr()->RecordTimedPowerupPickup(
                m_playerIndex,
                static_cast<PickupType>(type)
            );
        } else if (type >= IDX(PICKUP_CURSEZ_FIRST) && type <= IDX(PICKUP_CURSEZ_LAST)) {
            g_pGruntzMgr->GetStatsMgr()->RecordCursePickup(
                m_playerIndex,
                static_cast<PickupType>(type)
            );
        }
    }

    SET_ANIMATION_ACT("J");

    i32 id = 0;
    b32 alwaysPlay = false;
    switch (static_cast<PickupType>(type)) {
        case PICKUP_NONE:
            return true;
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
            m_wandSpellOverride = static_cast<SpellId>(pickupParam);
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
            m_scrollSpell = static_cast<SpellId>(pickupParam);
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
            CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
            CAni* pickupAnimation = FindAnimation("GRUNTZ_PICKUPS_MEGAPHONE");
            m_pickupAnimation = pickupAnimation;
            PickupType n = static_cast<PickupType>(play->GetStatusBar()->GetNextItem());
            if (countStats != false) {
                if (n >= PICKUP_TOOLZ_FIRST && n <= PICKUP_TOOLZ_LAST && n != PICKUP_WARPSTONE) {
                    g_pGruntzMgr->GetStatsMgr()->RecordToolFound();
                    g_pGruntzMgr->GetStatsMgr()->RecordToolPickup(m_playerIndex, n);
                } else if (n >= PICKUP_TOYZ_FIRST && n <= PICKUP_TOYZ_LAST) {
                    g_pGruntzMgr->GetStatsMgr()->RecordToyFound();
                    g_pGruntzMgr->GetStatsMgr()->RecordToyPickup(m_playerIndex, n);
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
                    alwaysPlay = true;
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
            alwaysPlay = true;
            break;
        case PICKUP_SCREENSHAKE:
            PICKUP("GRUNTZ_PICKUPS_SCREENSHAKE", VOICE_PICKUPZ_SCREENSHAKE);
            alwaysPlay = true;
            break;
        case PICKUP_BLACKSCREEN:
            PICKUP("GRUNTZ_PICKUPS_BLACKSCREEN", VOICE_PICKUPZ_BLACKSCREEN);
            alwaysPlay = true;
            break;
        case PICKUP_MINICAM:
            PICKUP("GRUNTZ_PICKUPS_MINICAM", VOICE_PICKUPZ_MINICAM);
            alwaysPlay = true;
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
            return false;
    }

    if (m_pickupAnimation == NULL) {
        return false;
    }
    if (id != 0) {
        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), m_object->m_screenX, m_object->m_screenY)
            || alwaysPlay != false) {
            g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                this,
                id,
                VOICE_ANY_VARIANT,
                false,
                VOICE_DEFAULT_PRIORITY,
                VOICE_DEFAULT_PERCENT
            );
        }
    }
    m_busy = true;
    m_pendingPickupType = static_cast<PickupType>(type);
    m_helpMessageId = helpMessageId;
    HideHealthSprite();
    HideStaminaSprite();
    HideToySprite();
    HideToyTimeSprite();
    HideWingzTimeSprite();
    SetAni(m_pickupAnimation, false);
    SetImageSetByName("GRUNTZ_PICKUPS");
    return true;
}

RVA(0x00067850, 0x214)
b32 CGrunt::AcquireItem() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (!m_wwdObject->GetAnimationCursor().IsComplete() && m_pendingPickupType != PICKUP_NONE) {
        return false;
    }

    RESTORE_PREVIOUS_APPEARANCE();

    if (m_selected != false) {
        ShowHealthSprite();
        ShowStaminaSprite();
        ShowToySprite();
    }

    PickupType mode = m_pendingPickupType;
    if (mode == PICKUP_INVALID) {
        return false;
    }
    if (mode >= PICKUP_POWERUPZ_FIRST) {
        return AcquireTool(IDX(mode));
    }
    if (mode >= PICKUP_BRICKZ_FIRST) {
        return ApplyPendingBrick();
    }
    if (mode >= PICKUP_TOYZ_FIRST) {
        return AcquireToy(IDX(mode));
    }
    return AcquireTool(IDX(mode));
}

RVA(0x00067b00, 0x92)
b32 CGrunt::IsEnemyInDefendRadius(i32 playerIndex, i32 unitIndex) {
    CGrunt* other = m_gruntMgr->UnitAt(playerIndex, unitIndex);
    if (other != NULL && other->IsEntranceCommitted() != false
        && other->GetPowerupType() != PICKUP_GHOST) {
        CPoint otherPx = other->TilePx();
        CPoint postPx = DefenderPosition();
        i32 dy = (otherPx.y >> TILE_SHIFT_PX) - (postPx.y >> TILE_SHIFT_PX);
        i32 dx = (otherPx.x >> TILE_SHIFT_PX) - (postPx.x >> TILE_SHIFT_PX);
        i32 reach = m_defenderRadius + m_toolAA.right;
        i32 distance = abs(SquaredDistance(dy, dx));
        return distance < SQR(reach);
    }
    return false;
}

RVA(0x00067bd0, 0x2ef)
i32 CGrunt::SetEnter(i32 mode) {
    SET_ANIMATION_ACT("K");

    m_entranceArmed = true;
    m_entranceCommitted = false;
    m_busy = true;
    m_object->SetSortKey(SORTKEY_ACTOR);

    Deselect();

    CString imageSetName;

    CAni* entranceAnimation;

    if (mode == GRUNT_ENTRANCE_WORMHOLE) {
        b32 playVoice = false;
        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), m_object->m_screenX, m_object->m_screenY)) {
            playVoice = true;
        } else if (this == g_pGruntzMgr->GetGruntMgr()->SoleSelectedGrunt()
                   && m_playerIndex == g_curPlayer) {
            playVoice = true;
        }

        i32 roll = GetRandom(0, 480);
        if (roll > 320) {
            entranceAnimation = FindAnimation("GRUNTZ_ENTRANCEZ_ONE");
            if (playVoice != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    this,
                    VOICE_ENTRANCEZ_ONE,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            imageSetName = "GRUNTZ_ENTRANCEZ";
        } else if (roll > 160) {
            entranceAnimation = FindAnimation("GRUNTZ_ENTRANCEZ_TWO");
            if (playVoice != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    this,
                    VOICE_ENTRANCEZ_TWO,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            imageSetName = "GRUNTZ_ENTRANCEZ";
        } else {
            entranceAnimation = FindAnimation("GRUNTZ_ENTRANCEZ_THREE");
            if (playVoice != false) {
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    this,
                    VOICE_ENTRANCEZ_THREE,
                    VOICE_ANY_VARIANT,
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                );
            }
            imageSetName = "GRUNTZ_ENTRANCEZ";
        }
    } else if (mode == GRUNT_ENTRANCE_DROP) {
        entranceAnimation = FindAnimation("GRUNTZ_ENTRANCEZ_DROP");
        imageSetName = "GRUNTZ_ENTRANCEZ_DROP";
    } else {
        entranceAnimation = FindAnimation("GRUNTZ_ENTRANCEZ_RESSURECT");
        imageSetName = "GRUNTZ_DEATHZ_MELT";
    }

    if (entranceAnimation == NULL) {
        SetIdle(true, false, false);
    } else {
        SetAni(entranceAnimation, false);
        APPLY_FIRST_ANIMATION_FRAME_SPRITE(imageSetName, animation, record)
    }
    return 0;
}

#define RESOLVE_ENTRANCE_OCCUPANT()                                                                \
    do {                                                                                           \
        i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(GetScreenTileX(), GetScreenTileY());    \
        if (flags & IDX(CELL_FLAG_OCCUPIED)) {                                                     \
            i32 owner = g_pGruntzMgr->GetMapMgr()->OccupantAt(GetScreenTileX(), GetScreenTileY()); \
            i32 playerIndex = GruntIdentity::UnpackPlayerIndex(owner);                             \
            i32 unitIndex = GruntIdentity::UnpackUnitIndex(owner);                                 \
            if (m_playerIndex != playerIndex || m_unitIndex != unitIndex) {                        \
                m_gruntMgr->RemoveGrunt(playerIndex, unitIndex, DEATH_SQUASH, m_playerIndex);      \
            }                                                                                      \
        }                                                                                          \
    } while (0)

#define COMPLETE_ENTRANCE_COMMIT()                                                                 \
    do {                                                                                           \
        m_entranceCommitted = true;                                                                \
        m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);                         \
        if (m_wwdObject->GetAnimationCursor().GetAnimation()                                       \
            == m_wwdObject->GetWorld()->GetAniMgr()->GetAni("GRUNTZ_ENTRANCEZ_DROP")) {            \
            if (m_playerIndex == g_curPlayer) {                                                    \
                g_pGruntzMgr->GetVoiceMgr()->PlayVoice(                                            \
                    this,                                                                          \
                    VOICE_CURSOR_GOOD,                                                             \
                    VOICE_ANY_VARIANT,                                                             \
                    false,                                                                         \
                    VOICE_DEFAULT_PRIORITY,                                                        \
                    VOICE_DEFAULT_PERCENT                                                          \
                );                                                                                 \
                m_gruntMgr->SelectGrunt(m_playerIndex, m_unitIndex, false, false);                 \
            }                                                                                      \
            m_spawnProtectionActive = true;                                                        \
            m_entranceTiming.Start(g_ButeMgr.GetDword("Grunt", "EntranceSafeTime", 5000));         \
            m_flashTiming.Stop();                                                                  \
        } else if (m_gruntMgr->IsGruntSelected(m_playerIndex, m_unitIndex)) {                      \
            Select();                                                                              \
        }                                                                                          \
        m_busy = false;                                                                            \
        SetAttributes();                                                                           \
        SetImages(false, false);                                                                   \
        SetAnis(false, false);                                                                     \
    } while (0)

RVA(0x00067f80, 0x313)
i32 CGrunt::Enter() {
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) == ANIM_EVENT_KEY_FRAME) {
        RESOLVE_ENTRANCE_OCCUPANT();
        CSprite* sprite = m_object;
        i32 oldPxX = m_tilePx.x;
        m_entranceArmed = false;
        i32 newPxX = sprite->m_screenX;
        i32 newPxY = sprite->m_screenY;
        i32 oldTileX = oldPxX >> TILE_SHIFT_PX;
        i32 oldTileY = m_tilePx.y >> TILE_SHIFT_PX;
        i32 newTileX = newPxX >> TILE_SHIFT_PX;
        i32 newTileY = newPxY >> TILE_SHIFT_PX;

        if (oldPxX != COORD_NONE && m_tilePx.y != COORD_NONE) {
            g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldTileX, oldTileY);
        }
        g_pGruntzMgr->GetMapMgr()
            ->AcquireCellOccupancy(newTileX, newTileY, m_playerIndex, m_unitIndex);
        m_tilePx.x = newPxX;
        m_tilePx.y = newPxY;
        m_gruntMgr->StepOnTile(this, CPoint(newPxX, newPxY));

        COMPLETE_ENTRANCE_COMMIT();
    }

    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    SetIdle(true, false, false);
    return 0;
}

RVA(0x00068370, 0x14c)
i32 CGrunt::UsingBomb() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        m_bombRunStarting = false;
        SetAni(AT(m_poseItem, GRUNT_ITEM2), false);

        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)

        SetImageFrameByName(FacingInfo()->ItemName().GetBuffer(0), frame);
    }

    if (m_bombRunStarting == false) {
        i32 playerIndex;
        i32 unitIndex;
        m_entranceCommitted = false;
        if (m_gruntMgr->FindGruntAtPoint(
                m_object->m_screenX,
                m_object->m_screenY,
                &playerIndex,
                &unitIndex,
                false
            )
            != NULL) {
            // Retail bug: the kill is credited to nobody, although the explosion below names the
            // player of this grunt.
            m_gruntMgr->RemoveGrunt(playerIndex, unitIndex, DEATH_EXPLODE, IDX(PLAYER_SLOT_NONE));
            m_gruntMgr
                ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
        } else {
            m_entranceCommitted = true;
        }
    }
    return 0;
}

RVA(0x00068520, 0x2a2)
i32 CGrunt::StartBombGruntRun() {
    FinishActiveAction();
    HideHealthSprite();
    HideStaminaSprite();
    HideToySprite();
    HideToyTimeSprite();
    HideWingzTimeSprite();
    HidePowerupSprite();
    HideSelectedSprite();
    m_powerupType = PICKUP_NONE;
    FinishCombat();
    SetBusyAndDeselect();
    SnapForward(true);
    StopGrunt(true, true);
    if (GiveItem(PICKUP_BOMB, true, 0, true) == false) {
        m_gruntMgr->MakeExplosion(
            m_object->m_screenX,
            m_object->m_screenY,
            IDX(PLAYER_SLOT_NONE),
            EXPLOSION_ANIM_ANY
        );
        return 0;
    }
    i32 tileX = rand() % 3 - 1;
    i32 tileY = rand() % 3 - 1;
    if (tileX == 0 && tileY == 0) {
        tileX = 1;
    }
    tileX += m_object->m_screenX >> TILE_SHIFT_PX;
    tileY += m_object->m_screenY >> TILE_SHIFT_PX;
    FaceTowardTile(tileX, tileY);
    m_toolTargetTile.x = tileX;
    m_toolTargetTile.y = tileY;
    SET_ANIMATION_ACT("M");
    m_timePerTile = g_ButeMgr.GetDword("BOMBGRUNT", "RunningTimePerTile", 100);
    m_bombRunStarting = true;
    PlayGruntVoiceInView(GRUNT_VOICE_ITEM);
    SetAni(AT(m_poseItem, GRUNT_ITEM1), false);
    SetImageSetByName(FacingInfo()->ItemName().GetBuffer(0));
    return 0;
}

RVA(0x00068880, 0x67c)
b32 CGrunt::SetWingz(b32 enable) {
    if (enable != false) {
        m_wingzEnabled = true;
        m_wingzTiming.Start(static_cast<i32>((m_wingzTime * 100.0) - (-0.5)));
        ShowWingzTimeSprite();

        m_directionInfo[0].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_ITEM";
        m_directionInfo[1].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionInfo[2].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_ITEM";
        m_directionInfo[3].IdleName() = "GRUNTZ_WINGZGRUNT_WEST_ITEM";
        m_directionInfo[4].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionInfo[5].IdleName() = "GRUNTZ_WINGZGRUNT_EAST_ITEM";
        m_directionInfo[6].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_ITEM";
        m_directionInfo[7].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTH_ITEM";
        m_directionInfo[8].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_ITEM";
        m_directionInfo[0].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_ITEM";
        m_directionInfo[1].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionInfo[2].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_ITEM";
        m_directionInfo[3].WalkName() = "GRUNTZ_WINGZGRUNT_WEST_ITEM";
        m_directionInfo[4].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_ITEM";
        m_directionInfo[5].WalkName() = "GRUNTZ_WINGZGRUNT_EAST_ITEM";
        m_directionInfo[6].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_ITEM";
        m_directionInfo[7].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTH_ITEM";
        m_directionInfo[8].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_ITEM";

        m_poseWalk = FindAnimation("GRUNTZ_WINGZGRUNT_ITEM");
        AT(m_poseIdle, GRUNT_IDLE1) = FindAnimation("GRUNTZ_WINGZGRUNT_ITEM");
        AT(m_poseIdle, GRUNT_IDLE2) = AT(m_poseIdle, GRUNT_IDLE1);
        AT(m_poseIdle, GRUNT_IDLE3) = NULL;
        AT(m_poseIdle, GRUNT_IDLE4) = NULL;
        AT(m_poseIdle, GRUNT_IDLE5) = NULL;

        PlayGruntVoiceInView(GRUNT_VOICE_ITEM);
    } else {
        m_wingzEnabled = false;
        m_wingzTiming.Stop();
        HideWingzTimeSprite();

        m_directionInfo[0].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_WALK";
        m_directionInfo[1].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_WALK";
        m_directionInfo[2].WalkName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_WALK";
        m_directionInfo[3].WalkName() = "GRUNTZ_WINGZGRUNT_WEST_WALK";
        m_directionInfo[4].WalkName() = "GRUNTZ_WINGZGRUNT_NORTH_WALK";
        m_directionInfo[5].WalkName() = "GRUNTZ_WINGZGRUNT_EAST_WALK";
        m_directionInfo[6].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_WALK";
        m_directionInfo[7].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTH_WALK";
        m_directionInfo[8].WalkName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_WALK";
        m_directionInfo[0].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHWEST_IDLE";
        m_directionInfo[1].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_IDLE";
        m_directionInfo[2].IdleName() = "GRUNTZ_WINGZGRUNT_NORTHEAST_IDLE";
        m_directionInfo[3].IdleName() = "GRUNTZ_WINGZGRUNT_WEST_IDLE";
        m_directionInfo[4].IdleName() = "GRUNTZ_WINGZGRUNT_NORTH_IDLE";
        m_directionInfo[5].IdleName() = "GRUNTZ_WINGZGRUNT_EAST_IDLE";
        m_directionInfo[6].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHWEST_IDLE";
        m_directionInfo[7].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTH_IDLE";
        m_directionInfo[8].IdleName() = "GRUNTZ_WINGZGRUNT_SOUTHEAST_IDLE";

        m_poseWalk = FindAnimation("GRUNTZ_WINGZGRUNT_WALK");
        AT(m_poseIdle, GRUNT_IDLE1) = FindAnimation("GRUNTZ_WINGZGRUNT_IDLE1");
        AT(m_poseIdle, GRUNT_IDLE2) = FindAnimation("GRUNTZ_WINGZGRUNT_IDLE2");
        AT(m_poseIdle, GRUNT_IDLE3) = FindAnimation("GRUNTZ_WINGZGRUNT_IDLE3");
        AT(m_poseIdle, GRUNT_IDLE4) = FindAnimation("GRUNTZ_WINGZGRUNT_IDLE4");
        AT(m_poseIdle, GRUNT_IDLE5) = FindAnimation("GRUNTZ_WINGZGRUNT_IDLE5");
    }

    if (IsAnimationAct("D")) {
        SetAni(m_poseWalk, false);
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
        char* name = AT(FacingInfo()->m_names, CDirectionInfo::NAME_WALK).GetBuffer(0);
        m_wwdObject->SetImageFrameByName(name, frame);
        return true;
    }

    if (IsAnimationAct("A")) {
        SetAni(AT(m_poseIdle, GRUNT_IDLE1), false);
        DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
        char* name = AT(FacingInfo()->m_names, CDirectionInfo::NAME_IDLE).GetBuffer(0);
        m_wwdObject->SetImageFrameByName(name, frame);
    }
    return true;
}

RVA(0x000690a0, 0x1c5)
i32 CGrunt::UsingScroll() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }

    if (m_toyBreakStarted == false) {
        SetToyBreakPose();

        m_toyBreakStarted = true;
        if (m_activeSpell != SPELL_RANDOM) {
            CastRandomSpell(IDX(m_activeSpell));
        } else {
            CastRandomSpell(IDX(m_scrollSpell));
        }
        return 0;
    }

    if (m_selected != false) {
        ShowHealthSprite();
        ShowStaminaSprite();
        ShowToySprite();
    }

    SET_ANIMATION_ACT("A");
    GiveItem(m_savedToolType, true, 0, false);
    m_busy = false;

    i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
        m_tilePx.x >> TILE_SHIFT_PX,
        m_tilePx.y >> TILE_SHIFT_PX
    );
    if (flags & IDX(CELL_FLAG_ARROW)) {
        StopGrunt(true, true);
        m_gruntMgr->StepOnTile(this, m_tilePx);
        return 0;
    }

    m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
    return 0;
}

RVA(0x000692f0, 0x850)
i32 CGrunt::SetFreeze() {
    if (m_entranceCommitted == false) {
        return 0;
    }

    if (IsNotAnimationAct("A") && IsNotAnimationAct("D")) {
        if (IsAnimationAct("I")) {
            if (m_activePickupType == PICKUP_WAND) {
                g_pGruntzMgr->GetVoiceMgr()->StopGruntTalking(m_object->GetObjectId());
            }
            CancelToolAnimationEffects();
            if (m_activePickupType == PICKUP_BOMB) {
                m_gruntMgr
                    ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
                return 0;
            }
        } else if (GRUNT_IS_USING_TOY()) {
            RESTORE_TOOL_AFTER_TOY_USE(false)
        } else if (IsAnimationAct("O")) {
            SettleKnockback();
        } else if (IsAnimationAct("J")) {
            RESTORE_PREVIOUS_APPEARANCE();
            ApplyPendingPickup();
        } else if (IsAnimationAct("N")) {
            SettleTubeMove();
        } else if (GetAnimationActName() == "M") {
            m_gruntMgr
                ->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, IDX(PLAYER_SLOT_NONE));
            return 0;
        }
    }
    SnapGrunt(true);
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_healthSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_staminaSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toySprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_toyTimeSprite)
    HIDE_AND_CLEAR_GRUNT_SPRITE(m_wingzTimeSprite)
    FinishCombat();
    SetBusyAndDeselect();
    SET_ANIMATION_ACT("Q");
    m_object->SetSortKey(m_object->m_screenY + SORTKEY_SCREEN_Y_BASE);
    SwitchAnimationByName("GRUNTZ_DEATHZ_FREEZE", false);
    DECLARE_FIRST_ANIMATION_FRAME(frame, desc, elem)
    SET_IMAGE_FRAME_BY_NAME("GRUNTZ_DEATHZ_FREEZE", frame);
    m_freezeDelayDone = true;
    m_freezeUnfrozen = false;
    return 0;
}

#undef HIDE_AND_CLEAR_GRUNT_SPRITE

RVA(0x00069d60, 0x1e1)
i32 CGrunt::Freeze() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        if (m_freezeUnfrozen != false) {
            m_busy = false;
            SetAttributes();
            SetImages(false, false);
            SetAnis(false, false);
            SetIdle(true, false, false);
            i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
                m_tilePx.x >> TILE_SHIFT_PX,
                m_tilePx.y >> TILE_SHIFT_PX
            );
            if (flags & IDX(CELL_FLAG_ARROW)) {
                m_gruntMgr->StepOnTile(this, m_tilePx);
            }
            return 0;
        }
        SwitchAnimationByName("GRUNTZ_DEATHZ_SPARKLE", false);
        m_idleDelayTiming.Start(g_ButeMgr.GetDword("Spellz", "FreezeDelay", 10000));
        m_freezeDelayDone = false;
    }
    if (m_freezeDelayDone == false && m_idleDelayTiming.Expired()) {
        SwitchAnimationByName("GRUNTZ_DEATHZ_UNFREEZE", false);
        PlayVoiceInView(VOICE_DEATHZ_UNFREEZE);
        m_freezeUnfrozen = true;
        m_freezeDelayDone = true;
    }
    return 0;
}

RVA(0x00069fd0, 0x69)
i32 CGrunt::MovingDeath() {

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (!m_wwdObject->GetAnimationCursor().IsComplete()) {
        return 0;
    }
    UnregisterFromBoard(false);
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return 0;
}

RVA(0x0006a060, 0x520)
b32 CGrunt::SetMovingDeath() {
    m_moveSpeed = 16.0 / static_cast<double>(g_ButeMgr.GetDword("Grunt", "MovingDeathTime", 1000));

    CGruntzMgr* game = g_pGruntzMgr;
    CState* state = game->GetCurrentState();
    i32 tileId = game->GetMapMgr()->TileIdAt(
        m_object->m_screenX >> TILE_SHIFT_PX,
        m_object->m_screenY >> TILE_SHIFT_PX
    );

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
                return false;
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
                return false;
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
    return true;
}

#define FINISH_ENTRANCE_DROP()                                                                     \
    do {                                                                                           \
        RESOLVE_ENTRANCE_OCCUPANT();                                                               \
        m_entranceArmed = false;                                                                   \
        i32 newX = m_object->m_screenX;                                                            \
        i32 newY = m_object->m_screenY;                                                            \
        i32 oldTx = m_tilePx.x >> TILE_SHIFT_PX;                                                   \
        i32 oldTy = m_tilePx.y >> TILE_SHIFT_PX;                                                   \
        i32 newTx = newX >> TILE_SHIFT_PX;                                                         \
        i32 newTy = newY >> TILE_SHIFT_PX;                                                         \
        if (oldTx != COORD_NONE && oldTy != COORD_NONE) {                                          \
            CGruntzMapMgr* oldGrid = g_pGruntzMgr->GetMapMgr();                                    \
            oldGrid->ReleaseCellOccupancy(oldTx, oldTy);                                           \
        }                                                                                          \
        CGruntzMapMgr* newGrid = g_pGruntzMgr->GetMapMgr();                                        \
        newGrid->AcquireCellOccupancy(newTx, newTy, m_playerIndex, m_unitIndex);                   \
        m_tilePx.x = newX;                                                                         \
        m_tilePx.y = newY;                                                                         \
        m_gruntMgr->StepOnTile(this, CPoint(newX, newY));                                          \
        COMPLETE_ENTRANCE_COMMIT();                                                                \
    } while (0)

RVA(0x0006a6d0, 0x936)
b32 CGrunt::FinishActiveAction() {
    if (IsNotAnimationAct("A") && IsNotAnimationAct("D")) {
        if (IsAnimationAct("I")) {
            if (m_activePickupType == PICKUP_WAND) {
                g_pGruntzMgr->GetVoiceMgr()->StopGruntTalking(m_object->GetObjectId());
            }
            CancelToolAnimationEffects();
            return true;
        }
        if (GRUNT_IS_USING_TOY()) {
            RESTORE_TOOL_AFTER_TOY_USE(true)
            return true;
        }
        if (IsAnimationAct("O")) {
            SettleKnockback();
            return true;
        }
        if (IsAnimationAct("J")) {
            RESTORE_PREVIOUS_APPEARANCE();
            ApplyPendingPickup();
            return true;
        }
        if (IsAnimationAct("N")) {
            SettleTubeMove();
            return true;
        }
        if (IsAnimationAct("K") && m_entranceArmed != false) {
            FINISH_ENTRANCE_DROP();
            return true;
        }
    }
    return false;
}

#undef RESOLVE_ENTRANCE_OCCUPANT
#undef FINISH_ENTRANCE_DROP
#undef COMPLETE_ENTRANCE_COMMIT

RVA_COMPGEN(0x0006b260, 0x5, ??_9@$BCE@AE)
