#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/GameRand.h>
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
            i32 tileId = grid->GetTileHandle(tileX, tileY);
            if (tileId != -1) {
                tileId &= 0xffff;
            }
            cell->m_flags = 0;
            cell->m_occupantId = -1;
            cell->m_objectId = 0;
            cell->m_tileId = -1;

            if (g_gameReg->IsEasyMode()) {
                BridgeTileId bridgeTile = static_cast<BridgeTileId>(tileId);
                if (bridgeTile == BRIDGETILE_WATER_UP_ALT) {
                    grid->SetCell(tileX, tileY, IDX(BRIDGETILE_WATER_UP));
                    tileId = IDX(BRIDGETILE_WATER_UP);
                } else if (bridgeTile == BRIDGETILE_DEATH_UP_ALT) {
                    grid->SetCell(tileX, tileY, IDX(BRIDGETILE_DEATH_UP));
                    tileId = IDX(BRIDGETILE_DEATH_UP);
                }
            }

            if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                switch (static_cast<BrickTileId>(tileId)) {
                    case BRICKTILE_BROWN_1:
                    case BRICKTILE_RED_1:
                    case BRICKTILE_BLUE_1:
                    case BRICKTILE_GOLD_1:
                    case BRICKTILE_BLACK_1: {
                        i32 colorRoll = GetRandom(1, totalWeight);
                        if (colorRoll <= brownThreshold) {
                            tileId = IDX(BRICKTILE_BROWN_1);
                        } else if (colorRoll <= redThreshold) {
                            tileId = IDX(BRICKTILE_RED_1);
                        } else if (colorRoll <= blueThreshold) {
                            tileId = IDX(BRICKTILE_BLUE_1);
                        } else if (colorRoll <= goldThreshold) {
                            tileId = IDX(BRICKTILE_GOLD_1);
                        } else {
                            tileId = IDX(BRICKTILE_BLACK_1);
                        }
                        break;
                    }
                    case BRICKTILE_BROWN_2:
                    case BRICKTILE_RED_2_LOW:
                    case BRICKTILE_RED_2_TOP:
                    case BRICKTILE_BLUE_2_LOW:
                    case BRICKTILE_BLUE_2_TOP:
                    case BRICKTILE_GOLD_2_LOW:
                    case BRICKTILE_GOLD_2_TOP:
                    case BRICKTILE_BLACK_2_LOW:
                    case BRICKTILE_BLACK_2_TOP: {
                        i32 colorRoll = GetRandom(1, totalWeight);
                        if (colorRoll <= brownThreshold) {
                            tileId = IDX(BRICKTILE_BROWN_2);
                        } else if (colorRoll <= redThreshold) {
                            tileId =
                                IDX((GetRandom(1, BRICK_COLOR_ROLL_PERCENT_MAX)
                                     <= BRICK_TWO_STACK_TOP_PERCENT)
                                        ? BRICKTILE_RED_2_TOP
                                        : BRICKTILE_RED_2_LOW);
                        } else if (colorRoll <= blueThreshold) {
                            tileId =
                                IDX((GetRandom(1, BRICK_COLOR_ROLL_PERCENT_MAX)
                                     <= BRICK_TWO_STACK_TOP_PERCENT)
                                        ? BRICKTILE_BLUE_2_TOP
                                        : BRICKTILE_BLUE_2_LOW);
                        } else if (colorRoll <= goldThreshold) {
                            tileId =
                                IDX((GetRandom(1, BRICK_COLOR_ROLL_PERCENT_MAX)
                                     <= BRICK_TWO_STACK_TOP_PERCENT)
                                        ? BRICKTILE_GOLD_2_TOP
                                        : BRICKTILE_GOLD_2_LOW);
                        } else {
                            tileId =
                                IDX((GetRandom(1, BRICK_COLOR_ROLL_PERCENT_MAX)
                                     <= BRICK_TWO_STACK_TOP_PERCENT)
                                        ? BRICKTILE_BLACK_2_TOP
                                        : BRICKTILE_BLACK_2_LOW);
                        }
                        break;
                    }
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
                    case BRICKTILE_BLACK_3_TOP: {
                        i32 colorRoll = GetRandom(1, totalWeight);
                        if (colorRoll <= brownThreshold) {
                            tileId = IDX(BRICKTILE_BROWN_3);
                        } else if (colorRoll <= redThreshold) {
                            i32 layerRoll = GetRandom(1, BRICK_THREE_STACK_LAYER_ROLL_MAX);
                            if (layerRoll <= BRICK_THREE_STACK_LOW_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_RED_3_LOW);
                            } else if (layerRoll <= BRICK_THREE_STACK_MIDDLE_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_RED_3_MID);
                            } else {
                                tileId = IDX(BRICKTILE_RED_3_TOP);
                            }
                        } else if (colorRoll <= blueThreshold) {
                            i32 layerRoll = GetRandom(1, BRICK_THREE_STACK_LAYER_ROLL_MAX);
                            if (layerRoll <= BRICK_THREE_STACK_LOW_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_BLUE_3_LOW);
                            } else if (layerRoll <= BRICK_THREE_STACK_MIDDLE_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_BLUE_3_MID);
                            } else {
                                tileId = IDX(BRICKTILE_BLUE_3_TOP);
                            }
                        } else if (colorRoll <= goldThreshold) {
                            i32 layerRoll = GetRandom(1, BRICK_THREE_STACK_LAYER_ROLL_MAX);
                            if (layerRoll <= BRICK_THREE_STACK_LOW_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_GOLD_3_LOW);
                            } else if (layerRoll <= BRICK_THREE_STACK_MIDDLE_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_GOLD_3_MID);
                            } else {
                                tileId = IDX(BRICKTILE_GOLD_3_TOP);
                            }
                        } else {
                            i32 layerRoll = GetRandom(1, BRICK_THREE_STACK_LAYER_ROLL_MAX);
                            if (layerRoll <= BRICK_THREE_STACK_LOW_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_BLACK_3_LOW);
                            } else if (layerRoll <= BRICK_THREE_STACK_MIDDLE_ROLL_MAX) {
                                tileId = IDX(BRICKTILE_BLACK_3_MID);
                            } else {
                                tileId = IDX(BRICKTILE_BLACK_3_TOP);
                            }
                        }
                        break;
                    }
                    default:
                        break;
                }
                grid->SetCell(tileX, tileY, tileId);
            }

            ComputeCellFlags(tileX, tileY, tileId);
        }
    }

    CDynamicMgr* childGroup = g_gameReg->m_world->m_childGroup;
    for (CDynamic* obj = childGroup->FirstChild(); obj != NULL;
         obj = g_gameReg->m_world->m_childGroup->NextChild()) {

        if (obj->m_logicRecord->m_dispatch == &ExitTrigger) {
            i32 tileX = obj->m_screenX / TILE_SIZE_PX;
            i32 tileY = obj->m_screenY / TILE_SIZE_PX;
            for (i32 xo = -1; xo < 2; xo++) {
                i32 cx = tileX + xo;
                for (i32 yo = -1; yo < 2; yo++) {
                    Coord cell;
                    m_arr.Add(g_coordPool.PopCopy(*cell.Set(cx, tileY + yo)));
                }
            }

            for (i32 k = 0; k < m_arr.GetSize(); k++) {
                Coord* elem = static_cast<Coord*>(m_arr[k]);
                if (elem != NULL && static_cast<u32>(elem->m_x) < m_width
                    && static_cast<u32>(elem->m_y) < m_height) {
                    m_cellPool[elem->m_y * m_width + elem->m_x].m_flags = IDX(CELL_FLAG_EXIT_AREA);
                    m_cellPool[elem->m_y * m_width + elem->m_x].m_tileId = 0;

                    g_coordPool.Push(elem);
                }
            }
            m_arr.RemoveAll();
        }
    }

    m_dirty = true;
    return 1;
}
