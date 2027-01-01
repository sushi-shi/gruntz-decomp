#ifndef GRUNTZ_GRUNTZ_GAMEOBJECTLOGICTYPES_H
#define GRUNTZ_GRUNTZ_GAMEOBJECTLOGICTYPES_H

#include <Ints.h>

class CWap;
class CDynamic;

void RegisterGameObjectLogicTypes(CWap* ctx);

i32 AniCycle(CDynamic* obj);
i32 DoNothingNormal(CDynamic* obj);
i32 DoNothing(CDynamic* obj);
i32 SimpleAnimation(CDynamic* obj);
i32 MenuSparkle(CDynamic* obj);
i32 FrontCandy(CDynamic* obj);
i32 BehindCandy(CDynamic* obj);
i32 FrontCandyAni(CDynamic* obj);
i32 BehindCandyAni(CDynamic* obj);
i32 EyeCandy(CDynamic* obj);
i32 EyeCandyAni(CDynamic* obj);
i32 Grunt(CDynamic* obj);
i32 GlobalAmbientSound(CDynamic* obj);
i32 AmbientSound(CDynamic* obj);
i32 AmbientPosSound(CDynamic* obj);
i32 SpotAmbientSound(CDynamic* obj);
i32 ActionArea(CDynamic* obj);
i32 StatusBarSprite(CDynamic* obj);
i32 Particlez(CDynamic* obj);
i32 Explosion(CDynamic* obj);
i32 GruntSelectedSprite(CDynamic* obj);
i32 GruntHealthSprite(CDynamic* obj);
i32 GruntStaminaSprite(CDynamic* obj);
i32 GruntToySprite(CDynamic* obj);
i32 GruntToyTimeSprite(CDynamic* obj);
i32 GruntWingzTimeSprite(CDynamic* obj);
i32 GruntPowerupSprite(CDynamic* obj);
i32 ToyPeek(CDynamic* obj);
i32 TileTriggerSwitch(CDynamic* obj);
i32 TileTrigger(CDynamic* obj);
i32 TileSecretTrigger(CDynamic* obj);
i32 Brickz(CDynamic* obj);
i32 TileTriggerTransition(CDynamic* obj);
i32 GruntStartingPoint(CDynamic* obj);
i32 GruntCreationPoint(CDynamic* obj);
i32 FortressFlag(CDynamic* obj);
i32 ExitTrigger(CDynamic* obj);
i32 GiantRock(CDynamic* obj);
i32 CoveredPowerup(CDynamic* obj);
i32 InGameIcon(CDynamic* obj);
i32 InGameText(CDynamic* obj);
i32 Wormhole(CDynamic* obj);
i32 GruntPuddle(CDynamic* obj);
i32 RollingBall(CDynamic* obj);
i32 ObjectDropper(CDynamic* obj);
i32 DroppedObject(CDynamic* obj);
i32 DroppedObjectShadow(CDynamic* obj);
i32 CheckpointTrigger(CDynamic* obj);
i32 Teleporter(CDynamic* obj);
i32 SecretTeleporterTrigger(CDynamic* obj);
i32 SecretLevelTrigger(CDynamic* obj);
i32 Projectile(CDynamic* obj);
i32 Boomerang(CDynamic* obj);
i32 ToobSpikez(CDynamic* obj);
i32 TimeBomb(CDynamic* obj);
i32 SpotLight(CDynamic* obj);
i32 KitchenSlime(CDynamic* obj);
i32 SingleAnimation(CDynamic* obj);
i32 WayPoint(CDynamic* obj);
i32 Warlord(CDynamic* obj);
i32 PathHazard(CDynamic* obj);
i32 RainCloud(CDynamic* obj);
i32 UFO(CDynamic* obj);
i32 GruntVoice(CDynamic* obj);
i32 WarpStonePad(CDynamic* obj);
i32 GuardPoint(CDynamic* obj);
i32 VoiceTrigger(CDynamic* obj);
i32 LevelTime(CDynamic* obj);
i32 CursorSnapSprite(CDynamic* obj);
i32 LightFx(CDynamic* obj);
i32 DemoMover(CDynamic* obj);
i32 DemoSign(CDynamic* obj);

i32 LogicHit(CDynamic* obj);
i32 DispatchLogicAttack(CDynamic* obj);
i32 LogicBump(CDynamic* obj);

#endif // GRUNTZ_GRUNTZ_GAMEOBJECTLOGICTYPES_H
