#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GameObjectLogicTypes.h>

#include <DDrawMgr/LogicMgr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/ObjTypeRegistrars.h>
#include <Gruntz/StaticHazard.h>
#include <Wap/Wap.h>

RVA(0x0000a3b0, 0x6e2)
void AddLogics(CWap* ctx) {
    ctx->GetLogicMgr()->RegisterLogicType(AniCycle, "AniCycle", 2);
    CAniCycle::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(DoNothingNormal, "DoNothingNormal", 0);
    ctx->GetLogicMgr()->RegisterLogicType(DoNothing, "DoNothing", 2);
    ctx->GetLogicMgr()->RegisterLogicType(SimpleAnimation, "SimpleAnimation", 2);
    CSimpleAnimation::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(MenuSparkle, "MenuSparkle", 2);
    CMenuSparkle::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(FrontCandy, "FrontCandy", 2);
    ctx->GetLogicMgr()->RegisterLogicType(BehindCandy, "BehindCandy", 2);
    ctx->GetLogicMgr()->RegisterLogicType(FrontCandyAni, "FrontCandyAni", 2);
    CFrontCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(BehindCandyAni, "BehindCandyAni", 2);
    CBehindCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(EyeCandy, "EyeCandy", 2);
    ctx->GetLogicMgr()->RegisterLogicType(EyeCandyAni, "EyeCandyAni", 2);
    CEyeCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Grunt, "Grunt", 4);
    CGrunt::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GlobalAmbientSound, "GlobalAmbientSound", 4);
    ctx->GetLogicMgr()->RegisterLogicType(AmbientSound, "AmbientSound", 1);
    ctx->GetLogicMgr()->RegisterLogicType(AmbientPosSound, "AmbientPosSound", 0);
    ctx->GetLogicMgr()->RegisterLogicType(SpotAmbientSound, "SpotAmbientSound", 0);
    ctx->GetLogicMgr()->RegisterLogicType(ActionArea, "ActionArea", 4);
    CActionArea::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(StatusBarSprite, "StatusBarSprite", 2);
    CStatusBarSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Particlez, "Particlez", 4);
    CParticlez::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Explosion, "Explosion", 4);
    CExplosion::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntSelectedSprite, "GruntSelectedSprite", 2);
    CGruntSelectedSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntHealthSprite, "GruntHealthSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntStaminaSprite, "GruntStaminaSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntToySprite, "GruntToySprite", 2);
    CGruntToySprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntToyTimeSprite, "GruntToyTimeSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntWingzTimeSprite, "GruntWingzTimeSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntPowerupSprite, "GruntPowerupSprite", 2);
    CGruntPowerupSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(ToyPeek, "ToyPeek", 4);
    CToyPeek::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(TileTriggerSwitch, "TileTriggerSwitch", 4);
    CTileTriggerSwitch::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(TileTrigger, "TileTrigger", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(TileSecretTrigger, "TileSecretTrigger", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Brickz, "Brickz", 4);
    CBrickz::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(TileTriggerTransition, "TileTriggerTransition", 4);
    CTileTriggerTransition::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntStartingPoint, "GruntStartingPoint", 4);
    CGruntStartingPoint::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntCreationPoint, "GruntCreationPoint", 4);
    CGruntCreationPoint::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(FortressFlag, "FortressFlag", 4);
    CFortressFlag::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(ExitTrigger, "ExitTrigger", 4);
    CExitTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GiantRock, "GiantRock", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(CoveredPowerup, "CoveredPowerup", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(InGameIcon, "InGameIcon", 4);
    CInGameIcon::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(InGameText, "InGameText", 4);
    CInGameText::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Wormhole, "Wormhole", 4);
    CWormhole::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntPuddle, "GruntPuddle", 4);
    CGruntPuddle::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(RollingBall, "RollingBall", 4);
    CRollingBall::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(ObjectDropper, "ObjectDropper", 4);
    CObjectDropper::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(DroppedObject, "DroppedObject", 4);
    CDroppedObject::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(DroppedObjectShadow, "DroppedObjectShadow", 4);
    CDroppedObjectShadow::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(CheckpointTrigger, "CheckpointTrigger", 4);
    CCheckpointTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Teleporter, "Teleporter", 4);
    CTeleporter::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(SecretTeleporterTrigger, "SecretTeleporterTrigger", 4);
    CSecretTeleporterTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(SecretLevelTrigger, "SecretLevelTrigger", 4);
    CSecretLevelTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Projectile, "Projectile", 4);
    CProjectile::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Boomerang, "Boomerang", 4);
    CProjectile::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(StaticHazard, "StaticHazard", 4);
    CStaticHazard::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(ToobSpikez, "ToobSpikez", 4);
    CToobSpikez::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(TimeBomb, "TimeBomb", 4);
    CTimeBomb::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(SpotLight, "SpotLight", 4);
    CSpotLight::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(KitchenSlime, "KitchenSlime", 4);
    CKitchenSlime::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(SingleAnimation, "SingleAnimation", 4);
    CSingleAnimation::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(WayPoint, "WayPoint", 4);
    ctx->GetLogicMgr()->RegisterLogicType(Warlord, "Warlord", 4);
    CWarlord::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(PathHazard, "PathHazard", 4);
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(RainCloud, "RainCloud", 4);
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(UFO, "UFO", 4);
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GruntVoice, "GruntVoice", 4);
    CGruntVoice::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(WarpStonePad, "WarpStonePad", 4);
    CWarpStonePad::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(GuardPoint, "GuardPoint", 4);
    ctx->GetLogicMgr()->RegisterLogicType(VoiceTrigger, "VoiceTrigger", 4);
    CVoiceTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(LevelTime, "LevelTime", 4);
    ctx->GetLogicMgr()->RegisterLogicType(CursorSnapSprite, "CursorSnapSprite", 1);
    CCursorSnapSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(LightFx, "LightFx", 4);
    CLightFx::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(DemoMover, "DemoMover", 0);
    ctx->GetLogicMgr()->RegisterLogicType(DemoSign, "DemoSign", 0);
}
