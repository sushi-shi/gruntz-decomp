#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GameObjectLogicTypes.h>

#include <Gruntz/ActionArea.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Gruntz/CursorSnapSprite.h>
#include <Gruntz/Demo.h>
#include <Gruntz/EffectLogic.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIndicatorLogic.h>
#include <Gruntz/GruntVoice.h>
#include <Gruntz/HazardLogic.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/ObjectDropper.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/StaticHazard.h>
#include <Gruntz/StatusBarSprite.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/ToobSpikez.h>
#include <Gruntz/VisualAndMarkerLogic.h>
#include <Gruntz/VoiceTrigger.h>
#include <Wap/Wap.h>
#include <Wwd/LogicMgr.h>

RVA(0x0000a3b0, 0x6e2)
void AddLogics(CWap* ctx) {
    ctx->GetLogicMgr()->AddLogic(AniCycle, "AniCycle", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CAniCycle::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(DoNothingNormal, "DoNothingNormal", 0);
    ctx->GetLogicMgr()
        ->AddLogic(DoNothing, "DoNothing", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()
        ->AddLogic(SimpleAnimation, "SimpleAnimation", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CSimpleAnimation::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(MenuSparkle, "MenuSparkle", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CMenuSparkle::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(FrontCandy, "FrontCandy", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()
        ->AddLogic(BehindCandy, "BehindCandy", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()
        ->AddLogic(FrontCandyAni, "FrontCandyAni", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CFrontCandyAni::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(BehindCandyAni, "BehindCandyAni", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CBehindCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(EyeCandy, "EyeCandy", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()
        ->AddLogic(EyeCandyAni, "EyeCandyAni", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CEyeCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Grunt, "Grunt", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGrunt::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(GlobalAmbientSound, "GlobalAmbientSound", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()
        ->AddLogic(AmbientSound, "AmbientSound", IDX(LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION));
    ctx->GetLogicMgr()->AddLogic(AmbientPosSound, "AmbientPosSound", 0);
    ctx->GetLogicMgr()->AddLogic(SpotAmbientSound, "SpotAmbientSound", 0);
    ctx->GetLogicMgr()->AddLogic(ActionArea, "ActionArea", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CActionArea::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(StatusBarSprite, "StatusBarSprite", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CStatusBarSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Particlez, "Particlez", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CParticlez::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Explosion, "Explosion", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CExplosion::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        GruntSelectedSprite,
        "GruntSelectedSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntSelectedSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        GruntHealthSprite,
        "GruntHealthSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        GruntStaminaSprite,
        "GruntStaminaSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(GruntToySprite, "GruntToySprite", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CGruntToySprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        GruntToyTimeSprite,
        "GruntToyTimeSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        GruntWingzTimeSprite,
        "GruntWingzTimeSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        GruntPowerupSprite,
        "GruntPowerupSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntPowerupSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(ToyPeek, "ToyPeek", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CToyPeek::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(TileTriggerSwitch, "TileTriggerSwitch", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTriggerSwitch::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(TileTrigger, "TileTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(TileSecretTrigger, "TileSecretTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Brickz, "Brickz", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CBrickz::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        TileTriggerTransition,
        "TileTriggerTransition",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CTileTriggerTransition::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(GruntStartingPoint, "GruntStartingPoint", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGruntStartingPoint::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(GruntCreationPoint, "GruntCreationPoint", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGruntCreationPoint::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(FortressFlag, "FortressFlag", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CFortressFlag::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(ExitTrigger, "ExitTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CExitTrigger::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(GiantRock, "GiantRock", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(CoveredPowerup, "CoveredPowerup", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(InGameIcon, "InGameIcon", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CInGameIcon::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(InGameText, "InGameText", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CInGameText::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Wormhole, "Wormhole", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CWormhole::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(GruntPuddle, "GruntPuddle", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGruntPuddle::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(RollingBall, "RollingBall", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CRollingBall::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(ObjectDropper, "ObjectDropper", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CObjectDropper::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(DroppedObject, "DroppedObject", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CDroppedObject::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(DroppedObjectShadow, "DroppedObjectShadow", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CDroppedObjectShadow::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(CheckpointTrigger, "CheckpointTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CCheckpointTrigger::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Teleporter, "Teleporter", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTeleporter::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(
        SecretTeleporterTrigger,
        "SecretTeleporterTrigger",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CSecretTeleporterTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(SecretLevelTrigger, "SecretLevelTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CSecretLevelTrigger::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Projectile, "Projectile", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CProjectile::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(Boomerang, "Boomerang", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CProjectile::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(StaticHazard, "StaticHazard", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CStaticHazard::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(ToobSpikez, "ToobSpikez", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CToobSpikez::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(TimeBomb, "TimeBomb", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTimeBomb::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(SpotLight, "SpotLight", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CSpotLight::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(KitchenSlime, "KitchenSlime", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CKitchenSlime::BuildStateMap();
    ctx->GetLogicMgr()
        ->AddLogic(SingleAnimation, "SingleAnimation", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CSingleAnimation::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(WayPoint, "WayPoint", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()->AddLogic(Warlord, "Warlord", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CWarlord::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(PathHazard, "PathHazard", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(RainCloud, "RainCloud", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(UFO, "UFO", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(GruntVoice, "GruntVoice", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGruntVoice::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(WarpStonePad, "WarpStonePad", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CWarpStonePad::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(GuardPoint, "GuardPoint", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()->AddLogic(VoiceTrigger, "VoiceTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CVoiceTrigger::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(LevelTime, "LevelTime", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()->AddLogic(
        CursorSnapSprite,
        "CursorSnapSprite",
        IDX(LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION)
    );
    CCursorSnapSprite::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(LightFx, "LightFx", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CLightFx::BuildStateMap();
    ctx->GetLogicMgr()->AddLogic(DemoMover, "DemoMover", 0);
    ctx->GetLogicMgr()->AddLogic(DemoSign, "DemoSign", 0);
}
