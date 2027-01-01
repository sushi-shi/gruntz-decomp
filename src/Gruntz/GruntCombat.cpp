#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/ArrivalFlagsPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntEntranceArrival.h>
#include <Gruntz/GruntEntranceMove.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntRouteInline.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapTraversalInline.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/MovingLogicSerial.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WorldMgr.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap/Dynamic.h>
#include <Wap/Wap.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Ani.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/RenderStateInline.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

RVA_DYNINIT(0x00058f60, 0x5, N)
RVA_DYNINIT(0x00058f80, 0x1a, N)
RVA_DYNINIT(0x00058fb0, 0x5, NE)
RVA_DYNINIT(0x00058fd0, 0x1a, NE)
RVA_DYNINIT(0x00059000, 0x5, E)
RVA_DYNINIT(0x00059020, 0x1f, E)
RVA_DYNINIT(0x00059050, 0x5, SE)
RVA_DYNINIT(0x00059070, 0x1a, SE)
RVA_DYNINIT(0x000590a0, 0x5, S)
RVA_DYNINIT(0x000590c0, 0x1f, S)
RVA_DYNINIT(0x000590f0, 0x5, SW)
RVA_DYNINIT(0x00059110, 0x1f, SW)
RVA_DYNINIT(0x00059140, 0x5, W)
RVA_DYNINIT(0x00059160, 0x1f, W)
RVA_DYNINIT(0x00059190, 0x5, NW)
RVA_DYNINIT(0x000591b0, 0x17, NW)
RVA_DYNINIT(0x000591e0, 0x5, None)
RVA_DYNINIT(0x00059200, 0x1a, None)

// Percent of health lost: [defender's tool][attacker's tool].
DATA(0x001e9788)
static const u8 s_toolDamage[IDX(PICKUP_EQUIPPABLE_END)][IDX(PICKUP_EQUIPPABLE_END)] = {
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

// @early-stop
// Retail keeps the unit index of the lookup in esi; every later difference is
// the scratch registers turned by that one choice.
RVA(0x00059230, 0x450)
b32 CGrunt::HandleCombatContact(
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
            case AI_DUMBCHASER:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_SMARTCHASER:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                break;
            case AI_HITANDRUNNER:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_DEFENDER:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_POSTGUARD:
                m_arrivalCell.Set(otherPlayerIndex, otherUnitIndex);
                m_aiState = AISTATE_ATTACK;
                break;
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
            Coord targetId = ArrivalCell();
            CGrunt* target = m_triggerMgr->UnitAt(targetId.m_x, targetId.m_y);
            if (target != NULL) {
                CDynamic* sprite = target->GetSpriteObject();
                i32 screenX = sprite->m_screenX;
                i32 screenY = sprite->m_screenY;
                i32 targetPxX = (screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 targetPxY = (screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 useResult;
                if (arrivalAction == ARRIVAL_ACTION_USE_TOY) {
                    if (IsPtInToyAA(targetPxX, targetPxY) != 0) {
                        FinishActiveAction();
                    }
                    useResult = m_triggerMgr->UseToy(m_playerIndex, m_unitIndex, screenX, screenY);
                } else {
                    if (IsPtInToolAA(targetPxX, targetPxY) != 0) {
                        FinishActiveAction();
                    }
                    useResult = m_triggerMgr->UseTool(m_playerIndex, m_unitIndex, screenX, screenY);
                }
                if (useResult == 0 || useResult == 1) {
                    if (useResult == 1) {
                        StopGrunt(true, true);
                    }
                }
            }
        }
    } else {
        TurnToFace(otherPxX, otherPxY);

        if (IsNotAnimationAct("H") && IsNotAnimationAct("F") && IsNotAnimationAct("O")) {
            SetAttackIdle();
        }
    }
    return true;
}

// @early-stop
// Every call and every referent stands in retail's order; registers and the
// stack slots of the last third differ.
RVA(0x000597a0, 0x13c0)
b32 CGrunt::ApplyCombatHitEffects(
    PickupType attackKind,
    i32 struckPose,
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 srcPxX,
    i32 srcPxY,
    b32 fromProjectile,
    PickupType attackerPowerupType
) {
    if (m_powerupType == GRUNT_INVULNERABLE && m_activePickupType != PICKUP_BOMB) {
        return true;
    }

    if (attackerPowerupType == GRUNT_CONVERSION) {
        CGrunt* enemy = m_triggerMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
        if (enemy != NULL
            && m_triggerMgr->ConvertGrunt(
                   m_playerIndex,
                   m_unitIndex,
                   srcPlayerIndex,
                   IDX(enemy->GetColorIndex())
               ) != 0) {
            i32 health = enemy->GetHealth() + 25;
            enemy->SetHealth(min(health, HEALTH_FULL));

            m_ownerLogicRecord->GetWorld()->SoundRegistry()->PlaySound("GAME_CONVERSIONHIT");
            return false;
        }
    }

    i32 damage = AT(AT(s_toolDamage, m_activePickupType), attackKind);
    if (g_gameReg->IsEasyMode() && m_playerIndex == g_curPlayer) {
        i32 halfDamage = damage / 2;
        damage = halfDamage + halfDamage % 5;
    }

    if (attackerPowerupType == GRUNT_DEATHTOUCH) {
        damage = HEALTH_FULL;
    } else if (m_powerupType == GRUNT_REACTIVEARMOR) {
        damage = static_cast<i32>(static_cast<float>(damage) * DATA_COMPGEN(0x001e999c, 0.25f));
        if (fromProjectile == false) {
            CGrunt* enemy = m_triggerMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
            if (enemy != NULL && enemy->IsEntranceCommitted() != false) {
                i32 enemyHealth = enemy->GetHealth() - damage * 3;
                enemyHealth = max(0, enemyHealth);
                enemy->SetHealth(enemyHealth);
                if (enemyHealth <= 0) {
                    m_triggerMgr->RemoveGrunt(srcPlayerIndex, srcUnitIndex, DEATH_NORMAL, -1);
                }
            }
        }
    }

    i32 health = m_health - damage;
    health = max(0, health);
    m_health = health;
    if (m_activePickupType == PICKUP_BOMB) {
        m_triggerMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, srcPlayerIndex);
        return false;
    }
    if (health <= 0) {
        m_entranceCommitted = false;
        m_killerPlayerIndex = srcPlayerIndex;
    }

    i32 screenX = m_object->m_screenX;
    i32 screenY = m_object->m_screenY;
    if (::PtInRect(g_gameReg->GetViewBounds(), screenX, screenY)) {
        CSound* cue;
        if (attackerPowerupType == GRUNT_DEATHTOUCH) {
            cue = g_gameReg->World()->SoundRegistry()->GetSound("GAME_DEATHTOUCHHIT");
        } else if (attackKind == PICKUP_NERFGUN || attackKind == PICKUP_GLOVEZ
                   || attackKind == PICKUP_WINGZ) {
            if (m_activePickupType == PICKUP_GRAVITYBOOTZ) {
                cue =
                    g_gameReg->World()->SoundRegistry()->GetSound("GRUNTZ_NORMALGRUNT_BLOCKBODY2");
            } else {
                cue = g_gameReg->World()->SoundRegistry()->GetSound("GRUNTZ_NORMALGRUNT_IMPACTMM2");
            }
        } else if (m_activePickupType == PICKUP_GUNHAT) {
            if (attackKind == PICKUP_GAUNTLETZ || attackKind == PICKUP_SHOVEL
                || attackKind == PICKUP_SPRING || attackKind == PICKUP_CLUB) {
                cue = g_gameReg->World()->SoundRegistry()->GetSound("GRUNTZ_NORMALGRUNT_IMPACTMM4");
            } else {
                cue = g_gameReg->World()->SoundRegistry()->GetSound("GRUNTZ_NORMALGRUNT_IMPACTMM3");
            }
        } else if (m_activePickupType == PICKUP_SHIELD) {
            cue = g_gameReg->World()->SoundRegistry()->GetSound("GRUNTZ_NORMALGRUNT_BLOCKMETAL1");
        } else if (m_activePickupType == PICKUP_SPRING) {
            if (struckPose == IDX(GRUNT_STRUCK2)) {
                cue = g_gameReg->World()->SoundRegistry()->GetSound(
                    "GRUNTZ_SPRINGGRUNT_SPRINGGRUNTS2S1"
                );
            } else {
                cue = g_gameReg->World()->SoundRegistry()->GetSound(
                    "GRUNTZ_SPRINGGRUNT_SPRINGGRUNTS1S1"
                );
            }
        } else if (m_activePickupType == PICKUP_TOOB && m_toobWaterMode != false) {
            cue = g_gameReg->World()->SoundRegistry()->GetSound("GRUNTZ_TOOBGRUNT_TOOBZGRUNTUI1B");
        } else {
            switch (attackKind) {
                case PICKUP_NONE:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                        );
                    }
                    break;
                case PICKUP_BOOMERANG:
                    cue = g_gameReg->World()->SoundRegistry()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                    );
                    break;
                case PICKUP_BRICK:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                        );
                    }
                    break;
                case PICKUP_CLUB:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                        );
                    }
                    break;
                case PICKUP_GAUNTLETZ:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                        );
                    }
                    break;
                case PICKUP_GOOBER:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTWM1"
                        );
                    }
                    break;
                case PICKUP_GRAVITYBOOTZ:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY1"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                        );
                    }
                    break;
                case PICKUP_GUNHAT:
                    cue = g_gameReg->World()->SoundRegistry()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTWM2"
                    );
                    break;
                case PICKUP_ROCK:
                    cue = g_gameReg->World()->SoundRegistry()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTMM2"
                    );
                    break;
                case PICKUP_SHIELD:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY1"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                        );
                    }
                    break;
                case PICKUP_SHOVEL:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKMETAL1"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                        );
                    }
                    break;
                case PICKUP_SPRING:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTWM3"
                        );
                    }
                    break;
                case PICKUP_SPY:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                        );
                    }
                    break;
                case PICKUP_SWORD:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                        );
                    }
                    break;
                case PICKUP_TOOB:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                        );
                    }
                    break;
                case PICKUP_WAND:
                    if (struckPose == IDX(GRUNT_STRUCK1)) {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                        );
                    } else {
                        cue = g_gameReg->World()->SoundRegistry()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                        );
                    }
                    break;
                case PICKUP_WARPSTONE:
                    cue = g_gameReg->World()->SoundRegistry()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTWM2"
                    );
                    break;
                case PICKUP_WELDER:
                    cue = g_gameReg->World()->SoundRegistry()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTWM2"
                    );
                    break;
                default:
                    cue = g_gameReg->World()->SoundRegistry()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                    );
                    break;
            }
        }
        if (cue != NULL) {
            cue->Play(g_soundVolumePercent, 0, 0, false);
        }
    }

    if (!(attackKind == PICKUP_GLOVEZ || attackKind == PICKUP_NERFGUN
          || attackKind == PICKUP_WINGZ)) {
        if (attackKind != PICKUP_WELDER) {
            return true;
        }
        if (m_health > 0) {
            return true;
        }
        m_triggerMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_BURN, srcPlayerIndex);
        return false;
    }

    if (m_activePickupType == PICKUP_GRAVITYBOOTZ) {
        return true;
    }

    if (GetAnimationActName() == "O") {
        return true;
    }

    i32 dy = srcPxY - m_object->m_screenY;
    i32 dx = srcPxX - m_object->m_screenX;
    Coord newPos;
    if (attackKind == PICKUP_WINGZ) {
        switch (static_cast<GruntDirection>(rand() % IDX(DIR_RING_COUNT) + IDX(DIR_NORTH))) {
            case DIR_NORTHEAST:
                SETDIR(SW, m_lastTilePx.m_x + TILE_SIZE_PX, m_lastTilePx.m_y - TILE_SIZE_PX);
                break;
            case DIR_EAST:
                SETDIR(W, m_lastTilePx.m_x + TILE_SIZE_PX, m_lastTilePx.m_y);
                break;
            case DIR_SOUTHEAST:
                SETDIR(NW, m_lastTilePx.m_x + TILE_SIZE_PX, m_lastTilePx.m_y + TILE_SIZE_PX);
                break;
            case DIR_SOUTH:
                SETDIR(N, m_lastTilePx.m_x, m_lastTilePx.m_y + TILE_SIZE_PX);
                break;
            case DIR_SOUTHWEST:
                SETDIR(NE, m_lastTilePx.m_x - TILE_SIZE_PX, m_lastTilePx.m_y + TILE_SIZE_PX);
                break;
            case DIR_WEST:
                SETDIR(E, m_lastTilePx.m_x - TILE_SIZE_PX, m_lastTilePx.m_y);
                break;
            case DIR_NORTHWEST:
                SETDIR(SE, m_lastTilePx.m_x - TILE_SIZE_PX, m_lastTilePx.m_y - TILE_SIZE_PX);
                break;
            default:
                SETDIR(S, m_lastTilePx.m_x, m_lastTilePx.m_y - TILE_SIZE_PX);
                break;
        }
    } else if (dx == 0) {
        if (srcPxY > m_object->m_screenY) {
            SETDIR(S, m_lastTilePx.m_x, m_lastTilePx.m_y - TILE_SIZE_PX);
        } else if (srcPxY < m_object->m_screenY) {
            SETDIR(N, m_lastTilePx.m_x, m_lastTilePx.m_y + TILE_SIZE_PX);
        }
    } else {
        float slope = static_cast<float>(dy) / dx;
        if (slope > DATA_COMPGEN(0x001e99a0, 2.0f) || slope < DATA_COMPGEN(0x001e99a4, -2.0f)) {
            if (srcPxY > m_object->m_screenY) {
                SETDIR(S, m_lastTilePx.m_x, m_lastTilePx.m_y - TILE_SIZE_PX);
            } else {
                SETDIR(N, m_lastTilePx.m_x, m_lastTilePx.m_y + TILE_SIZE_PX);
            }
        } else if (slope > DATA_COMPGEN(0x001e99a8, 0.5) || slope < DATA_COMPGEN(0x001e99b0, -0.5)) {
            if (slope > 0.5) {
                if (srcPxX > m_object->m_screenX) {
                    SETDIR(SE, m_lastTilePx.m_x - TILE_SIZE_PX, m_lastTilePx.m_y - TILE_SIZE_PX);
                } else {
                    SETDIR(NW, m_lastTilePx.m_x + TILE_SIZE_PX, m_lastTilePx.m_y + TILE_SIZE_PX);
                }
            } else if (slope < -0.5) {
                if (srcPxX > m_object->m_screenX) {
                    SETDIR(NE, m_lastTilePx.m_x - TILE_SIZE_PX, m_lastTilePx.m_y + TILE_SIZE_PX);
                } else {
                    SETDIR(SW, m_lastTilePx.m_x + TILE_SIZE_PX, m_lastTilePx.m_y - TILE_SIZE_PX);
                }
            }
        } else {
            if (srcPxX > m_object->m_screenX) {
                SETDIR(E, m_lastTilePx.m_x - TILE_SIZE_PX, m_lastTilePx.m_y);
            } else {
                SETDIR(W, m_lastTilePx.m_x + TILE_SIZE_PX, m_lastTilePx.m_y);
            }
        }
    }

    i32 blockedMask = m_arrivalFlags | BRICKZ_CELL_OCCUPIED;
    CMapMgr* grid = g_gameReg->GetMapMgr();
    i32 newTileY = newPos.m_y >> TILE_SHIFT_PX;
    i32 newTileX = newPos.m_x >> TILE_SHIFT_PX;
    Coord tile = ScreenTile(LastTilePx());
    if (!grid->CanStepBetween(
            tile.m_x,
            tile.m_y,
            newTileX,
            newTileY,
            blockedMask,
            m_passableMask | PASSABLE_FLAGS_INVOLUNTARY
        )) {
        return true;
    }

    if (m_arrivalPending == false) {
        m_triggerMgr->ApplySwitch(this, m_lastTilePx.m_x, m_lastTilePx.m_y);
    }
    Coord oldTile = ScreenTile(LastTilePx());
    g_gameReg->GetMapMgr()->ReleaseCellOccupancy(oldTile.m_x, oldTile.m_y);
    g_gameReg->GetMapMgr()
        ->AcquireCellOccupancy(newTileX, newTileY, GetPlayerIndex(), GetUnitIndex());

    if (!CoordsEmpty()) {
        AddHeadCoord(g_coordPool.PopCopy(
            Coord(m_lastTilePx.m_x >> TILE_SHIFT_PX, m_lastTilePx.m_y >> TILE_SHIFT_PX)
        ));
    }

    m_lastTilePx = newPos;
    SET_ANIMATION_ACT("O");
    double distanceX = m_lastTilePx.m_x - m_object->m_screenX;
    double distanceY = m_lastTilePx.m_y - m_object->m_screenY;
    double distance = sqrt(distanceX * distanceX + distanceY * distanceY);
    m_moveSpeed =
        distance / static_cast<double>(g_buteMgr.GetDword("Grunt", "KnockBackTimePerTile", 200));
    m_movePosX = static_cast<double>(m_object->m_screenX);
    m_movePosY = static_cast<double>(m_object->m_screenY);

    if (!CoordsEmpty()) {
        RecycleCoords();
    }
    m_arrivalPending = false;

    return true;
}

// @early-stop
RVA(0x0005b050, 0x40b)
b32 CGrunt::AttackGrunt(i32 targetPlayerIndex, i32 targetUnitIndex, i32 targetPxX, i32 targetPxY) {
    if (targetPlayerIndex == m_playerIndex && g_traitorMode == false) {
        return false;
    }
    PickupType toolType = m_activePickupType;
    if (toolType == PICKUP_WARPSTONE || toolType == PICKUP_WAND) {
        return false;
    }
    i32 flags = g_gameReg->GetMapMgr()->CellFlagsAt(
        m_lastTilePx.m_x >> TILE_SHIFT_PX,
        m_lastTilePx.m_y >> TILE_SHIFT_PX
    );
    if (flags & IDX(CELL_FLAG_ARROW)) {
        return false;
    }

    ShowHealthSprite();
    ArmCombatTimeout();
    m_neighborScanEnabled = true;

    CGrunt* target = m_triggerMgr->UnitAt(targetPlayerIndex, targetUnitIndex);
    if (target == NULL || target->IsEntranceCommitted() == false || m_entranceCommitted == false) {
        return false;
    }

    if (IsAnimationAct("F")) {
        return false;
    }

    b32 hasBomb = false;
    if (GetEquippedToolType() == PICKUP_BOMB) {
        hasBomb = true;
    }
    if (hasBomb != false) {
        SetUsingItem(targetPxX >> TILE_SHIFT_PX, targetPxY >> TILE_SHIFT_PX);
        return true;
    }

    if (IsAnimationAct("I")) {
        CancelToolAnimationEffects();
    } else if (IsAnimationAct("N")) {
        SettleTubeMove();
    }

    if (m_arrivalPending != false) {
        Coord pos = ScreenPos(m_object);
        m_triggerMgr->WireTileSwitchLogic(this, pos.m_x, pos.m_y);
        m_arrivalPending = false;
    }
    m_inCombat = true;
    target->ShowHealthSprite();
    target->ArmCombatTimeout();
    HandleCombatContact(targetPxX, targetPxY, true, targetPlayerIndex, targetUnitIndex);
    i32 stamina = m_stamina;
    SetAttackTargetIdentity(targetPlayerIndex, targetUnitIndex);
    m_attackTargetPx = Coord(targetPxX, targetPxY);
    if (stamina < STAMINA_FULL || m_busy != false) {
        m_attackQueued = true;
        return true;
    }
    m_attackQueued = false;
    target->HandleCombatContact(
        m_object->m_screenX,
        m_object->m_screenY,
        false,
        m_playerIndex,
        m_unitIndex
    );
    SetAttack(targetPlayerIndex, targetUnitIndex);
    return true;
}

// @early-stop
// The same instructions as retail; the receiver of the last call is loaded one
// store later here.
RVA(0x0005b570, 0x12b)
b32 CGrunt::BeginAttack(i32 targetPxX, i32 targetPxY) {
    if (m_entranceCommitted != false && !IsAnimationAct("F") && m_stamina >= STAMINA_FULL) {
        TurnToFace(targetPxX, targetPxY);
        m_inCombat = true;
        m_attackWindupActive = true;
        ShowHealthSprite();

        ArmCombatTimeout();
        m_neighborScanEnabled = true;
        m_attackTargetPx.Set(targetPxX, targetPxY);
        StartRangedAttackAnimation();
        return true;
    }
    return false;
}

RVA(0x0005b6f0, 0xb5)
CGrunt* CGrunt::TryAttackRememberedTarget(b32 requireTargetAtTile) {
    if (m_attackTarget.m_x == -1 || m_attackTarget.m_y == -1) {
        return NULL;
    }

    CGrunt* target = m_triggerMgr->UnitAt(m_attackTarget.m_x, m_attackTarget.m_y);
    if (target != NULL && target->IsEntranceCommitted() != false) {
        if (requireTargetAtTile != false && !IsGruntAtSavedScreenPos(target)) {
            return NULL;
        }
        if (IsPtInToolAA(
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            )) {
            AttackGrunt(
                m_attackTarget.m_x,
                m_attackTarget.m_y,
                target->GetSpriteObject()->m_screenX,
                target->GetSpriteObject()->m_screenY
            );
            return target;
        }
    }

    m_attackQueued = false;
    return NULL;
}
