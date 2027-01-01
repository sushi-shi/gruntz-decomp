#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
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
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WorldMgr.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f7d90, 0x171)
b32 CGrunt::UpdateToyThief() {
    m_defenderPx = m_tilePx;
    if (m_carriedToyType == PICKUP_NONE) {
        m_aiType = AI_POSTGUARD;
        m_aiState = AISTATE_SEEK;
        ResetDwell();
        return true;
    }

    CGrunt* enemy = m_gruntMgr->GetClosestEnemyGrunt(this);
    if (enemy == NULL || enemy->IsEntranceCommitted() == false) {
        return true;
    }
    if (IsGruntAtSavedScreenPos(enemy)
        && IsPtInToyAA(enemy->GetSpriteObject()->m_screenX, enemy->GetSpriteObject()->m_screenY)) {
        g_gameReg->GetGruntMgr()->UseToy(
            m_playerIndex,
            m_unitIndex,
            enemy->GetSpriteObject()->m_screenX,
            enemy->GetSpriteObject()->m_screenY
        );
    } else if (static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
        if (GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
            CPoint targetTile = ScreenTile(enemy);
            MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), 1, 0);
            ResetDwell();
            if (m_enemyDetectVoicePending != false) {
                PlayVoiceInView(VOICE_ENEMYDETECT);
                m_enemyDetectVoicePending = false;
            }
        } else {
            // Retail bug: with no enemy near the cry should be made ready again. Nothing here sets
            // it.
            m_enemyDetectVoicePending = false;
        }
    }
    return true;
}
