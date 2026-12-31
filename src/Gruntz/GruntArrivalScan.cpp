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
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntRandomPointMacros.h>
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

RVA(0x000ec670, 0x298)
b32 CGrunt::StepBomberBehavior() {
    CGrunt* enemy = m_triggerMgr->FindNearestEnemy(this);
    m_defenderPx = m_lastTilePx;
    if (enemy != NULL && GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
        if (static_cast<u32>(m_dwell) > 250) {
            Coord targetTile = ScreenTile(enemy);
            if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, m_arrivalFlags, 1, 0)) {
                CGameObject* object = enemy->GetSpriteObject();
                if (m_triggerMgr->UseEquippedToolAt(
                        m_playerIndex,
                        m_unitIndex,
                        object->m_screenX,
                        object->m_screenY
                    )
                    == -1) {
                    m_dwell = 0;
                    if (m_blockedVoicePending != false) {
                        PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
                        m_blockedVoicePending = false;
                        m_dwell = 0;
                        return true;
                    }
                }
            }
            m_dwell = 0;
        }
        return true;
    }

    if (static_cast<u32>(m_dwell) > DWELL_SEEK_PATH_MS && m_idleVariantActive == false
        && m_hasExtent != false && static_cast<u32>(m_dwell) > DWELL_STUCK_RESET_MS) {
        if (IsArrivalRerollPending()) {
            CGameObject* object = m_object;
            SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST(object, spanX, spanY, destination)
            MoveToTile(destination.m_x, destination.m_y, 0, m_arrivalFlags, 1, 0);
            i32 routeLength = CoordCount();
            if (routeLength != 0 && routeLength > Max(spanX, spanY)) {
                SetEntrancePos(1, 1);
            }
        } else {
            ResetArrivalReroll();
        }
        m_blockedVoicePending = true;
        m_dwell = 0;
    }
    return true;
}
