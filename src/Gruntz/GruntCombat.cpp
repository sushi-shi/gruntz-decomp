#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntCombat.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniElement.h>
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
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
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
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapTraversalInline.h>
#include <Gruntz/MotionState.h>
#include <Gruntz/MovingLogicSerial.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdSpriteAnimationInline.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

RVA_DYNINIT(0x00058f60, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x00058f80, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x00058fb0, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x00058fd0, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x00059000, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x00059020, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x00059050, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x00059070, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x000590a0, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x000590c0, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x000590f0, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x00059110, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x00059140, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x00059160, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x00059190, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x000591b0, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x000591e0, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x00059200, 0x1a, s_gruntDirCenter)

DATA(0x001e9788)
const u8 g_hitTable[23][23] = {
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
     100, 100, 100, 100, 100, 100, 100, 0,   100, 100, 100},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 15, 20, 40, 25, 5, 10, 15, 25, 0, 20, 5, 30, 25, 20, 50, 100, 10, 0, 100, 50, 5},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {0, 100, 30, 10, 20, 10, 0, 5, 5, 50, 5, 40, 0, 15, 10, 10, 25, 100, 5, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
    {5, 100, 30, 20, 40, 25, 5, 10, 15, 50, 5, 40, 5, 30, 25, 20, 50, 100, 10, 0, 100, 100, 10},
};

#define LK(key)                                                                                    \
    do {                                                                                           \
        SoundCue* out = reg->m_world->SoundRegistry()->FindCue(key);                               \
        cue = out;                                                                                 \
    } while (0)

RVA(0x00059230, 0x450)
i32 CGrunt::HandleCombatContact(
    i32 otherPxX,
    i32 otherPxY,
    b32 isAttacker,
    i32 otherPlayerIndex,
    i32 otherUnitIndex
) {
    if (isAttacker == false) {
        switch (m_aiType) {
            case AI_NONE:
                break;
            case AI_SMARTCHASER:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                break;
            case AI_DUMBCHASER:
            case AI_DEFENDER:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_POSTGUARD:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_HITANDRUNNER:
            case AI_OBJECTGUARD:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_BATTLEZ_PATH:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                break;
            default:
                break;
        }

        i32 arrivalAction = m_arrivalAction;
        if ((arrivalAction == ARRIVAL_ACTION_USE_TOY || arrivalAction == ARRIVAL_ACTION_USE_TOOL)
            && m_actionTargetsGrunt != false) {
            CGrunt* occ = m_triggerMgr->UnitAt(m_arrivalCell.m_x, m_arrivalCell.m_y);
            if (occ != NULL) {
                CGameObject* inner = occ->GetSpriteObject();
                i32 sx = inner->m_screenX;
                i32 sy = inner->m_screenY;
                i32 xMasked = (sx & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 yMasked = (sy & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 applied;
                if (arrivalAction == ARRIVAL_ACTION_USE_TOY) {
                    if (IsInToyUseRange(xMasked, yMasked) != 0) {
                        FinishActiveAction();
                    }
                    applied = m_triggerMgr->UseToyAt(m_playerIndex, m_unitIndex, sx, sy);
                } else {
                    if (IsWithinReach(xMasked, yMasked) != 0) {
                        FinishActiveAction();
                    }
                    applied = m_triggerMgr->UseEquippedToolAt(m_playerIndex, m_unitIndex, sx, sy);
                }
                if (applied == 0 || applied == 1) {
                    if (applied == 1) {
                        SetEntrancePos(1, 1);
                    }
                }
            }
        }
    } else {
        FaceTowardPixel(otherPxX, otherPxY);

        if (IsNotAnimationAct("H")) {
            if (IsNotAnimationAct("F")) {
                if (IsNotAnimationAct("O")) {
                    StartAttackIdleAnimation();
                }
            }
        }
    }
    return 1;
}

inline void CGrunt::SelectCombatHitCue(
    CGruntzMgr* reg,
    SoundCue*& cue,
    PickupType attackKind,
    i32 struckPose,
    PickupType attackerPowerupType
) {
    if (attackerPowerupType == GRUNT_DEATHTOUCH) {
        LK("GAME_DEATHTOUCHHIT");
        return;
    }
    if (attackKind == PICKUP_NERFGUN || attackKind == PICKUP_GLOVEZ || attackKind == PICKUP_WINGZ) {
        if (this->m_activePickupType == PICKUP_GRAVITYBOOTZ) {
            LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
        } else {
            LK("GRUNTZ_NORMALGRUNT_IMPACTMM2");
        }
        return;
    }
    if (this->m_activePickupType == PICKUP_GUNHAT) {
        if (attackKind == PICKUP_GAUNTLETZ || attackKind == PICKUP_SHOVEL
            || attackKind == PICKUP_SPRING || attackKind == PICKUP_CLUB) {
            LK("GRUNTZ_NORMALGRUNT_IMPACTMM4");
        } else {
            LK("GRUNTZ_NORMALGRUNT_IMPACTMM3");
        }
        return;
    }
    if (this->m_activePickupType == PICKUP_SHIELD) {
        LK("GRUNTZ_NORMALGRUNT_BLOCKMETAL1");
        return;
    }
    if (this->m_activePickupType == PICKUP_SPRING) {
        if (struckPose == 1) {
            LK("GRUNTZ_SPRINGGRUNT_SPRINGGRUNTS2S1");
        } else {
            LK("GRUNTZ_SPRINGGRUNT_SPRINGGRUNTS1S1");
        }
        return;
    }
    if (this->m_activePickupType == PICKUP_TOOB && this->m_toobWaterMode != false) {
        LK("GRUNTZ_TOOBGRUNT_TOOBZGRUNTUI1B");
        return;
    }

    switch (attackKind) {
        case PICKUP_NONE:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM1");
            }
            break;
        case PICKUP_BOOMERANG:
            LK("GRUNTZ_NORMALGRUNT_IMPACTMM1");
            break;
        case PICKUP_BRICK:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM4");
            }
            break;
        case PICKUP_CLUB:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM4");
            }
            break;
        case PICKUP_GAUNTLETZ:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM3");
            }
            break;
        case PICKUP_GOOBER:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTWM1");
            }
            break;
        case PICKUP_GRAVITYBOOTZ:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY1");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM1");
            }
            break;
        case PICKUP_GUNHAT:
            LK("GRUNTZ_NORMALGRUNT_IMPACTWM2");
            break;
        case PICKUP_ROCK:
            LK("GRUNTZ_NORMALGRUNT_IMPACTMM2");
            break;
        case PICKUP_SHIELD:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY1");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM4");
            }
            break;
        case PICKUP_SHOVEL:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKMETAL1");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM4");
            }
            break;
        case PICKUP_SPRING:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTWM3");
            }
            break;
        case PICKUP_SPY:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM1");
            }
            break;
        case PICKUP_SWORD:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM3");
            }
            break;
        case PICKUP_TOOB:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM1");
            }
            break;
        case PICKUP_WAND:
            if (struckPose == 0) {
                LK("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                LK("GRUNTZ_NORMALGRUNT_IMPACTMM1");
            }
            break;
        case PICKUP_WARPSTONE:
            LK("GRUNTZ_NORMALGRUNT_IMPACTWM2");
            break;
        case PICKUP_WELDER:
            LK("GRUNTZ_NORMALGRUNT_IMPACTWM2");
            break;
        default:
            LK("GRUNTZ_NORMALGRUNT_IMPACTMM3");
            break;
    }
}

RVA(0x000597a0, 0x13c0)
i32 CGrunt::ApplyCombatHitEffects(
    PickupType attackKind,
    i32 struckPose,
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 srcPxX,
    i32 srcPxY,
    i32 fromProjectile,
    PickupType attackerPowerupType
) {
    if (this->m_powerupType == GRUNT_INVULNERABLE && this->m_activePickupType != PICKUP_BOMB) {
        return 1;
    }

    if (attackerPowerupType == GRUNT_CONVERSION) {
        CGrunt* enemy = m_triggerMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
        if (enemy != NULL
            && m_triggerMgr->ConvertGrunt(
                   this->m_playerIndex,
                   this->m_unitIndex,
                   srcPlayerIndex,
                   IDX(enemy->GetColorIndex())
               ) != 0) {
            i32 h = enemy->GetHealth() + 0x19;
            enemy->SetHealth(min(h, HEALTH_FULL));

            SoundCueRegistry* registry =
                (static_cast<CGameWorld*>(m_ownerLogicRecord->GetWorld()))->SoundRegistry();
            if (registry->IsSilent() == false) {
                SoundCue* cue = static_cast<SoundCue*>(registry->Lookup("GAME_CONVERSIONHIT"));
                if (cue != NULL) {
                    cue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
                }
            }
            return 0;
        }
    }

    i32 hit = AT(AT(g_hitTable, this->m_activePickupType), attackKind);
    if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ
        && this->m_playerIndex == g_curPlayer) {
        i32 t = hit / 2;
        hit = t + t % 5;
    }

    if (attackerPowerupType == GRUNT_DEATHTOUCH) {
        hit = 0x64;
    } else if (this->m_powerupType == GRUNT_REACTIVEARMOR) {
        hit = static_cast<i32>((static_cast<float>(hit) * 0.25f));
        if (fromProjectile == 0) {
            CGrunt* enemy = m_triggerMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
            if (enemy != NULL && enemy->IsEntranceCommitted() != false) {
                i32 nh = enemy->GetHealth() - hit * 3;
                nh = max(0, nh);
                enemy->SetHealth(nh);
                if (nh <= 0) {
                    m_triggerMgr->StartUnitDeath(srcPlayerIndex, srcUnitIndex, DEATH_NORMAL, -1);
                }
            }
        }
    }

    i32 nh = this->m_health - hit;
    nh = max(0, nh);
    this->m_health = nh;
    if (this->m_activePickupType == PICKUP_BOMB) {
        m_triggerMgr
            ->StartUnitDeath(this->m_playerIndex, this->m_unitIndex, DEATH_NORMAL, srcPlayerIndex);
        return 0;
    }
    if (nh <= 0) {
        this->m_entranceCommitted = false;
        this->m_killerPlayerIndex = srcPlayerIndex;
    }

    SoundCue* cue = NULL;
    i32 vx = this->m_object->m_screenX;
    i32 vy = this->m_object->m_screenY;
    CGruntzMgr* reg = g_gameReg;
    if (::PtInRect(reg->GetViewBounds(), vx, vy)) {
        SelectCombatHitCue(reg, cue, attackKind, struckPose, attackerPowerupType);

        if (cue != NULL) {
            PlaySoundCueIfElapsed(cue, g_soundVolumePercent, 0, 0, false);
        }
    }

    if (!(attackKind == PICKUP_GLOVEZ || attackKind == PICKUP_NERFGUN
          || attackKind == PICKUP_WINGZ)) {
        if (attackKind != PICKUP_WELDER) {
            return 1;
        }
        if (this->m_health > 0) {
            return 1;
        }
        m_triggerMgr
            ->StartUnitDeath(this->m_playerIndex, this->m_unitIndex, DEATH_BURN, srcPlayerIndex);
        return 0;
    }

    if (this->m_activePickupType == PICKUP_GRAVITYBOOTZ) {
        return 1;
    }

    if (IsAnimationAct("O")) {
        return 1;
    }

    i32 dy = srcPxY - this->m_object->m_screenY;
    i32 dx = srcPxX - this->m_object->m_screenX;
    Coord newPos;
    if (attackKind == PICKUP_WINGZ) {
        switch (static_cast<WingzKnockbackChoice>(rand() % 8 - 1)) {
            case WINGZ_KNOCKBACK_NORTHEAST:
                SETDIR(
                    s_gruntDirSouthWest,
                    this->m_lastTilePx.m_x + 0x20,
                    this->m_lastTilePx.m_y - 0x20
                );
                break;
            case WINGZ_KNOCKBACK_EAST:
                SETDIR(s_gruntDirWest, this->m_lastTilePx.m_x + 0x20, this->m_lastTilePx.m_y);
                break;
            case WINGZ_KNOCKBACK_SOUTHEAST:
                SETDIR(
                    s_gruntDirNorthWest,
                    this->m_lastTilePx.m_x + 0x20,
                    this->m_lastTilePx.m_y + 0x20
                );
                break;
            case WINGZ_KNOCKBACK_SOUTH:
                SETDIR(s_gruntDirNorth, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y + 0x20);
                break;
            case WINGZ_KNOCKBACK_SOUTHWEST:
                SETDIR(
                    s_gruntDirNorthEast,
                    this->m_lastTilePx.m_x - 0x20,
                    this->m_lastTilePx.m_y + 0x20
                );
                break;
            case WINGZ_KNOCKBACK_WEST:
                SETDIR(s_gruntDirEast, this->m_lastTilePx.m_x - 0x20, this->m_lastTilePx.m_y);
                break;
            case WINGZ_KNOCKBACK_NORTHWEST:
                SETDIR(
                    s_gruntDirSouthEast,
                    this->m_lastTilePx.m_x - 0x20,
                    this->m_lastTilePx.m_y - 0x20
                );
                break;
            default:
                SETDIR(s_gruntDirSouth, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y - 0x20);
                break;
        }
    } else if (dx == 0) {
        if (srcPxY > this->m_object->m_screenY) {
            SETDIR(s_gruntDirSouth, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y - 0x20);
        } else if (srcPxY < this->m_object->m_screenY) {
            SETDIR(s_gruntDirNorth, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y + 0x20);
        }
    } else {
        float slope = static_cast<float>(dy) / dx;
        if (slope > 2.0f || slope < -2.0f) {
            if (srcPxY > this->m_object->m_screenY) {
                SETDIR(s_gruntDirSouth, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y - 0x20);
            } else {
                SETDIR(s_gruntDirNorth, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y + 0x20);
            }
        } else if (slope > 0.5 || slope < -0.5) {
            if (slope > 0.5) {
                if (srcPxX > this->m_object->m_screenX) {
                    SETDIR(
                        s_gruntDirSouthEast,
                        this->m_lastTilePx.m_x - 0x20,
                        this->m_lastTilePx.m_y - 0x20
                    );
                } else {
                    SETDIR(
                        s_gruntDirNorthWest,
                        this->m_lastTilePx.m_x + 0x20,
                        this->m_lastTilePx.m_y + 0x20
                    );
                }
            } else if (slope < -0.5) {
                if (srcPxX > this->m_object->m_screenX) {
                    SETDIR(
                        s_gruntDirNorthEast,
                        this->m_lastTilePx.m_x - 0x20,
                        this->m_lastTilePx.m_y + 0x20
                    );
                } else {
                    SETDIR(
                        s_gruntDirSouthWest,
                        this->m_lastTilePx.m_x + 0x20,
                        this->m_lastTilePx.m_y - 0x20
                    );
                }
            }
        } else {
            if (srcPxX > this->m_object->m_screenX) {
                SETDIR(s_gruntDirEast, this->m_lastTilePx.m_x - 0x20, this->m_lastTilePx.m_y);
            } else {
                SETDIR(s_gruntDirWest, this->m_lastTilePx.m_x + 0x20, this->m_lastTilePx.m_y);
            }
        }
    }

    {
        i32 flags = this->m_arrivalFlags | BRICKZ_CELL_OCCUPIED;
        CMapMgr* grid = g_gameReg->GetTileGrid();
        i32 nyt = newPos.m_y >> TILE_SHIFT_PX;
        i32 nxt = newPos.m_x >> TILE_SHIFT_PX;
        i32 oxt = this->m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 oyt = this->m_lastTilePx.m_y >> TILE_SHIFT_PX;
        if (!grid->CanStepBetween(oxt, oyt, nxt, nyt, flags, this->m_passableMask | 0x18000482)) {
            return 1;
        }

        if (this->m_arrivalPending == false) {
            m_triggerMgr->ApplySwitch(this, this->m_lastTilePx.m_x, this->m_lastTilePx.m_y);
        }
        CGruntzMapMgr* oldGrid = g_gameReg->GetTileGrid();
        i32 ox = this->m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 oy = this->m_lastTilePx.m_y >> TILE_SHIFT_PX;
        oldGrid->ReleaseCellOccupancy(ox, oy);

        CGruntzMapMgr* newGrid = g_gameReg->GetTileGrid();
        newGrid->AcquireCellOccupancy(nxt, nyt, this->m_playerIndex, this->m_unitIndex);

        if (!CoordsEmpty()) {
            Coord tile;
            m_coordList.AddHead(g_coordPool.PopCopy(*tile.Set(
                this->m_lastTilePx.m_x >> TILE_SHIFT_PX,
                this->m_lastTilePx.m_y >> TILE_SHIFT_PX
            )));
        }

        this->m_lastTilePx = newPos;
        SET_ANIMATION_ACT("O");
        double ddx = static_cast<double>(this->m_lastTilePx.m_x);
        ddx -= this->m_object->m_screenX;
        double ddy = static_cast<double>(this->m_lastTilePx.m_y);
        ddy -= this->m_object->m_screenY;
        double dist = sqrt(SQR(ddx) + SQR(ddy));
        m_moveSpeed =
            dist / static_cast<double>(g_buteMgr.GetDword("Grunt", "KnockBackTimePerTile", 200));
        m_movePosX = static_cast<double>((this->m_object->m_screenX));
        m_movePosY = static_cast<double>((this->m_object->m_screenY));

        if (!CoordsEmpty()) {
            this->RecycleCoords();
        }
        this->m_arrivalPending = false;
    }

    return 1;
}

// @early-stop
RVA(0x0005b050, 0x40b)
i32 CGrunt::AttackGrunt(i32 targetPlayerIndex, i32 targetUnitIndex, i32 targetPxX, i32 targetPxY) {
    if (targetPlayerIndex == m_playerIndex && g_traitorMode == false) {
        return 0;
    }
    PickupType toolType = m_activePickupType;
    if (toolType == PICKUP_WARPSTONE || toolType == PICKUP_WAND) {
        return 0;
    }
    {
        CGruntzMapMgr* grid = g_gameReg->GetTileGrid();
        i32 tileX = m_lastTilePx.m_x >> TILE_SHIFT_PX;
        i32 tileY = m_lastTilePx.m_y >> TILE_SHIFT_PX;
        i32 cellFlags = grid->CellFlagsAt(tileX, tileY);
        if (cellFlags & IDX(CELL_FLAG_ARROW)) {
            return 0;
        }
    }

    CreateHealthSprite();
    ArmCombatTimeout();
    m_neighborScanEnabled = true;

    CGrunt* target = m_triggerMgr->UnitAt(targetPlayerIndex, targetUnitIndex);
    if (target == NULL || target->IsEntranceCommitted() == false || m_entranceCommitted == false) {
        return 0;
    }

    bool matchesAct;
    matchesAct = IsAnimationAct("F");
    if (matchesAct) {
        return 0;
    }

    i32 bombTool = 0;
    PickupType equippedToolType = GetEquippedToolType();
    if (equippedToolType == PICKUP_BOMB) {
        bombTool = IDX(equippedToolType);
    }
    if (bombTool != 0) {
        StartToolUseAnimation(targetPxX >> TILE_SHIFT_PX, targetPxY >> TILE_SHIFT_PX);
        return 1;
    }

    matchesAct = IsAnimationAct("I");
    if (matchesAct) {
        CancelToolAnimationEffects();
    } else {
        matchesAct = IsAnimationAct("N");
        if (matchesAct) {
            SettleTubeMove();
        }
    }

    if (m_arrivalPending != false) {
        m_triggerMgr->WireTileSwitchLogic(this, m_object->m_screenX, m_object->m_screenY);
        m_arrivalPending = false;
    }
    m_inCombat = true;
    target->CreateHealthSprite();
    target->ArmCombatTimeout();
    HandleCombatContact(targetPxX, targetPxY, true, targetPlayerIndex, targetUnitIndex);
    i32 stamina = m_stamina;
    SetAttackTargetIdentity(targetPlayerIndex, targetUnitIndex);
    m_attackTargetPx.Set(targetPxX, targetPxY);
    if (stamina < STAMINA_FULL || m_busy != false) {
        m_attackQueued = true;
        return 1;
    }
    m_attackQueued = false;
    target->HandleCombatContact(
        m_object->m_screenX,
        m_object->m_screenY,
        false,
        m_playerIndex,
        m_unitIndex
    );
    StartTargetedAttackAnimation(targetPlayerIndex, targetUnitIndex);
    return 1;
}

RVA(0x0005b570, 0x12b)
i32 CGrunt::BeginAttack(i32 targetPxX, i32 targetPxY) {
    if (m_entranceCommitted != false) {

        if (!IsAnimationAct("F")) {
            if (m_stamina >= STAMINA_FULL) {

                FaceTowardPixel(targetPxX, targetPxY);
                m_inCombat = true;
                m_attackWindupActive = true;
                CreateHealthSprite();

                ArmCombatTimeout();
                m_neighborScanEnabled = true;
                m_attackTargetPx.Set(targetPxX, targetPxY);
                StartRangedAttackAnimation();
                return 1;
            }
        }
    }
    return 0;
}

RVA(0x0005b6f0, 0xb5)
CGrunt* CGrunt::TryAttackRememberedTarget(i32 requireTargetAtTile) {
    if (m_attackTarget.m_playerIndex == -1) {
        return NULL;
    }
    if (m_attackTarget.m_unitIndex == -1) {
        return NULL;
    }

    CGrunt* target = m_triggerMgr->UnitAt(m_attackTarget.m_playerIndex, m_attackTarget.m_unitIndex);
    if (target != NULL && target->IsEntranceCommitted() != false) {
        if (requireTargetAtTile != 0) {
            if (!IsGruntAtSavedScreenPos(target)) {
                return NULL;
            }
        }
        if (IsWithinReach(
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            )) {
            AttackGrunt(
                m_attackTarget.m_playerIndex,
                m_attackTarget.m_unitIndex,
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            );
            return target;
        }
    }

    m_attackQueued = false;
    return NULL;
}

RVA(0x0005b7e0, 0x23)
CObject* SoundCueRegistry::Lookup(const char* key) {
    CObject* value = NULL;
    MapLookup(m_cues, key, value);
    return value;
}
