#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SerialObjectFactory.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Enums.h>
#include <Gruntz/ActionArea.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Io/GameSave.h>
// The class headers stand in retail's class-definition order: cl emits the inline
// members and vtables of a unit in that order (include-order-pinned.tsv).
#include <Gruntz/Grunt.h>
#include <Gruntz/AniCycle.h>
#include <Gruntz/SingleFrameMessage.h>
#include <Gruntz/DoNothing.h>
#include <Gruntz/DoNothingNormal.h>
#include <Gruntz/SimpleAnimation.h>
#include <Gruntz/FrontCandy.h>
#include <Gruntz/BehindCandy.h>
#include <Gruntz/EyeCandy.h>
#include <Gruntz/FrontCandyAni.h>
#include <Gruntz/EyeCandyAni.h>
#include <Gruntz/BehindCandyAni.h>
#include <Gruntz/MenuSparkle.h>
#include <Gruntz/WayPoint.h>
#include <Gruntz/GuardPoint.h>
#include <Gruntz/SingleAnimation.h>
#include <Gruntz/GruntStartingPoint.h>
#include <Gruntz/GruntCreationPoint.h>
#include <Gruntz/Warlord.h>
#include <Gruntz/ExitTrigger.h>
#include <Gruntz/Wormhole.h>
#include <Gruntz/SecretTeleporterTrigger.h>
#include <Gruntz/SecretLevelTrigger.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/Teleporter.h>
#include <Gruntz/FortressFlag.h>
#include <Gruntz/WarpStonePad.h>
#include <Gruntz/TileTriggerSwitch.h>
#include <Gruntz/CBrickz.h>
#include <Gruntz/CheckpointTrigger.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/TileTriggerTransition.h>
#include <Gruntz/CursorSnapSprite.h>
#include <Gruntz/LevelTime.h>
#include <Gruntz/StatusBarSprite.h>
#include <Gruntz/ToyPeek.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/InGameText.h>
#include <Gruntz/GruntSelectedSprite.h>
#include <Gruntz/GruntHealthSprite.h>
#include <Gruntz/GruntStaminaSprite.h>
#include <Gruntz/GruntToyTimeSprite.h>
#include <Gruntz/GruntWingzTimeSprite.h>
#include <Gruntz/GruntToySprite.h>
#include <Gruntz/GruntPowerupSprite.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/ObjectDropper.h>
#include <Gruntz/DroppedObject.h>
#include <Gruntz/DroppedObjectShadow.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/Boomerang.h>
#include <Gruntz/TimeBomb.h>
#include <Gruntz/StaticHazard.h>
#include <Gruntz/ToobSpikez.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/Explosion.h>
#include <Gruntz/RollingBall.h>
#include <Gruntz/SpotLight.h>
#include <Gruntz/KitchenSlime.h>
#include <Gruntz/PathHazard.h>
#include <Gruntz/RainCloud.h>
#include <Gruntz/Ufo.h>
#include <Gruntz/VoiceTrigger.h>

#include <string.h>

DATA(0x00229930)
i32 g_saveBuf[0x24];

RVA(0x0000d170, 0x74)
i32 SaveGame(CGruntzMgr* gameMgr, char* name) {
    if (gameMgr == NULL) {
        return 0;
    }
    if (name == NULL) {
        return 0;
    }
    if (strlen(name) == 0) {
        return 0;
    }
    g_serialCounter = 0;
    memset(g_saveBuf, 0, sizeof(g_saveBuf));
    g_saveBuf[0] = 1;
    CGameWorld* world = gameMgr->World();
    if (world == NULL) {
        return 0;
    }
    return world->SaveSnapshot(&GameSerializationCallback, name, "Gruntz Save Game", LOGIC_UNSET)
           != LOGIC_UNSET;
}

RVA(0x0000d210, 0x65)
i32 RestoreGameFromFile(CGruntzMgr* mgr, char* path) {
    if (mgr == NULL) {
        return 0;
    }
    if (path == NULL) {
        return 0;
    }
    if (strlen(path) == 0) {
        return 0;
    }
    g_serialCounter = 0;
    memset(g_saveBuf, 0, sizeof(g_saveBuf));
    if (mgr->World() == NULL) {
        return 0;
    }
    return mgr->World()->LoadSnapshot(&GameSerializationCallback, path, LOGIC_UNSET) != LOGIC_UNSET;
}

// @early-stop
RVA(0x0000d2a0, 0x1984)
i32 __cdecl GameSerializationCallback(
    CGameWorld* ctx,
    CFileMemBase* archive,
    SerialMode mode,
    LogicTypeId typeId,
    void* payload
) {
    if (ctx == NULL) {
        return 0;
    }
    if (archive == NULL) {
        return 0;
    }

    CUserLogic** result = static_cast<CUserLogic**>(payload);

    switch (mode) {
        case SERIAL_SNAPSHOT_BEGIN:
            archive->Write(g_saveBuf, sizeof(g_saveBuf));
            break;
        case SERIAL_RESTORE_BEGIN:
            archive->Read(g_saveBuf, sizeof(g_saveBuf));
            break;
        case SERIAL_CREATE:
            switch (typeId) {
                case LOGIC_GRUNT:
                    *result = new CGrunt();
                    break;
                case LOGIC_ROLLINGBALL:
                    *result = new CRollingBall();
                    break;
                case LOGIC_ANICYCLE:
                    *result = new CAniCycle();
                    break;
                case LOGIC_SINGLEFRAMEMESSAGE:
                    *result = new CSingleFrameMessage();
                    break;
                case LOGIC_DONOTHING:
                    *result = new CDoNothing();
                    break;
                case LOGIC_DONOTHINGNORMAL:
                    *result = new CDoNothingNormal();
                    break;
                case LOGIC_SIMPLEANIMATION:
                    *result = new CSimpleAnimation();
                    break;
                case LOGIC_FRONTCANDY:
                    *result = new CFrontCandy();
                    break;
                case LOGIC_BEHINDCANDY:
                    *result = new CBehindCandy();
                    break;
                case LOGIC_EYECANDY:
                    *result = new CEyeCandy();
                    break;
                case LOGIC_FRONTCANDYANI:
                    *result = new CFrontCandyAni();
                    break;
                case LOGIC_BEHINDCANDYANI:
                    *result = new CBehindCandyAni();
                    break;
                case LOGIC_EYECANDYANI:
                    *result = new CEyeCandyAni();
                    break;
                case LOGIC_MENUSPARKLE:
                    *result = new CMenuSparkle();
                    break;
                case LOGIC_GRUNTSTARTINGPOINT:
                    *result = new CGruntStartingPoint();
                    break;
                case LOGIC_EXITTRIGGER:
                    *result = new CExitTrigger();
                    break;
                case LOGIC_GRUNTCREATIONPOINT:
                    *result = new CGruntCreationPoint();
                    break;
                case LOGIC_WORMHOLE:
                    *result = new CWormhole();
                    break;
                case LOGIC_GRUNTPUDDLE:
                    *result = new CGruntPuddle();
                    break;
                case LOGIC_TELEPORTER:
                    *result = new CTeleporter();
                    break;
                case LOGIC_CURSORSNAPSPRITE:
                    *result = new CCursorSnapSprite();
                    break;
                case LOGIC_LEVELTIME:
                    *result = new CLevelTime();
                    break;
                case LOGIC_STATUSBARSPRITE:
                    *result = new CStatusBarSprite();
                    break;
                case LOGIC_TILETRIGGERSWITCH:
                    *result = new CTileTriggerSwitch();
                    break;
                case LOGIC_TILETRIGGER:
                    *result = new CTileTrigger(CUserLogic::INLINE_BASE);
                    break;
                case LOGIC_CHECKPOINTTRIGGER:
                    *result = new CCheckpointTrigger();
                    break;
                case LOGIC_TILESECRETTRIGGER:
                    *result = new CTileSecretTrigger();
                    break;
                case LOGIC_COVEREDPOWERUP:
                    *result = new CCoveredPowerup();
                    break;
                case LOGIC_TILETRIGGERTRANSITION:
                    *result = new CTileTriggerTransition();
                    break;
                case LOGIC_GIANTROCK:
                    *result = new CGiantRock();
                    break;
                case LOGIC_INGAMEICON:
                    *result = new CInGameIcon();
                    break;
                case LOGIC_INGAMETEXT:
                    *result = new CInGameText();
                    break;
                case LOGIC_BRICKZ:
                    *result = new CBrickz();
                    break;
                case LOGIC_GRUNTSELECTEDSPRITE:
                    *result = new CGruntSelectedSprite();
                    break;
                case LOGIC_GRUNTHEALTHSPRITE:
                    *result = new CGruntHealthSprite(CUserLogic::INLINE_BASE);
                    break;
                case LOGIC_GRUNTTOYSPRITE:
                    *result = new CGruntToySprite();
                    break;
                case LOGIC_LIGHTFX:
                    *result = new CLightFx();
                    break;
                case LOGIC_OBJECTDROPPER:
                    *result = new CObjectDropper();
                    break;
                case LOGIC_GRUNTSTAMINASPRITE:
                    *result = new CGruntStaminaSprite();
                    break;
                case LOGIC_GRUNTTOYTIMESPRITE:
                    *result = new CGruntToyTimeSprite();
                    break;
                case LOGIC_PROJECTILE:
                    *result = new CProjectile(CUserLogic::INLINE_BASE);
                    break;
                case LOGIC_BOOMERANG:
                    *result = new CBoomerang();
                    break;
                case LOGIC_DROPPEDOBJECT:
                    *result = new CDroppedObject();
                    break;
                case LOGIC_DROPPEDOBJECTSHADOW:
                    *result = new CDroppedObjectShadow();
                    break;
                case LOGIC_STATICHAZARD:
                    *result = new CStaticHazard();
                    break;
                case LOGIC_GRUNTWINGZTIMESPRITE:
                    *result = new CGruntWingzTimeSprite();
                    break;
                case LOGIC_TOOBSPIKEZ:
                    *result = new CToobSpikez();
                    break;
                case LOGIC_TIMEBOMB:
                    *result = new CTimeBomb();
                    break;
                case LOGIC_GRUNTPOWERUPSPRITE:
                    *result = new CGruntPowerupSprite();
                    break;
                case LOGIC_EXPLOSION:
                    *result = new CExplosion();
                    break;
                case LOGIC_PARTICLEZ:
                    *result = new CParticlez();
                    break;
                case LOGIC_SPOTLIGHT:
                    *result = new CSpotLight();
                    break;
                case LOGIC_SECRETTELEPORTERTRIGGER:
                    *result = new CSecretTeleporterTrigger();
                    break;
                case LOGIC_KITCHENSLIME:
                    *result = new CKitchenSlime();
                    break;
                case LOGIC_WAYPOINT:
                    *result = new CWayPoint();
                    break;
                case LOGIC_SINGLEANIMATION:
                    *result = new CSingleAnimation();
                    break;
                case LOGIC_WARLORD:
                    *result = new CWarlord();
                    break;
                case LOGIC_ACTIONAREA:
                    *result = new CActionArea();
                    break;
                case LOGIC_PATHHAZARD:
                    *result = new CPathHazard(CUserLogic::INLINE_BASE);
                    break;
                case LOGIC_RAINCLOUD:
                    *result = new CRainCloud();
                    break;
                case LOGIC_UFO:
                    *result = new CUFO();
                    break;
                case LOGIC_FORTRESSFLAG:
                    *result = new CFortressFlag();
                    break;
                case LOGIC_TOYPEEK:
                    *result = new CToyPeek();
                    break;
                case LOGIC_WARPSTONEPAD:
                    *result = new CWarpStonePad();
                    break;
                case LOGIC_GUARDPOINT:
                    *result = new CGuardPoint();
                    break;
                case LOGIC_VOICETRIGGER:
                    *result = new CVoiceTrigger();
                    break;
                case LOGIC_SECRETLEVELTRIGGER:
                    *result = new CSecretLevelTrigger();
                    break;
                default:
                    return 0;
            }
            return 1;
        case SERIAL_CREATE_BY_SERIAL_ID:
            return 0;
    }

    // byte-evidenced: the reconstructed serializer family uses an i32 payload slot.
    return g_gameReg->SerializeGameState(archive, mode, typeId, reinterpret_cast<i32>(payload))
           != 0;
}

RVA_COMPGEN(0x0000f2c0, 0x1e, ??_GCGrunt@@UAEPAXI@Z)
RVA_COMPGEN(0x0000f400, 0x1b, ??0CGruntDirectionData@@QAE@XZ)
RVA_COMPGEN(0x0000f430, 0x10, ??1CGruntDirectionData@@QAE@XZ)
RVA_COMPGEN(0x0000f4e0, 0x1e, ??_GCAniCycle@@UAEPAXI@Z)
RVA_COMPGEN(0x0000f510, 0x44, ??1CAniCycle@@UAE@XZ)
RVA_COMPGEN(0x0000f610, 0x1e, ??_GCSingleFrameMessage@@UAEPAXI@Z)
RVA_COMPGEN(0x0000f640, 0x44, ??1CSingleFrameMessage@@UAE@XZ)
RVA_COMPGEN(0x0000f740, 0x1e, ??_GCDoNothing@@UAEPAXI@Z)
RVA_COMPGEN(0x0000f770, 0x44, ??1CDoNothing@@UAE@XZ)
RVA_COMPGEN(0x0000f870, 0x1e, ??_GCDoNothingNormal@@UAEPAXI@Z)
RVA_COMPGEN(0x0000f8a0, 0x44, ??1CDoNothingNormal@@UAE@XZ)
RVA_COMPGEN(0x0000f9a0, 0x1e, ??_GCSimpleAnimation@@UAEPAXI@Z)
RVA_COMPGEN(0x0000f9d0, 0x44, ??1CSimpleAnimation@@UAE@XZ)
RVA_COMPGEN(0x0000fad0, 0x1e, ??_GCFrontCandy@@UAEPAXI@Z)
RVA_COMPGEN(0x0000fb00, 0x44, ??1CFrontCandy@@UAE@XZ)
RVA_COMPGEN(0x0000fc00, 0x1e, ??_GCBehindCandy@@UAEPAXI@Z)
RVA_COMPGEN(0x0000fc30, 0x44, ??1CBehindCandy@@UAE@XZ)
RVA_COMPGEN(0x0000fd30, 0x1e, ??_GCEyeCandy@@UAEPAXI@Z)
RVA_COMPGEN(0x0000fd60, 0x44, ??1CEyeCandy@@UAE@XZ)
RVA_COMPGEN(0x0000fe60, 0x1e, ??_GCFrontCandyAni@@UAEPAXI@Z)
RVA_COMPGEN(0x0000fe90, 0x44, ??1CFrontCandyAni@@UAE@XZ)
RVA_COMPGEN(0x0000ff90, 0x1e, ??_GCEyeCandyAni@@UAEPAXI@Z)
RVA_COMPGEN(0x0000ffc0, 0x44, ??1CEyeCandyAni@@UAE@XZ)
RVA_COMPGEN(0x000100c0, 0x1e, ??_GCBehindCandyAni@@UAEPAXI@Z)
RVA_COMPGEN(0x000100f0, 0x44, ??1CBehindCandyAni@@UAE@XZ)
RVA_COMPGEN(0x00010180, 0x1e, ??_GCMenuSparkle@@UAEPAXI@Z)
RVA_COMPGEN(0x000101b0, 0x44, ??1CMenuSparkle@@UAE@XZ)
RVA_COMPGEN(0x000102b0, 0x1e, ??_GCWayPoint@@UAEPAXI@Z)
RVA_COMPGEN(0x000102e0, 0x44, ??1CWayPoint@@UAE@XZ)
RVA_COMPGEN(0x000103e0, 0x1e, ??_GCGuardPoint@@UAEPAXI@Z)
RVA_COMPGEN(0x00010410, 0x44, ??1CGuardPoint@@UAE@XZ)
RVA_COMPGEN(0x00010510, 0x1e, ??_GCSingleAnimation@@UAEPAXI@Z)
RVA_COMPGEN(0x00010540, 0x44, ??1CSingleAnimation@@UAE@XZ)
RVA_COMPGEN(0x00010640, 0x1e, ??_GCGruntStartingPoint@@UAEPAXI@Z)
RVA_COMPGEN(0x00010670, 0x44, ??1CGruntStartingPoint@@UAE@XZ)
RVA_COMPGEN(0x00010700, 0x1e, ??_GCGruntCreationPoint@@UAEPAXI@Z)
RVA_COMPGEN(0x00010730, 0x44, ??1CGruntCreationPoint@@UAE@XZ)
RVA_COMPGEN(0x000107c0, 0x1e, ??_GCWarlord@@UAEPAXI@Z)
RVA_COMPGEN(0x000107f0, 0x55, ??1CWarlord@@UAE@XZ)
RVA_COMPGEN(0x00010890, 0x1e, ??_GCExitTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x000108c0, 0x44, ??1CExitTrigger@@UAE@XZ)
RVA_COMPGEN(0x00010950, 0x1e, ??_GCWormhole@@UAEPAXI@Z)
RVA_COMPGEN(0x00010980, 0x44, ??1CWormhole@@UAE@XZ)
RVA_COMPGEN(0x00010a80, 0x1e, ??_GCSecretTeleporterTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x00010ab0, 0x44, ??1CSecretTeleporterTrigger@@UAE@XZ)

RVA(0x00010b20, 0x4b)
CSecretLevelTrigger::CSecretLevelTrigger() : CUserLogic(CUserLogic::INLINE_BASE) {}

RVA_COMPGEN(0x00010c20, 0x1e, ??_GCSecretLevelTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x00010c50, 0x44, ??1CSecretLevelTrigger@@UAE@XZ)
RVA_COMPGEN(0x00010ce0, 0x1e, ??_GCGruntPuddle@@UAEPAXI@Z)
RVA_COMPGEN(0x00010d10, 0x44, ??1CGruntPuddle@@UAE@XZ)
RVA_COMPGEN(0x00010da0, 0x1e, ??_GCTeleporter@@UAEPAXI@Z)
RVA_COMPGEN(0x00010dd0, 0x44, ??1CTeleporter@@UAE@XZ)
RVA_COMPGEN(0x00010e60, 0x1e, ??_GCFortressFlag@@UAEPAXI@Z)
RVA_COMPGEN(0x00010e90, 0x44, ??1CFortressFlag@@UAE@XZ)
RVA_COMPGEN(0x00010f90, 0x1e, ??_GCWarpStonePad@@UAEPAXI@Z)
RVA_COMPGEN(0x00010fc0, 0x44, ??1CWarpStonePad@@UAE@XZ)
RVA_COMPGEN(0x000110c0, 0x1e, ??_GCTileTriggerSwitch@@UAEPAXI@Z)
RVA_COMPGEN(0x000110f0, 0x44, ??1CTileTriggerSwitch@@UAE@XZ)

RVA(0x00011160, 0x4b)
CTileTrigger::CTileTrigger() : CUserLogic(CUserLogic::INLINE_BASE) {}

RVA_COMPGEN(0x00011260, 0x1e, ??_GCTileTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x00011290, 0x44, ??1CTileTrigger@@UAE@XZ)
RVA_COMPGEN(0x00011390, 0x1e, ??_GCBrickz@@UAEPAXI@Z)
RVA_COMPGEN(0x000113c0, 0x44, ??1CBrickz@@UAE@XZ)
RVA_COMPGEN(0x00011450, 0x1e, ??_GCCheckpointTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x00011480, 0x44, ??1CCheckpointTrigger@@UAE@XZ)
RVA_COMPGEN(0x00011510, 0x1e, ??_GCTileSecretTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x00011540, 0x44, ??1CTileSecretTrigger@@UAE@XZ)
RVA_COMPGEN(0x000115d0, 0x1e, ??_GCGiantRock@@UAEPAXI@Z)
RVA_COMPGEN(0x00011600, 0x44, ??1CGiantRock@@UAE@XZ)
RVA_COMPGEN(0x00011690, 0x1e, ??_GCCoveredPowerup@@UAEPAXI@Z)
RVA_COMPGEN(0x000116c0, 0x44, ??1CCoveredPowerup@@UAE@XZ)
RVA_COMPGEN(0x000117c0, 0x1e, ??_GCTileTriggerTransition@@UAEPAXI@Z)
RVA_COMPGEN(0x000117f0, 0x44, ??1CTileTriggerTransition@@UAE@XZ)
RVA_COMPGEN(0x000118f0, 0x1e, ??_GCCursorSnapSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00011920, 0x44, ??1CCursorSnapSprite@@UAE@XZ)
RVA_COMPGEN(0x00011a20, 0x1e, ??_GCLevelTime@@UAEPAXI@Z)
RVA_COMPGEN(0x00011a50, 0x44, ??1CLevelTime@@UAE@XZ)
RVA_COMPGEN(0x00011b50, 0x1e, ??_GCStatusBarSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00011b80, 0x44, ??1CStatusBarSprite@@UAE@XZ)
RVA_COMPGEN(0x00011c10, 0x1e, ??_GCToyPeek@@UAEPAXI@Z)
RVA_COMPGEN(0x00011c40, 0x44, ??1CToyPeek@@UAE@XZ)
RVA_COMPGEN(0x00011cd0, 0x1e, ??_GCInGameIcon@@UAEPAXI@Z)
RVA_COMPGEN(0x00011d00, 0x44, ??1CInGameIcon@@UAE@XZ)
RVA_COMPGEN(0x00011d90, 0x1e, ??_GCInGameText@@UAEPAXI@Z)
RVA_COMPGEN(0x00011dc0, 0x44, ??1CInGameText@@UAE@XZ)
RVA_COMPGEN(0x00011e50, 0x1e, ??_GCGruntSelectedSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00011e80, 0x44, ??1CGruntSelectedSprite@@UAE@XZ)

RVA(0x00011ef0, 0x4b)
CGruntHealthSprite::CGruntHealthSprite() : CUserLogic(CUserLogic::INLINE_BASE) {}

RVA_COMPGEN(0x00011f80, 0x1e, ??_GCGruntHealthSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00011fb0, 0x44, ??1CGruntHealthSprite@@UAE@XZ)
RVA_COMPGEN(0x00012040, 0x1e, ??_GCGruntStaminaSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00012070, 0x44, ??1CGruntStaminaSprite@@UAE@XZ)
RVA_COMPGEN(0x00012100, 0x1e, ??_GCGruntToyTimeSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00012130, 0x44, ??1CGruntToyTimeSprite@@UAE@XZ)
RVA_COMPGEN(0x000121c0, 0x1e, ??_GCGruntWingzTimeSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x000121f0, 0x44, ??1CGruntWingzTimeSprite@@UAE@XZ)
RVA_COMPGEN(0x00012280, 0x1e, ??_GCGruntToySprite@@UAEPAXI@Z)
RVA_COMPGEN(0x000122b0, 0x44, ??1CGruntToySprite@@UAE@XZ)
RVA_COMPGEN(0x00012340, 0x1e, ??_GCGruntPowerupSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x00012370, 0x44, ??1CGruntPowerupSprite@@UAE@XZ)
RVA_COMPGEN(0x00012400, 0x1e, ??_GCLightFx@@UAEPAXI@Z)
RVA_COMPGEN(0x00012430, 0x44, ??1CLightFx@@UAE@XZ)
RVA_COMPGEN(0x000124c0, 0x1e, ??_GCObjectDropper@@UAEPAXI@Z)
RVA_COMPGEN(0x000124f0, 0x44, ??1CObjectDropper@@UAE@XZ)
RVA_COMPGEN(0x00012580, 0x1e, ??_GCDroppedObject@@UAEPAXI@Z)
RVA_COMPGEN(0x000125b0, 0x44, ??1CDroppedObject@@UAE@XZ)
RVA_COMPGEN(0x00012640, 0x1e, ??_GCDroppedObjectShadow@@UAEPAXI@Z)
RVA_COMPGEN(0x00012670, 0x44, ??1CDroppedObjectShadow@@UAE@XZ)

RVA(0x000126e0, 0x1fc)
CProjectile::CProjectile() : CMovingLogic(CMotionState::INLINE_BASE) {}

RVA_COMPGEN(0x00012980, 0x1e, ??_GCProjectile@@UAEPAXI@Z)
RVA_COMPGEN(0x000129d0, 0x1e, ??_GCBoomerang@@UAEPAXI@Z)
RVA_COMPGEN(0x00012a00, 0x5, ??1CBoomerang@@UAE@XZ)
RVA_COMPGEN(0x00012a40, 0x1e, ??_GCTimeBomb@@UAEPAXI@Z)
RVA_COMPGEN(0x00012a70, 0x44, ??1CTimeBomb@@UAE@XZ)
RVA_COMPGEN(0x00012b00, 0x1e, ??_GCStaticHazard@@UAEPAXI@Z)
RVA_COMPGEN(0x00012b30, 0x44, ??1CStaticHazard@@UAE@XZ)
RVA_COMPGEN(0x00012c30, 0x1e, ??_GCToobSpikez@@UAEPAXI@Z)
RVA_COMPGEN(0x00012c60, 0x44, ??1CToobSpikez@@UAE@XZ)
RVA_COMPGEN(0x00012d60, 0x1e, ??_GCParticlez@@UAEPAXI@Z)
RVA_COMPGEN(0x00012d90, 0x44, ??1CParticlez@@UAE@XZ)
RVA_COMPGEN(0x00012e90, 0x1e, ??_GCExplosion@@UAEPAXI@Z)
RVA_COMPGEN(0x00012ec0, 0x44, ??1CExplosion@@UAE@XZ)
RVA_COMPGEN(0x00012f50, 0x1e, ??_GCRollingBall@@UAEPAXI@Z)
RVA_COMPGEN(0x00012f80, 0x44, ??1CRollingBall@@UAE@XZ)
RVA_COMPGEN(0x00013010, 0x1e, ??_GCSpotLight@@UAEPAXI@Z)
RVA_COMPGEN(0x00013040, 0x44, ??1CSpotLight@@UAE@XZ)
RVA_COMPGEN(0x000130d0, 0x1e, ??_GCKitchenSlime@@UAEPAXI@Z)
RVA_COMPGEN(0x00013100, 0x44, ??1CKitchenSlime@@UAE@XZ)

RVA(0x00013170, 0x7b)
CPathHazard::CPathHazard() : CUserLogic(CUserLogic::INLINE_BASE) {}

RVA_COMPGEN(0x00013250, 0x1e, ??_GCPathHazard@@UAEPAXI@Z)
RVA_COMPGEN(0x00013280, 0x44, ??1CPathHazard@@UAE@XZ)
RVA_COMPGEN(0x00013310, 0x1e, ??_GCRainCloud@@UAEPAXI@Z)
RVA_COMPGEN(0x00013340, 0x44, ??1CRainCloud@@UAE@XZ)
RVA_COMPGEN(0x000133d0, 0x1e, ??_GCUFO@@UAEPAXI@Z)
RVA_COMPGEN(0x00013400, 0x44, ??1CUFO@@UAE@XZ)

RVA(0x00013470, 0x4b)
CVoiceTrigger::CVoiceTrigger() : CUserLogic(CUserLogic::INLINE_BASE) {}

RVA_COMPGEN(0x00013570, 0x1e, ??_GCVoiceTrigger@@UAEPAXI@Z)
RVA_COMPGEN(0x000135a0, 0x44, ??1CVoiceTrigger@@UAE@XZ)

DATA(0x00229a50)
char g_syncErrMsgBuf[0x80];
DATA(0x00229ad0)
i32 g_serialCounter;

GZ_ENUM_CONST_BEGIN(SerialSyncMarker)
    SERIAL_SYNC_MARKER_BASE = 0x1234666
GZ_ENUM_CONST_END(SerialSyncMarker)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00013610, 0x8c)
i32 SerializeSyncMarker(CFileMemBase* arc, i32 mode, const char* name, i32 line) {
    SerialMode serialMode = static_cast<SerialMode>(mode);
    if (serialMode == SERIAL_SAVE) {
        i32 marker = g_serialCounter + SERIAL_SYNC_MARKER_BASE;
        arc->Write(&marker, sizeof(marker));
        return 1;
    }
    if (serialMode == SERIAL_LOAD) {
        i32 readVal;
        arc->Read(&readVal, sizeof(readVal));
        if (readVal != g_serialCounter + SERIAL_SYNC_MARKER_BASE) {
            wsprintfA(g_syncErrMsgBuf, "save/load out of sync at %s, %d", name, line);
            g_gameReg->ShowModalMessage(g_syncErrMsgBuf);
            return 0;
        }
    }
    return 1;
}

RVA(0x000136d0, 0x184)
CMotionState::CMotionState() {
    InitializeDefaults();
}

RVA(0x000138d0, 0x4b)
CUserLogic::CUserLogic() {}

RVA(0x00013940, 0x1e1)
CMovingLogic::CMovingLogic()
    : CUserLogic(CUserLogic::INLINE_BASE), m_motion(CMotionState::INLINE_BASE) {}

RVA_COMPGEN(0x00013bd0, 0x44, ??1CMovingLogic@@UAE@XZ)
RVA_COMPGEN(0x00013c40, 0x1e, ??_GCMovingLogic@@UAEPAXI@Z)
