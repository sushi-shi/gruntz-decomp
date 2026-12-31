#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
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
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f7d90, 0x171)
b32 CGrunt::StepToyerBehavior() {
    m_defenderPx = m_lastTilePx;
    if (m_carriedToyType == PICKUP_NONE) {
        m_aiType = AI_POSTGUARD;
        m_aiState = AISTATE_SEEK;
        m_dwell = 0;
        return true;
    }

    CGrunt* enemy = m_triggerMgr->FindNearestEnemy(this);
    if (enemy == NULL || enemy->IsEntranceCommitted() == false) {
        return true;
    }
    if (IsGruntAtSavedScreenPos(enemy)
        && IsInToyUseRange(
            enemy->GetSpriteObject()->m_screenX,
            enemy->GetSpriteObject()->m_screenY
        )) {
        g_gameReg->GetTriggerMgr()->UseToyAt(
            m_playerIndex,
            m_unitIndex,
            enemy->GetSpriteObject()->m_screenX,
            enemy->GetSpriteObject()->m_screenY
        );
    } else if (static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS) {
        if (GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
            Coord targetTile = ScreenTile(enemy);
            MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0);
            m_dwell = 0;
            if (m_blockedVoicePending != false) {
                PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
                m_blockedVoicePending = false;
            }
        } else {
            m_blockedVoicePending = false;
        }
    }
    return true;
}
