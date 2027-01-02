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
#include <Gruntz/CompConAI.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntActionInline.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Logic/UserLogic.h>
#include <Motion/MovingLogicSerial.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap/AniMgr.h>
#include <Wap/Dynamic.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Ani.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/LogicState.h>
#include <Wwd/RenderStateInline.h>
#include <Wwd/WorldMgr.h>

#include <math.h>
#include <minmax.h>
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
static const u8 s_toolDamage[IDX(PICKUP_TOOLZ_END)][IDX(PICKUP_TOOLZ_END)] = {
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
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_SMARTCHASER:
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                break;
            case AI_CHEAPCHASER:
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_DEFENDER:
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_POSTGUARD:
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_OBJECTGUARD:
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                m_aiState = AISTATE_ATTACK;
                break;
            case AI_BATTLEZ_PATH:
                m_arrivalCell.x = otherPlayerIndex;
                m_arrivalCell.y = otherUnitIndex;
                break;
            default:
                break;
        }

        i32 arrivalAction = m_arrivalAction;
        if ((arrivalAction == ARRIVAL_ACTION_USE_TOY || arrivalAction == ARRIVAL_ACTION_USE_TOOL)
            && m_actionTargetsGrunt != false) {
            CGrunt* target = m_gruntMgr->UnitAt(m_arrivalCell.x, m_arrivalCell.y);
            if (target != NULL) {
                CDynamic* sprite = target->GetSpriteObject();
                i32 screenX = sprite->m_screenX;
                i32 screenY = sprite->m_screenY;
                i32 targetPxX = (screenX & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 targetPxY = (screenY & ~TILE_MASK_PX) + TILE_HALF_PX;
                i32 useResult;
                if (arrivalAction == ARRIVAL_ACTION_USE_TOY) {
                    if (IsPtInToyAA(targetPxX, targetPxY) != false) {
                        FinishActiveAction();
                    }
                    useResult = m_gruntMgr->UseToy(m_playerIndex, m_unitIndex, screenX, screenY);
                } else {
                    if (IsPtInToolAA(targetPxX, targetPxY) != false) {
                        FinishActiveAction();
                    }
                    useResult = m_gruntMgr->UseTool(m_playerIndex, m_unitIndex, screenX, screenY);
                }
                if (useResult == UNIT_ACTION_REFUSED || useResult == UNIT_ACTION_DONE) {
                    if (useResult == UNIT_ACTION_DONE) {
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

RVA(0x000597a0, 0x13c0)
b32 CGrunt::OnStruck(
    i32 attackKind,
    i32 struckPose,
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 srcPxX,
    i32 srcPxY,
    b32 fromProjectile,
    i32 attackerPowerupType
) {
    if (m_powerupType != PICKUP_INVULNERABILITY || m_activePickupType == PICKUP_BOMB) {
        if (attackerPowerupType == IDX(PICKUP_CONVERSION)) {
            CGrunt* enemy = m_gruntMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
            if (enemy != NULL
                && m_gruntMgr->ConvertGrunt(
                       m_playerIndex,
                       m_unitIndex,
                       srcPlayerIndex,
                       IDX(enemy->GetColorIndex())
                   ) != false) {
                i32 health = enemy->GetHealth() + 25;
                enemy->SetHealth(min(health, HEALTH_FULL));

                m_ownerLogicRecord->GetWorld()->GetSoundMgr()->PlaySound("GAME_CONVERSIONHIT");
                return false;
            }
        }

        i32 damage = AT(AT(s_toolDamage, m_activePickupType), attackKind);
        if (g_pGruntzMgr->IsEasyMode() && m_playerIndex == g_curPlayer) {
            i32 halfDamage = damage / 2;
            // Retail bug: this adds the remainder to the half, so 25 becomes 14. It was meant to round
            // the half to a multiple of five.
            damage = halfDamage + halfDamage % 5;
        }

        if (attackerPowerupType == IDX(PICKUP_DEATHTOUCH)) {
            damage = HEALTH_FULL;
        } else if (m_powerupType == PICKUP_REACTIVEARMOR) {
            damage = static_cast<i32>(static_cast<float>(damage) * DATA_COMPGEN(0x001e999c, 0.25f));
            if (fromProjectile == false) {
                CGrunt* enemy = m_gruntMgr->UnitAt(srcPlayerIndex, srcUnitIndex);
                if (enemy != NULL && enemy->IsEntranceCommitted() != false) {
                    i32 enemyHealth = max(0, enemy->GetHealth() - damage * 3);
                    enemy->SetHealth(enemyHealth);
                    if (enemyHealth <= 0) {
                        m_gruntMgr->RemoveGrunt(
                            srcPlayerIndex,
                            srcUnitIndex,
                            DEATH_NORMAL,
                            IDX(PLAYER_SLOT_NONE)
                        );
                    }
                }
            }
        }

        i32 health = m_health - damage;
        health = max(0, health);
        m_health = health;
        if (m_activePickupType == PICKUP_BOMB) {
            m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_NORMAL, srcPlayerIndex);
            return false;
        }
        if (health <= 0) {
            m_entranceCommitted = false;
            m_killerPlayerIndex = srcPlayerIndex;
        }

        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), m_object->m_screenX, m_object->m_screenY)) {
            CSound* cue;
            if (attackerPowerupType == IDX(PICKUP_DEATHTOUCH)) {
                cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound("GAME_DEATHTOUCHHIT");
            } else if (attackKind == IDX(PICKUP_NERFGUN) || attackKind == IDX(PICKUP_GLOVEZ)
                       || attackKind == IDX(PICKUP_WINGZ)) {
                if (m_activePickupType == PICKUP_GRAVITYBOOTZ) {
                    cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                        "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                    );
                } else {
                    cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTMM2"
                    );
                }
            } else if (m_activePickupType == PICKUP_GUNHAT) {
                if (attackKind == IDX(PICKUP_GAUNTLETZ) || attackKind == IDX(PICKUP_SHOVEL)
                    || attackKind == IDX(PICKUP_SPRING) || attackKind == IDX(PICKUP_CLUB)) {
                    cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                    );
                } else {
                    cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                        "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                    );
                }
            } else if (m_activePickupType == PICKUP_SHIELD) {
                cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                    "GRUNTZ_NORMALGRUNT_BLOCKMETAL1"
                );
            } else if (m_activePickupType == PICKUP_SPRING) {
                if (struckPose == IDX(GRUNT_STRUCK2)) {
                    cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                        "GRUNTZ_SPRINGGRUNT_SPRINGGRUNTS2S1"
                    );
                } else {
                    cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                        "GRUNTZ_SPRINGGRUNT_SPRINGGRUNTS1S1"
                    );
                }
            } else if (m_activePickupType == PICKUP_TOOB && m_toobWaterMode != false) {
                cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                    "GRUNTZ_TOOBGRUNT_TOOBZGRUNTUI1B"
                );
            } else {
                switch (static_cast<PickupType>(attackKind)) {
                    case PICKUP_NONE:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                            );
                        }
                        break;
                    case PICKUP_BOOMERANG:
                        cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                        );
                        break;
                    case PICKUP_BRICK:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                            );
                        }
                        break;
                    case PICKUP_CLUB:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                            );
                        }
                        break;
                    case PICKUP_GAUNTLETZ:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                            );
                        }
                        break;
                    case PICKUP_GOOBER:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTWM1"
                            );
                        }
                        break;
                    case PICKUP_GRAVITYBOOTZ:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY1"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                            );
                        }
                        break;
                    case PICKUP_GUNHAT:
                        cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTWM2"
                        );
                        break;
                    case PICKUP_ROCK:
                        cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM2"
                        );
                        break;
                    case PICKUP_SHIELD:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY1"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                            );
                        }
                        break;
                    case PICKUP_SHOVEL:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKMETAL1"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM4"
                            );
                        }
                        break;
                    case PICKUP_SPRING:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTWM3"
                            );
                        }
                        break;
                    case PICKUP_SPY:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                            );
                        }
                        break;
                    case PICKUP_SWORD:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                            );
                        }
                        break;
                    case PICKUP_TOOB:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                            );
                        }
                        break;
                    case PICKUP_WAND:
                        if (struckPose == IDX(GRUNT_STRUCK1)) {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_BLOCKBODY2"
                            );
                        } else {
                            cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                                "GRUNTZ_NORMALGRUNT_IMPACTMM1"
                            );
                        }
                        break;
                    case PICKUP_WARPSTONE:
                        cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTWM2"
                        );
                        break;
                    case PICKUP_WELDER:
                        cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTWM2"
                        );
                        break;
                    default:
                        cue = g_pGruntzMgr->World()->GetSoundMgr()->GetSound(
                            "GRUNTZ_NORMALGRUNT_IMPACTMM3"
                        );
                        break;
                }
            }
            if (cue != NULL) {
                cue->Play(g_soundVolumePercent, 0, 0, false);
            }
        }

        if (attackKind == IDX(PICKUP_GLOVEZ) || attackKind == IDX(PICKUP_NERFGUN)
            || attackKind == IDX(PICKUP_WINGZ)) {
            if (m_activePickupType == PICKUP_GRAVITYBOOTZ) {
                return true;
            }

            if (GetAnimationActName() == "O") {
                return true;
            }

            i32 dy = srcPxY - m_object->m_screenY;
            i32 dx = srcPxX - m_object->m_screenX;
            CPoint newPos;
            if (attackKind == IDX(PICKUP_WINGZ)) {
                switch (
                    static_cast<GruntDirection>(rand() % IDX(DIR_RING_COUNT) + IDX(DIR_NORTH))
                ) {
                    case DIR_NORTHEAST:
                        SETDIR(SW, m_tilePx.x + TILE_SIZE_PX, m_tilePx.y - TILE_SIZE_PX);
                        break;
                    case DIR_EAST:
                        SETDIR(W, m_tilePx.x + TILE_SIZE_PX, m_tilePx.y);
                        break;
                    case DIR_SOUTHEAST:
                        SETDIR(NW, m_tilePx.x + TILE_SIZE_PX, m_tilePx.y + TILE_SIZE_PX);
                        break;
                    case DIR_SOUTH:
                        SETDIR(N, m_tilePx.x, m_tilePx.y + TILE_SIZE_PX);
                        break;
                    case DIR_SOUTHWEST:
                        SETDIR(NE, m_tilePx.x - TILE_SIZE_PX, m_tilePx.y + TILE_SIZE_PX);
                        break;
                    case DIR_WEST:
                        SETDIR(E, m_tilePx.x - TILE_SIZE_PX, m_tilePx.y);
                        break;
                    case DIR_NORTHWEST:
                        SETDIR(SE, m_tilePx.x - TILE_SIZE_PX, m_tilePx.y - TILE_SIZE_PX);
                        break;
                    default:
                        SETDIR(S, m_tilePx.x, m_tilePx.y - TILE_SIZE_PX);
                        break;
                }
            } else if (dx == 0) {
                if (srcPxY > m_object->m_screenY) {
                    SETDIR(S, m_tilePx.x, m_tilePx.y - TILE_SIZE_PX);
                } else if (srcPxY < m_object->m_screenY) {
                    SETDIR(N, m_tilePx.x, m_tilePx.y + TILE_SIZE_PX);
                }
            } else {
                float slope = static_cast<float>(dy) / dx;
                if (slope
                    > DATA_COMPGEN(0x001e99a0, 2.0f) || slope < DATA_COMPGEN(0x001e99a4, -2.0f)) {
                    if (srcPxY > m_object->m_screenY) {
                        SETDIR(S, m_tilePx.x, m_tilePx.y - TILE_SIZE_PX);
                    } else {
                        SETDIR(N, m_tilePx.x, m_tilePx.y + TILE_SIZE_PX);
                    }
                } else if (
                    slope > DATA_COMPGEN(0x001e99a8, 0.5) || slope < DATA_COMPGEN(0x001e99b0, -0.5)) {
                    if (slope > 0.5) {
                        if (srcPxX > m_object->m_screenX) {
                            SETDIR(SE, m_tilePx.x - TILE_SIZE_PX, m_tilePx.y - TILE_SIZE_PX);
                        } else {
                            SETDIR(NW, m_tilePx.x + TILE_SIZE_PX, m_tilePx.y + TILE_SIZE_PX);
                        }
                    } else if (slope < -0.5) {
                        if (srcPxX > m_object->m_screenX) {
                            SETDIR(NE, m_tilePx.x - TILE_SIZE_PX, m_tilePx.y + TILE_SIZE_PX);
                        } else {
                            SETDIR(SW, m_tilePx.x + TILE_SIZE_PX, m_tilePx.y - TILE_SIZE_PX);
                        }
                    }
                } else {
                    if (srcPxX > m_object->m_screenX) {
                        SETDIR(E, m_tilePx.x - TILE_SIZE_PX, m_tilePx.y);
                    } else {
                        SETDIR(W, m_tilePx.x + TILE_SIZE_PX, m_tilePx.y);
                    }
                }
            }

            CPoint newTile(newPos.x >> TILE_SHIFT_PX, newPos.y >> TILE_SHIFT_PX);
            // Nothing reads these flags. Retail still stores the map that this look-up asks.
            i32 cellFlags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(newTile.x, newTile.y);
            CPoint tile(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX);
            if (g_pGruntzMgr->GetMapMgr()->CanStepBetween(
                    tile.x,
                    tile.y,
                    newTile.x,
                    newTile.y,
                    m_blockedMask | IDX(CELL_FLAG_OCCUPIED),
                    m_passableMask | PASSABLE_FLAGS_INVOLUNTARY
                )) {
                if (m_betweenTiles == false) {
                    m_gruntMgr->StepOffTile(this, m_tilePx);
                }
                i32 oldY = m_tilePx.y >> TILE_SHIFT_PX;
                i32 oldX = m_tilePx.x >> TILE_SHIFT_PX;
                g_pGruntzMgr->GetMapMgr()->ReleaseCellOccupancy(oldX, oldY);
                g_pGruntzMgr->GetMapMgr()->AcquireCellOccupancy(
                    newPos.x >> TILE_SHIFT_PX,
                    newPos.y >> TILE_SHIFT_PX,
                    m_playerIndex,
                    m_unitIndex
                );

                if (!CoordsEmpty()) {
                    AddHeadCoord(g_coordPool.PopCopy(
                        CPoint(m_tilePx.x >> TILE_SHIFT_PX, m_tilePx.y >> TILE_SHIFT_PX)
                    ));
                }

                m_tilePx = newPos;
                SET_ANIMATION_ACT("O");
                double distanceX = static_cast<double>(m_tilePx.x) - m_object->m_screenX;
                double distanceY = static_cast<double>(m_tilePx.y) - m_object->m_screenY;
                double distance = sqrt(distanceX * distanceX + distanceY * distanceY);
                m_moveSpeed =
                    distance
                    / static_cast<double>(g_ButeMgr.GetDword("Grunt", "KnockBackTimePerTile", 200));
                m_movePosX = static_cast<double>(m_object->m_screenX);
                m_movePosY = static_cast<double>(m_object->m_screenY);

                if (!CoordsEmpty()) {
                    DeletePathList();
                }
                m_betweenTiles = false;
            }
        } else if (attackKind == IDX(PICKUP_WELDER)) {
            if (GetHealth() <= 0) {
                m_gruntMgr->RemoveGrunt(m_playerIndex, m_unitIndex, DEATH_BURN, srcPlayerIndex);
                return false;
            }
        }
    }

    return true;
}

RVA(0x0005b050, 0x40b)
b32 CGrunt::AttackGrunt(i32 targetPlayerIndex, i32 targetUnitIndex, i32 targetPxX, i32 targetPxY) {
    if (targetPlayerIndex == m_playerIndex && g_traitorMode == false) {
        return false;
    }
    PickupType toolType = m_activePickupType;
    if (toolType == PICKUP_WARPSTONE || toolType == PICKUP_WAND) {
        return false;
    }
    i32 flags = g_pGruntzMgr->GetMapMgr()->CellFlagsAt(
        m_tilePx.x >> TILE_SHIFT_PX,
        m_tilePx.y >> TILE_SHIFT_PX
    );
    if (flags & IDX(CELL_FLAG_ARROW)) {
        return false;
    }

    ShowHealthSprite();
    ArmCombatTimeout();
    m_neighborScanEnabled = true;

    CGrunt* target = m_gruntMgr->UnitAt(targetPlayerIndex, targetUnitIndex);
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

    if (m_betweenTiles != false) {
        CPoint pos = ScreenPos(m_object);
        m_gruntMgr->StepOnTile(this, pos);
        m_betweenTiles = false;
    }
    m_inCombat = true;
    target->ShowHealthSprite();
    target->ArmCombatTimeout();
    HandleCombatContact(targetPxX, targetPxY, true, targetPlayerIndex, targetUnitIndex);
    i32 stamina = m_stamina;
    SetAttackTargetIdentity(targetPlayerIndex, targetUnitIndex);
    SetAttackTargetPx(targetPxX, targetPxY);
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

RVA(0x0005b570, 0x12b)
b32 CGrunt::ThrowProjectile(i32 targetPxX, i32 targetPxY) {
    if (m_entranceCommitted != false && !IsAnimationAct("F") && m_stamina >= STAMINA_FULL) {
        TurnToFace(targetPxX, targetPxY);
        m_inCombat = true;
        m_attackWindupActive = true;
        ShowHealthSprite();

        ArmCombatTimeout();
        m_neighborScanEnabled = true;
        SetAttackTargetPx(targetPxX, targetPxY);
        SetProjectile();
        return true;
    }
    return false;
}

RVA(0x0005b6f0, 0xb5)
CGrunt* CGrunt::TryAttackRememberedTarget(b32 requireTargetAtTile) {
    if (m_attackTarget.x == IDX(PLAYER_SLOT_NONE) || m_attackTarget.y == TM_UNIT_NONE) {
        return NULL;
    }

    CGrunt* target = m_gruntMgr->UnitAt(m_attackTarget.x, m_attackTarget.y);
    if (target != NULL && target->IsEntranceCommitted() != false) {
        if (requireTargetAtTile != false && !target->IsAtSavedScreenPos()) {
            return NULL;
        }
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
            return target;
        }
    }

    m_attackQueued = false;
    return NULL;
}
