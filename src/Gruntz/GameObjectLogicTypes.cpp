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
    ctx->GetLogicMgr()
        ->RegisterLogicType(AniCycle, "AniCycle", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CAniCycle::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(DoNothingNormal, "DoNothingNormal", 0);
    ctx->GetLogicMgr()
        ->RegisterLogicType(DoNothing, "DoNothing", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()->RegisterLogicType(
        SimpleAnimation,
        "SimpleAnimation",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CSimpleAnimation::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(MenuSparkle, "MenuSparkle", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CMenuSparkle::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(FrontCandy, "FrontCandy", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()
        ->RegisterLogicType(BehindCandy, "BehindCandy", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()->RegisterLogicType(
        FrontCandyAni,
        "FrontCandyAni",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CFrontCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        BehindCandyAni,
        "BehindCandyAni",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CBehindCandyAni::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(EyeCandy, "EyeCandy", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    ctx->GetLogicMgr()
        ->RegisterLogicType(EyeCandyAni, "EyeCandyAni", IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION));
    CEyeCandyAni::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Grunt, "Grunt", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGrunt::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GlobalAmbientSound,
        "GlobalAmbientSound",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    ctx->GetLogicMgr()->RegisterLogicType(
        AmbientSound,
        "AmbientSound",
        IDX(LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION)
    );
    ctx->GetLogicMgr()->RegisterLogicType(AmbientPosSound, "AmbientPosSound", 0);
    ctx->GetLogicMgr()->RegisterLogicType(SpotAmbientSound, "SpotAmbientSound", 0);
    ctx->GetLogicMgr()
        ->RegisterLogicType(ActionArea, "ActionArea", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CActionArea::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        StatusBarSprite,
        "StatusBarSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CStatusBarSprite::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(Particlez, "Particlez", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CParticlez::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(Explosion, "Explosion", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CExplosion::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntSelectedSprite,
        "GruntSelectedSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntSelectedSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntHealthSprite,
        "GruntHealthSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntStaminaSprite,
        "GruntStaminaSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntToySprite,
        "GruntToySprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntToySprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntToyTimeSprite,
        "GruntToyTimeSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntWingzTimeSprite,
        "GruntWingzTimeSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntHealthSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntPowerupSprite,
        "GruntPowerupSprite",
        IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
    );
    CGruntPowerupSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(ToyPeek, "ToyPeek", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CToyPeek::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        TileTriggerSwitch,
        "TileTriggerSwitch",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CTileTriggerSwitch::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(TileTrigger, "TileTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        TileSecretTrigger,
        "TileSecretTrigger",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Brickz, "Brickz", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CBrickz::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        TileTriggerTransition,
        "TileTriggerTransition",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CTileTriggerTransition::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntStartingPoint,
        "GruntStartingPoint",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CGruntStartingPoint::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        GruntCreationPoint,
        "GruntCreationPoint",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CGruntCreationPoint::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(FortressFlag, "FortressFlag", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CFortressFlag::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(ExitTrigger, "ExitTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CExitTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(GiantRock, "GiantRock", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(CoveredPowerup, "CoveredPowerup", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTileTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(InGameIcon, "InGameIcon", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CInGameIcon::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(InGameText, "InGameText", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CInGameText::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(Wormhole, "Wormhole", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CWormhole::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(GruntPuddle, "GruntPuddle", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGruntPuddle::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(RollingBall, "RollingBall", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CRollingBall::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(ObjectDropper, "ObjectDropper", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CObjectDropper::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(DroppedObject, "DroppedObject", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CDroppedObject::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        DroppedObjectShadow,
        "DroppedObjectShadow",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CDroppedObjectShadow::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        CheckpointTrigger,
        "CheckpointTrigger",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CCheckpointTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(Teleporter, "Teleporter", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTeleporter::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        SecretTeleporterTrigger,
        "SecretTeleporterTrigger",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CSecretTeleporterTrigger::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(
        SecretLevelTrigger,
        "SecretLevelTrigger",
        IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
    );
    CSecretLevelTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(Projectile, "Projectile", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CProjectile::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(Boomerang, "Boomerang", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CProjectile::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(StaticHazard, "StaticHazard", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CStaticHazard::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(ToobSpikez, "ToobSpikez", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CToobSpikez::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(TimeBomb, "TimeBomb", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CTimeBomb::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(SpotLight, "SpotLight", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CSpotLight::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(KitchenSlime, "KitchenSlime", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CKitchenSlime::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(SingleAnimation, "SingleAnimation", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CSingleAnimation::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(WayPoint, "WayPoint", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()->RegisterLogicType(Warlord, "Warlord", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CWarlord::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(PathHazard, "PathHazard", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(RainCloud, "RainCloud", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(UFO, "UFO", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CPathHazard::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(GruntVoice, "GruntVoice", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CGruntVoice::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(WarpStonePad, "WarpStonePad", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CWarpStonePad::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(GuardPoint, "GuardPoint", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()
        ->RegisterLogicType(VoiceTrigger, "VoiceTrigger", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CVoiceTrigger::BuildStateMap();
    ctx->GetLogicMgr()
        ->RegisterLogicType(LevelTime, "LevelTime", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    ctx->GetLogicMgr()->RegisterLogicType(
        CursorSnapSprite,
        "CursorSnapSprite",
        IDX(LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION)
    );
    CCursorSnapSprite::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(LightFx, "LightFx", IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE));
    CLightFx::BuildStateMap();
    ctx->GetLogicMgr()->RegisterLogicType(DemoMover, "DemoMover", 0);
    ctx->GetLogicMgr()->RegisterLogicType(DemoSign, "DemoSign", 0);
}
