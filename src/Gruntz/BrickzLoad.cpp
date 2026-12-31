#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <Gruntz/BrickStackInline.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BrickzNeighborMacros.h>
#include <Gruntz/BridgeTileId.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>

#include <stdlib.h>

static inline void MarkExitArea(CGruntzMapMgr* grid, CGameObject* obj) {
    i32 tileX = obj->m_screenX / TILE_SIZE_PX;
    i32 tileY = obj->m_screenY / TILE_SIZE_PX;
    for (i32 xo = -1; xo < 2; xo++) {
        i32 cx = tileX + xo;
        for (i32 yo = -1; yo < 2; yo++) {
            Coord cell;
            grid->m_arr.Add(g_coordPool.PopCopy(*cell.Set(cx, tileY + yo)));
        }
    }

    for (i32 k = 0; k < grid->m_arr.GetSize(); k++) {
        Coord* elem = static_cast<Coord*>(grid->m_arr[k]);
        if (elem != NULL && static_cast<u32>(elem->m_x) < grid->m_width
            && static_cast<u32>(elem->m_y) < grid->m_height) {
            grid->m_cellPool[elem->m_y * grid->m_width + elem->m_x].m_flags =
                IDX(CELL_FLAG_EXIT_AREA);
            grid->m_cellPool[elem->m_y * grid->m_width + elem->m_x].m_tileId = 0;

            g_coordPool.Push(elem);
        }
    }
    grid->m_arr.RemoveAll();
}

RVA(0x000810f0, 0xa80)
i32 CGruntzMapMgr::BuildCellAttributes(i32 width, i32 height) {
    m_attrMgr = g_gameReg->m_world;
    CLevelPlane* grid = m_attrMgr->m_level->m_mainPlane;
    if (grid == NULL) {
        return 0;
    }
    AllocGrid(width, height, NULL);
    m_reserved90 = 0;

    i32 totalWeight = g_buteMgr.GetInt("Brickz", "Brown");
    i32 brownThreshold = totalWeight;
    totalWeight += g_buteMgr.GetInt("Brickz", "Red");
    i32 redThreshold = totalWeight;
    totalWeight += g_buteMgr.GetInt("Brickz", "Blue");
    i32 blueThreshold = totalWeight;
    totalWeight += g_buteMgr.GetInt("Brickz", "Gold");
    i32 goldThreshold = totalWeight;
    totalWeight += g_buteMgr.GetInt("Brickz", "Black");

    BrickzCell* cell = m_cellPool;
    for (u32 tileY = 0; tileY < m_height; tileY++) {
        for (u32 tileX = 0; tileX < m_width; tileX++, cell++) {
            i32 tileId = grid->m_tileHandles[grid->m_tileRowOffsets[tileY] + tileX];
            if (tileId != -1) {
                tileId &= 0xffff;
            }
            cell->m_flags = 0;
            cell->m_occupantId = -1;
            cell->m_objectId = 0;
            cell->m_tileId = -1;

            if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                BridgeTileId bridgeTile = static_cast<BridgeTileId>(tileId);
                if (bridgeTile == BRIDGETILE_WATER_UP_ALT) {
                    SET_LEVEL_PLANE_CELL(grid, tileX, tileY, IDX(BRIDGETILE_WATER_UP));
                    tileId = IDX(BRIDGETILE_WATER_UP);
                } else if (bridgeTile == BRIDGETILE_DEATH_UP_ALT) {
                    SET_LEVEL_PLANE_CELL(grid, tileX, tileY, IDX(BRIDGETILE_DEATH_UP));
                    tileId = IDX(BRIDGETILE_DEATH_UP);
                }
            }

            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                switch (static_cast<BrickTileId>(tileId)) {
                    case BRICKTILE_BROWN_1:
                    case BRICKTILE_RED_1:
                    case BRICKTILE_BLUE_1:
                    case BRICKTILE_GOLD_1:
                    case BRICKTILE_BLACK_1:
                        tileId = IDX(PickOneBrickStack(
                            RollBrickColor(totalWeight),
                            brownThreshold,
                            redThreshold,
                            blueThreshold,
                            goldThreshold
                        ));
                        break;
                    case BRICKTILE_BROWN_2:
                    case BRICKTILE_RED_2_LOW:
                    case BRICKTILE_RED_2_TOP:
                    case BRICKTILE_BLUE_2_LOW:
                    case BRICKTILE_BLUE_2_TOP:
                    case BRICKTILE_GOLD_2_LOW:
                    case BRICKTILE_GOLD_2_TOP:
                    case BRICKTILE_BLACK_2_LOW:
                    case BRICKTILE_BLACK_2_TOP:
                        tileId = IDX(PickTwoBrickStack(
                            RollBrickColor(totalWeight),
                            brownThreshold,
                            redThreshold,
                            blueThreshold,
                            goldThreshold
                        ));
                        break;
                    case BRICKTILE_BROWN_3:
                    case BRICKTILE_RED_3_LOW:
                    case BRICKTILE_RED_3_MID:
                    case BRICKTILE_RED_3_TOP:
                    case BRICKTILE_BLUE_3_LOW:
                    case BRICKTILE_BLUE_3_MID:
                    case BRICKTILE_BLUE_3_TOP:
                    case BRICKTILE_GOLD_3_LOW:
                    case BRICKTILE_GOLD_3_MID:
                    case BRICKTILE_GOLD_3_TOP:
                    case BRICKTILE_BLACK_3_LOW:
                    case BRICKTILE_BLACK_3_MID:
                    case BRICKTILE_BLACK_3_TOP:
                        tileId = IDX(PickThreeBrickStack(
                            RollBrickColor(totalWeight),
                            brownThreshold,
                            redThreshold,
                            blueThreshold,
                            goldThreshold
                        ));
                        break;
                    default:
                        break;
                }
                SET_LEVEL_PLANE_CELL(grid, tileX, tileY, tileId);
            }

            BrickzCell* tile = &m_rows[tileY][tileX];
            TileCollisionKind typeCode = m_attrMgr->m_level->LookupTile(tileX, tileY);
            tile->SetTileAttributes(tileId, typeCode);

            for (i32 neighborTileX = static_cast<i32>(tileX) - 1;
                 neighborTileX <= static_cast<i32>(tileX) + 1;
                 neighborTileX++) {
                for (i32 neighborTileY = static_cast<i32>(tileY) - 1;
                     neighborTileY <= static_cast<i32>(tileY) + 1;
                     neighborTileY++) {
                    if (neighborTileY < 0
                        || static_cast<u32>(neighborTileY) >= static_cast<u32>(m_height)
                        || neighborTileX <= 0
                        || static_cast<u32>(neighborTileX) >= static_cast<u32>(m_width)) {
                        continue;
                    }
                    BrickzCell* nc = &m_rows[neighborTileY][neighborTileX];
                    i32 nf = nc->m_flags & ~IDX(CELL_FLAG_WATER_CROSSING);
                    nc->m_flags = nf;
                    if ((nf & IDX(CELL_FLAG_WATER)) == 0) {
                        continue;
                    }
                    DECLARE_BRICKZ_NEIGHBORS(nc, neighborTileX, neighborTileY)
                    if (BRICKZ_OPPOSITE_NEIGHBORS_OPEN) {
                        nc->m_flags = nf | IDX(CELL_FLAG_WATER_CROSSING);
                    }
                }
            }
        }
    }

    CDDrawChildGroup* childGroup = g_gameReg->m_world->m_childGroup;
    for (CGameObject* obj = childGroup->FirstChild(); obj != NULL;
         obj = g_gameReg->m_world->m_childGroup->NextChild()) {

        if (obj->m_logicRecord->m_dispatch == &DispatchExitTriggerLogic) {
            MarkExitArea(this, obj);
        }
    }

    m_dirty = true;
    return 1;
}
