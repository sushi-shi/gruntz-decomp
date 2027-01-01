#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GameObjectLogicTypes.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/LogicMgr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/ObjTypeRegistrars.h>
#include <Gruntz/StaticHazard.h>

RVA(0x0000a3b0, 0x6e2)
void RegisterGameObjectLogicTypes(CWap* ctx) {
    ctx->GetLogicRegistry()->RegisterLogicType(AniCycle, "AniCycle", 2);
    CAniCycle::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(DoNothingNormal, "DoNothingNormal", 0);
    ctx->GetLogicRegistry()->RegisterLogicType(DoNothing, "DoNothing", 2);
    ctx->GetLogicRegistry()->RegisterLogicType(SimpleAnimation, "SimpleAnimation", 2);
    CSimpleAnimation::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(MenuSparkle, "MenuSparkle", 2);
    CMenuSparkle::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(FrontCandy, "FrontCandy", 2);
    ctx->GetLogicRegistry()->RegisterLogicType(BehindCandy, "BehindCandy", 2);
    ctx->GetLogicRegistry()->RegisterLogicType(FrontCandyAni, "FrontCandyAni", 2);
    CFrontCandyAni::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(BehindCandyAni, "BehindCandyAni", 2);
    CBehindCandyAni::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(EyeCandy, "EyeCandy", 2);
    ctx->GetLogicRegistry()->RegisterLogicType(EyeCandyAni, "EyeCandyAni", 2);
    CEyeCandyAni::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Grunt, "Grunt", 4);
    CGrunt::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GlobalAmbientSound, "GlobalAmbientSound", 4);
    ctx->GetLogicRegistry()->RegisterLogicType(AmbientSound, "AmbientSound", 1);
    ctx->GetLogicRegistry()->RegisterLogicType(AmbientPosSound, "AmbientPosSound", 0);
    ctx->GetLogicRegistry()->RegisterLogicType(SpotAmbientSound, "SpotAmbientSound", 0);
    ctx->GetLogicRegistry()->RegisterLogicType(ActionArea, "ActionArea", 4);
    CActionArea::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(StatusBarSprite, "StatusBarSprite", 2);
    CStatusBarSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Particlez, "Particlez", 4);
    CParticlez::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Explosion, "Explosion", 4);
    CExplosion::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntSelectedSprite, "GruntSelectedSprite", 2);
    CGruntSelectedSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntHealthSprite, "GruntHealthSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntStaminaSprite, "GruntStaminaSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntToySprite, "GruntToySprite", 2);
    CGruntToySprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntToyTimeSprite, "GruntToyTimeSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntWingzTimeSprite, "GruntWingzTimeSprite", 2);
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntPowerupSprite, "GruntPowerupSprite", 2);
    CGruntPowerupSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(ToyPeek, "ToyPeek", 4);
    CToyPeek::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(TileTriggerSwitch, "TileTriggerSwitch", 4);
    CTileTriggerSwitch::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(TileTrigger, "TileTrigger", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(TileSecretTrigger, "TileSecretTrigger", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Brickz, "Brickz", 4);
    CBrickz::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(TileTriggerTransition, "TileTriggerTransition", 4);
    CTileTriggerTransition::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntStartingPoint, "GruntStartingPoint", 4);
    CGruntStartingPoint::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntCreationPoint, "GruntCreationPoint", 4);
    CGruntCreationPoint::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(FortressFlag, "FortressFlag", 4);
    CFortressFlag::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(ExitTrigger, "ExitTrigger", 4);
    CExitTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GiantRock, "GiantRock", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(CoveredPowerup, "CoveredPowerup", 4);
    CTileTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(InGameIcon, "InGameIcon", 4);
    CInGameIcon::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(InGameText, "InGameText", 4);
    CInGameText::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Wormhole, "Wormhole", 4);
    CWormhole::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntPuddle, "GruntPuddle", 4);
    CGruntPuddle::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(RollingBall, "RollingBall", 4);
    CRollingBall::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(ObjectDropper, "ObjectDropper", 4);
    CObjectDropper::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(DroppedObject, "DroppedObject", 4);
    CDroppedObject::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(DroppedObjectShadow, "DroppedObjectShadow", 4);
    CDroppedObjectShadow::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(CheckpointTrigger, "CheckpointTrigger", 4);
    CCheckpointTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Teleporter, "Teleporter", 4);
    CTeleporter::BuildStateMap();
    ctx->GetLogicRegistry()
        ->RegisterLogicType(SecretTeleporterTrigger, "SecretTeleporterTrigger", 4);
    CSecretTeleporterTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(SecretLevelTrigger, "SecretLevelTrigger", 4);
    CSecretLevelTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Projectile, "Projectile", 4);
    CProjectile::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(Boomerang, "Boomerang", 4);
    CProjectile::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(StaticHazard, "StaticHazard", 4);
    CStaticHazard::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(ToobSpikez, "ToobSpikez", 4);
    CToobSpikez::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(TimeBomb, "TimeBomb", 4);
    CTimeBomb::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(SpotLight, "SpotLight", 4);
    CSpotLight::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(KitchenSlime, "KitchenSlime", 4);
    CKitchenSlime::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(SingleAnimation, "SingleAnimation", 4);
    CSingleAnimation::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(WayPoint, "WayPoint", 4);
    ctx->GetLogicRegistry()->RegisterLogicType(Warlord, "Warlord", 4);
    CWarlord::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(PathHazard, "PathHazard", 4);
    CPathHazard::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(RainCloud, "RainCloud", 4);
    CPathHazard::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(UFO, "UFO", 4);
    CPathHazard::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GruntVoice, "GruntVoice", 4);
    CGruntVoice::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(WarpStonePad, "WarpStonePad", 4);
    CWarpStonePad::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(GuardPoint, "GuardPoint", 4);
    ctx->GetLogicRegistry()->RegisterLogicType(VoiceTrigger, "VoiceTrigger", 4);
    CVoiceTrigger::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(LevelTime, "LevelTime", 4);
    ctx->GetLogicRegistry()->RegisterLogicType(CursorSnapSprite, "CursorSnapSprite", 1);
    CCursorSnapSprite::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(LightFx, "LightFx", 4);
    CLightFx::BuildStateMap();
    ctx->GetLogicRegistry()->RegisterLogicType(DemoMover, "DemoMover", 0);
    ctx->GetLogicRegistry()->RegisterLogicType(DemoSign, "DemoSign", 0);
}
