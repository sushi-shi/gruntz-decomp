#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>
#include <ZTools/BitSet.h>

#include <limits.h>
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000350d0, 0xfa)
b32 CBattlezAiController::RouteToNearestGooPuddle(CGrunt* unit) {
    if (static_cast<u32>(unit->GetDwell()) > static_cast<u32>(m_gooPuddleSearchDelay)) {
        POSITION pos = m_triggerMgr->GetPuddleHeadPosition();
        CGruntPuddle* best = NULL;
        i32 bestDist = INT_MAX;
        while (pos != NULL) {
            CGruntPuddle* cand = m_triggerMgr->GetPuddleAt(pos);
            m_triggerMgr->GetNextPuddle(pos);
            if (cand->IsPending() == false) {
                i32 candX = cand->GetTileX();
                i32 candY = cand->GetTileY();
                CGameObject* object = unit->GetSpriteObject();
                i32 screenX = object->m_screenX;
                i32 screenY = object->m_screenY;
                Coord current = ScreenTile(unit);
                if (candX != current.m_x || candY != current.m_y) {
                    i32 dx = candX - (screenX >> TILE_SHIFT_PX);
                    dx = abs(dx);
                    i32 dy = candY - (screenY >> TILE_SHIFT_PX);
                    dy = abs(dy);
                    i32 dist = SquaredDistance(dx, dy);
                    if (dist < bestDist) {
                        bestDist = dist;
                        best = cand;
                    }
                }
            }
        }
        if (best != NULL) {
            RouteUnitTo(
                unit,
                best->GetTileX(),
                best->GetTileY(),
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                0,
                0
            );
        }
        unit->ResetDwell();
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00035210, 0x4f)
b32 CBattlezAiController::HasAvailableGooPuddleAt(i32 tileX, i32 tileY) {
    CTriggerMgr* manager = m_game->GetTriggerMgr();
    POSITION pos = manager->GetPuddleHeadPosition();
    while (pos != NULL) {
        CGruntPuddle* puddle = manager->GetNextPuddle(pos);
        if (puddle != NULL && puddle->GetTileX() == tileX && puddle->GetTileY() == tileY
            && puddle->IsPending() == false) {
            return true;
        }
    }
    return false;
}
