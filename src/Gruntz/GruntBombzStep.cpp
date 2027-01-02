#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntRandomPointMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ec670, 0x298)
b32 CGrunt::UpdateBombz() {
    CGrunt* enemy = m_gruntMgr->GetClosestEnemyGrunt(this);
    m_defenderPx = m_tilePx;
    if (enemy != NULL && IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
        if (static_cast<u32>(GetDwell()) > DWELL_BOMBER_REPATH_MS) {
            CPoint targetTile = ScreenTile(enemy);
            if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0)) {
                CDynamic* object = enemy->GetSpriteObject();
                if (m_gruntMgr
                        ->UseTool(m_playerIndex, m_unitIndex, object->m_screenX, object->m_screenY)
                    == UNIT_ACTION_OUT_OF_RANGE) {
                    ResetDwell();
                    if (m_enemyDetectVoicePending != false) {
                        PlayVoiceInView(VOICE_ENEMYDETECT);
                        m_enemyDetectVoicePending = false;
                        ResetDwell();
                        return true;
                    }
                }
            }
            ResetDwell();
        }
        return true;
    }

    if (static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS && m_idleVariantActive == false
        && m_hasExtent != false && static_cast<u32>(GetDwell()) > DWELL_WANDER_MS) {
        if (IsArrivalRerollPending()) {
            CDynamic* object = m_object;
            SELECT_RANDOM_EXTENT_POINT(object, spanX, spanY, destination)
            MoveToTile(destination.x, destination.y, 0, GetBlockedMask(), true, 0);
            i32 routeLength = CoordCount();
            if (routeLength != 0 && routeLength > Max(spanX, spanY)) {
                StopGrunt(true, true);
            }
        } else {
            ResetArrivalReroll();
        }
        m_enemyDetectVoicePending = true;
        ResetDwell();
    }
    return true;
}
