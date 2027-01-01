#ifndef GRUNTZ_GRUNTZ_GAMEOBJECTLOGICTYPES_H
#define GRUNTZ_GRUNTZ_GAMEOBJECTLOGICTYPES_H

#include <Ints.h>

class CWap;
class CDynamic;

void RegisterGameObjectLogicTypes(CWap* ctx);

i32 DispatchAniCycleLogic(CDynamic* obj);
i32 DispatchDoNothingNormalLogic(CDynamic* obj);
i32 DispatchDoNothingLogic(CDynamic* obj);
i32 DispatchSimpleAnimationLogic(CDynamic* obj);
i32 DispatchMenuSparkleLogic(CDynamic* obj);
i32 DispatchFrontCandyLogic(CDynamic* obj);
i32 DispatchBehindCandyLogic(CDynamic* obj);
i32 DispatchFrontCandyAniLogic(CDynamic* obj);
i32 DispatchBehindCandyAniLogic(CDynamic* obj);
i32 DispatchEyeCandyLogic(CDynamic* obj);
i32 DispatchEyeCandyAniLogic(CDynamic* obj);
i32 DispatchGruntLogic(CDynamic* obj);
i32 DispatchGlobalAmbientSoundLogic(CDynamic* obj);
i32 DispatchAmbientSoundLogic(CDynamic* obj);
i32 DispatchAmbientPosSoundLogic(CDynamic* obj);
i32 DispatchSpotAmbientSoundLogic(CDynamic* obj);
i32 DispatchActionAreaLogic(CDynamic* obj);
i32 DispatchStatusBarSpriteLogic(CDynamic* obj);
i32 DispatchParticlezLogic(CDynamic* obj);
i32 DispatchExplosionLogic(CDynamic* obj);
i32 DispatchGruntSelectedSpriteLogic(CDynamic* obj);
i32 DispatchGruntHealthSpriteLogic(CDynamic* obj);
i32 DispatchGruntStaminaSpriteLogic(CDynamic* obj);
i32 DispatchGruntToySpriteLogic(CDynamic* obj);
i32 DispatchGruntToyTimeSpriteLogic(CDynamic* obj);
i32 DispatchGruntWingzTimeSpriteLogic(CDynamic* obj);
i32 DispatchGruntPowerupSpriteLogic(CDynamic* obj);
i32 DispatchToyPeekLogic(CDynamic* obj);
i32 DispatchTileTriggerSwitchLogic(CDynamic* obj);
i32 DispatchTileTriggerLogic(CDynamic* obj);
i32 DispatchTileSecretTriggerLogic(CDynamic* obj);
i32 DispatchBrickzLogic(CDynamic* obj);
i32 DispatchTileTriggerTransitionLogic(CDynamic* obj);
i32 DispatchGruntStartingPointLogic(CDynamic* obj);
i32 DispatchGruntCreationPointLogic(CDynamic* obj);
i32 DispatchFortressFlagLogic(CDynamic* obj);
i32 DispatchExitTriggerLogic(CDynamic* obj);
i32 DispatchGiantRockLogic(CDynamic* obj);
i32 DispatchCoveredPowerupLogic(CDynamic* obj);
i32 DispatchInGameIconLogic(CDynamic* obj);
i32 DispatchInGameTextLogic(CDynamic* obj);
i32 DispatchWormholeLogic(CDynamic* obj);
i32 DispatchGruntPuddleLogic(CDynamic* obj);
i32 DispatchRollingBallLogic(CDynamic* obj);
i32 DispatchObjectDropperLogic(CDynamic* obj);
i32 DispatchDroppedObjectLogic(CDynamic* obj);
i32 DispatchDroppedObjectShadowLogic(CDynamic* obj);
i32 DispatchCheckpointTriggerLogic(CDynamic* obj);
i32 DispatchTeleporterLogic(CDynamic* obj);
i32 DispatchSecretTeleporterTriggerLogic(CDynamic* obj);
i32 DispatchSecretLevelTriggerLogic(CDynamic* obj);
i32 DispatchProjectileLogic(CDynamic* obj);
i32 DispatchBoomerangLogic(CDynamic* obj);
i32 DispatchToobSpikezLogic(CDynamic* obj);
i32 DispatchTimeBombLogic(CDynamic* obj);
i32 DispatchSpotLightLogic(CDynamic* obj);
i32 DispatchKitchenSlimeLogic(CDynamic* obj);
i32 DispatchSingleAnimationLogic(CDynamic* obj);
i32 DispatchWayPointLogic(CDynamic* obj);
i32 DispatchWarlordLogic(CDynamic* obj);
i32 DispatchPathHazardLogic(CDynamic* obj);
i32 DispatchRainCloudLogic(CDynamic* obj);
i32 DispatchUFOLogic(CDynamic* obj);
i32 DispatchGruntVoiceLogic(CDynamic* obj);
i32 DispatchWarpStonePadLogic(CDynamic* obj);
i32 DispatchGuardPointLogic(CDynamic* obj);
i32 DispatchVoiceTriggerLogic(CDynamic* obj);
i32 DispatchLevelTimeLogic(CDynamic* obj);
i32 DispatchCursorSnapSpriteLogic(CDynamic* obj);
i32 DispatchLightFxLogic(CDynamic* obj);
i32 DispatchDemoMoverLogic(CDynamic* obj);
i32 DispatchDemoSignLogic(CDynamic* obj);

i32 DispatchLogicHit(CDynamic* obj);
i32 DispatchLogicAttack(CDynamic* obj);
i32 DispatchLogicBump(CDynamic* obj);

#endif // GRUNTZ_GRUNTZ_GAMEOBJECTLOGICTYPES_H
