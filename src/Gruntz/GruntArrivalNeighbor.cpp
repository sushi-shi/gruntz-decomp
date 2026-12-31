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
b32 CGrunt::StepPostGuardBehavior() {
    switch (m_aiState) {
        case AISTATE_SEEK:
            break;

        case AISTATE_ATTACK:
            if (m_inCombat == false) {
                m_aiState = AISTATE_SEEK;
            }
            if (m_inCombat != false) {
                if (m_attackQueued == false && m_attackWindupActive == false
                    && m_stamina >= STAMINA_FULL) {
                    TryAttackRememberedTarget(1);
                }
            } else {
                CGrunt* enemy = m_triggerMgr->FindNearestEnemy(this);
                if (enemy != NULL && m_inCombat == false && m_stamina >= STAMINA_FULL
                    && IsWithinReach(
                        enemy->GetSpriteObject()->m_screenX,
                        enemy->GetSpriteObject()->m_screenY
                    )
                    && IsGruntAtSavedScreenPos(enemy)) {
                    ATTACK_GRUNT(enemy);
                }
            }
            break;
    }
    return true;
}
