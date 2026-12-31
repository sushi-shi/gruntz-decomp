#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f26f0, 0x106)
i32 CGrunt::StepPostGuardBehavior() {
    switch (m_aiState) {
        case AISTATE_SEEK:
            return 1;
        case AISTATE_ATTACK:
            break;
        default:
            return 1;
    }

    if (m_inCombat == false) {
        m_aiState = AISTATE_SEEK;
    }
    if (m_inCombat != false) {
        if (m_attackQueued != false) {
            return 1;
        }
        if (m_attackWindupActive != false) {
            return 1;
        }
        if (m_stamina < STAMINA_FULL) {
            return 1;
        }
        TryAttackRememberedTarget(1);
        return 1;
    }

    CGrunt* occ = m_triggerMgr->FindNearestEnemy(this);
    if (occ == NULL) {
        return 1;
    }
    if (m_inCombat != false) {
        return 1;
    }
    if (m_stamina < STAMINA_FULL) {
        return 1;
    }
    if (IsWithinReach(occ->GetSpriteObject()->m_screenX, occ->GetSpriteObject()->m_screenY) == 0) {
        return 1;
    }
    if (!IsGruntAtSavedScreenPos(occ)) {
        return 1;
    }
    ATTACK_GRUNT(occ);
    return 1;
}
